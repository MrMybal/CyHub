#include "mcp_service.hpp"
#include "insight_session.hpp"

#include <iostream>

namespace {
int run(const std::vector<std::string>& argv) {
    const auto argc = static_cast<int>(argv.size());
    cyhub::InsightSession insight;
    CYMCP_INSIGHT_THREAD_NAME("CyHub/MCP/Main");
    CYMCP_INSIGHT_SCOPE("CyHub/MCP/Run");
    try {
        const auto directory = cyhub::executable_directory();
        auto configuration = directory / "mcp.json";
        bool legacy = false;
        for (int i = 1; i < argc; ++i) {
            const auto argument = std::string_view(argv[i]);
            if (argument == "--config" && i + 1 < argc) configuration = cyhub::fs::u8path(argv[++i]);
            else if (argument == "--legacy-tools") legacy = true;
            else throw std::runtime_error("Usage: CyHubMCP [--config FILE] [--legacy-tools]");
        }
        auto options = cyhub::load_mcp_options(configuration);
        if (legacy) { options.legacy_tools = true; options.code_mode = false; }
        cyhub::McpService mcp(directory, cymcp::LocalAccessProfile::free, std::move(options));
        mcp.serve_stdio(std::cin, std::cout);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "CyHub MCP: " << error.what() << '\n';
        return 1;
    }
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    std::vector<std::string> arguments;
    for (int i = 0; i < argc; ++i)
        arguments.push_back(cymcp::path_utf8(cyhub::fs::path(argv[i])));
    return run(arguments);
}
#else
int main(int argc, char** argv) {
    return run(std::vector<std::string>(argv, argv + argc));
}
#endif
