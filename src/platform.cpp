#include "hub.hpp"

#include <SDL3/SDL.h>
#include <cstdlib>
#include <system_error>
#include <cwchar>
#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

namespace cyhub {
#ifdef _WIN32
namespace {
fs::path known_folder(REFKNOWNFOLDERID id, const char* error) {
    PWSTR path = nullptr;
    if (FAILED(SHGetKnownFolderPath(id, 0, nullptr, &path)))
        throw std::runtime_error(error);
    const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> folder(path, CoTaskMemFree);
    return fs::path(folder.get());
}

std::wstring environment_without_github_token() {
    const std::unique_ptr<wchar_t, decltype(&FreeEnvironmentStringsW)> original(
        GetEnvironmentStringsW(), FreeEnvironmentStringsW);
    if (!original)
        throw std::runtime_error("Could not prepare the application environment.");
    std::wstring environment;
    for (auto* value = original.get(); *value; value += std::wcslen(value) + 1) {
        const auto length = std::wcslen(value);
        if (_wcsnicmp(value, L"GH_TOKEN=", 9) != 0)
            environment.append(value, length + 1);
    }
    if (environment.empty())
        environment.push_back(L'\0');
    environment.push_back(L'\0');
    return environment;
}

constexpr auto startup_key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr auto startup_name = L"CyHub";

std::wstring startup_command() {
    return L"\"" + (executable_directory() / "CyHub.exe").native() + L"\" --startup";
}

bool launch_application(const fs::path& path, const std::wstring& arguments) {
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    const auto directory = path.parent_path();
    auto command = L"\"" + path.native() + L"\"" + arguments;
    auto environment = environment_without_github_token();
    if (!CreateProcessW(path.c_str(), command.data(), nullptr, nullptr, FALSE,
                        CREATE_UNICODE_ENVIRONMENT, environment.data(), directory.c_str(), &startup, &process))
        return false;
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
    return true;
}
}
#endif

fs::path executable_directory() {
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length >= path.size())
        throw std::runtime_error("Could not locate CyHub.");
    path.resize(length);
    return fs::path(path).parent_path();
#elif defined(__APPLE__)
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string path(size, '\0');
    if (_NSGetExecutablePath(path.data(), &size) != 0)
        throw std::runtime_error("Could not locate CyHub.");
    return fs::canonical(path.c_str()).parent_path();
#else
    return fs::read_symlink("/proc/self/exe").parent_path();
#endif
}

fs::path user_data_directory() {
    if (const auto portable = portable_paths(executable_directory())) {
        fs::create_directories(portable->data);
        return portable->data;
    }
    const std::unique_ptr<char, decltype(&SDL_free)> root(SDL_GetPrefPath("CyHub", "CyHub"), SDL_free);
    if (!root)
        throw std::runtime_error("Could not locate the CyHub data folder.");
    return fs::u8path(root.get());
}

std::string file_url(const fs::path& file) {
    const auto path = fs::absolute(file).generic_u8string();
    std::string url = path.starts_with(u8"//") ? "file:" :
        path.starts_with(u8"/") ? "file://" : "file:///";
    constexpr char hex[] = "0123456789ABCDEF";
    for (const auto c : path) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' ||
            c == '~' || c == '/' || c == ':') {
            url += static_cast<char>(c);
        } else {
            url += '%';
            url += hex[c >> 4];
            url += hex[c & 0x0f];
        }
    }
    return url;
}

fs::path managed_root() {
    if (const auto portable = portable_paths(executable_directory()))
        return portable->data / "Packages";
#ifdef _WIN32
    return known_folder(FOLDERID_ProgramFiles, "Could not locate Program Files.") / "CyHub" / "Managed";
#else
    return {};
#endif
}

fs::path companion_root() {
    if (const auto portable = portable_paths(executable_directory()))
        return portable->data / "Companions";
#ifdef _WIN32
    return known_folder(FOLDERID_LocalAppData, "Could not locate the local user data directory.") /
           "CyHub" / "Companions";
#else
    return {};
#endif
}

fs::path user_projects_root() {
    if (const auto portable = portable_paths(executable_directory()))
        return portable->data / "Projects";
#ifdef _WIN32
    return companion_root().parent_path() / "Projects";
#else
    return {};
#endif
}

std::string_view app_version() { return CYHUB_VERSION; }

fs::path default_download_directory() {
    if (const auto portable = portable_paths(executable_directory()))
        return portable->data / "Downloads";
#ifdef _WIN32
    return known_folder(FOLDERID_Downloads, "Could not locate Downloads.") / "CyHub";
#else
    const auto* home = std::getenv("HOME");
    return home ? fs::u8path(home) / "Downloads" / "CyHub" : fs::temp_directory_path() / "CyHub";
#endif
}

bool starts_with_windows() {
#ifdef _WIN32
    wchar_t value[261]{};
    DWORD size = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, startup_key, startup_name, RRF_RT_REG_SZ, nullptr, value, &size)
               == ERROR_SUCCESS && _wcsicmp(value, startup_command().c_str()) == 0;
#else
    return false;
#endif
}

