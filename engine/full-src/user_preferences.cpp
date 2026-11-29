#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "user_preferences.h"

#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <locale>
#include <sstream>
#include <string_view>
#include <vector>

namespace hp1native {
namespace {

constexpr std::size_t kMaxFileSize = 512;
constexpr char kMagic[] = "HP1NATIVE_USER_PREFERENCES";
constexpr int kMinWidth = 640;
constexpr int kMaxWidth = 7680;
constexpr int kMinHeight = 480;
constexpr int kMaxHeight = 4320;

std::wstring sibling_path(const std::wstring& path, const wchar_t* suffix) {
    return path + suffix;
}

void set_win32_error(std::string& error, const char* action, DWORD code) {
    std::ostringstream out;
    out << action << " failed (Windows error " << code << ')';
    error = out.str();
}

bool write_all(HANDLE file, const char* data, std::size_t size) {
    std::size_t offset = 0;
    while (offset < size) {
        const DWORD chunk = static_cast<DWORD>((size - offset) > 0x7fffffffU
                                                    ? 0x7fffffffU
                                                    : (size - offset));
        DWORD written = 0;
        if (!WriteFile(file, data + offset, chunk, &written, nullptr) || written == 0) {
            return false;
        }
        offset += written;
    }
    return true;
}

bool read_file(const std::wstring& path, std::string& contents, std::string& error,
               bool& missing) {
    missing = false;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        const DWORD code = GetLastError();
        if (code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND) {
            missing = true;
            return false;
        }
        set_win32_error(error, "Opening preferences", code);
        return false;
    }

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size)) {
        const DWORD code = GetLastError();
        CloseHandle(file);
        set_win32_error(error, "Reading preferences size", code);
        return false;
    }
    if (size.QuadPart < 0 || static_cast<unsigned long long>(size.QuadPart) > kMaxFileSize) {
        CloseHandle(file);
        error = "Preferences file exceeds the 512-byte size limit";
        return false;
    }

    contents.resize(static_cast<std::size_t>(size.QuadPart));
    std::size_t offset = 0;
    while (offset < contents.size()) {
        const DWORD request = static_cast<DWORD>(contents.size() - offset);
        DWORD read = 0;
        if (!ReadFile(file, &contents[offset], request, &read, nullptr) || read == 0) {
            const DWORD code = GetLastError();
            CloseHandle(file);
            set_win32_error(error, "Reading preferences", code);
            contents.clear();
            return false;
        }
        offset += read;
    }
    if (!CloseHandle(file)) {
        set_win32_error(error, "Closing preferences", GetLastError());
        return false;
    }
    return true;
}

std::uint32_t fnv1a(std::string_view bytes) {
    std::uint32_t hash = 2166136261U;
    for (const unsigned char byte : bytes) {
        hash ^= byte;
        hash *= 16777619U;
    }
    return hash;
}

std::string checksum_line(std::uint32_t checksum) {
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "checksum=%08X\n", checksum);
    return buffer;
}

bool parse_integer(std::string_view text, int& value) {
    if (text.empty()) {
        return false;
    }
    int parsed = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto result = std::from_chars(begin, end, parsed, 10);
    if (result.ec != std::errc{} || result.ptr != end) {
        return false;
    }
    value = parsed;
    return true;
}

bool parse_bool(std::string_view text, bool& value) {
    if (text == "0") {
        value = false;
        return true;
    }
    if (text == "1") {
        value = true;
        return true;
    }
    return false;
}

