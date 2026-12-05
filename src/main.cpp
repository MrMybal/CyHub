#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cyui/Core.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <functional>

#include "dashboard.hpp"
#include "cyinstaller.hpp"
#include "desktop_tray.hpp"
#include "localization.hpp"
#include "insight_session.hpp"

#ifdef _WIN32
#include <windows.h>
#include <array>
#include <cmath>
#endif

namespace {
using cyhub::show_window;

#ifdef _WIN32
class WindowFrame {
public:
    WindowFrame(SDL_Window* window, bool smoke) : window_(window) {
        const auto* driver = SDL_GetCurrentVideoDriver();
        preview_ = smoke && driver && std::string_view(driver) == "dummy";
        if (!preview_) {
            attached_ = SDL_SetWindowHitTest(window_, hit_test, this) && SDL_SetWindowBordered(window_, false);
            if (!attached_)
                SDL_SetWindowHitTest(window_, nullptr, nullptr);
        }
    }

    ~WindowFrame() {
        if (attached_)
            SDL_SetWindowHitTest(window_, nullptr, nullptr);
    }

    float render() const {
        if (!attached_ && !preview_)
            return 0;
        const auto width = ImGui::GetIO().DisplaySize.x;
        const auto height = static_cast<float>(pixels(title_height));
        const auto button_width = static_cast<float>(pixels(control_width));
        const bool maximized = SDL_GetWindowFlags(window_) & SDL_WINDOW_MAXIMIZED;
        const auto& palette = cyui::palette();
        cyui::ScopedVar padding(ImGuiStyleVar_WindowPadding, {0, 0});
        cyui::ScopedVar spacing(ImGuiStyleVar_ItemSpacing, {0, 0});
        cyui::ScopedVar rounding(ImGuiStyleVar_WindowRounding, 0.0f);
        cyui::ScopedVar border(ImGuiStyleVar_WindowBorderSize, 0.0f);
        cyui::ScopedVar button_rounding(ImGuiStyleVar_FrameRounding, 0.0f);
        cyui::ScopedColor background(ImGuiCol_WindowBg, palette.bg0);
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({width, height});
        ImGui::Begin("##CyHub window controls", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
        auto* draw = ImGui::GetWindowDrawList();
        draw->AddLine({0, height - 0.5f}, {width, height - 0.5f}, palette.line);
        draw->AddText({cyui::dp(15), (height - ImGui::GetFontSize()) * 0.5f}, palette.textDim, "CyHub");

        ImGui::SetCursorPos({width - 3 * button_width, 0});
        const auto button = [&](const char* id, const char* hint, bool close = false) {
            cyui::ScopedColor idle(ImGuiCol_Button, palette.bg0);
            cyui::ScopedColor hover(ImGuiCol_ButtonHovered, close ? cyui::rgb(0xb22239) : palette.bg3);
            cyui::ScopedColor pressed(ImGuiCol_ButtonActive, close ? cyui::rgb(0x8e1d2e) : palette.bg4);
            const bool clicked = ImGui::Button(id, {button_width, height - 1.0f});
            cyui::tooltip(cyui::tr(hint).c_str());
            return clicked;
        };
        const auto center = [] {
            const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            return ImVec2{(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f};
        };
        const auto color = palette.text;
        const auto size = cyui::dp(5);
        const auto stroke = cyui::dp(1.2f);
        if (button("##minimize", "Minimize"))
            SDL_MinimizeWindow(window_);
        auto p = center();
        draw->AddLine({p.x - size, p.y + size - stroke}, {p.x + size, p.y + size - stroke}, color, stroke);

        ImGui::SameLine(0, 0);
        if (button("##maximize", maximized ? "Restore window" : "Maximize")) {
            if (maximized)
                SDL_RestoreWindow(window_);
            else
                SDL_MaximizeWindow(window_);
        }
        p = center();
        if (maximized) {
            const auto offset = cyui::dp(2.5f);
            const std::array<ImVec2, 4> back{{
                {p.x - size + offset, p.y - size}, {p.x + size, p.y - size},
                {p.x + size, p.y + size - offset}, {p.x + size - offset, p.y + size - offset}
            }};
            draw->AddPolyline(back.data(), static_cast<int>(back.size()), color, stroke);
            draw->AddRect({p.x - size, p.y - size + offset}, {p.x + size - offset, p.y + size}, color, 0, stroke);
        } else {
            draw->AddRect({p.x - size, p.y - size}, {p.x + size, p.y + size}, color, 0, stroke);
        }

        ImGui::SameLine(0, 0);
        if (button("##close", "Close", true)) {
            SDL_Event event{};
            event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
            event.window.windowID = SDL_GetWindowID(window_);
            SDL_PushEvent(&event);
        }
        p = center();
        draw->AddLine({p.x - size, p.y - size}, {p.x + size, p.y + size}, color, stroke);
        draw->AddLine({p.x + size, p.y - size}, {p.x - size, p.y + size}, color, stroke);
        ImGui::End();
        return height;
    }

private:
    static constexpr int title_height = 34;
    static constexpr int control_width = 46;

    int pixels(int logical) const {
        const auto density = SDL_GetWindowPixelDensity(window_);
        const auto scale = SDL_GetWindowDisplayScale(window_);
        return static_cast<int>(std::lround(logical * (density > 0 && scale > 0 ? scale / density : 1.0f)));
    }

    static SDL_HitTestResult SDLCALL hit_test(SDL_Window* window, const SDL_Point* point, void* data) {
        const auto& frame = *static_cast<const WindowFrame*>(data);
        int width = 0, height = 0;
        if (!SDL_GetWindowSize(window, &width, &height))
            return SDL_HITTEST_NORMAL;
        const auto flags = SDL_GetWindowFlags(window);
        if ((flags & SDL_WINDOW_RESIZABLE) && !(flags & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN))) {
            const int edge = frame.pixels(6);
            const bool left = point->x < edge, right = point->x >= width - edge;
            if (point->y < edge)
                return left ? SDL_HITTEST_RESIZE_TOPLEFT : right ? SDL_HITTEST_RESIZE_TOPRIGHT : SDL_HITTEST_RESIZE_TOP;
            if (point->y >= height - edge)
                return left ? SDL_HITTEST_RESIZE_BOTTOMLEFT : right ? SDL_HITTEST_RESIZE_BOTTOMRIGHT : SDL_HITTEST_RESIZE_BOTTOM;
            if (left)
                return SDL_HITTEST_RESIZE_LEFT;
            if (right)
                return SDL_HITTEST_RESIZE_RIGHT;
        }
        if (point->y < frame.pixels(title_height) && point->x < width - 3 * frame.pixels(control_width))
            return SDL_HITTEST_DRAGGABLE;
        return SDL_HITTEST_NORMAL;
    }

    SDL_Window* window_;
    bool attached_ = false;
    bool preview_ = false;
};
#endif

class DesktopInstance {
public:
    explicit DesktopInstance(bool smoke) {
#ifdef _WIN32
        if (!smoke) {
            const auto directory = cyhub::executable_directory();
            const auto suffix = cyhub::fs::is_regular_file(directory / "_cyinstall" / "portable.json")
                ? L"." + std::to_wstring(std::hash<std::wstring>{}(cyhub::fs::weakly_canonical(directory).wstring())) : L"";
            activation_ = CreateEventW(nullptr, FALSE, FALSE, (L"Local\\CyHub.ActivateWindow" + suffix).c_str());
            if (activation_) {
                mutex_ = CreateMutexW(nullptr, FALSE, (L"Local\\CyHub.SingleInstance" + suffix).c_str());
                duplicate_ = mutex_ && GetLastError() == ERROR_ALREADY_EXISTS;
            }
        }
#else
        (void)smoke;
#endif
    }

