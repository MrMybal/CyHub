#include "hub.hpp"

namespace cyhub {
std::optional<PortablePaths> portable_paths(const fs::path& directory) {
    const auto base = fs::weakly_canonical(fs::absolute(directory));
    const auto engine = base / "_cyinstall";
    if (!fs::exists(engine / "portable.json"))
        return {};
    const auto within = [&](const fs::path& path) {
        const auto relative = fs::weakly_canonical(path).lexically_relative(base);
        return !relative.empty() && !relative.is_absolute() && *relative.begin() != ".." && relative != ".";
    };
    if (!within(engine) || !within(engine / "state") || !within(engine / "portable.json") || !within(engine / "app-install.json"))
        throw std::runtime_error("The portable engine escapes the CyHub folder.");
    const auto marker = read_json(engine / "portable.json", 64 * 1024);
    const auto receipt = read_json(engine / "app-install.json", 8 * 1024 * 1024);
    if (marker.value("portable_format", 0) != 1 || marker.value("app_id", "") != "mrmybal.cyhub" ||
        !receipt.value("portable", false) || receipt.value("app_id", "") != "mrmybal.cyhub" ||
        receipt.value("install_dir", "") != "." || receipt.value("scope", "") != "user")
        throw std::runtime_error("The portable CyHub receipt does not match this copy.");
    const auto resolve = [&](const char* field) {
        const auto path = receipt.at("paths").at(field).get<std::string>();
        if (!portable_path(path) || fold(path.substr(0, path.find('/'))) == "_cyinstall" ||
            !within(base / fs::u8path(path)))
            throw std::runtime_error("A portable data path escapes the CyHub folder.");
        return fs::weakly_canonical(base / fs::u8path(path));
    };
    const auto config = resolve("config"), data = resolve("data");
    resolve("cache");
    resolve("logs");
    return PortablePaths{config, data};
}

fs::path user_config_directory() {
    if (const auto portable = portable_paths(executable_directory())) {
        fs::create_directories(portable->config);
        return portable->config;
    }
    return user_data_directory();
}
}
