#pragma once

#include <string>

namespace hp1native {

enum class WindowMode {
    Windowed = 0,
    Borderless = 1,
};

struct UserPreferences {
    int width = 1280;
    int height = 720;
    WindowMode window_mode = WindowMode::Windowed;
    bool vsync = true;
    int fps_limit = 0;
    float mouse_sensitivity = 0.004f;
    bool invert_y = false;
    int move_forward = 'W';
    int move_back = 'S';
    int move_left = 'A';
    int move_right = 'D';
    int pause = 27;       // VK_ESCAPE
    int quick_save = 116; // VK_F5
    int quick_load = 120; // VK_F9
};

enum class UserPreferencesLoadStatus {
    Missing,
    Loaded,
    RecoveredBackup,
    Invalid,
    IoFailure,
};

// Validates supported display, frame-limit, sensitivity, and key-binding values.
bool validate_user_preferences(const UserPreferences& preferences, std::string& error);

// Reads a bounded, versioned HP1Native preferences file. Invalid and unknown-version
// files are never modified by this function. A valid sibling "<path>.bak" is used
// when the primary file is missing or invalid.
UserPreferencesLoadStatus load_user_preferences(const std::wstring& path,
                                                UserPreferences& preferences,
                                                std::string& error);

// Writes a temporary file, flushes it, and atomically installs it. On replacement,
// the prior primary file becomes "<path>.bak". An unsuccessful save preserves the
// existing primary file.
bool save_user_preferences(const std::wstring& path,
                           const UserPreferences& preferences,
                           std::string& error);

} // namespace hp1native
