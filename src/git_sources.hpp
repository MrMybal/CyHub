#pragma once

#include "hub.hpp"

namespace cyhub {
struct SourceCheck {
    std::string local, remote;
    bool can_fast_forward = false;
    bool update_available() const { return can_fast_forward && local != remote; }
};

fs::path source_checkout(const Project& project);
bool has_source_checkout(const fs::path& directory);
SourceCheck check_source(const Project& project, const fs::path& directory, const Cancellation& cancel);
void clone_source(const Project& project, const fs::path& directory, const Cancellation& cancel);
void update_source(const Project& project, const fs::path& directory, const Cancellation& cancel);
}
