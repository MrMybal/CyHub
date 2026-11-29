#include "cyinstaller.hpp"
#include "companion.hpp"

#include <cymcp/process.hpp>
#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <mutex>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace cyhub::cyinstaller {
namespace {
constexpr auto app_id = "mrmybal.cyhub";

constexpr std::string_view target() {
#if defined(_WIN32)
    #if defined(_M_ARM64) || defined(__aarch64__)
    return "win-arm64";
    #elif defined(_M_IX86) || defined(__i386__)
    return "win-x86";
    #else
    return "win-x64";
    #endif
#elif defined(__linux__) && defined(__aarch64__)
    return "linux-arm64";
#elif defined(__linux__) && defined(__x86_64__)
    return "linux-x64";
#else
    return {};
#endif
}

struct Installation {
    fs::path cli, ui;
    std::string scope;
};

std::optional<Installation> engine() {
    if (target().empty())
        return {};
    const auto directory = executable_directory() / "_cyinstall";
#ifdef _WIN32
    const auto cli = directory / "cyinstall.exe";
    const auto ui = directory / "cyinstall-ui.exe";
#else
    const auto cli = directory / "cyinstall";
    const auto ui = directory / "cyinstall-ui";
#endif
    std::error_code error;
    if (!fs::is_regular_file(cli, error) || !fs::is_regular_file(ui, error))
        return {};
    return Installation{cli, ui, {}};
}

std::optional<Installation> installation() {
    auto app = engine();
    if (!app)
        return {};
    const auto info = app->cli.parent_path() / "app-install.json";
    std::error_code error;
    if (!fs::is_regular_file(info, error))
        return {};
    const auto data = read_json(info, 8 * 1024 * 1024);
    if (data.value("portable", false)) {
        if (!portable_paths(executable_directory()))
            throw std::runtime_error("The portable CyHub receipt is unavailable.");
        return app;
    }
    const auto scope = data.value("scope", "");
    const auto registered = fs::u8path(data.value("install_dir", ""));
    if (data.value("app_id", "") != app_id || (scope != "user" && scope != "machine") ||
        !registered.is_absolute() || !fs::equivalent(executable_directory(), registered, error))
        return {};
    app->scope = scope;
    return app;
}

std::mutex mutex;
std::unique_ptr<SDL_Process, decltype(&SDL_DestroyProcess)> window(nullptr, SDL_DestroyProcess);
cymcp::Clock::time_point launching_until{};

bool is_window_open() {
    if (window && SDL_WaitProcess(window.get(), false, nullptr))
        window.reset();
#ifdef _WIN32
    // The installed UI relaunches itself outside the installation before replacing its files.
    constexpr auto window_class = L"CyInstallerWindow";
    if (FindWindowW(window_class, L"Update - CyHub") || FindWindowW(window_class, L"Mise à jour - CyHub") ||
        FindWindowW(window_class, L"Startup check - CyHub") ||
        FindWindowW(window_class, L"Vérification du démarrage - CyHub"))
        return true;
#endif
    return window || cymcp::Clock::now() < launching_until;
}

struct Response {
    int code;
    Json result;
};

Response run(const Installation& app, std::vector<std::string> arguments, int seconds,
             const Cancellation& parent = {}) {
    auto cancel = parent.child();
    cancel.deadline = std::min(cancel.deadline, cymcp::Clock::now() + std::chrono::seconds(seconds));
    cymcp::ProcessOptions options;
    options.executable = app.cli;
    options.cwd = app.cli.parent_path();
    options.arguments = {"--json"};
    if (!app.scope.empty())
        options.arguments.insert(options.arguments.end(), {"--scope", app.scope});
    options.arguments.insert(options.arguments.end(), arguments.begin(), arguments.end());
    options.environment = {{"GH_TOKEN", ""}};
    options.max_line_bytes = 1024 * 1024;
    options.max_queue_bytes = 2 * 1024 * 1024;
    cymcp::Process process(options);
    process.close_input();
    Json result;
    std::string failure;
    cymcp::ProcessLine line;
    while (process.next(line, cancel)) {
        const auto event = Json::parse(line.text, nullptr, false);
        if (!event.is_object())
            continue;
        if (event.value("type", "") == "result")
            result = event;
        else if (event.value("type", "") == "error")
            failure = event.value("message", "");
    }
    const auto code = process.wait(cancel);
    if (!result.is_object() || (code != 0 && code != 100 && code != 102 && code != 103)) {
        if (failure.empty() && result.is_object())
            failure = result.value("message", "");
        throw std::runtime_error(failure.empty() ? "CyInstaller failed with exit code " + std::to_string(code) :
                                cymcp::redact_error_message(failure));
    }
    return {code, std::move(result)};
}

UpdateCheck check_app(const Installation& app, const std::string& id, const std::string& url,
                      bool automatic, const Cancellation& cancel) {
    std::vector<std::string> args{"check", "--app", id};
    if (automatic)
        args.emplace_back("--auto");
    const auto reply = run(app, std::move(args), 25, cancel);
    const auto& result = reply.result;
    const auto tag = result.value("latest_version", "");
    if (tag.empty())
        return {};
    const auto date = result.value("released_at", "");
    const auto has_payload = result.value("download_size", std::uint64_t{0}) > 0;
    return {Release{tag, url, {}, {}, date}, (reply.code == 100 || reply.code == 102) && has_payload, has_payload};
}

std::string receipt_id(const Project& project, const DetectedInstallation& receipt) {
    if (!project.installer || receipt.source != InstallationSource::cyinstaller)
        throw std::runtime_error("CyInstaller has no receipt for this project.");
    return project.installer->app_id;
}

void launch(const Installation& app, std::vector<std::string> arguments) {
    const std::unique_lock lock(mutex, std::try_to_lock);
    if (!lock || is_window_open())
        throw std::runtime_error("CyInstaller is already working.");
    if (!app.scope.empty())
        arguments.insert(arguments.begin(), {"--scope", app.scope});
    arguments.insert(arguments.begin(), cymcp::path_utf8(app.ui));
    std::vector<const char*> argv;
    for (const auto& arg : arguments)
        argv.push_back(arg.c_str());
    argv.push_back(nullptr);
    const auto props = SDL_CreateProperties();
    if (!props)
        throw std::runtime_error("Could not open the CyInstaller window.");
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, argv.data());
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
    if (auto* environment = SDL_CreateEnvironment(true)) {
        SDL_UnsetEnvironmentVariable(environment, "GH_TOKEN");
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ENVIRONMENT_POINTER, environment);
        window.reset(SDL_CreateProcessWithProperties(props));
        SDL_DestroyEnvironment(environment);
    }
    SDL_DestroyProperties(props);
    if (!window)
        throw std::runtime_error("Could not open the CyInstaller window.");
    launching_until = cymcp::Clock::now() + std::chrono::seconds(2);
}

