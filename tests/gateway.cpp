#include "mcp_service.hpp"
#include <fstream>
#include <future>
#include <iostream>
#include <set>
#include <cymcp/insight.hpp>
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/Trace.hpp>
#endif

namespace {
using namespace cyhub;
void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
Json request(McpService& server, const std::string& method, const Json& params,
             const cymcp::CallContext& context = {}) {
    static std::atomic_uint64_t id{0};
    return server.handle({{"jsonrpc", "2.0"}, {"id", ++id}, {"method", method}, {"params", params}}, context);
}
Json rpc(McpService& server, const std::string& method, const Json& params,
         const cymcp::CallContext& context = {}) {
    const auto reply = request(server, method, params, context);
    if (reply.contains("error")) throw std::runtime_error(reply.at("error").dump());
    return reply.at("result");
}
void initialize(McpService& server) {
    rpc(server, "initialize", {{"protocolVersion", "2025-11-25"}, {"capabilities", Json::object()},
                              {"clientInfo", {{"name", "CyHub tests"}, {"version", "1"}}}});
}
Json tool_reply(McpService& server, const std::string& name, const Json& args,
                const cymcp::CallContext& context = {}) {
    return rpc(server, "tools/call", {{"name", name}, {"arguments", args}}, context);
}
Json tool(McpService& server, const std::string& name, const Json& args,
          const cymcp::CallContext& context = {}) {
    auto reply = tool_reply(server, name, args, context);
    if (reply.value("isError", false)) throw std::runtime_error(reply.dump());
    return reply.at("structuredContent");
}
Json invoke(McpService& server, const std::string& name, const Json& args,
            const cymcp::CallContext& context = {}) {
    return tool(server, "cy_tools_call", {{"name", name}, {"arguments", args}}, context);
}

struct Scratch {
    fs::path path = fs::temp_directory_path() / ("cyhub-gateway-" + cymcp::random_token(16));
    Scratch() { fs::create_directories(path); }
    ~Scratch() { std::error_code error; fs::remove_all(path, error); }
};

void verify_configuration(const fs::path& directory) {
    Scratch scratch;
    const auto defaults = load_mcp_options(scratch.path / "missing.json");
    check(defaults.documentation, "documentation index is enabled without configuration");
#ifdef CYMCP_HAS_CODE_MODE
    check(defaults.code_mode, "embedded Code Mode is enabled by default when compiled");
#else
    check(!defaults.code_mode, "build without Code Mode remains usable by default");
#endif
    const auto path = scratch.path / "mcp.json";
    { std::ofstream file(path); file << R"({"code_mode":false,"documentation":{"enabled":true,"entries":[{"id":"custom","title":"OpenAPI","uri":"https://example.invalid/openapi.json","format":"openapi","kind":"ai"}]}})"; }
    const auto options = load_mcp_options(path);
    check(options.documentation && options.gateway.documentation.at(0).format == "openapi", "custom formats survive configuration");
    McpService server(directory, cymcp::LocalAccessProfile::free, options);
    initialize(server);
    const auto docs = tool(server, "cy_tools_search", {{"view", "documentation"}}).at("documentation");
    check(docs.size() == 1 && !docs[0].at("readable").get<bool>(), "external links are not fetched or registered");
    { std::ofstream file(path); file << R"({"documentation":{"enabled":true,"entries":[]}})"; }
    check(!load_mcp_options(path).documentation, "empty index disables documentation");
    { std::ofstream file(path); file << R"({"code_mode":"yes"})"; }
    bool rejected = false;
    try { load_mcp_options(path); } catch (const cymcp::Error&) { rejected = true; }
    check(rejected, "configuration rejects invalid types");

    fs::copy_file(directory / "catalog.json", scratch.path / "catalog.json");
    fs::create_directories(scratch.path / "Documentation");
    const auto guide = scratch.path / "Documentation/DocAI.md";
    { std::ofstream file(guide); file << "initial document"; }
    McpServiceOptions lazy;
    lazy.documentation = true;
    McpService deferred(scratch.path, cymcp::LocalAccessProfile::free, lazy);
    initialize(deferred);
    { std::ofstream file(guide); file << "changed documentation after server construction"; }
    check(tool(deferred, "cy_tools_search", {{"view", "documentation"}, {"kind", "ai"}}).at("documentation").size() == 1,
          "index remains metadata only after the document changes");
    check(tool_reply(deferred, "cy_resources_read", {{"uri", "cyhub://documentation/ai"}}).value("isError", false),
          "lazy resource rejects a changed snapshot instead of serving mixed chunks");
}

void verify_legacy(const fs::path& directory) {
    McpServiceOptions options;
    options.legacy_tools = true;
    options.code_mode = false;
    McpService server(directory, cymcp::LocalAccessProfile::protected_access, options);
    initialize(server);
    check(rpc(server, "tools/list", Json::object()).at("tools").size() == 6, "legacy MCP retains six tools");
    check(tool(server, "search_skills", {{"query", "CyHub"}}).at("items").at(0).at("id") == "cyhub", "legacy skill search");
    check(tool(server, "get_skill", {{"skill_id", "cyhub"}}).at("content").is_string(), "legacy skill import");
    check(tool_reply(server, "get_skill", {{"skill_id", "../outside"}}).value("isError", false), "legacy wrapper retains validation");
}

void verify_stdio(const fs::path& executable) {
    Scratch scratch;
    const auto config = scratch.path / fs::u8path("mcp options-é.json");
    for (const bool legacy : {false, true}) {
        { std::ofstream file(config); file << R"({"code_mode":false,"documentation":{"enabled":true}})"; }
        cymcp::ProcessOptions process;
        process.executable = executable;
        process.arguments = {"--config", cymcp::path_utf8(config)};
        if (legacy) process.arguments.push_back("--legacy-tools");
        cymcp::McpClient client(process);
        client.connect();
        check(client.list_tools().size() == (legacy ? 6 : 5), "native stdio selects configured gateway or legacy tools");
        const auto reply = legacy ? client.call_tool("search_skills", {{"query", "CyHub"}}) :
            client.call_tool("cy_tools_call", {{"name", "skills.search"}, {"arguments", {{"query", "CyHub"}}}});
        check(!reply.value("isError", false) && reply.at("structuredContent").at("items").at(0).at("id") == "cyhub", "actual stdio API call");
        check(client.list_resources().size() == 2, "stdio shares registered documentation resources");
    }
#ifdef CYMCP_HAS_CODE_MODE
    { std::ofstream file(config); file << R"({"code_mode":true})"; }
    cymcp::ProcessOptions process;
    process.executable = executable;
    process.arguments = {"--config", cymcp::path_utf8(config)};
    cymcp::McpClient client(process);
    client.connect();
    const auto reply = client.call_tool("cy_tools_execute", {{"code", "const found = await tools.call('skills.search',{query:'CyHub'}); return (await tools.call('skills.get',{skill_id:found.items[0].id})).id;"}});
    check(!reply.value("isError", false) && reply.at("structuredContent") == Json{{"result", "cyhub"}, {"calls", 2}}, "actual stdio embedded API chain");
#endif
    cymcp::ProcessOptions defaults;
    defaults.executable = executable;
    cymcp::McpClient default_client(defaults);
    default_client.connect();
    const auto docs = default_client.call_tool("cy_tools_search", {{"view", "documentation"}, {"kind", "ai"}});
    check(!docs.value("isError", false) && docs.at("structuredContent").at("documentation").at(0).at("readable") == true &&
          docs.at("structuredContent").at("documentation").at(0).at("version") == std::string(app_version()), "packaged defaults expose lazy documentation at the application version");
#ifdef CYMCP_HAS_CODE_MODE
    const auto enabled = default_client.call_tool("cy_tools_execute", {{"code", "return (await tools.call('skills.search',{query:'CyHub'})).items[0].id;"}});
    check(!enabled.value("isError", false) && enabled.at("structuredContent").at("result") == "cyhub", "packaged Code Mode works without a configuration file");
#endif
}

void verify_gateway(const fs::path& directory, bool code) {
    McpServiceOptions options;
    options.code_mode = code;
    options.documentation = true;
    options.gateway.page_size = 1;
    options.gateway.resources.chunk_bytes = 256;
    McpService server(directory, cymcp::LocalAccessProfile::protected_access, options);
    initialize(server);
    const auto bootstrap = rpc(server, "tools/list", Json::object()).at("tools");
    check(bootstrap.size() == (code ? 6 : 5), "compact discovery bootstrap");
    check(bootstrap.dump().find("cyhub://documentation") == std::string::npos &&
          bootstrap.dump().find("projects.check_update") == std::string::npos, "bootstrap contains no documents or application schemas");

    auto categories = tool(server, "cy_tools_search", {{"view", "categories"}});
    check(categories.at("total_categories") == 2 && categories.at("total_functions") == 6, "category totals cover every function");
    check(categories.at("categories").at(0) == Json{{"name", "projects"}, {"functions", 2}}, "project category and count");
    categories = tool(server, "cy_tools_search", {{"view", "categories"}, {"cursor", categories.at("nextCursor")}});
    check(categories.at("categories").at(0) == Json{{"name", "skills"}, {"functions", 4}}, "category pagination");
    check(tool(server, "cy_tools_search", {{"category", "unknown"}}).at("tools").empty(), "exact category filter");
    std::set<std::string> found;
    Json search{{"category", "skills"}};
    do {
        const auto page = tool(server, "cy_tools_search", search);
        for (const auto& summary : page.at("tools")) {
            found.insert(summary.at("name"));
            check(!summary.contains("inputSchema") && !summary.at("description").get<std::string>().empty(), "useful summaries without schemas");
        }
        if (!page.contains("nextCursor")) break;
        search["cursor"] = page.at("nextCursor");
    } while (true);
    check(found == std::set<std::string>{"skills.get", "skills.list", "skills.read", "skills.search"}, "all skills remain discoverable across pages");
    const auto schema = tool(server, "cy_tools_describe", {{"name", "projects.check_update"}});
    check(schema.at("inputSchema").at("required") == Json::array({"id"}) && schema.at("annotations").at("readOnlyHint") == true, "original schema and annotations loaded on demand");
    check(tool(server, "cy_tools_search", {{"category", "projects"}, {"query", "GitHub"}}).at("tools").at(0).at("name") == "projects.check_update", "search includes full descriptions");
    check(invoke(server, "skills.search", {{"query", "CyHub"}}).at("items").at(0).at("id") == "cyhub", "single native API call");
    check(tool_reply(server, "cy_tools_call", {{"name", "skills.read"}, {"arguments", {{"id", 7}}}}).value("isError", false), "original input schema enforced");

    cymcp::CallContext owner;
    owner.principal = "owner";
    const Json filter{{"text", "id"}, {"ignore_case", true}, {"limit", 1}, {"context_lines", 1}};
    auto page = tool(server, "cy_tools_call", {{"name", "skills.list"}, {"arguments", Json::object()}, {"grep", filter}}, owner);
    const auto uri = page.at("resource").at("uri");
    check(page.at("matches").size() == 1 && !page.at("complete").get<bool>(), "native grep returns a bounded first page");
    check(page.at("matches").at(0).contains("before") && page.at("matches").at(0).contains("after"), "grep includes context");
    auto query = filter;
    query["uri"] = uri;
    std::size_t count = page.at("matches").size();
    while (page.contains("nextCursor")) {
        query["cursor"] = page.at("nextCursor");
        page = tool(server, "cy_resources_grep", query, owner);
        count += page.at("matches").size();
        check(count <= 100, "grep pagination terminates");
    }
    check(page.at("complete").get<bool>() && count > 10, "all retained grep pages read without another API call");
    cymcp::CallContext other;
    other.principal = "other";
    check(tool_reply(server, "cy_resources_read", {{"uri", uri}}, other).value("isError", false), "retained result belongs to its original principal");
    check(tool_reply(server, "cy_resources_grep", query, other).value("isError", false), "grep cannot cross principals");
    cymcp::CallContext cancelled;
    cancelled.cancellation.cancel();
    const auto cancelled_reply = request(server, "tools/call", {{"name", "cy_tools_call"}, {"arguments", {{"name", "skills.list"}, {"arguments", Json::object()}}}}, cancelled);
    check(cancelled_reply.contains("error") || cancelled_reply.at("result").value("isError", false), "cancellation reaches the native registry");

    Json docs_query{{"view", "documentation"}};
    std::map<std::string, Json> documents;
    do {
        const auto docs = tool(server, "cy_tools_search", docs_query);
        check(docs.at("total_documents") == 4, "optional documentation index");
        for (const auto& link : docs.at("documentation")) documents.emplace(link.at("id"), link);
        if (!docs.contains("nextCursor")) break;
        docs_query["cursor"] = docs.at("nextCursor");
    } while (true);
    check(documents.at("ai-guide").at("readable") == true && documents.at("manual-data").at("readable") == true, "agent-readable documents explicitly registered");
    check(documents.at("manual-fr").at("format") == "cydoc" && documents.at("manual-fr").at("uri").get<std::string>().ends_with("#/fr/overview") &&
          documents.at("manual-fr").at("readable") == false, "CyDoc reader link retains locale and does not imply a download");
    check(rpc(server, "resources/list", Json::object()).at("resources").size() == 2, "native MCP exposes the same documentation resources");
    const auto guide = tool(server, "cy_resources_read", {{"uri", "cyhub://documentation/ai"}});
    check(guide.contains("contents"), "guide readable through shared registry");
    const auto grep_doc = tool(server, "cy_resources_grep", {{"uri", "cyhub://documentation/manual"}, {"text", "CyHub"}, {"limit", 1}});
    check(!grep_doc.at("matches").empty(), "native grep can read offline manual contents");

    if (code) {
        const auto chain = tool(server, "cy_tools_execute", {{"code", R"(
            const items = await tools.call('skills.search', {query: input.query});
            const guide = await tools.call('skills.get', {skill_id: items.items[0].id});
            return {id: guide.id, hasContent: guide.content.startsWith('---')};
        )"}, {"input", {{"query", "CyHub"}}}});
        check(chain.at("calls") == 2 && chain.at("result") == Json{{"id", "cyhub"}, {"hasContent", true}}, "embedded JavaScript chains real APIs and returns only selected fields");
        const auto filtered = tool(server, "cy_tools_execute", {{"code", R"(
            const page = await tools.call('skills.list', {}, {grep:{text:'id', limit:1, context_lines:1}});
            const next = resources.grep({uri:page.resource.uri,text:'id',limit:1,context_lines:1,cursor:page.nextCursor});
            return {matches:page.matches.length+next.matches.length, categories:tools.search({view:'categories'}).total_functions,
                    docs:tools.search({view:'documentation',kind:'ai'}).total_documents, node:typeof require, process:typeof process};
        )"}});
        check(filtered.at("calls") == 1 && filtered.at("result").at("matches") == 2 && filtered.at("result").at("categories") == 6 &&
              filtered.at("result").at("docs") == 1 && filtered.at("result").at("node") == "undefined" && filtered.at("result").at("process") == "undefined", "Code Mode uses native grep and metadata without a Node runtime");
        check(tool_reply(server, "cy_tools_execute", {{"code", "return await tools.call('skills.read',{id:7});"}}).value("isError", false), "Code Mode retains schema validation");
    } else {
        check(tool_reply(server, "cy_tools_execute", {{"code", "return 1;"}}).value("isError", false), "Code Mode remains absent when disabled");
    }

    std::vector<std::future<void>> workers;
    for (int i = 0; i < 4; ++i) workers.push_back(std::async(std::launch::async, [&] {
        for (int n = 0; n < 4; ++n) {
            if (code) check(tool(server, "cy_tools_execute", {{"code", "return (await tools.call('skills.search',{query:'CyHub'})).items[0].id;"}}).at("result") == "cyhub", "concurrent VM isolation");
            else check(invoke(server, "skills.search", {{"query", "CyHub"}}).at("items").size() == 1, "concurrent gateway calls");
        }
    }));
    for (auto& worker : workers) worker.get();
    server.start_http();
    cymcp::McpClient client(server.url(), server.token());
    client.connect();
    const auto remote = code ? client.call_tool("cy_tools_execute", {{"code", "const items = await tools.call('skills.search',{query:'CyHub'}); return (await tools.call('skills.get',{skill_id:items.items[0].id})).id;"}}) :
        client.call_tool("cy_tools_call", {{"name", "skills.search"}, {"arguments", {{"query", "CyHub"}}}});
    check(!remote.value("isError", false), "authenticated HTTP supports the selected gateway");
    if (code) check(remote.at("structuredContent") == Json{{"calls", 2}, {"result", "cyhub"}}, "actual HTTP API chain");
}

#if CYMCP_INSIGHT_ENABLED
void verify_insight(const fs::path& directory) {
    struct Visitor : cyi::TraceVisitor {
        std::set<std::string> sites;
        void Site(const cyi::SiteInfo& site) override {
            sites.insert(site.name);
            check(site.name.find("CYHUB_PRIVATE_") == std::string::npos, "trace sites are static");
        }
        void Event(const cyi::TraceEvent& event) override {
            check(event.payload.empty() && event.text.find("CYHUB_PRIVATE_") == std::string::npos,
                  "trace events contain no application payload");
        }
    } visitor;
    Scratch scratch;
    cyi::Session session;
    cyi::Config config;
    config.file = cymcp::path_utf8(scratch.path / "shared.cytrace");
    config.live = false;
    std::string error;
    check(session.Start(config, error), "start one host-owned CyInsight session");
    {
        CYMCP_INSIGHT_SCOPE("CyHub/Test/SharedSession");
        McpServiceOptions options;
        options.documentation = true;
        options.gateway.documentation = {{"private", "CYHUB_PRIVATE_TITLE", "https://example.invalid/CYHUB_PRIVATE_LINK"}};
#ifdef CYMCP_HAS_CODE_MODE
        options.code_mode = true;
#endif
        McpService server(directory, cymcp::LocalAccessProfile::free, options);
        initialize(server);
        tool(server, "cy_tools_search", {{"view", "categories"}});
        tool(server, "cy_tools_search", {{"view", "documentation"}, {"query", "CYHUB_PRIVATE_TITLE"}});
        invoke(server, "skills.search", {{"query", "CYHUB_PRIVATE_ARGUMENT"}});
#ifdef CYMCP_HAS_CODE_MODE
        tool(server, "cy_tools_execute", {{"code", "await tools.call('skills.search',{query:'CYHUB_PRIVATE_SCRIPT'}); return 'CYHUB_PRIVATE_RESULT';"}});
#endif
    } // Join/destroy every producer before closing the session.
    session.Stop();
    cyi::TraceSummary summary;
    check(cyi::ReadTrace(config.file, visitor, summary, error, false), "read real CyInsight capture");
    check(summary.complete && !summary.dropped && !summary.oversized && !summary.scope_errors, "shared trace is complete and well formed");
    check(visitor.sites.contains("CyHub/Test/SharedSession") && visitor.sites.contains("CyHub/MCP/Dispatch") &&
          visitor.sites.contains("CyMCP.Core/Registry::invoke") && visitor.sites.contains("CyMCP.Core/ToolGateway::documentation_page"), "application and SDK share the same capture");
#ifdef CYMCP_HAS_CODE_MODE
    check(visitor.sites.contains("CyMCP.CodeMode/execute") && visitor.sites.contains("CyMCP.CodeMode/tools.call"), "embedded VM uses the common runtime");
#endif
    std::ifstream file(fs::u8path(config.file), std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(file)), {});
    check(bytes.find("CYHUB_PRIVATE_") == std::string::npos, "no private arguments, scripts, links or results in capture bytes");
}
#endif
}

int main(int argc, char** argv) {
    try {
        check(argc >= 3, "supply directory and mode");
        const auto directory = fs::u8path(argv[1]);
        const std::string_view mode = argv[2];
        if (mode == "legacy") verify_legacy(directory);
        else if (mode == "stdio") {
            check(argc >= 4, "supply stdio executable");
            verify_stdio(fs::u8path(argv[3]));
        }
        else if (mode == "configuration") verify_configuration(directory);
#if CYMCP_INSIGHT_ENABLED
        else if (mode == "insight") verify_insight(directory);
#endif
        else {
#ifndef CYMCP_HAS_CODE_MODE
            if (mode == "code") {
                McpServiceOptions options;
                options.code_mode = true;
                bool rejected = false;
                try { McpService server(directory, cymcp::LocalAccessProfile::free, options); }
                catch (const cymcp::Error& error) { rejected = error.code == "Unsupported"; }
                check(rejected, "build without Code Mode rejects explicit activation");
            } else
#endif
                verify_gateway(directory, mode == "code");
        }
        std::cout << "CyHub " << mode << " verified\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
