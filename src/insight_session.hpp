#pragma once
#include <cymcp/insight.hpp>
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/CyInsight.hpp>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#endif

namespace cyhub {
// One application-owned session, declared before all SDK objects and their workers.
class InsightSession {
#if CYMCP_INSIGHT_ENABLED
    std::unique_ptr<cyi::Session> session_;
#endif
public:
    InsightSession() noexcept {
#if CYMCP_INSIGHT_ENABLED
        try {
#ifdef _WIN32
            const auto* file = _wgetenv(L"CYHUB_TRACE_FILE");
#else
            const auto* file = std::getenv("CYHUB_TRACE_FILE");
#endif
            if (!file || !*file) return;
            auto session = std::make_unique<cyi::Session>();
            cyi::Config config;
#ifdef _WIN32
            const auto utf8 = std::filesystem::path(file).u8string();
            config.file.assign(utf8.begin(), utf8.end());
#else
            config.file = file;
#endif
            config.live = false;
            config.max_threads = 128;
            config.events_per_thread = 4096;
            std::string error;
            if (session->Start(config, error)) session_ = std::move(session);
            else std::cerr << "CyHub: trace capture could not start\n";
        } catch (...) {
            std::cerr << "CyHub: trace capture could not start\n";
        }
#endif
    }
    ~InsightSession() {
#if CYMCP_INSIGHT_ENABLED
        if (session_) session_->Stop();
#endif
    }
    InsightSession(const InsightSession&) = delete;
    InsightSession& operator=(const InsightSession&) = delete;
};
}
