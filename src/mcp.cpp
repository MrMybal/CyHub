#include "mcp_service.hpp"

#include <iostream>

int main() {
    try {
        cyhub::McpService mcp(cyhub::executable_directory());
        mcp.serve_stdio(std::cin, std::cout);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "CyHub MCP: " << error.what() << '\n';
        return 1;
    }
}
