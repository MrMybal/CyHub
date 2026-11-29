#include "mcp_service.hpp"
#include "companion.hpp"
#include "cyinstaller.hpp"
#include "git_sources.hpp"
#include "installed_apps.hpp"
#include <algorithm>

namespace cyhub {
namespace {
constexpr auto server_name = "CyHub";
static_assert(std::string_view(cymcp::version) == "0.7.5", "Build with CyMCPSDK 0.7.5");
}

McpService::McpService(fs::path directory, cymcp::LocalAccessProfile profile)
    : directory_(std::move(directory)), catalog_(load_catalog(directory_ / "catalog.json")), profile_(profile),
      operations_(cymcp::Policy([this](const cymcp::CallContext&, const std::string& name, const Json&) {
          if (!cymcp::local_access_settings(profile_.load()).control_operations)
              return cymcp::Decision::allow;
          const auto op = operations_.describe(name);
          return op.at("annotations").value("readOnlyHint", false)
              ? cymcp::Decision::allow : cymcp::Decision::deny;
      })), mcp_(operations_, server_name) {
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

    operations_.add({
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

    operations_.add({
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

    operations_.add({
        "list_project_skills", "Find the CyMCPSDK integration skills shipped with CyHub.",
        {{"type", "object"}, {"additionalProperties", false},
         {"properties", {{"query", {{"type", "string"}, {"maxLength", 120}}}}}},
        output_schema, true,
        [this](const Json& args, const cymcp::CallContext&) {
            auto skills = Json::array();
            for (const auto& project : catalog_) {
                if (!project.skill.empty() && matches(project, args.value("query", "")))
                    skills.push_back({{"id", project.id}, {"project", project.name}, {"skill", project.skill}});
            }
            return Json{{"skills", skills}};
        }});

    operations_.add({
        "get_project_skill", "Read the bundled SKILL.md for a project from list_project_skills.",
        {{"type", "object"}, {"additionalProperties", false}, {"required", {"id"}},
         {"properties", {{"id", {{"type", "string"}, {"maxLength", 80}}}}}},
        output_schema, true,
        [this](const Json& args, const cymcp::CallContext&) {
            const auto* project = find_project(catalog_, args.at("id").get<std::string>());
            if (!project || project->skill.empty())
                throw cymcp::Error("NotFound", "No skill for this project ID");
            return Json{{"id", project->id}, {"skill", project->skill},
                        {"markdown", read_skill(directory_, *project)}};
        }});

    operations_.add({
        "search_skills", "Find CyHub skills for import into a shared skill library.",
        {{"type", "object"}, {"additionalProperties", false},
         {"properties", {{"query", {{"type", "string"}, {"maxLength", 120}}},
                          {"limit", {{"type", "integer"}, {"minimum", 1}, {"maximum", 300}}}}}},
        output_schema, true,
        [this](const Json& args, const cymcp::CallContext&) {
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

    operations_.add({
        "get_skill", "Read a full skill document returned by search_skills.",
        {{"type", "object"}, {"additionalProperties", false}, {"required", {"skill_id"}},
         {"properties", {{"skill_id", {{"type", "string"}, {"maxLength", 80}}}}}},
        output_schema, true,
        [this](const Json& args, const cymcp::CallContext&) {
            const auto* project = find_project(catalog_, args.at("skill_id").get<std::string>());
            if (!project || project->skill.empty())
                throw cymcp::Error("NotFound", "No skill for this project ID");
            return Json{{"id", project->id}, {"name", project->skill}, {"title", project->name},
                        {"content", read_skill(directory_, *project)}};
        }});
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
            return mcp_.handle(request, context);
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
    mcp_.serve_stdio(input, output);
}
}
