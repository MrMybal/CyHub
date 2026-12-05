#include "hub.hpp"
#include "companion.hpp"
#include "github_project.hpp"
#include "git_sources.hpp"

#include <iostream>
#ifdef _WIN32
#include "packages.hpp"
#include <miniz.h>
#include <fstream>
#include <windows.h>
#endif

namespace {
using namespace cyhub;
void check(bool value, const char* label) {
    if (!value)
        throw std::runtime_error(label);
}

void portable_profile_paths() {
    const auto scratch = fs::temp_directory_path() / ("cyhub-portable-" + cymcp::random_token(16));
    fs::create_directories(scratch / "copy" / "_cyinstall");
    struct Cleanup { fs::path path; ~Cleanup() { std::error_code error; fs::remove_all(path, error); } } cleanup{scratch};
    const auto root = scratch / "copy";
    check(!portable_paths(root), "plain archive retains the existing installed data paths");
    write_json(root / "_cyinstall" / "portable.json", {{"portable_format", 1}, {"app_id", "mrmybal.cyhub"}});
    Json receipt{{"app_id", "mrmybal.cyhub"}, {"portable", true}, {"scope", "user"}, {"install_dir", "."},
        {"paths", {{"config", "UserData/config"},
        {"data", "UserData/data"}, {"cache", "UserData/cache"}, {"logs", "UserData/logs"}}}};
    write_json(root / "_cyinstall" / "app-install.json", receipt);
    check(portable_paths(root)->config == fs::weakly_canonical(root / "UserData/config"), "portable config is local");
    fs::rename(root, scratch / "moved");
    const auto moved = scratch / "moved";
    check(portable_paths(moved)->data == fs::weakly_canonical(moved / "UserData/data"), "portable paths survive a move");
    const auto rejected = [&] {
        try { portable_paths(moved); return false; } catch (const std::exception&) { return true; }
    };
    receipt["paths"]["config"] = "../outside";
    write_json(moved / "_cyinstall" / "app-install.json", receipt);
    check(rejected(), "portable traversal is rejected before accessing user settings");
    receipt["paths"]["config"] = "UserData/config";
    receipt["app_id"] = "mrmybal.another-app";
    write_json(moved / "_cyinstall" / "app-install.json", receipt);
    check(rejected(), "another application's portable receipt is rejected");
    receipt["app_id"] = "mrmybal.cyhub";
    write_json(moved / "_cyinstall" / "app-install.json", receipt);
    fs::create_directories(scratch / "outside");
    std::error_code link_error;
    fs::create_directory_symlink(scratch / "outside", moved / "UserData", link_error);
    if (!link_error)
        check(rejected(), "portable symlink escape is rejected");
}

#ifdef _WIN32
void windows_startup_preferences() {
    const auto fixture = L"Software\\CyHubStartupTest-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
        std::to_wstring(GetTickCount64());
    HKEY temporary = nullptr;
    check(RegCreateKeyExW(HKEY_CURRENT_USER, fixture.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
        KEY_ALL_ACCESS, nullptr, &temporary, nullptr) == ERROR_SUCCESS, "create isolated Windows registry");
    struct Cleanup {
        HKEY key;
        const std::wstring& path;
        ~Cleanup() {
            RegOverridePredefKey(HKEY_CURRENT_USER, nullptr);
            RegCloseKey(key);
            RegDeleteTreeW(HKEY_CURRENT_USER, path.c_str());
        }
    } cleanup{temporary, fixture};
    check(RegOverridePredefKey(HKEY_CURRENT_USER, temporary) == ERROR_SUCCESS, "redirect Windows registry for test");

    check(!starts_with_windows(), "isolated registry initially has no startup entry");
    set_windows_startup(true);
    check(starts_with_windows(), "Windows startup command was registered");
    wchar_t value[261]{};
    DWORD bytes = sizeof(value);
    check(RegGetValueW(temporary, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"CyHub",
        RRF_RT_REG_SZ, nullptr, value, &bytes) == ERROR_SUCCESS &&
        std::wstring_view(value).ends_with(L"CyHub.exe\" --startup"), "Windows startup command is quoted");
    set_windows_startup(false);
    check(!starts_with_windows(), "Windows startup registration can be removed");
}

void packages(const Project& project, const fs::path& scratch) {
    const auto bad = scratch / "bad.zip";
    mz_zip_archive zip{};
    check(mz_zip_writer_init_heap(&zip, 0, 0), "init fixture");
    check(mz_zip_writer_add_mem(&zip, "../outside.txt", "test", 4, 0), "add bad path");
    void* bytes = nullptr;
    size_t size = 0;
    check(mz_zip_writer_finalize_heap_archive(&zip, &bytes, &size), "finalize fixture");
    mz_zip_writer_end(&zip);
    {
        std::ofstream file(bad, std::ios::binary);
        file.write(static_cast<const char*>(bytes), static_cast<std::streamsize>(size));
    }
    mz_free(bytes);
    fs::create_directory(scratch / "extraction");
    bool rejected = false;
    try {
        extract_archive(bad, scratch / "extraction", {});
    } catch (const std::exception&) {
        rejected = true;
    }
    check(rejected && !fs::exists(scratch / "outside.txt"), "reject unsafe ZIP path");

    const auto file = scratch / "package.exe";
    { std::ofstream fixture(file, std::ios::binary); fixture << "abc"; }
    Project portable = project;
    portable.windows_x64 = Package{"Test-{version}.exe", "test.exe"};
    const std::string digest = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    Release release{"v1.2.0", "", Asset{"Test-1.2.0.exe", "", digest, 3}};
    activate_archive(scratch, portable, release, file, {});
    const auto current = installed_version(scratch, portable);
    check(current && current->version == "v1.2.0" && fs::exists(installed_entry(scratch, portable, *current)),
          "activate verified version");
    release.tag = "v1.3.0";
    release.asset->sha256 = std::string(64, 'a');
    rejected = false;
    try {
        activate_archive(scratch, portable, release, file, {});
    } catch (const std::exception&) {
        rejected = true;
    }
    check(rejected && installed_version(scratch, portable)->version == "v1.2.0",
          "digest mismatch preserves active version");
}
#endif
}