bool parse_payload(const std::string& contents, UserPreferences& out, std::string& error) {
    if (contents.empty() || contents.back() != '\n' || contents.find('\r') != std::string::npos) {
        error = "Preferences must use LF lines and end with a newline";
        return false;
    }

    const std::size_t checksum_pos = contents.rfind("checksum=");
    if (checksum_pos == std::string::npos || checksum_pos == 0 ||
        checksum_pos + 18 != contents.size() ||
        contents.compare(checksum_pos + 17, 1, "\n") != 0) {
        error = "Preferences checksum line is missing or malformed";
        return false;
    }
    const std::string_view checksum_text(contents.data() + checksum_pos + 9, 8);
    std::uint32_t expected = 0;
    for (const char ch : checksum_text) {
        expected <<= 4U;
        if (ch >= '0' && ch <= '9') {
            expected |= static_cast<std::uint32_t>(ch - '0');
        } else if (ch >= 'A' && ch <= 'F') {
            expected |= static_cast<std::uint32_t>(ch - 'A' + 10);
        } else {
            error = "Preferences checksum must be eight uppercase hexadecimal digits";
            return false;
        }
    }
    if (fnv1a(std::string_view(contents.data(), checksum_pos)) != expected) {
        error = "Preferences checksum does not match";
        return false;
    }

    std::array<std::string_view, 17> lines{};
    std::size_t line_count = 0;
    std::size_t start = 0;
    while (start < checksum_pos) {
        const std::size_t end = contents.find('\n', start);
        if (end == std::string::npos || line_count >= lines.size()) {
            error = "Preferences contain too many or incomplete fields";
            return false;
        }
        lines[line_count++] = std::string_view(contents.data() + start, end - start);
        start = end + 1;
    }
    if (line_count != lines.size() || lines[0] != kMagic) {
        error = "Preferences header or field count is invalid";
        return false;
    }
    if (lines[1] != "version=1") {
        error = "Unsupported preferences version; file was preserved";
        return false;
    }

    constexpr std::array<std::string_view, 15> expected_keys = {
        "width=", "height=", "window_mode=", "vsync=", "fps_limit=",
        "mouse_sensitivity_micros=", "invert_y=", "move_forward=", "move_back=",
        "move_left=", "move_right=", "pause=", "quick_save=", "quick_load=",
        "reserved=0"};
    for (std::size_t i = 0; i < expected_keys.size(); ++i) {
        if (lines[i + 2].substr(0, expected_keys[i].size()) != expected_keys[i]) {
            error = "Preferences fields are missing, reordered, or unknown";
            return false;
        }
    }
    if (lines[16] != "reserved=0") {
        error = "Reserved preferences field must be zero";
        return false;
    }

    UserPreferences parsed;
    int sensitivity_micros = 0;
    auto field = [&](std::size_t index, std::string_view key) {
        return lines[index].substr(key.size());
    };
    if (!parse_integer(field(2, "width="), parsed.width) ||
        !parse_integer(field(3, "height="), parsed.height)) {
        error = "Display dimensions are not valid integers";
        return false;
    }
    if (field(4, "window_mode=") == "windowed") {
        parsed.window_mode = WindowMode::Windowed;
    } else if (field(4, "window_mode=") == "borderless") {
        parsed.window_mode = WindowMode::Borderless;
    } else {
        error = "Window mode is not supported";
        return false;
    }
    if (!parse_bool(field(5, "vsync="), parsed.vsync) ||
        !parse_integer(field(6, "fps_limit="), parsed.fps_limit) ||
        !parse_integer(field(7, "mouse_sensitivity_micros="), sensitivity_micros) ||
        !parse_bool(field(8, "invert_y="), parsed.invert_y) ||
        !parse_integer(field(9, "move_forward="), parsed.move_forward) ||
        !parse_integer(field(10, "move_back="), parsed.move_back) ||
        !parse_integer(field(11, "move_left="), parsed.move_left) ||
        !parse_integer(field(12, "move_right="), parsed.move_right) ||
        !parse_integer(field(13, "pause="), parsed.pause) ||
        !parse_integer(field(14, "quick_save="), parsed.quick_save) ||
        !parse_integer(field(15, "quick_load="), parsed.quick_load)) {
        error = "Preferences contain a malformed field value";
        return false;
    }
    parsed.mouse_sensitivity = static_cast<float>(sensitivity_micros) / 1000000.0f;
    if (!validate_user_preferences(parsed, error)) {
        return false;
    }
    out = parsed;
    return true;
}

enum class FileInspection {
    Missing,
    Valid,
    Invalid,
    IoFailure,
};

FileInspection inspect_file(const std::wstring& path, std::string& error) {
    std::string contents;
    bool missing = false;
    if (!read_file(path, contents, error, missing)) {
        if (missing) {
            return FileInspection::Missing;
        }
        if (error == "Preferences file exceeds the 512-byte size limit") {
            return FileInspection::Invalid;
        }
        return FileInspection::IoFailure;
    }
    UserPreferences ignored;
    return parse_payload(contents, ignored, error) ? FileInspection::Valid : FileInspection::Invalid;
}