    ~DesktopInstance() {
#ifdef _WIN32
        if (mutex_)
            CloseHandle(mutex_);
        if (activation_)
            CloseHandle(activation_);
#endif
    }

    bool duplicate() const { return duplicate_; }

    void request_activation() const {
#ifdef _WIN32
        if (activation_)
            SetEvent(activation_);
#endif
    }

    bool activation_requested() const {
#ifdef _WIN32
        return activation_ && WaitForSingleObject(activation_, 0) == WAIT_OBJECT_0;
#else
        return false;
#endif
    }

private:
    bool duplicate_ = false;
#ifdef _WIN32
    HANDLE activation_ = nullptr;
    HANDLE mutex_ = nullptr;
#endif
};

void apply_theme() {
    cyui::Config config;
    config.themeKey = "navy";
    config.density = cyui::Density::comfortable;
    cyui::apply(config);
    auto palette = cyui::palette();
    palette.bg0 = cyui::rgb(0x0a1020);
    palette.bg1 = cyui::rgb(0x10182a);
    palette.bg2 = cyui::rgb(0x172238);
    palette.bg3 = cyui::rgb(0x1c2b43);
    palette.bg4 = cyui::rgb(0x253956);
    palette.bg5 = cyui::rgb(0x304969);
    palette.line = cyui::rgb(0x263650);
    palette.lineStrong = cyui::rgb(0x334a67);
    palette.accent = cyui::rgb(0x78e5dc);
    palette.accentHover = cyui::rgb(0x9bf3eb);
    palette.accentDim = cyui::rgb(0x4a9c98);
    palette.accentText = cyui::rgb(0x06252b);
    palette.selection = cyui::rgb(0x477f99, 0.44f);
    cyui::setPalette(palette);
    cyui::loadFonts();
}

int run(SDL_Window* window, SDL_Renderer* renderer,
        const cyhub::fs::path& preferences, const DesktopInstance& instance, bool start_hidden, bool force_tray,
        int frame_limit, const char* snapshot, const std::string& startup_error, std::string_view updated_from) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    apply_theme();
    cyhub::register_ui_translations();
    cyui::setLocale(cyhub::load_language(preferences).c_str());
    if (!startup_error.empty())
        cyui::notify(cyhub::localized_diagnostic(startup_error).c_str(), cyui::Tone::warning);
    if (!updated_from.empty()) {
        const auto message = cyui::tr("CyHub updated from") + " " + std::string(updated_from) + " → " +
            std::string(cyhub::app_version());
        cyui::notify(message.c_str(), cyui::Tone::success);
    }
    const bool platform_ready = ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    const bool renderer_ready = platform_ready && ImGui_ImplSDLRenderer3_Init(renderer);
    int result = 0;
    try {
        if (!renderer_ready)
            throw std::runtime_error("Could not initialize the renderer.");
        cyhub::DesktopTray tray(window, frame_limit > 0);
        cyhub::Dashboard dashboard(renderer, preferences, tray.supported(), frame_limit == 0);
#ifdef _WIN32
        WindowFrame frame(window, frame_limit > 0);
#endif
        tray.configure(force_tray || dashboard.tray_enabled());
        if (!start_hidden)
            SDL_ShowWindow(window);
        else if (!tray.available())
            show_window(window);
        bool active = true;
        float scale = 0;
        int frames = 0;
        while (active) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                ImGui_ImplSDL3_ProcessEvent(&event);
                if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_TERMINATING)
                    active = false;
                if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                    if (cyhub::cyinstaller::window_open() || !tray.available() || !dashboard.close_to_tray() || !SDL_HideWindow(window))
                        active = false;
                }
            }
            if (!active)
                break;
            if (instance.activation_requested())
                show_window(window);
            tray.configure(force_tray || dashboard.tray_enabled());
            dashboard.poll();
            if (const auto notification = dashboard.take_update_notification()) {
                cyui::notify(notification->c_str(), cyui::Tone::info);
                tray.notify(*notification);
            }
            if (SDL_GetWindowFlags(window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED)) {
                SDL_Delay(75);
                continue;
            }

            const auto density = SDL_GetWindowPixelDensity(window);
            const auto desired_scale = density > 0 ? SDL_GetWindowDisplayScale(window) / density : 1.0f;
            if (desired_scale > 0 && desired_scale != scale) {
                scale = desired_scale;
                cyui::applyDpi(scale);
            }
            ImGui_ImplSDLRenderer3_NewFrame();
            ImGui_ImplSDL3_NewFrame();
            ImGui::NewFrame();
