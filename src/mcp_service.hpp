#pragma once

#include "hub.hpp"

#include <cymcp/mcp.hpp>
#ifdef CYMCP_HAS_CODE_MODE
#include <cymcp/code_mode.hpp>
#endif

namespace cyhub {
struct McpServiceOptions {
#ifdef CYMCP_HAS_CODE_MODE
    bool code_mode = true;
#else
    bool code_mode = false;
#endif
    // Native MCP compatibility for clients importing search_skills/get_skill directly.
    bool legacy_tools = false;
    bool documentation = true;
    cymcp::ToolGatewayOptions gateway;
};
McpServiceOptions load_mcp_options(const fs::path& configuration);

class McpService {
public:
    explicit McpService(fs::path directory, cymcp::LocalAccessProfile profile = cymcp::LocalAccessProfile::free);
    McpService(fs::path directory, cymcp::LocalAccessProfile profile, McpServiceOptions options);

    void set_profile(cymcp::LocalAccessProfile profile) { profile_.store(profile); }
    void start_http();
    void serve_stdio(std::istream& input, std::ostream& output);
    Json handle(const Json& request, const cymcp::CallContext& context = {});
    const std::string& url() const { return url_; }
    const std::string& token() const { return token_; }

private:
    const fs::path directory_;
    const Catalog catalog_;
    std::atomic<cymcp::LocalAccessProfile> profile_;
    // Destruction order: stop HTTP workers, MCP, gateway, resources, then operations.
    std::shared_ptr<cymcp::Registry> operations_;
    std::shared_ptr<cymcp::ResourceRegistry> resources_;
    std::unique_ptr<cymcp::ToolGateway> gateway_;
#ifdef CYMCP_HAS_CODE_MODE
    std::unique_ptr<cymcp::CodeModeGateway> code_gateway_;
#endif
    std::shared_ptr<const cymcp::Registry> exposed_;
    std::unique_ptr<cymcp::McpServer> mcp_;
    std::string url_, token_;
    std::unique_ptr<cymcp::LocalHttpServer> http_;
};
}
