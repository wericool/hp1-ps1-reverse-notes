#pragma once
#include <filesystem>
#include <memory>
#include <string>

namespace hp1native {
class RendererD3D11;
class NativeMenu;
// Native visual policy using recovered original bitmap composition. This view
// owns no input, simulation, settings, checkpoint or menu transition state.
class NativeMenuView {
public:
    NativeMenuView();
    ~NativeMenuView();
    NativeMenuView(const NativeMenuView&) = delete;
    NativeMenuView& operator=(const NativeMenuView&) = delete;
    bool load(const std::filesystem::path& workspace_root, std::string& error);
    bool draw(RendererD3D11&, const NativeMenu&, double seconds, std::string& error);
    // Client-pixel coordinates of the most recent successful draw. Disabled
    // rows, hidden menus, failed draws and points outside rows return -1.
    int hit_test(int x, int y) const;
private:
    struct State;
    std::unique_ptr<State> state_;
};
} // namespace hp1native
