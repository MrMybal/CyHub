#pragma once

#include "hub.hpp"
#include <map>

namespace cyhub {
enum class InstallationSource { registry, shortcut, executable, cyinstaller };

struct DetectedInstallation {
    std::string version;
    InstallationSource source;
    fs::path directory;
    std::string scope;
};

using InstallationInventory = std::map<std::string, DetectedInstallation>;
bool supports_installation_detection();
InstallationInventory detect_installations(const Catalog& catalog, const Cancellation& cancel = {});
InstallationInventory catalog_installations(const Catalog& catalog, const Cancellation& cancel = {});
}
