#include "mcp_service.hpp"
#include "companion.hpp"
#include "cyinstaller.hpp"
#include "git_sources.hpp"
#include "installed_apps.hpp"
#include <algorithm>
#include <fstream>
#include <cymcp/insight.hpp>

namespace cyhub {
namespace {
constexpr auto server_name = "CyHub";
static_assert(std::string_view(cymcp::version) == "0.8.0", "Build with CyMCPSDK 0.8.0");

void register_document(cymcp::ResourceRegistry& resources, const fs::path& directory,
                       const fs::path& relative, std::string uri, std::string name, std::string mime) {
    const auto root = fs::weakly_canonical(directory / "Documentation");
    const auto trusted = root.lexically_relative(fs::weakly_canonical(directory));
    const auto path = fs::weakly_canonical(directory / relative);
    const auto within = path.lexically_relative(root);
    if (trusted.empty() || *trusted.begin() == ".." || within.empty() || *within.begin() == "..")
        throw cymcp::Error("AccessDenied", "Documentation resource escapes the bundled manual");
    std::error_code error;
    const auto size = fs::file_size(path, error);
    if (error) return; // Missing optional documentation remains a link, unreadable over MCP.
    if (size > 8 * 1024 * 1024)
        throw cymcp::Error("ResourceLimit", "Bundled documentation exceeds the resource limit");
    const auto modified = fs::last_write_time(path);
    cymcp::Resource resource;
    resource.uri = std::move(uri);
    resource.name = std::move(name);
    resource.mime_type = std::move(mime);
    resource.size = static_cast<std::size_t>(size);
    // Capture metadata only. Read bounded chunks lazily; reject changes to the snapshot.
    resource.read = [path, original = directory / relative, size, modified](
        std::size_t offset, std::size_t length, const cymcp::CallContext& context) {
        CYMCP_INSIGHT_SCOPE("CyHub/Documentation/Read");
        context.cancellation.check();
        const auto unchanged = [&] {
            if (fs::weakly_canonical(original) != path || fs::file_size(path) != size ||
                fs::last_write_time(path) != modified)
                throw cymcp::Error("ResourceChanged", "Restart CyHub to read updated documentation");
        };
        unchanged();
        if (offset >= size) return std::string{};
        std::ifstream input(path, std::ios::binary);
        if (!input) throw cymcp::Error("ResourceUnavailable", "Cannot open bundled documentation");
        input.seekg(static_cast<std::streamoff>(offset));
        std::string bytes(std::min(length, static_cast<std::size_t>(size) - offset), '\0');
        input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (static_cast<std::size_t>(input.gcount()) != bytes.size())
            throw cymcp::Error("ResourceUnavailable", "Cannot read bundled documentation");
        unchanged();
        context.cancellation.check();
        return bytes;
    };
    resources.add(std::move(resource));
}

std::vector<cymcp::DocumentationLink> bundled_documentation(const fs::path& directory) {
    const auto version = std::string(app_version());
    return {
        {"ai-guide", "CyHub agent guide", "cyhub://documentation/ai", "ai", "markdown", "text/markdown", "Build and integration instructions", "en", version},
        {"manual-en", "CyHub complete manual", file_url(directory / "Documentation/Documentation.html") + "#/en/overview", "app", "cydoc", "text/html", "Offline application reader", "en", version},
        {"manual-fr", "Manuel complet CyHub", file_url(directory / "Documentation/Documentation.html") + "#/fr/overview", "app", "cydoc", "text/html", "Lecteur hors ligne", "fr", version},
        {"manual-data", "CyHub complete manual text and HTML", "cyhub://documentation/manual", "app", "json", "application/json", "CyDoc manifest: every English and French page, text, HTML and anchors", "en,fr", version}
    };
}
}

McpServiceOptions load_mcp_options(const fs::path& configuration) {
    McpServiceOptions options;
    if (!fs::exists(configuration)) return options;
    const auto config = read_json(configuration, 256 * 1024);
    const Json text{{"type", "string"}};
    const Json entry{{"type", "object"}, {"additionalProperties", false}, {"required", {"id", "title", "uri"}},
        {"properties", {{"id", text}, {"title", text}, {"uri", text}, {"kind", text}, {"format", text},
                        {"mime_type", text}, {"description", text}, {"language", text}, {"version", text}}}};
    const Json documentation_schema{{"type", "object"}, {"additionalProperties", false},
        {"properties", {{"enabled", {{"type", "boolean"}}},
                        {"entries", {{"type", "array"}, {"maxItems", 1024}, {"items", entry}}}}}};
    const Json configuration_schema{{"type", "object"}, {"additionalProperties", false},
        {"properties", {{"code_mode", {{"type", "boolean"}}}, {"legacy_tools", {{"type", "boolean"}}},
                        {"documentation", documentation_schema}}}};
    cymcp::validate(config, configuration_schema);
    options.legacy_tools = config.value("legacy_tools", false);
    options.code_mode = config.value("code_mode", options.code_mode && !options.legacy_tools);
    if (config.contains("documentation")) {
        const auto& docs = config.at("documentation");
        options.documentation = docs.value("enabled", options.documentation);
        if (docs.contains("entries")) {
            options.documentation = options.documentation && !docs.at("entries").empty();
            for (const auto& item : docs.at("entries")) {
                options.gateway.documentation.push_back({item.at("id"), item.at("title"), item.at("uri"),
                    item.value("kind", "app"), item.value("format", "link"), item.value("mime_type", ""),
                    item.value("description", ""), item.value("language", ""), item.value("version", "")});
            }
        }
    }
    return options;
}

McpService::McpService(fs::path directory, cymcp::LocalAccessProfile profile)
    : McpService(directory, profile, load_mcp_options(directory / "mcp.json")) {}

McpService::McpService(fs::path directory, cymcp::LocalAccessProfile profile, McpServiceOptions options)
    : directory_(fs::absolute(std::move(directory))), catalog_(load_catalog(directory_ / "catalog.json")), profile_(profile),
      operations_(std::make_shared<cymcp::Registry>(cymcp::Policy([this](const cymcp::CallContext&, const std::string& name, const Json&) {
          if (!cymcp::local_access_settings(profile_.load()).control_operations)
              return cymcp::Decision::allow;
          const auto op = operations_->describe(name);
          return op.at("annotations").value("readOnlyHint", false)
              ? cymcp::Decision::allow : cymcp::Decision::deny;
      }))) {
    CYMCP_INSIGHT_SCOPE("CyHub/MCP/Configure");
    if (options.code_mode && options.legacy_tools)
        throw cymcp::Error("InvalidConfiguration", "Code Mode and legacy tools are mutually exclusive");
#ifndef CYMCP_HAS_CODE_MODE
    if (options.code_mode)
        throw cymcp::Error("Unsupported", "Rebuild with CYMCP_BUILD_CODE_MODE=ON to enable Code Mode");
#endif
    const auto legacy = std::make_shared<cymcp::Registry>(cymcp::Policy::allow_all());
    const std::map<std::string, std::string> names{
        {"list_projects", "projects.list"}, {"check_project_update", "projects.check_update"},
        {"list_project_skills", "skills.list"}, {"get_project_skill", "skills.read"},
        {"search_skills", "skills.search"}, {"get_skill", "skills.get"}};
    const auto add_operation = [&](cymcp::Operation operation) {
        const auto canonical = names.at(operation.name);
        auto compatibility = operation;
        compatibility.handler = [this, canonical](const Json& args, const cymcp::CallContext& context) {
            return operations_->invoke(canonical, args, context);
        };
        legacy->add(std::move(compatibility));
        operation.name = canonical;
        operations_->add(std::move(operation));
    };
    const auto root = managed_root();
    const auto local_companions = companion_root();
    const auto local_projects = user_projects_root();
    const Json output_schema = {{"type", "object"}};
    const auto describe = [root, local_companions, local_projects](const Project& project, const InstallationInventory& inventory) {
        const auto detected = inventory.find(project.id);
        const bool managed = detected != inventory.end() && detected->second.source == InstallationSource::cyinstaller;
        const bool library = source_library(project);
        const bool cloned = library && has_source_checkout(source_checkout(project));
        auto installed = installed_version(is_companion(project) ? local_companions : root, project);
        if (!installed && !is_companion(project))
            installed = installed_version(local_projects, project);
        const auto version = managed ? detected->second.version : installed ? installed->version :
            !library && detected != inventory.end() ? detected->second.version : "";
        return Json{{"id", project.id}, {"name", project.name}, {"category", project.category},
                    {"description", project.description}, {"repository", project.url()},
                    {"distribution", library ? "git" : project.installer || project.id == "cyhub" ? "cyinstaller" : "github"},
                    {"installerAppId", project.installer ? Json(project.installer->app_id) : Json(nullptr)},
                    {"windowsManagedPackage", project.windows_x64.has_value() || (project.installer &&
                        std::ranges::find(project.installer->platforms, "win-x64") != project.installer->platforms.end())},
                    {"browserExtension", project.browser_extension.has_value()},
                    {"skill", project.skill.empty() ? Json(nullptr) : Json(project.skill)},
                    {"installed", library ? cloned : installed.has_value() || detected != inventory.end()},
                    {"installationSource", managed ? Json("cyinstaller") : cloned ? Json("git") : installed ? Json("cyhub") :
                        !library && detected != inventory.end() ? Json("windows") : Json(nullptr)},
                    {"installedVersion", version.empty() ? Json(nullptr) : Json(version)}};
    };

    add_operation({
        "list_projects", "List CyHub projects, detected installations and installed versions.",
        {{"type", "object"}, {"additionalProperties", false},
         {"properties", {{"query", {{"type", "string"}, {"maxLength", 120}}}}}},
        output_schema, true,
        [this, describe](const Json& args, const cymcp::CallContext& ctx) {
            const auto inventory = catalog_installations(catalog_, ctx.cancellation);
            auto projects = Json::array();
            for (const auto& project : catalog_) {
                if (matches(project, args.value("query", "")))
                    projects.push_back(describe(project, inventory));
            }
            return Json{{"projects", projects}};
        }});

    add_operation({
        "check_project_update", "Check a CyInstaller installation, a Git checkout or a GitHub release for updates.",
        {{"type", "object"}, {"additionalProperties", false}, {"required", {"id"}},
         {"properties", {{"id", {{"type", "string"}, {"maxLength", 80}}}}}},
        output_schema, true,
        [this, describe](const Json& args, const cymcp::CallContext& ctx) {
            const auto* project = find_project(catalog_, args.at("id").get<std::string>());
            if (!project)
                throw cymcp::Error("NotFound", "Unknown project ID");
            const auto inventory = catalog_installations({*project}, ctx.cancellation);
            auto info = describe(*project, inventory);
            if (source_library(*project)) {
                const auto git = check_source(*project, source_checkout(*project), ctx.cancellation);
                return Json{{"project", std::move(info)},
                            {"currentCommit", git.local.empty() ? Json(nullptr) : Json(git.local)},
                            {"remoteCommit", git.remote.empty() ? Json(nullptr) : Json(git.remote)},
                            {"latestVersion", nullptr}, {"releaseUrl", nullptr}, {"managedAssetAvailable", false},
                            {"updateAvailable", git.update_available()}};
            }
            if (project->id == "cyhub" || project->installer) {
                cyinstaller::UpdateCheck update;
                if (project->id == "cyhub")
                    update = cyinstaller::check(false, ctx.cancellation);
                else if (const auto receipt = inventory.find(project->id);
                         receipt != inventory.end() && receipt->second.source == InstallationSource::cyinstaller)
                    update = cyinstaller::check(*project, receipt->second, false, ctx.cancellation);
                return Json{{"project", std::move(info)},
                            {"latestVersion", update.release ? Json(update.release->tag) : Json(nullptr)},
                            {"releaseUrl", update.release ? Json(update.release->url) : Json(nullptr)},
                            {"managedAssetAvailable", update.has_payload},
                            {"updateAvailable", update.available}};
            }
            const auto& installed = info.at("installedVersion");
            const auto release = discover_release(*project, ctx.cancellation);
            const bool update = release && installed.is_string() &&
                newer_version(installed.get_ref<const std::string&>(), release->tag);
            return Json{{"project", std::move(info)},
                        {"latestVersion", release ? Json(release->tag) : Json(nullptr)},
                        {"releaseUrl", release ? Json(release->url) : Json(nullptr)},
                        {"managedAssetAvailable", release && release->asset.has_value()},
                        {"updateAvailable", update}};
        }});

    add_operation({
        "list_project_skills", "Find the CyMCPSDK integration skills shipped with CyHub.",
        {{"type", "object"}, {"additionalProperties", false},
         {"properties", {{"query", {{"type", "string"}, {"maxLength", 120}}}}}},
        output_schema, true,
        [this](const Json& args, const cymcp::CallContext& ctx) {
            ctx.cancellation.check();
            auto skills = Json::array();
            for (const auto& project : catalog_) {
                if (!project.skill.empty() && matches(project, args.value("query", "")))
                    skills.push_back({{"id", project.id}, {"project", project.name}, {"skill", project.skill}});
            }
            return Json{{"skills", skills}};
        }});

    add_operation({
        "get_project_skill", "Read the bundled SKILL.md for a project from list_project_skills.",
        {{"type", "object"}, {"additionalProperties", false}, {"required", {"id"}},
         {"properties", {{"id", {{"type", "string"}, {"maxLength", 80}}}}}},
        output_schema, true,
        [this](const Json& args, const cymcp::CallContext& ctx) {
            ctx.cancellation.check();
            const auto* project = find_project(catalog_, args.at("id").get<std::string>());
            if (!project || project->skill.empty())
                throw cymcp::Error("NotFound", "No skill for this project ID");
            return Json{{"id", project->id}, {"skill", project->skill},
                        {"markdown", read_skill(directory_, *project)}};
        }});

    add_operation({
        "search_skills", "Find CyHub skills for import into a shared skill library.",
        {{"type", "object"}, {"additionalProperties", false},
         {"properties", {{"query", {{"type", "string"}, {"maxLength", 120}}},
                          {"limit", {{"type", "integer"}, {"minimum", 1}, {"maximum", 300}}}}}},
        output_schema, true,
        [this](const Json& args, const cymcp::CallContext& ctx) {
            ctx.cancellation.check();
            auto items = Json::array();
            const auto query = args.value("query", "");
            const auto limit = args.value("limit", catalog_.size());
            for (const auto& project : catalog_) {
                if (!project.skill.empty() && matches(project, query))
                    items.push_back({{"id", project.id}, {"name", project.skill}, {"title", project.name}});
                if (items.size() == limit)
                    break;
            }
            return Json{{"items", items}};
        }});

    add_operation({
        "get_skill", "Read a full skill document returned by search_skills.",
        {{"type", "object"}, {"additionalProperties", false}, {"required", {"skill_id"}},
         {"properties", {{"skill_id", {{"type", "string"}, {"maxLength", 80}}}}}},
        output_schema, true,
        [this](const Json& args, const cymcp::CallContext& ctx) {
            ctx.cancellation.check();
            const auto* project = find_project(catalog_, args.at("skill_id").get<std::string>());
            if (!project || project->skill.empty())
                throw cymcp::Error("NotFound", "No skill for this project ID");
            return Json{{"id", project->id}, {"name", project->skill}, {"title", project->name},
                        {"content", read_skill(directory_, *project)}};
        }});

    resources_ = std::make_shared<cymcp::ResourceRegistry>(cymcp::Policy::allow_all(), options.gateway.resources);
    if (options.documentation) {
        register_document(*resources_, directory_, "Documentation/DocAI.md",
                          "cyhub://documentation/ai", "CyHub agent guide", "text/markdown");
        register_document(*resources_, directory_, "Documentation/DocData/manifest.json",
                          "cyhub://documentation/manual", "CyHub complete manual data", "application/json");
        if (options.gateway.documentation.empty())
            options.gateway.documentation = bundled_documentation(directory_);
    } else {
        options.gateway.documentation.clear();
    }
    if (options.legacy_tools) {
        // Validate the same optional index even when only native compatibility tools are exposed.
        gateway_ = std::make_unique<cymcp::ToolGateway>(operations_, options.gateway, resources_);
        exposed_ = legacy;
    } else {
#ifdef CYMCP_HAS_CODE_MODE
        if (options.code_mode) {
            cymcp::CodeModeOptions code_options;
            code_options.gateway = options.gateway;
            code_gateway_ = std::make_unique<cymcp::CodeModeGateway>(operations_, code_options, resources_);
            exposed_ = code_gateway_->tools();
        } else
#endif
        {
            gateway_ = std::make_unique<cymcp::ToolGateway>(operations_, options.gateway, resources_);
            exposed_ = gateway_->tools();
        }
    }
    cymcp::McpServerOptions mcp_options;
    mcp_options.resources = resources_;
    mcp_ = std::make_unique<cymcp::McpServer>(*exposed_, server_name, mcp_options);
}

Json McpService::handle(const Json& request, const cymcp::CallContext& context) {
    CYMCP_INSIGHT_SCOPE("CyHub/MCP/Dispatch");
    return mcp_->handle(request, context);
}

void McpService::start_http() {
    if (http_)
        return;
    auto credential = cymcp::random_token();
    cymcp::LocalMcpEndpoint endpoint{
        server_name,
        cymcp::version,
        [this] { return cymcp::local_access_settings(profile_.load()).require_token; },
        [this](const Json& request, const cymcp::CallContext& context) {
            return handle(request, context);
        }
    };
    auto http = std::make_unique<cymcp::LocalHttpServer>(credential,
        [](const Json&, const cymcp::CallContext&) -> Json {
            throw cymcp::Error("AccessDenied", "CyHub business operations are available through MCP.");
        }, 4, cymcp::provider_message_limit, std::move(endpoint));
    const auto port = http->start();
    url_ = "http://127.0.0.1:" + std::to_string(port) + "/mcp";
    token_ = std::move(credential);
    http_ = std::move(http);
}

void McpService::serve_stdio(std::istream& input, std::ostream& output) {
    CYMCP_INSIGHT_SCOPE("CyHub/MCP/Stdio");
    mcp_->serve_stdio(input, output);
}
}
