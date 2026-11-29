#include "git_sources.hpp"

#include <cymcp/process.hpp>
#include <algorithm>
#include <chrono>

namespace cyhub {
namespace {
std::string git(const fs::path& directory, std::vector<std::string> arguments, const Cancellation& parent) {
    auto cancel = parent.child();
    cancel.deadline = std::min(cancel.deadline, cymcp::Clock::now() + std::chrono::minutes(5));
    cymcp::ProcessOptions options;
    options.executable = cymcp::find_executable("git");
    if (options.executable.empty())
        throw std::runtime_error("Git was not found. Install Git to manage source checkouts.");
    options.cwd = directory;
    options.arguments = {"-c", "core.hooksPath=/dev/null", "-c", "core.fsmonitor=false"};
    options.arguments.insert(options.arguments.end(), arguments.begin(), arguments.end());
    options.environment = {{"GIT_TERMINAL_PROMPT", "0"}, {"GCM_INTERACTIVE", "Never"}};
    options.max_line_bytes = 256 * 1024;
    options.max_queue_bytes = 512 * 1024;
    cymcp::Process process(options);
    process.close_input();
    std::string output, failure;
    cymcp::ProcessLine line;
    while (process.next(line, cancel)) {
        if (line.stderr_stream) {
            if (!line.text.empty())
                failure = line.text;
        } else if (output.size() < 512 * 1024) {
            if (!output.empty())
                output += '\n';
            output += line.text;
        }
    }
    if (process.wait(cancel) != 0)
        throw std::runtime_error(failure.empty() ? "Git could not complete the operation." :
                                 cymcp::redact_error_message(failure));
    return output;
}

std::string origin(const Project& project) {
    if (!source_library(project) || project.repo.empty())
        throw std::runtime_error("This project has no Git source checkout.");
    return project.url() + ".git";
}

std::string tracked_ref(const Project& project, const fs::path& directory, const Cancellation& cancel) {
    if (!has_source_checkout(directory) ||
        git(directory, {"config", "--local", "--get", "remote.origin.url"}, cancel) != origin(project))
        throw std::runtime_error("This Git checkout does not belong to the catalog project.");
    const auto branch = git(directory, {"symbolic-ref", "--short", "HEAD"}, cancel);
    const auto ref = git(directory, {"config", "--local", "--get", "branch." + branch + ".merge"}, cancel);
    if (!ref.starts_with("refs/heads/") ||
        git(directory, {"config", "--local", "--get", "branch." + branch + ".remote"}, cancel) != "origin")
        throw std::runtime_error("The Git branch must track its origin.");
    git(directory, {"check-ref-format", ref}, cancel);
    return ref;
}

std::string fetch_source(const Project& project, const fs::path& directory, const std::string& ref,
                         const Cancellation& cancel) {
    const std::string tracking = "refs/cyhub/upstream";
    git(directory, {"fetch", "--no-write-fetch-head", "--no-tags", "--no-recurse-submodules", "--",
                    origin(project), "+" + ref + ":" + tracking}, cancel);
    return git(directory, {"rev-parse", tracking}, cancel);
}
}

fs::path source_checkout(const Project& project) {
    return user_data_directory() / "Sources" / project.id;
}

bool has_source_checkout(const fs::path& directory) {
    std::error_code error;
    return fs::is_directory(fs::symlink_status(directory, error)) &&
           fs::is_directory(fs::symlink_status(directory / ".git", error));
}

SourceCheck check_source(const Project& project, const fs::path& directory, const Cancellation& cancel) {
    if (!has_source_checkout(directory))
        return {};
    const auto remote = fetch_source(project, directory, tracked_ref(project, directory, cancel), cancel);
    const auto local = git(directory, {"rev-parse", "HEAD"}, cancel);
    const auto base = git(directory, {"merge-base", local, remote}, cancel);
    return {local, remote, local == base};
}

void clone_source(const Project& project, const fs::path& directory, const Cancellation& cancel) {
    const auto url = origin(project);
    fs::create_directories(directory.parent_path());
    if (fs::exists(fs::symlink_status(directory)))
        throw std::runtime_error("The Git checkout folder already exists.");
    git(directory.parent_path(), {"clone", "--no-recurse-submodules", "--", url, cymcp::path_utf8(directory)}, cancel);
}

void update_source(const Project& project, const fs::path& directory, const Cancellation& cancel) {
    const auto ref = tracked_ref(project, directory, cancel);
    const auto clean = [&] {
        if (!git(directory, {"status", "--porcelain"}, cancel).empty())
            throw std::runtime_error("Commit or stash the Git checkout changes before updating.");
    };
    clean();
    const auto remote = fetch_source(project, directory, ref, cancel);
    clean();
    git(directory, {"merge", "--ff-only", "--no-overwrite-ignore", remote}, cancel);
}
}
