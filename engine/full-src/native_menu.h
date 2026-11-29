#pragma once

#include "user_preferences.h"

#include <string>
#include <vector>

namespace hp1native {

enum class MenuScreen {
    Hidden,
    Main,
    Pause,
    Settings,
    Display,
    Controls,
    ConfirmVideo,
};

enum class MenuCommand {
    None,
    NewGame,
    ContinueCheckpoint,
    SaveCheckpoint,
    LoadCheckpoint,
    MainMenu,
    Exit,
    ApplyPreferences,
    ConfirmVideo,
    RevertVideo,
};

struct MenuRow {
    std::u16string text;
    bool enabled = true;
};

class NativeMenu {
public:
    MenuScreen screen = MenuScreen::Main;
    UserPreferences draft;
    std::u16string notice;
    bool checkpoint_available = false;
    bool save_allowed = false;
    int selected = 0;
    MenuCommand pending = MenuCommand::None;

    bool active() const;
    void open_main(const UserPreferences& preferences);
    void open_pause(const UserPreferences& preferences);
    void key(int virtual_key);
    void activate(int row);
    void hover(int row);
    std::vector<MenuRow> rows() const;
    std::u16string title() const;
    MenuCommand take_command();
    void set_applied_preferences(const UserPreferences& preferences);
    void begin_video_confirmation();

private:
    MenuScreen settings_return_screen_ = MenuScreen::Main;
    MenuScreen confirmation_return_screen_ = MenuScreen::Settings;
    UserPreferences applied_preferences_;
    int rebinding_row_ = -1;

    void cancel_settings();
    void adjust_selected(int direction);
    void finish_rebinding(int virtual_key);
};

} // namespace hp1native
