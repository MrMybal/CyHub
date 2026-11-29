#pragma once

#include "hub.hpp"

#include <cymcp/mcp.hpp>

namespace cyhub {
class McpService {
public:
    explicit McpService(fs::path directory, cymcp::LocalAccessProfile profile = cymcp::LocalAccessProfile::free);

    void set_profile(cymcp::LocalAccessProfile profile) { profile_.store(profile); }
    void start_http();
    void serve_stdio(std::istream& input, std::ostream& output);
    const std::string& url() const { return url_; }
    const std::string& token() const { return token_; }

private:
    const fs::path directory_;
    const Catalog catalog_;
    std::atomic<cymcp::LocalAccessProfile> profile_;
    cymcp::Registry operations_;
    cymcp::McpServer mcp_;
    std::string url_, token_;
    std::unique_ptr<cymcp::LocalHttpServer> http_;
};
}
