#include "hub.hpp"

#include <fstream>

namespace cyhub {
namespace {
using Profile = cymcp::LocalAccessProfile;
constexpr std::pair<Profile, std::string_view> mcp_profiles[] = {
    {Profile::free, "free"},
    {Profile::local_controlled, "local_controlled"},
    {Profile::token_only, "token_only"},
    {Profile::protected_access, "protected"}
};

Profile read_mcp_profile(const Json& data) {
    const auto value = data.find("mcpProfile");
    if (value == data.end())
        return Profile::free;
    if (!value->is_string())
        return Profile::protected_access;
    const auto& saved = value->get_ref<const std::string&>();
    for (const auto& [profile, id] : mcp_profiles)
        if (saved == id)
            return profile;
    return Profile::protected_access;
}
}

std::string_view mcp_profile_id(cymcp::LocalAccessProfile profile) {
    for (const auto& [known, id] : mcp_profiles)
        if (profile == known)
            return id;
    return "protected";
}

Preferences load_preferences(const fs::path& file) {
    Preferences defaults;
    if (!file.empty()) {
        try {
            const auto data = read_json(file, 32768);
            defaults.mcp_profile = read_mcp_profile(data);
            return {data.value("language", "en") == "fr" ? "fr" : "en",
                    data.value("downloadDirectory", ""), data.value("checkOnStart", true),
                    data.value("cards", false), data.value("trayEnabled", true),
                    data.value("closeToTray", false), data.value("startWithWindows", true),
                    data.value("notifiedVersions", std::map<std::string, std::string>{}),
                    defaults.mcp_profile};
        } catch (const std::exception&) {
            // Missing or invalid settings use the first-run language.
        }
    }
    return defaults;
}

void write_json(const fs::path& file, const Json& data) {
    if (file.empty())
        throw std::runtime_error("The preferences directory is unavailable.");
    auto pending = file;
    pending += "." + std::to_string(cymcp::Clock::now().time_since_epoch().count()) + ".tmp";
    try {
        std::ofstream stream(pending, std::ios::binary | std::ios::trunc);
        stream << data.dump() << '\n';
        stream.close();
        if (!stream)
            throw std::runtime_error("Could not save the language preference.");
        fs::rename(pending, file);
    } catch (...) {
        std::error_code ignored;
        fs::remove(pending, ignored);
        throw;
    }
}

void save_preferences(const fs::path& file, const Preferences& preferences) {
    write_json(file, {{"language", preferences.language}, {"downloadDirectory", preferences.download_directory},
                      {"checkOnStart", preferences.check_on_start}, {"cards", preferences.cards},
                      {"trayEnabled", preferences.tray_enabled}, {"closeToTray", preferences.close_to_tray},
                      {"startWithWindows", preferences.start_with_windows},
                      {"notifiedVersions", preferences.notified_versions},
                      {"mcpProfile", mcp_profile_id(preferences.mcp_profile)}});
}

std::string load_language(const fs::path& file) { return load_preferences(file).language; }

void save_language(const fs::path& file, std::string_view language) {
    auto preferences = load_preferences(file);
    preferences.language = language;
    save_preferences(file, preferences);
}
}