#ifdef _WIN32
            dashboard.render(frame.render());
#else
            dashboard.render(0);
#endif
            cyui::renderNotifications();
            ImGui::Render();
            SDL_SetRenderScale(renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
            SDL_SetRenderDrawColor(renderer, 10, 16, 32, 255);
            SDL_RenderClear(renderer);
            ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
            if (snapshot && frames + 1 == frame_limit) {
                const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>
                    pixels(SDL_RenderReadPixels(renderer, nullptr), SDL_DestroySurface);
                if (!pixels || !SDL_SaveBMP(pixels.get(), snapshot))
                    throw std::runtime_error(SDL_GetError());
            }
            SDL_RenderPresent(renderer);
            if (frame_limit) {
                if (++frames >= frame_limit)
                    active = false;
                else
                    SDL_Delay(25);
            }
        }
    } catch (const std::exception& error) {
        if (frame_limit)
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", error.what());
        else
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CyHub", cyhub::localized_diagnostic(error.what()).c_str(), window);
        result = 1;
    }
    if (renderer_ready)
        ImGui_ImplSDLRenderer3_Shutdown();
    if (platform_ready)
        ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    return result;
}
}

int main(int argc, char** argv) {
    cyhub::InsightSession insight;
    CYMCP_INSIGHT_THREAD_NAME("CyHub/Main");
    CYMCP_INSIGHT_SCOPE("CyHub/Run");
    int first_option = 1;
    std::string_view updated_from;
    if (argc > 2 && std::string_view(argv[1]) == "--cy-updated-from" && cyhub::newer_version("", argv[2])) {
        updated_from = argv[2];
        first_option = 3;
    }
    const auto argument = argc > first_option ? std::string_view(argv[first_option]) : std::string_view{};
    const bool smoke = argument == "--smoke";
    const bool force_tray = argument == "--tray";
    const bool windows_startup = argument == "--startup";
    const bool configure_startup = argument == "--configure-startup";
    const DesktopInstance instance(smoke || configure_startup);
    if (instance.duplicate()) {
        if (!windows_startup && !force_tray)
            instance.request_activation();
        return 0;
    }
    cyhub::fs::path preferences;
    bool portable = false;
    if (smoke) {
        if (argc > first_option + 2)
            preferences = cyhub::fs::u8path(argv[first_option + 2]);
    } else {
        try {
            portable = cyhub::portable_paths(cyhub::executable_directory()).has_value();
            preferences = cyhub::user_config_directory() / "settings.json";
        } catch (const std::exception& error) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CyHub", error.what(), nullptr);
            return 1;
        }
    }
    auto options = cyhub::load_preferences(preferences);
    if (portable)
        options.start_with_windows = false;
    if (windows_startup && !options.start_with_windows)
        return 0;
    std::string startup_error;