std::string serialize(const UserPreferences& preferences) {
    const int sensitivity_micros = static_cast<int>(std::lround(
        static_cast<double>(preferences.mouse_sensitivity) * 1000000.0));
    std::ostringstream out;
    out.imbue(std::locale::classic()); // Version 1 uses ungrouped ASCII integers.
    out << kMagic << '\n'
        << "version=1\n"
        << "width=" << preferences.width << '\n'
        << "height=" << preferences.height << '\n'
        << "window_mode=" << (preferences.window_mode == WindowMode::Windowed ? "windowed" : "borderless") << '\n'
        << "vsync=" << (preferences.vsync ? 1 : 0) << '\n'
        << "fps_limit=" << preferences.fps_limit << '\n'
        << "mouse_sensitivity_micros=" << sensitivity_micros << '\n'
        << "invert_y=" << (preferences.invert_y ? 1 : 0) << '\n'
        << "move_forward=" << preferences.move_forward << '\n'
        << "move_back=" << preferences.move_back << '\n'
        << "move_left=" << preferences.move_left << '\n'
        << "move_right=" << preferences.move_right << '\n'
        << "pause=" << preferences.pause << '\n'
        << "quick_save=" << preferences.quick_save << '\n'
        << "quick_load=" << preferences.quick_load << '\n'
        << "reserved=0\n";
    const std::string body = out.str();
    return body + checksum_line(fnv1a(body));
}

bool supported_key(int key) {
    // Letters, digits, standard navigation/editing keys, and F1-F12 are supported.
    return (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') ||
           (key >= 0x70 && key <= 0x7B) || // VK_F1..VK_F12
           key == 0x08 || key == 0x09 || key == 0x0D || key == 0x1B ||
           key == 0x20 || key == 0x21 || key == 0x22 || key == 0x23 ||
           key == 0x24 || key == 0x25 || key == 0x26 || key == 0x27 ||
           key == 0x28 || key == 0x2D || key == 0x2E;
}

} // namespace

bool validate_user_preferences(const UserPreferences& p, std::string& error) {
    if (p.width < kMinWidth || p.width > kMaxWidth ||
        p.height < kMinHeight || p.height > kMaxHeight) {
        error = "Resolution must be between 640x480 and 7680x4320";
        return false;
    }
    if (p.window_mode != WindowMode::Windowed && p.window_mode != WindowMode::Borderless) {
        error = "Window mode is not supported";
        return false;
    }
    if (p.fps_limit != 0 && p.fps_limit != 30 && p.fps_limit != 60 &&
        p.fps_limit != 120 && p.fps_limit != 144 && p.fps_limit != 165 &&
        p.fps_limit != 240) {
        error = "FPS limit must be unlimited, 30, 60, 120, 144, 165, or 240";
        return false;
    }
    if (!std::isfinite(p.mouse_sensitivity) || p.mouse_sensitivity < 0.001f ||
        p.mouse_sensitivity > 0.02f) {
        error = "Mouse sensitivity must be between 0.001 and 0.02";
        return false;
    }

    const std::array<int, 7> keys = {p.move_forward, p.move_back, p.move_left,
                                     p.move_right, p.pause, p.quick_save, p.quick_load};
    for (const int key : keys) {
        if (!supported_key(key)) {
            error = "A key binding uses an unsupported virtual-key code";
            return false;
        }
        if (key == 0x5B || key == 0x5C || key == 0x5D) {
            error = "Windows and Applications keys are reserved";
            return false;
        }
    }
    for (std::size_t i = 0; i < keys.size(); ++i) {
        for (std::size_t j = i + 1; j < keys.size(); ++j) {
            if (keys[i] == keys[j]) {
                error = "Key bindings must not conflict";
                return false;
            }
        }
    }
    error.clear();
    return true;
}

UserPreferencesLoadStatus load_user_preferences(const std::wstring& path,
                                                UserPreferences& preferences,
                                                std::string& error) {
    std::string primary_contents;
    std::string primary_error;
    bool primary_missing = false;
    const bool primary_read = read_file(path, primary_contents, primary_error, primary_missing);
    if (primary_read) {
        UserPreferences parsed;
        if (parse_payload(primary_contents, parsed, primary_error)) {
            preferences = parsed;
            error.clear();
            return UserPreferencesLoadStatus::Loaded;
        }
    }

    std::string backup_contents;
    std::string backup_error;
    bool backup_missing = false;
    const bool backup_read = read_file(sibling_path(path, L".bak"), backup_contents,
                                       backup_error, backup_missing);
    if (backup_read) {
        UserPreferences parsed;
        if (parse_payload(backup_contents, parsed, backup_error)) {
            preferences = parsed;
            error = primary_missing ? "Primary preferences are missing; recovered from .bak"
                                    : "Primary preferences are invalid; recovered from .bak";
            return UserPreferencesLoadStatus::RecoveredBackup;
        }
    }

    if (!primary_read && !primary_missing) {
        error = primary_error;
        if (!backup_error.empty()) {
            error += "; backup: " + backup_error;
        }
        return UserPreferencesLoadStatus::IoFailure;
    }
    if (!primary_read && primary_missing && !backup_read && !backup_missing && !backup_error.empty()) {
        error = backup_error;
        return UserPreferencesLoadStatus::IoFailure;
    }
    if (!primary_read && primary_missing && backup_missing) {
        error.clear();
        return UserPreferencesLoadStatus::Missing;
    }

    error = primary_error;
    if (!backup_error.empty()) {
        error += "; backup: " + backup_error;
    }
    return UserPreferencesLoadStatus::Invalid;
}

