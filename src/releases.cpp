#include "hub.hpp"
#include "companion.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>

namespace cyhub {
namespace {
struct Version {
    std::array<unsigned, 4> numbers{};
    std::string_view pre;
    std::string_view label;
};

bool url_token(std::string_view value) {
    return !value.empty() && value.size() <= 120 && std::ranges::all_of(value, [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '+';
    });
}

std::optional<Version> version(std::string_view tag) {
    if (!url_token(tag))
        return {};
    // GitHub project tags may have a product prefix, such as studio-v0.1.2.
    const auto first = tag.find_first_of("0123456789");
    if (first == std::string_view::npos)
        return {};
    auto text = tag.substr(first);
    Version v;
    v.label = text;
    text = text.substr(0, text.find('+'));
    for (std::size_t part = 0; part < v.numbers.size(); ++part) {
        if (part > 0) {
            if (part == 3 && !text.starts_with('.'))
                break;
            if (!text.starts_with('.'))
                return {};
            text.remove_prefix(1);
        }
        auto& number = v.numbers[part];
        const auto result = std::from_chars(text.data(), text.data() + text.size(), number);
        if (result.ptr == text.data() || result.ec != std::errc{})
            return {};
        text.remove_prefix(static_cast<std::size_t>(result.ptr - text.data()));
    }
    if (!text.empty()) {
        if (!text.starts_with('-') || text.size() == 1)
            return {};
        text.remove_prefix(1);
        v.pre = text;
    }
    return v;
}

bool numeric(std::string_view value) {
    return !value.empty() && std::ranges::all_of(value, [](char c) { return c >= '0' && c <= '9'; });
}

bool prerelease_less(std::string_view a, std::string_view b) {
    if (a.empty() || b.empty())
        return !a.empty() && b.empty();
    while (true) {
        const auto left = a.substr(0, a.find('.'));
        const auto right = b.substr(0, b.find('.'));
        const auto left_numeric = numeric(left);
        const auto right_numeric = numeric(right);
        if (left_numeric != right_numeric)
            return left_numeric;
        if (left != right) {
            if (left_numeric && left.size() != right.size())
                return left.size() < right.size();
            return left < right;
        }
        if (left.size() == a.size() || right.size() == b.size())
            return left.size() == a.size() && right.size() != b.size();
        a.remove_prefix(left.size() + 1);
        b.remove_prefix(right.size() + 1);
    }
}

std::string replace_version(std::string text, std::string_view label) {
    constexpr std::string_view variable = "{version}";
    for (auto pos = text.find(variable); pos != std::string::npos; pos = text.find(variable, pos + label.size()))
        text.replace(pos, variable.size(), label);
    return text;
}

std::string encoded_tag(std::string_view tag) {
    std::string result;
    for (char c : tag) {
        if (c == '+')
            result += "%2B";
        else
            result += c;
    }
    return result;
}
}

bool newer_version(std::string_view installed, std::string_view candidate) {
    const auto a = version(installed);
    const auto b = version(candidate);
    if (!b || (!installed.empty() && !a))
        return false;
    if (!a)
        return true;
    if (a->numbers != b->numbers)
        return a->numbers < b->numbers;
    return prerelease_less(a->pre, b->pre);
}

std::string package_entry(const Package& package, std::string_view tag) {
    const auto parsed = version(tag);
    return parsed ? replace_version(package.entry, parsed->label) : "";
}

Project self_update_project() {
    return {"cyhub", "CyHub", "", "", "", "MrMybal/CyHub"};
}

std::optional<Release> parse_release(const Project& project, const Json& data) {
    if (data.value("draft", false) || (data.value("prerelease", false) && !project.include_prerelease))
        return std::nullopt;
    const std::string tag = data.at("tag_name");
    const auto body = data.find("body");
    const auto published = data.find("published_at");
    Release release{tag, project.url() + "/releases", {},
                    body != data.end() && body->is_string() ? body->get<std::string>() : "",
                    published != data.end() && published->is_string() ? published->get<std::string>() : ""};
    if (url_token(tag))
        release.url += "/tag/" + encoded_tag(tag);
    const auto v = version(tag);
    const bool plugin = download_only(project);
    const auto& extension = project.browser_extension;
    const bool desktop_asset = supports_packages() && (plugin || project.windows_x64);
    if ((!desktop_asset && !extension) || !v)
        return release;

    const auto chromium = extension ? replace_version(extension->chromium, v->label) : "";
    const auto firefox = extension ? replace_version(extension->firefox, v->label) : "";
    for (const auto& item : data.at("assets")) {
        const auto name = item.value("name", "");
        if (!url_token(name) || item.value("state", "") != "uploaded")
            continue;
        auto* target = name == chromium ? &release.chromium_extension : name == firefox ? &release.firefox_extension : nullptr;
        if (!target && desktop_asset && (plugin ? fold(name).ends_with(".zip") :
                                         name == replace_version(project.windows_x64->asset, v->label)))
            target = &release.asset;
        if (!target || *target)
            continue;
        const auto expected_url = project.url() + "/releases/download/" + encoded_tag(tag) + "/" + encoded_tag(name);
        const auto digest = item.contains("digest") && item["digest"].is_string()
            ? item["digest"].get<std::string>() : std::string{};
        const auto size = item.value("size", std::uint64_t{0});
        if (item.value("browser_download_url", "") == expected_url && digest.starts_with("sha256:") &&
            valid_digest(digest.substr(7)) && size > 0 && size <= max_archive_size) {
            *target = Asset{name, expected_url, digest.substr(7), size};
            const auto id = item.value("id", std::uint64_t{0});
            if (id)
                (*target)->api_url = "https://api.github.com/repos/" + project.repo +
                    "/releases/assets/" + std::to_string(id);
            if (!extension || (!desktop_asset && release.chromium_extension && release.firefox_extension))
                break;
        }
    }
    return release;
}

namespace {
Json fetch_release_json(const Project& project, std::string_view route, const Cancellation& cancel,
                        std::string_view github_token) {
    cymcp::HttpRequest request;
    request.url = "https://api.github.com/repos/" + project.repo + std::string(route);
    request.headers["Accept"] = "application/vnd.github+json";
    if (!github_token.empty())
        request.headers["Authorization"] = "Bearer " + std::string(github_token);
    request.timeout = std::chrono::seconds(12);
    request.max_response_bytes = 4 * 1024 * 1024;
    const auto response = cymcp::HttpClient{}.perform(request, cancel);
    if (response.status == 404)
        return nullptr;
    const auto quota = response.headers.find("x-ratelimit-remaining");
    if (response.status == 429 || (response.status == 403 &&
        (response.headers.contains("retry-after") || (quota != response.headers.end() && quota->second == "0"))))
        throw cymcp::Error("GitHubLimit", "GitHub rate limit reached. Try again later.");
    if (response.status != 200)
        throw std::runtime_error("GitHub returned HTTP " + std::to_string(response.status) + ".");
    return cymcp::parse_json(response.body);
}
}

std::optional<Release> latest_release(const Project& project, const Cancellation& cancel,
                                      std::string_view github_token) {
    if (project.repo.empty() || source_library(project))
        return std::nullopt;
    const auto data = fetch_release_json(project, project.include_prerelease ? "/releases?per_page=10" :
        "/releases/latest", cancel, github_token);
    if (data.is_null())
        return std::nullopt;
    if (project.include_prerelease) {
        for (const auto& entry : data)
            if (auto release = parse_release(project, entry))
                return release;
        return std::nullopt;
    }
    return parse_release(project, data);
}

std::vector<Release> release_history(const Project& project, const Cancellation& cancel) {
    if (project.repo.empty() || source_library(project))
        return {};
    auto source = project;
    source.include_prerelease = true;
    const auto data = fetch_release_json(source, "/releases?per_page=30", cancel, github_project_token(source));
    std::vector<Release> history;
    for (const auto& entry : data)
        if (auto release = parse_release(source, entry))
            history.push_back(std::move(*release));
    return history;
}

std::string github_project_token(const Project& project) {
    const auto* value = std::getenv("GH_TOKEN");
    if (!value || !project.repo.starts_with("MrMybal/"))
        return {};
    const std::string_view token(value);
    if (token.size() > 4096 || !std::ranges::all_of(token, [](char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9') || c == '_' || c == '-';
        }))
        return {};
    return std::string(token);
}

std::optional<Release> discover_release(const Project& project, const Cancellation& cancel) {
    if (project.installer || source_library(project))
        return {};
    const auto token = github_project_token(project);
    if (is_companion(project) || download_only(project))
        return latest_release(project, cancel, token);
    auto release = latest_release(project, cancel);
    if (!release && !token.empty() && !cancel.cancelled()) {
        release = latest_release(project, cancel, token);
        if (release && release->asset && !release->asset->api_url.empty())
            release->asset->authenticated = true;
        else if (release)
            release->asset.reset();
    }
    return release;
}

cymcp::HttpResponse download_asset(const Asset& asset, const Cancellation& cancel,
                                 const cymcp::ChunkSink& sink, std::string_view github_token) {
    cymcp::HttpRequest request;
    request.url = asset.url;
    if (!github_token.empty()) {
        constexpr std::string_view prefix = "https://api.github.com/repos/MrMybal/";
        const auto endpoint = std::string_view(asset.api_url);
        constexpr std::string_view route = "/releases/assets/";
        const auto route_start = endpoint.find(route, prefix.size());
        if (!endpoint.starts_with(prefix) || route_start == std::string_view::npos ||
            !url_token(endpoint.substr(prefix.size(), route_start - prefix.size())) ||
            !numeric(endpoint.substr(route_start + route.size())))
            throw std::runtime_error("The authenticated GitHub asset is unavailable.");
        request.url = asset.api_url;
        request.headers["Authorization"] = "Bearer " + std::string(github_token);
        request.headers["Accept"] = "application/octet-stream";
    }
    request.timeout = std::chrono::minutes(15);
    request.idle_timeout = std::chrono::seconds(25);
    request.max_response_bytes = static_cast<std::size_t>(asset.size);
    request.error_body_limit = 16 * 1024;
    for (int redirect = 0; redirect < 4; ++redirect) {
        const auto response = cymcp::HttpClient{}.perform(request, cancel, sink);
        if (response.status != 301 && response.status != 302 && response.status != 303 &&
            response.status != 307 && response.status != 308)
            return response;
        const auto next = response.headers.find("location");
        if (next == response.headers.end() ||
            (!next->second.starts_with("https://release-assets.githubusercontent.com/") &&
             !next->second.starts_with("https://objects.githubusercontent.com/")))
            throw std::runtime_error("Download redirect refused.");
        request.url = next->second;
        request.headers.erase("Authorization");
    }
    throw std::runtime_error("Too many download redirects.");
}
}
