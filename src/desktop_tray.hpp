#pragma once

#include <memory>
#include <string_view>

struct SDL_Window;

namespace cyhub {
void show_window(SDL_Window* window);

class DesktopTray {
public:
    DesktopTray(SDL_Window* window, bool test_mode);
    ~DesktopTray();
    bool supported() const;
    bool available() const;
    void configure(bool enabled);
    bool notify(std::string_view message);

private:
    struct Native;
    std::unique_ptr<Native> native_;
};
}