Installation require_engine() {
    if (const auto app = engine())
        return *app;
    throw std::runtime_error("A CyInstaller setup or repair is required.");
}
}

bool installed() {
    try {
        return installation().has_value();
    } catch (const std::exception&) {
        return false;
    }
}

bool available() { return engine().has_value(); }

bool supports(const Project& project) {
    return project.installer && std::ranges::find(project.installer->platforms, target()) != project.installer->platforms.end();
}

InstallationInventory inventory(const Catalog& catalog, const Cancellation& cancel) {
    InstallationInventory result;
    const auto app = engine();
    if (!app || !std::ranges::any_of(catalog, [](const Project& project) { return project.installer.has_value(); }))
        return result;
    const auto reply = run(*app, {"list"}, 8, cancel);
    for (const auto& item : reply.result.at("apps")) {
        const auto id = item.at("app_id").get<std::string>();
        const auto repo = fold(item.at("source").value("github", ""));
        const auto project = std::ranges::find_if(catalog, [&](const Project& p) {
            return p.installer && p.installer->app_id == id && fold(p.repo) == repo;
        });
        const auto scope = item.at("scope").get<std::string>();
        const auto directory = fs::u8path(item.at("install_dir").get<std::string>());
        if (project != catalog.end() && (scope == "user" || scope == "machine") && directory.is_absolute())
            result.try_emplace(project->id, item.at("version").get<std::string>(),
                               InstallationSource::cyinstaller, directory, scope);
    }
    return result;
}