bool save_user_preferences(const std::wstring& path,
                           const UserPreferences& preferences,
                           std::string& error) {
    if (!validate_user_preferences(preferences, error)) {
        return false;
    }
    const std::string contents = serialize(preferences);
    if (contents.size() > kMaxFileSize) {
        error = "Serialized preferences exceed the 512-byte size limit";
        return false;
    }
    // A writer owns the temporary path and backup rotation until installation
    // completes. The exclusive handle is released by Windows on process exit.
    const std::wstring lock_path = sibling_path(path, L".lock");
    const HANDLE lock = CreateFileW(lock_path.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (lock == INVALID_HANDLE_VALUE) {
        const DWORD code = GetLastError();
        if (code == ERROR_SHARING_VIOLATION) {
            error = "Another process is saving preferences";
        } else {
            set_win32_error(error, "Locking preferences for save", code);
        }
        return false;
    }
    const struct SaveLock {
        HANDLE handle;
        ~SaveLock() { CloseHandle(handle); }
    } save_lock{lock};

    const std::wstring temporary = sibling_path(path, L".tmp");
    HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        set_win32_error(error, "Creating temporary preferences", GetLastError());
        return false;
    }
    const bool wrote = write_all(file, contents.data(), contents.size());
    if (!wrote || !FlushFileBuffers(file)) {
        const DWORD code = GetLastError();
        CloseHandle(file);
        DeleteFileW(temporary.c_str());
        set_win32_error(error, wrote ? "Flushing temporary preferences" : "Writing temporary preferences", code);
        return false;
    }
    if (!CloseHandle(file)) {
        const DWORD code = GetLastError();
        DeleteFileW(temporary.c_str());
        set_win32_error(error, "Closing temporary preferences", code);
        return false;
    }

    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD code = GetLastError();
        if (code != ERROR_FILE_NOT_FOUND && code != ERROR_PATH_NOT_FOUND) {
            DeleteFileW(temporary.c_str());
            set_win32_error(error, "Checking preferences destination", code);
            return false;
        }
        if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_WRITE_THROUGH)) {
            const DWORD move_error = GetLastError();
            DeleteFileW(temporary.c_str());
            set_win32_error(error, "Installing preferences", move_error);
            return false;
        }
    } else {
        const std::wstring backup = sibling_path(path, L".bak");
        std::string inspection_error;
        const FileInspection primary_state = inspect_file(path, inspection_error);
        if (primary_state == FileInspection::IoFailure) {
            DeleteFileW(temporary.c_str());
            error = "Cannot safely inspect existing preferences: " + inspection_error;
            return false;
        }

        inspection_error.clear();
        const FileInspection backup_state = inspect_file(backup, inspection_error);
        if (backup_state == FileInspection::IoFailure) {
            DeleteFileW(temporary.c_str());
            error = "Cannot safely inspect preferences backup: " + inspection_error;
            return false;
        }

        // A valid primary is a safe new backup. For an invalid or future-version
        // primary, preserve any existing .bak verbatim by replacing without a
        // backup name. This keeps the last known-good copy through later failures.
        // Let Windows replace the previous backup as part of the operation.
        // Deleting it up front loses recovery if a reader is holding the primary.
        const wchar_t* backup_name = primary_state == FileInspection::Valid ? backup.c_str() : nullptr;
        if (!ReplaceFileW(path.c_str(), temporary.c_str(), backup_name, 0, nullptr, nullptr)) {
            const DWORD code = GetLastError();
            DeleteFileW(temporary.c_str());
            set_win32_error(error, "Replacing preferences", code);
            return false;
        }
    }
    error.clear();
    return true;
}

} // namespace hp1native