int main(int argc, char** argv) {
    try {
        check(argc >= 2, "catalog path");
        portable_profile_paths();
        const auto catalog = load_catalog(fs::u8path(argv[1]));
        if (argc == 5 && std::string_view(argv[2]) == "--git-source") {
            const auto* library = find_project(catalog, "cyui");
            check(library && source_library(*library), "Git source fixture");
            const auto directory = fs::u8path(argv[4]);
            const auto action = std::string_view(argv[3]);
            if (action == "clone")
                clone_source(*library, directory, {});
            else if (action == "update")
                update_source(*library, directory, {});
            else {
                check(action == "check", "Git source action");
                const auto result = check_source(*library, directory, {});
                std::cout << Json{{"local", result.local}, {"remote", result.remote},
                                  {"updateAvailable", result.update_available()}}.dump() << '\n';
            }
            return 0;
        }
#ifdef _WIN32
        if (argc == 3 && std::string_view(argv[2]) == "--windows-startup")
            windows_startup_preferences();
#endif
        const auto* ui = find_project(catalog, "cyui");
        const auto* companion = find_project(catalog, "cymcphub");
        const auto* modelhub = find_project(catalog, "cymodelhub");
        check(companion && is_companion(*companion) && companion->windows_x64.has_value(),
              "CyMCPHub is a managed companion");
        check(modelhub && is_model_companion(*modelhub) && modelhub->windows_x64 &&
              package_entry(*modelhub->windows_x64, "v0.1.0") == "CyModelHub.exe",
              "CyModelHub has an independent Windows package");
        const auto bridge = companion_mcp_config(fs::u8path(argv[1]).parent_path());
        check(bridge["mcpServers"]["CyHub"]["args"] == Json::array({"--legacy-tools"}),
              "CyMCPHub skill collection retains its native MCP compatibility tools");
        check(bridge["mcpServers"]["CyHub"]["command"].get<std::string>().find("CyHubMCP") != std::string::npos,
              "CyMCPHub can discover the CyHub stdio server");
        check(ui && matches(*ui, "bibliotheques widgets"), "accent-insensitive catalog search");
        check(matches(*ui, "libraries native widgets"), "English catalog search");
        check(ui->description_for("en") == "Native Dear ImGui components, themes and widgets." &&
              ui->description_for("fr") == ui->description, "project description follows the UI language");
        check(category_for(ui->category, "en") == "Libraries and SDKs" &&
              category_for(ui->category, "fr") == ui->category, "localized category labels");
        for (const auto& project : catalog)
            check(!project.description_en.empty(), "bundled projects have English descriptions");
        auto custom = *ui;
        custom.description_en.clear();
        check(custom.description_for("en") == custom.description, "legacy catalog description fallback");
        check(!matches(*ui, "workflow"), "query excludes unrelated projects");
        check(source_library(*ui) && !ui->windows_x64 && !ui->installer &&
              !latest_release(*ui) && release_history(*ui).empty(), "library skips release delivery");
        check(companion->installer && companion->installer->app_id == "com.cyberalien.cymcphub",
              "CyMCPHub uses its published CyInstaller application ID");
        for (const auto& project : catalog) {
            if (!project.installer)
                continue;
            for (const auto& target : project.installer->platforms) {
                const auto manifest = read_json(fs::u8path(argv[1]).parent_path() / ".cyinstaller" / "catalog" /
                    project.id / (target + ".json"), 512 * 1024);
                check(manifest.at("app").at("id") == project.installer->app_id &&
                      fold(manifest.at("source").at("github").get<std::string>()) == fold(project.repo),
                      "installer manifest matches its project");
                check(manifest.at("platforms").contains(target.starts_with("win-") ? "windows" : "linux"),
                      "installer manifest supports the selected OS");
            }
        }
        check(file_url(fs::u8path("CyHub é #.html")).ends_with("CyHub%20%C3%A9%20%23.html"),
              "offline documentation URL encodes spaces, Unicode and fragments");
        for (const auto& project : catalog) {
            if (!project.skill.empty()) {
                const auto skill = read_skill(fs::u8path(argv[1]).parent_path(), project);
                check(skill.starts_with("---\nname: " + project.skill + "\n"), "bundled skill frontmatter");
            }
        }
        check(newer_version("v1.2.9", "v1.10.0"), "version comparison");
        check(newer_version("v2.0.0-alpha.8", "v2.0.0-alpha.12"), "prerelease comparison");
        check(newer_version("v2.0.0-beta", "v2.0.0"), "stable supersedes prerelease");
        check(!newer_version("2.4.1.0", "v2.4.1"), "zero Windows revision equals release tag");
        check(newer_version("2.4.1.5", "v2.4.1.6"), "compare Windows revisions");
        check(!newer_version("2.4.1.5", "v2.4.1"), "preserve newer Windows revision");
        check(newer_version("2.4.1.5", "v2.4.2"), "compare Windows revision with newer patch");
        check(!newer_version("v2.0.0", "v2.0.0+build"), "build data is not an upgrade");
        check(!newer_version("v2.0.0", "v1.9.0"), "reject downgrade");
        check(portable_path("sub/Program.exe") && !portable_path("../test") &&
              !portable_path("C:/Program.exe") && !portable_path("lpt1.txt") &&
              !portable_path("sub/stream:payload"), "portable file path validation");

        auto legacy_ui = *ui;
        legacy_ui.category = "Applications";
        legacy_ui.windows_x64 = Package{"CyUI-Demo-{version}-windows-x64.zip", "cyui_demo.exe"};
        ui = &legacy_ui;
        const auto tag = "v1.2.0";
        const auto asset_name = "CyUI-Demo-1.2.0-windows-x64.zip";
        Json asset{{"name", asset_name}, {"state", "uploaded"}, {"size", 123},
                   {"digest", "sha256:" + std::string(64, 'a')},
                   {"browser_download_url", ui->url() + "/releases/download/" + tag + "/" + asset_name}};
        Json metadata{{"tag_name", tag}, {"assets", Json::array({asset})}};
        auto release = parse_release(*ui, metadata);
        check(release && release->asset.has_value() == supports_packages(), "platform package selection");
        metadata["assets"][0]["browser_download_url"] = "https://example.org/file.zip";
        check(!parse_release(*ui, metadata)->asset, "reject unmanaged distribution URL");
        metadata["assets"][0]["browser_download_url"] = asset["browser_download_url"];
        metadata["assets"][0]["digest"] = nullptr;
        check(!parse_release(*ui, metadata)->asset, "require digest");
        metadata["prerelease"] = true;
        check(!parse_release(*ui, metadata), "no GitHub prerelease by default");
        auto preview = *ui;
        preview.include_prerelease = true;
        check(parse_release(preview, metadata).has_value(), "explicit prerelease channel");
        const auto* vidz = find_project(catalog, "vidzextractor");
        check(vidz && vidz->browser_extension && !vidz->windows_x64, "Vidz Extracteur is a browser extension");
        const auto browser_asset = [&](const std::string& name) {
            return Json{{"name", name}, {"state", "uploaded"}, {"size", 123},
                        {"digest", "sha256:" + std::string(64, 'a')},
                        {"browser_download_url", vidz->url() + "/releases/download/" + tag + "/" + name}};
        };
        Json browser_metadata{{"tag_name", tag}, {"assets", Json::array({
            browser_asset("VidzExtractor-Firefox-1.2.0.xpi"),
            browser_asset("VidzExtractor-Chrome-1.2.0.zip")})}};
        const auto extension = parse_release(*vidz, browser_metadata);
        check(extension && extension->chromium_extension && extension->firefox_extension && !extension->asset,
              "extension packages are selected independently of Windows installers");
        browser_metadata["assets"][0]["digest"] = nullptr;
        browser_metadata["assets"][1]["browser_download_url"] = "https://example.org/addon.zip";
        const auto unverified = parse_release(*vidz, browser_metadata);
        check(unverified && !unverified->chromium_extension && !unverified->firefox_extension,
              "extension packages require a GitHub URL and a digest");
        const auto companion_name = "CyMCPHub-0.3.1-win-x64.zip";
        Json companion_asset{{"name", companion_name}, {"id", 123}, {"state", "uploaded"}, {"size", 256},
                             {"digest", "sha256:" + std::string(64, 'b')},
                             {"browser_download_url", companion->url() + "/releases/download/v0.3.1/" + companion_name}};
        const auto companion_release = parse_release(*companion,
            {{"tag_name", "v0.3.1"}, {"assets", Json::array({companion_asset})}});
        check(companion_release && (!supports_packages() ||
            (companion_release->asset && companion_release->asset->api_url ==
                "https://api.github.com/repos/MrMybal/CyMCPHub/releases/assets/123")),
            "private update uses the verified GitHub asset ID");
        const auto self = self_update_project();
        check(self.repo == "MrMybal/CyHub" && !app_version().empty(), "fixed CyHub update identity");
        const auto setup = "CyHub-Setup-windows-x64.exe";
        Json update_asset{
            {"name", setup}, {"id", 42}, {"state", "uploaded"}, {"size", 256},
            {"digest", "sha256:" + std::string(64, 'b')},
            {"browser_download_url", self.url() + "/releases/download/v9.0.0/" + setup}};
        Json update_metadata{{"tag_name", "v9.0.0"}, {"assets", Json::array({update_asset})},
            {"body", "Release notes"}, {"published_at", "2026-01-12T10:30:00Z"}};
        const auto update = parse_release(self, update_metadata);
        check(update && update->notes == "Release notes" && update->published.starts_with("2026-01-12") &&
            !update->asset, "CyHub shows release notes without treating the legacy setup as an update");
        const auto* plugin = find_project(catalog, "cy_ism_utilities");
        const auto* vr = find_project(catalog, "cyvr_questdev");
        check(plugin && download_only(*plugin) && vr && !download_only(*vr), "plug-ins and VR applications are distinct");
        if (argc == 3 && std::string_view(argv[2]) == "--live-project") {
            const auto page = github_project(self, {});
            check(!page.description.empty() && !page.readme.empty() && !page.releases.empty(),
                  "live GitHub project metadata, README and releases");
            check(!page.images.empty(), "live GitHub README artwork");
            std::cout << page.releases.size() << " releases and " << page.images.size() << " images\n";
        }

        const auto scratch = fs::temp_directory_path() /
            ("cyhub-test-" + std::to_string(cymcp::Clock::now().time_since_epoch().count()));
        fs::create_directory(scratch);
        try {
#ifdef _WIN32
            if (argc == 3 && std::string_view(argv[2]) == "--live-browser-extension") {
                const auto published = latest_release(*vidz);
                check(published && published->chromium_extension && published->firefox_extension,
                      "public GitHub release has both verified browser packages");
                const auto chromium = prepare_browser_extension(*vidz, *published->chromium_extension,
                    Browser::chrome, scratch, {});
                const auto firefox = prepare_browser_extension(*vidz, *published->firefox_extension,
                    Browser::firefox, scratch, {});
                check(read_json(chromium / "manifest.json", 32 * 1024).at("manifest_version") == 3,
                      "Chromium package is unpacked and ready to load");
                check(firefox.extension() == L".xpi" && fs::file_size(firefox) == published->firefox_extension->size,
                      "verified Firefox XPI is ready to load");
                std::cout << "Prepared browser packages from " << published->tag << '\n';
            }
#endif
            const auto preferences = scratch / "settings.json";
            check(load_language(preferences) == "en", "default language is English");
            save_language(preferences, "fr");
            check(load_language(preferences) == "fr", "French selection persists");
            save_language(preferences, "en");
            check(load_language(preferences) == "en", "language preference is replaced");
            const auto defaults = load_preferences(preferences);
            check(defaults.tray_enabled && defaults.start_with_windows && !defaults.close_to_tray,
                "tray and Windows startup are enabled by default");
            save_preferences(preferences, {"fr", "D:/Downloads/CyHub", false, true, false, true, false,
                {{"cyhub", "v1.0.0"}}});
            save_language(preferences, "en");
            const auto options = load_preferences(preferences);
            check(options.language == "en" && options.cards && !options.check_on_start &&
                !options.tray_enabled && options.close_to_tray && !options.start_with_windows &&
                options.notified_versions.at("cyhub") == "v1.0.0" &&
                options.download_directory == "D:/Downloads/CyHub", "language preserves catalog and download preferences");
#ifdef _WIN32
            packages(*ui, scratch);
            if (argc == 6 && std::string_view(argv[2]) == "--model-bundle") {
                const fs::path archive = fs::u8path(argv[4]);
                const auto asset_name = cymcp::path_utf8(archive.filename());
                const Release release{argv[3], "", Asset{asset_name, "", argv[5], fs::file_size(archive)}};
                const auto root = scratch / "models";
                activate_archive(root, *modelhub, release, archive, {});
                const auto installed = installed_version(root, *modelhub);
                check(installed && installed->version == release.tag, "activate wrapped CyModelHub ZIP");
                const auto entry = installed_entry(root, *modelhub, *installed);
                check(fs::is_regular_file(entry) &&
                      fs::is_regular_file(entry.parent_path() / "CyModelHubService.exe"),
                      "CyModelHub layout is runnable after extraction");
            }
            if (argc == 4 && std::string_view(argv[2]) == "--companion") {
                const auto directory = fs::u8path(argv[3]);
                const auto bundle = bundled_companion(directory);
                check(bundle && bundle->asset && bundle->asset->url.empty(), "offline CyMCPHub bundle");
                install_companion(scratch / "companions", directory, *companion, *bundle, {});
                const auto installed = installed_version(scratch / "companions", *companion);
                check(installed && installed->version == bundle->tag, "CyMCPHub is active");
                const auto executable = installed_entry(scratch / "companions", *companion, *installed);
                check(fs::is_regular_file(executable) &&
                    fs::is_regular_file(executable.parent_path() / "CyMCPHubMcp.exe"), "companion pair installed");
            }
            if (argc == 3 && std::string_view(argv[2]) == "--live") {
                const auto live = latest_release(*ui);
                check(live && live->asset, "live CyUI Windows asset");
                install_release(scratch / "live", *ui, live->tag, {});
                const auto installed = installed_version(scratch / "live", *ui);
                check(installed && installed->version == live->tag &&
                      fs::is_regular_file(installed_entry(scratch / "live", *ui, *installed)),
                      "live CyUI package installation");
                std::cout << "CyUI " << installed->version << " downloaded, verified and installed.\n";
            }
            if (argc == 5 && std::string_view(argv[2]) == "--package") {
                const auto metadata = read_json(fs::u8path(argv[3]), 1024 * 1024);
                const auto official = parse_release(*ui, metadata);
                check(official && official->asset, "official CyUI Windows asset metadata");
                auto archive = fs::u8path(argv[4]);
                if (std::string_view(argv[4]) == "--download") {
                    archive = scratch / "official.zip";
                    std::ofstream output(archive, std::ios::binary);
                    const auto response = download_asset(*official->asset, {}, [&](const char* data, std::size_t size) {
                        output.write(data, static_cast<std::streamsize>(size));
                        return static_cast<bool>(output);
                    });
                    output.close();
                    check(response.status == 200 && static_cast<bool>(output), "official ZIP downloaded");
                }
                activate_archive(scratch / "official", *ui, *official, archive, {});
                const auto installed = installed_version(scratch / "official", *ui);
                check(installed && installed->version == official->tag, "official ZIP activated");
                std::cout << "Official CyUI ZIP verified and activated.\n";
            }
#endif
        } catch (...) {
            fs::remove_all(scratch);
            throw;
        }
        fs::remove_all(scratch);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