#ifdef _WIN32
    if (!smoke && !portable && !windows_startup && !force_tray) {
        try {
            if (cyhub::starts_with_windows() != options.start_with_windows)
                cyhub::set_windows_startup(options.start_with_windows);
        } catch (const std::exception& error) {
            startup_error = cymcp::redact_error_message(error.what());
        }
    }
#endif
    if (configure_startup)
        return startup_error.empty() ? 0 : 1;
    if (!smoke) {
        try {
            if (cyhub::cyinstaller::startup_needs_rollback()) {
                cyhub::cyinstaller::open_window(true);
                return 0;
            }
        } catch (const std::exception& error) {
            startup_error = cymcp::redact_error_message(error.what());
        }
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        if (smoke)
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
        else
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CyHub", SDL_GetError(), nullptr);
        return 1;
    }
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    int result = 1;
    const bool start_hidden = force_tray || (windows_startup && options.tray_enabled);
    const auto flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN;
    if (SDL_CreateWindowAndRenderer("CyHub", 1320, 850, flags, &window, &renderer)) {
        const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>
            icon([&] {
                const auto* base = SDL_GetBasePath();
                return base ? SDL_LoadPNG((std::string(base) + "assets/icons/cyhub.png").c_str()) : nullptr;
            }(), SDL_DestroySurface);
        if (icon)
            SDL_SetWindowIcon(window, icon.get());
        SDL_SetWindowMinimumSize(window, 790, 560);
        const bool vsync = SDL_SetRenderVSync(renderer, 1);
        result = run(window, renderer, preferences, instance, start_hidden, force_tray,
                     smoke ? 28 : 0, smoke && argc > first_option + 1 ? argv[first_option + 1] : nullptr,
                     startup_error, updated_from);
        (void)vsync;
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
    } else if (smoke) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
    } else {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CyHub", SDL_GetError(), nullptr);
    }
    SDL_Quit();
    return result;
}