void set_windows_startup(bool enabled) {
#ifdef _WIN32
    if (!enabled) {
        if (!starts_with_windows())
            return;
        if (RegDeleteKeyValueW(HKEY_CURRENT_USER, startup_key, startup_name) != ERROR_SUCCESS)
            throw std::runtime_error("Could not update Windows startup settings.");
        return;
    }
    const auto command = startup_command();
    if (command.size() > 260)
        throw std::runtime_error("The CyHub path is too long for Windows startup.");
    HKEY handle = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, startup_key, 0, nullptr, REG_OPTION_NON_VOLATILE,
                        KEY_SET_VALUE, nullptr, &handle, nullptr) != ERROR_SUCCESS)
        throw std::runtime_error("Could not update Windows startup settings.");
    const std::unique_ptr<std::remove_pointer_t<HKEY>, decltype(&RegCloseKey)> key(handle, RegCloseKey);
    const auto bytes = static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t));
    if (RegSetValueExW(key.get(), startup_name, 0, REG_SZ, reinterpret_cast<const BYTE*>(command.c_str()), bytes)
        != ERROR_SUCCESS)
        throw std::runtime_error("Could not update Windows startup settings.");
#else
    (void)enabled;
#endif
}

bool supports_packages() {
#if defined(_WIN32) && (defined(_M_X64) || defined(__x86_64__))
    return true;
#else
    return false;
#endif
}

std::optional<Installed> installed_version(const fs::path& root, const Project& project) {
    if (root.empty() || !project.windows_x64)
        return {};
    const auto path = root / project.id / "current.json";
    if (!fs::exists(path))
        return {};
    const auto state = read_json(path, 4096);
    Installed installed{state.at("version"), state.at("digest")};
    return valid_digest(installed.digest) && newer_version("", installed.version)
        ? std::optional{std::move(installed)} : std::nullopt;
}

Job update_job(const fs::path& root, const Project& project) {
    if (root.empty() || !project.windows_x64)
        return {};
    const auto path = root / project.id / "job.json";
    if (!fs::exists(path))
        return {};
    const auto state = read_json(path, 8192);
    return {state.at("phase"), state.value("detail", "")};
}

fs::path installed_entry(const fs::path& root, const Project& project, const Installed& installed) {
    if (!project.windows_x64 || !valid_digest(installed.digest))
        throw std::runtime_error("Unknown installation.");
    const auto name = package_entry(*project.windows_x64, installed.version);
    if (!portable_path(name))
        throw std::runtime_error("Invalid entry point.");
    return root / project.id / "versions" / installed.digest / fs::u8path(name);
}

void open_installed(const fs::path& path, bool execute, const fs::path& config) {
#ifdef _WIN32
    if (execute) {
        const auto arguments = config.empty() ? std::wstring{} : L" --config \"" + config.native() + L"\"";
        if (!launch_application(path, arguments))
            throw std::system_error(GetLastError(), std::system_category(), "Could not launch the application");
        return;
    }
    const auto directory = path.parent_path();
    const auto result = ShellExecuteW(nullptr, L"open", directory.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(result) <= 32)
        throw std::runtime_error("Could not open the folder.");
#else
    if (!execute) {
        if (!SDL_OpenURL(file_url(path.parent_path()).c_str()))
            throw std::runtime_error("Could not open the folder.");
        return;
    }
    const auto entry = cymcp::path_utf8(path);
    const auto settings = cymcp::path_utf8(config);
    const char* argv[] = {entry.c_str(), config.empty() ? nullptr : "--config", settings.c_str(), nullptr};
    const auto props = SDL_CreateProperties();
    if (!props)
        throw std::runtime_error("Could not launch the application.");
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, argv);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
    auto* environment = SDL_CreateEnvironment(true);
    SDL_Process* process = nullptr;
    if (environment) {
        SDL_UnsetEnvironmentVariable(environment, "GH_TOKEN");
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ENVIRONMENT_POINTER, environment);
        process = SDL_CreateProcessWithProperties(props);
        SDL_DestroyEnvironment(environment);
    }
    SDL_DestroyProperties(props);
    if (!process)
        throw std::runtime_error("Could not launch the application.");
    SDL_DestroyProcess(process);
#endif
}

bool open_browser_extensions(Browser browser) {
#ifdef _WIN32
    const auto executable = browser == Browser::firefox ? L"firefox.exe" :
        browser == Browser::edge ? L"msedge.exe" : L"chrome.exe";
    const auto arguments = browser == Browser::firefox ? L" -new-tab about:debugging#/runtime/this-firefox" :
        browser == Browser::edge ? L" --new-tab edge://extensions" : L" --new-tab chrome://extensions";
    const auto key = std::wstring(L"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\") + executable;
    for (const auto hive : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE}) {
        for (const auto view : {RRF_SUBKEY_WOW6464KEY, RRF_SUBKEY_WOW6432KEY}) {
            wchar_t value[32768];
            DWORD size = sizeof(value);
            if (RegGetValueW(hive, key.c_str(), nullptr, RRF_RT_REG_SZ | view, nullptr, value, &size) != ERROR_SUCCESS)
                continue;
            const fs::path path(value);
            std::error_code error;
            if (path.is_absolute() && _wcsicmp(path.filename().c_str(), executable) == 0 &&
                fs::is_regular_file(path, error) && launch_application(path, arguments))
                return true;
        }
    }
#else
    (void)browser;
#endif
    return false;
}

#ifndef _WIN32
bool updater_running() { return false; }

void request_update(const Project&, std::string_view) {
    throw std::runtime_error("The update service is available on Windows x64.");
}
#endif
}
