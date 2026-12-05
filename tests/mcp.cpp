#include "mcp_service.hpp"

#include <fstream>
#include <iostream>
#include <future>
#include "insight_session.hpp"

namespace {
using namespace cyhub;
using Profile = cymcp::LocalAccessProfile;

void check(bool ok, const char* reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

void verify_preferences() {
    const auto directory = fs::temp_directory_path() / ("cyhub-mcp-test-" + cymcp::random_token(16));
    fs::create_directory(directory);
    struct Cleanup {
        fs::path path;
        ~Cleanup() { std::error_code error; fs::remove_all(path, error); }
    } cleanup{directory};
    const auto path = directory / "settings.json";
    { std::ofstream file(path); file << R"({"language":"fr","checkOnStart":false})"; }
    auto preferences = load_preferences(path);
    check(preferences.mcp_profile == Profile::free && preferences.language == "fr" && !preferences.check_on_start,
          "legacy preferences retain their values and default to Free");
    for (const auto profile : {Profile::free, Profile::local_controlled, Profile::token_only, Profile::protected_access}) {
        preferences.mcp_profile = profile;
        save_preferences(path, preferences);
        check(load_preferences(path).mcp_profile == profile, "explicit MCP profiles round trip");
    }
    { std::ofstream file(path); file << R"({"language":"fr","mcpProfile":"invalid"})"; }
    check(load_preferences(path).mcp_profile == Profile::protected_access && load_preferences(path).language == "fr",
          "unrecognized saved profile fails closed without resetting language");
    { std::ofstream file(path); file << R"({"language":1,"mcpProfile":"token_only"})"; }
    check(load_preferences(path).mcp_profile == Profile::token_only,
          "a malformed unrelated preference preserves the saved MCP profile");
}

Json result(const Json& reply) {
    check(!reply.value("isError", false), "expected a successful MCP tool call");
    return reply.at("structuredContent");
}

Json invoke(cymcp::McpClient& client, const std::string& name, const Json& args) {
    return result(client.call_tool("cy_tools_call", {{"name", name}, {"arguments", args}}));
}

void verify_profile(McpService& server, Profile profile) {
    const bool requires_token = cymcp::local_access_settings(profile).require_token;
    server.set_profile(profile);
    const auto origin = server.url().substr(0, server.url().size() - 4);
    cymcp::HttpRequest request;
    request.url = origin + "/.well-known/cymcp";
    request.timeout = std::chrono::seconds(2);
    auto reply = cymcp::HttpClient().perform(request);
    const Json expected{{"protocol", "mcp"}, {"path", "/mcp"}, {"name", "CyHub"},
                        {"version", cymcp::version}, {"requiresToken", requires_token}};
    check(reply.status == 200 && cymcp::parse_json(reply.body) == expected &&
          reply.headers.at("cache-control") == "no-store", "public discovery publishes only metadata");
    request.headers["Origin"] = "https://example.com";
    check(cymcp::HttpClient().perform(request).status == 403, "browser origins cannot access discovery");
    request.headers.clear();

    const auto discovered = cymcp::probe_local_mcp(server.url(), {}, std::chrono::seconds(2));
    const auto expected_status = requires_token ? cymcp::LocalMcpStatus::authentication_required : cymcp::LocalMcpStatus::active;
    check(discovered.status == expected_status && discovered.name == "CyHub" && discovered.version == cymcp::version,
          "SDK discovery resolves server name, version and authentication");
    check(!requires_token || discovered.advertised, "protected discovery uses the public advertisement");

    request.url = origin + "/v1";
    request.method = "POST";
    request.body = R"({"method":"describe"})";
    request.headers["Content-Type"] = "application/json";
    check(cymcp::HttpClient().perform(request).status == 401, "/v1 retains authentication in every MCP profile");
    request.headers["Authorization"] = "Bearer " + server.token();
    check(cymcp::HttpClient().perform(request).status == 403, "/v1 does not expose CyHub operations");
    if (requires_token) {
        request.url = server.url();
        request.headers.erase("Authorization");
        check(cymcp::HttpClient().perform(request).status == 401, "protected MCP rejects unauthenticated requests");
        request.headers["Authorization"] = "Bearer wrong-token";
        check(cymcp::HttpClient().perform(request).status == 401, "protected MCP rejects an invalid token");
    }

    cymcp::McpClient client(server.url(), requires_token ? server.token() : "");
    client.connect();
    const auto tools = client.list_tools();
#ifdef CYMCP_HAS_CODE_MODE
    check(tools.size() == 6, "discovery and embedded Code Mode are enabled by default");
#else
    check(tools.size() == 5, "the five gateway tools remain available without Code Mode");
#endif
    const auto projects = invoke(client, "projects.list", {{"query", "Vidz Extracteur"}}).at("projects");
    check(projects.size() == 1 && projects[0].at("id") == "vidzextractor", "actual catalog query");
    const auto skills = invoke(client, "skills.list", {{"query", "CyHub"}}).at("skills");
    check(skills.size() == 1 && skills[0].at("id") == "cyhub", "actual project skill query");
    const auto guide = invoke(client, "skills.read", {{"id", "cyhub"}});
    check(guide.at("markdown").get<std::string>().starts_with("---"), "actual bundled Markdown");
    const auto search = invoke(client, "skills.search", {{"query", "CyHub"}}).at("items");
    check(search.size() == 1 && search[0].at("id") == "cyhub", "actual companion skill query");
    const auto imported = invoke(client, "skills.get", {{"skill_id", "cyhub"}});
    check(imported.at("content") == guide.at("markdown"), "companion retrieves the same bundled guide");
}
}

int main(int argc, char* argv[]) {
    cyhub::InsightSession insight;
    try {
        check(argc >= 2, "supply the CyHub catalog directory");
        const auto mode = argc > 2 ? std::string_view(argv[2]) : std::string_view{};
        cyhub::McpService server(cyhub::fs::u8path(argv[1]));
        server.start_http();
        if (mode == "--discovery-fixture") {
            if (argc > 3 && std::string_view(argv[3]) == "protected")
                server.set_profile(Profile::protected_access);
            std::cout << server.url() << std::endl;
            std::cin.get();
            return 0;
        }
        verify_preferences();
        for (const auto profile : {Profile::free, Profile::local_controlled, Profile::token_only, Profile::protected_access})
            verify_profile(server, profile);
        verify_profile(server, Profile::free);
        if (mode == "--check-github") {
            cymcp::McpClient client(server.url());
            client.connect();
            const auto update = invoke(client, "projects.check_update", {{"id", "vidzextractor"}});
            check(update.at("latestVersion").is_string() && update.at("releaseUrl").is_string(),
                  "actual GitHub release available through MCP");
            std::cout << "GitHub release checked " << update.at("latestVersion").get<std::string>() << '\n';
        }
        std::cout << "CyMCPSDK " << cymcp::version << " local profiles, discovery and tools verified\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
