#pragma once

#include "installed_apps.hpp"

namespace cyhub::cyinstaller {
inline constexpr auto releases_url = "https://github.com/MrMybal/CyHub/releases";

struct UpdateCheck {
    std::optional<Release> release;
    bool available = false;
    bool has_payload = false;
};

bool installed();
bool available();
bool supports(const Project& project);
InstallationInventory inventory(const Catalog& catalog, const Cancellation& cancel = {});
bool startup_needs_rollback();
void confirm_startup(const Cancellation& cancel = {});
UpdateCheck check(bool automatic, const Cancellation& cancel = {});
UpdateCheck check(const Project& project, const DetectedInstallation& receipt,
                  bool automatic, const Cancellation& cancel = {});
bool window_open();
void open_window(bool rollback = false);
void open_install(const Project& project);
void open_update(const Project& project, const DetectedInstallation& receipt);
void open_application(const Project& project, const DetectedInstallation& receipt);
}