bool startup_needs_rollback() {
    const auto app = installation();
    return app && run(*app, {"startup", "--app", app_id}, 6).code == 103;
}

void confirm_startup(const Cancellation& cancel) {
    if (const auto app = installation())
        run(*app, {"confirm", "--app", app_id}, 6, cancel);
}

UpdateCheck check(bool automatic, const Cancellation& cancel) {
    const auto app = installation();
    return app ? check_app(*app, app_id, releases_url, automatic, cancel) : UpdateCheck{};
}

UpdateCheck check(const Project& project, const DetectedInstallation& receipt, bool automatic, const Cancellation& cancel) {
    auto app = require_engine();
    app.scope = receipt.scope;
    return check_app(app, receipt_id(project, receipt), project.url() + "/releases", automatic, cancel);
}

bool window_open() {
    const std::unique_lock lock(mutex, std::try_to_lock);
    return lock && is_window_open();
}

void open_window(bool rollback) {
    const auto app = installation();
    if (!app)
        throw std::runtime_error("A CyInstaller setup or repair is required.");
#ifdef _WIN32
    const auto pid = std::to_string(GetCurrentProcessId());
#else
    const auto pid = std::to_string(getpid());
#endif
    std::vector<std::string> args{rollback ? "startup" : "update"};
    if (!rollback)
        args.emplace_back("ui");
    args.insert(args.end(), {"--app", app_id, "--wait-pid", pid, "--relaunch"});
    launch(*app, std::move(args));
}

void open_install(const Project& project) {
    if (!supports(project))
        throw std::runtime_error("No CyInstaller manifest for this platform.");
    const auto manifest = executable_directory() / "installers" / project.id / (std::string(target()) + ".json");
    const auto data = read_json(manifest, 512 * 1024);
    if (data.at("app").value("id", "") != project.installer->app_id ||
        fold(data.at("source").value("github", "")) != fold(project.repo))
        throw std::runtime_error("The CyInstaller manifest does not match this project.");
    std::vector<std::string> arguments{"install", "--repo", project.repo, "--manifest", cymcp::path_utf8(manifest)};
    if (project.include_prerelease)
        arguments.insert(arguments.end(), {"--channel", "beta"});
    launch(require_engine(), std::move(arguments));
}

void open_update(const Project& project, const DetectedInstallation& receipt) {
    auto app = require_engine();
    app.scope = receipt.scope;
    launch(app, {"update", "ui", "--app", receipt_id(project, receipt)});
}

void open_application(const Project& project, const DetectedInstallation& receipt) {
    const auto data = read_json(receipt.directory / "_cyinstall" / "cyinstaller.json", 512 * 1024);
    const auto platform = target().starts_with("win-") ? "windows" : "linux";
    const auto entry = data.at("platforms").at(platform).value("main_executable", "");
    if (receipt_id(project, receipt) != data.at("app").value("id", "") ||
        fold(data.at("source").value("github", "")) != fold(project.repo) || !portable_path(entry))
        throw std::runtime_error("The installed CyInstaller manifest does not match this project.");
    fs::path config;
    if (is_companion(project)) {
        config = user_data_directory() / "cyhub-mcp.json";
        write_json(config, companion_mcp_config(executable_directory()));
    }
    open_installed(receipt.directory / fs::u8path(entry), true, config);
}
}
