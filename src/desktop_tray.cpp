#include "desktop_tray.hpp"

#include <SDL3/SDL.h>
#include <cyui/Core.h>
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#include <string>
#endif

namespace cyhub {
void show_window(SDL_Window* window) {
    SDL_ShowWindow(window);
    if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)
        SDL_RestoreWindow(window);
    SDL_RaiseWindow(window);
}

#ifdef _WIN32
namespace {
constexpr auto window_class = L"CyHub.NotificationArea";
constexpr UINT tray_event = WM_APP + 1;
constexpr UINT open_command = 1, hide_command = 2, quit_command = 3;

std::wstring wide_text(std::string_view text) {
    const auto length = static_cast<int>(text.size());
    const auto size = MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0);
    std::wstring value(size, L'\0');
    if (size)
        MultiByteToWideChar(CP_UTF8, 0, text.data(), length, value.data(), size);
    return value;
}
}

struct DesktopTray::Native {
    SDL_Window* window;
    HWND handle = nullptr;
    HICON icon = nullptr;
    UINT taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    bool enabled = false;
    bool registered = false;

    explicit Native(SDL_Window* window) : window(window) {
        const auto module = GetModuleHandleW(nullptr);
        icon = static_cast<HICON>(LoadImageW(module, MAKEINTRESOURCEW(1), IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED));
        if (!icon)
            return;
        WNDCLASSW klass{};
        klass.hInstance = module;
        klass.lpszClassName = window_class;
        klass.lpfnWndProc = dispatch;
        if (!RegisterClassW(&klass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return;
        handle = CreateWindowExW(WS_EX_TOOLWINDOW, window_class, L"", WS_POPUP, 0, 0, 0, 0,
                                 nullptr, nullptr, module, this);
    }

    ~Native() {
        if (registered)
            remove_icon();
        if (handle)
            DestroyWindow(handle);
    }

    NOTIFYICONDATAW data() const {
        NOTIFYICONDATAW item{};
        item.cbSize = sizeof(item);
        item.hWnd = handle;
        item.uID = 1;
        return item;
    }

    void add_icon() {
        auto item = data();
        item.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP;
        item.uCallbackMessage = tray_event;
        item.hIcon = icon;
        wcscpy_s(item.szTip, L"CyHub");
        registered = Shell_NotifyIconW(NIM_ADD, &item) != FALSE;
        if (registered) {
            item.uVersion = NOTIFYICON_VERSION_4;
            Shell_NotifyIconW(NIM_SETVERSION, &item);
        }
    }

    void remove_icon() {
        auto item = data();
        Shell_NotifyIconW(NIM_DELETE, &item);
        registered = false;
    }

    void menu(WPARAM coordinates) {
        const auto menu = CreatePopupMenu();
        if (!menu)
            return;
        AppendMenuW(menu, MF_STRING, open_command, wide_text(cyui::tr("Open CyHub")).c_str());
        AppendMenuW(menu, MF_STRING, hide_command, wide_text(cyui::tr("Hide CyHub")).c_str());
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, quit_command, wide_text(cyui::tr("Quit CyHub")).c_str());
        POINT point{static_cast<short>(LOWORD(coordinates)), static_cast<short>(HIWORD(coordinates))};
        if (point.x == -1 && point.y == -1)
            GetCursorPos(&point);
        SetForegroundWindow(handle);
        const auto command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
                                           point.x, point.y, 0, handle, nullptr);
        PostMessageW(handle, WM_NULL, 0, 0);
        DestroyMenu(menu);
        switch (command) {
        case open_command:
            show_window(window);
            break;
        case hide_command:
            SDL_HideWindow(window);
            break;
        case quit_command: {
            SDL_Event event{};
            event.type = SDL_EVENT_QUIT;
            SDL_PushEvent(&event);
            break;
        }
        }
    }

    static LRESULT CALLBACK dispatch(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
        if (message == WM_NCCREATE) {
            const auto* details = reinterpret_cast<CREATESTRUCTW*>(lparam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(details->lpCreateParams));
        }
        auto* tray = reinterpret_cast<Native*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (tray && message == tray_event) {
            switch (LOWORD(lparam)) {
            case WM_CONTEXTMENU:
                tray->menu(wparam);
                return 0;
            case NIN_SELECT:
            case NIN_KEYSELECT:
            case NIN_BALLOONUSERCLICK:
                show_window(tray->window);
                return 0;
            }
        }
        if (tray && tray->taskbar_created && message == tray->taskbar_created && tray->enabled)
            tray->add_icon();
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }
};

DesktopTray::DesktopTray(SDL_Window* window, bool test_mode) {
    if (!test_mode)
        native_ = std::make_unique<Native>(window);
}
DesktopTray::~DesktopTray() = default;
bool DesktopTray::supported() const { return native_ && native_->handle; }
bool DesktopTray::available() const { return native_ && native_->registered; }

void DesktopTray::configure(bool enabled) {
    if (!supported() || native_->enabled == enabled)
        return;
    native_->enabled = enabled;
    if (enabled)
        native_->add_icon();
    else if (native_->registered)
        native_->remove_icon();
}

bool DesktopTray::notify(std::string_view message) {
    if (!available())
        return false;
    auto item = native_->data();
    item.uFlags = NIF_INFO;
    item.dwInfoFlags = NIIF_INFO | NIIF_RESPECT_QUIET_TIME;
    wcscpy_s(item.szInfoTitle, L"CyHub");
    wcsncpy_s(item.szInfo, wide_text(message).c_str(), _TRUNCATE);
    return Shell_NotifyIconW(NIM_MODIFY, &item) != FALSE;
}
#else
struct DesktopTray::Native {};
DesktopTray::DesktopTray(SDL_Window*, bool) {}
DesktopTray::~DesktopTray() = default;
bool DesktopTray::supported() const { return false; }
bool DesktopTray::available() const { return false; }
void DesktopTray::configure(bool) {}
bool DesktopTray::notify(std::string_view) { return false; }
#endif
}
