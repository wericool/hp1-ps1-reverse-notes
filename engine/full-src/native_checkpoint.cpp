#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "native_checkpoint.h"

#include <array>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <string_view>

namespace hp1native {
namespace {

constexpr std::size_t kMaxFileSize = 512;
constexpr std::uint64_t kMaxPlaySeconds = 315360000ULL;
constexpr char kMagic[] = "HP1NATIVE_CHECKPOINT";
constexpr char kCheckpointId[] = "castle_hub_after_intro_r1";
constexpr char kExeSha256[] = "40acb339706bb15b5b50f4c0c1707a589e93835c2bf4f158490c57251e1d8133";
constexpr char kWadSha256[] = "cf77b688d73ab4771137e4de9710513d85ef9ab37cc01cdb0afa8ee4f18cfcbc";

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
        set_win32_error(error, "Opening checkpoint", code);
        return false;
    }

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size)) {
        const DWORD code = GetLastError();
        CloseHandle(file);
        set_win32_error(error, "Reading checkpoint size", code);
        return false;
    }
    if (size.QuadPart < 0 || static_cast<unsigned long long>(size.QuadPart) > kMaxFileSize) {
        CloseHandle(file);
        error = "Checkpoint file exceeds the 512-byte size limit";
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
            contents.clear();
            set_win32_error(error, "Reading checkpoint", code);
            return false;
        }
        offset += read;
    }
    if (!CloseHandle(file)) {
        set_win32_error(error, "Closing checkpoint", GetLastError());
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

bool parse_u64(std::string_view text, std::uint64_t& value) {
    if (text.empty()) {
        return false;
    }
    std::uint64_t parsed = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto result = std::from_chars(begin, end, parsed, 10);
    if (result.ec != std::errc{} || result.ptr != end) {
        return false;
    }
    value = parsed;
    return true;
}

bool parse_payload(const std::string& contents, NativeCheckpoint& out, std::string& error) {
    if (contents.empty() || contents.back() != '\n' || contents.find('\r') != std::string::npos) {
        error = "Checkpoint must use LF lines and end with a newline";
        return false;
    }

    const std::size_t checksum_pos = contents.rfind("checksum=");
    if (checksum_pos == std::string::npos || checksum_pos == 0 ||
        checksum_pos + 18 != contents.size() ||
        contents.compare(checksum_pos + 17, 1, "\n") != 0) {
        error = "Checkpoint checksum line is missing or malformed";
        return false;
    }
    std::uint32_t expected = 0;
    for (const char ch : std::string_view(contents.data() + checksum_pos + 9, 8)) {
        expected <<= 4U;
        if (ch >= '0' && ch <= '9') {
            expected |= static_cast<std::uint32_t>(ch - '0');
        } else if (ch >= 'A' && ch <= 'F') {
            expected |= static_cast<std::uint32_t>(ch - 'A' + 10);
        } else {
            error = "Checkpoint checksum must be eight uppercase hexadecimal digits";
            return false;
        }
    }
    if (fnv1a(std::string_view(contents.data(), checksum_pos)) != expected) {
        error = "Checkpoint checksum does not match";
        return false;
    }

    std::array<std::string_view, 6> lines{};
    std::size_t line_count = 0;
    std::size_t start = 0;
    while (start < checksum_pos) {
        const std::size_t end = contents.find('\n', start);
        if (end == std::string::npos || line_count >= lines.size()) {
            error = "Checkpoint contains too many or incomplete fields";
            return false;
        }
        lines[line_count++] = std::string_view(contents.data() + start, end - start);
        start = end + 1;
    }
    if (line_count != lines.size() || lines[0] != kMagic) {
        error = "Checkpoint header or field count is invalid";
        return false;
    }
    if (lines[1] != "version=1") {
        error = "Unsupported checkpoint version; file was preserved";
        return false;
    }
    if (lines[2] != std::string("checkpoint_id=") + kCheckpointId) {
        error = "Checkpoint restart ID is not supported; file was preserved";
        return false;
    }
    if (lines[3] != std::string("exe_sha256=") + kExeSha256 ||
        lines[4] != std::string("wad_sha256=") + kWadSha256) {
        error = "Checkpoint asset fingerprint does not match; file was preserved";
        return false;
    }
    constexpr std::string_view kPlaySecondsPrefix = "play_seconds=";
    if (lines[5].substr(0, kPlaySecondsPrefix.size()) != kPlaySecondsPrefix) {
        error = "Checkpoint fields are missing, reordered, or unknown";
        return false;
    }

    NativeCheckpoint parsed;
    if (!parse_u64(lines[5].substr(kPlaySecondsPrefix.size()), parsed.play_seconds) ||
        parsed.play_seconds > kMaxPlaySeconds) {
        error = "Checkpoint play_seconds is malformed or exceeds its limit";
        return false;
    }
    out = parsed;
    return true;
}

std::string serialize(const NativeCheckpoint& checkpoint) {
    std::ostringstream out;
    out << kMagic << '\n'
        << "version=1\n"
        << "checkpoint_id=" << kCheckpointId << '\n'
        << "exe_sha256=" << kExeSha256 << '\n'
        << "wad_sha256=" << kWadSha256 << '\n'
        << "play_seconds=" << checkpoint.play_seconds << '\n';
    const std::string body = out.str();
    return body + checksum_line(fnv1a(body));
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
        if (error == "Checkpoint file exceeds the 512-byte size limit") {
            return FileInspection::Invalid;
        }
        return FileInspection::IoFailure;
    }
    NativeCheckpoint ignored;
    return parse_payload(contents, ignored, error) ? FileInspection::Valid : FileInspection::Invalid;
}

} // namespace

CheckpointLoadStatus load_native_checkpoint(const std::wstring& path,
                                           NativeCheckpoint& checkpoint,
                                           std::string& error) {
    std::string primary_contents;
    std::string primary_error;
    bool primary_missing = false;
    const bool primary_read = read_file(path, primary_contents, primary_error, primary_missing);
    if (primary_read) {
        NativeCheckpoint parsed;
        if (parse_payload(primary_contents, parsed, primary_error)) {
            checkpoint = parsed;
            error.clear();
            return CheckpointLoadStatus::Loaded;
        }
    }

    std::string backup_contents;
    std::string backup_error;
    bool backup_missing = false;
    const bool backup_read = read_file(sibling_path(path, L".bak"), backup_contents,
                                       backup_error, backup_missing);
    if (backup_read) {
        NativeCheckpoint parsed;
        if (parse_payload(backup_contents, parsed, backup_error)) {
            checkpoint = parsed;
            error = primary_missing ? "Primary checkpoint is missing; recovered from .bak"
                                    : "Primary checkpoint is invalid; recovered from .bak";
            return CheckpointLoadStatus::RecoveredBackup;
        }
    }

    if (!primary_read && !primary_missing) {
        error = primary_error;
        if (!backup_error.empty()) {
            error += "; backup: " + backup_error;
        }
        return CheckpointLoadStatus::IoFailure;
    }
    if (!primary_read && primary_missing && !backup_read && !backup_missing && !backup_error.empty()) {
        error = backup_error;
        return CheckpointLoadStatus::IoFailure;
    }
    if (!primary_read && primary_missing && backup_missing) {
        error.clear();
        return CheckpointLoadStatus::Missing;
    }

    error = primary_error;
    if (!backup_error.empty()) {
        error += "; backup: " + backup_error;
    }
    return CheckpointLoadStatus::Invalid;
}

bool save_native_checkpoint(const std::wstring& path,
                            const NativeCheckpoint& checkpoint,
                            std::string& error) {
    if (checkpoint.play_seconds > kMaxPlaySeconds) {
        error = "Checkpoint play_seconds exceeds 315360000 seconds";
        return false;
    }
    const std::string contents = serialize(checkpoint);
    if (contents.size() > kMaxFileSize) {
        error = "Serialized checkpoint exceeds the 512-byte size limit";
        return false;
    }

    const std::wstring temporary = sibling_path(path, L".tmp");
    HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        set_win32_error(error, "Creating temporary checkpoint", GetLastError());
        return false;
    }
    const bool wrote = write_all(file, contents.data(), contents.size());
    if (!wrote || !FlushFileBuffers(file)) {
        const DWORD code = GetLastError();
        CloseHandle(file);
        DeleteFileW(temporary.c_str());
        set_win32_error(error, wrote ? "Flushing temporary checkpoint" : "Writing temporary checkpoint", code);
        return false;
    }
    if (!CloseHandle(file)) {
        const DWORD code = GetLastError();
        DeleteFileW(temporary.c_str());
        set_win32_error(error, "Closing temporary checkpoint", code);
        return false;
    }

    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD code = GetLastError();
        if (code != ERROR_FILE_NOT_FOUND && code != ERROR_PATH_NOT_FOUND) {
            DeleteFileW(temporary.c_str());
            set_win32_error(error, "Checking checkpoint destination", code);
            return false;
        }
        if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_WRITE_THROUGH)) {
            const DWORD move_error = GetLastError();
            DeleteFileW(temporary.c_str());
            set_win32_error(error, "Installing checkpoint", move_error);
            return false;
        }
    } else {
        const std::wstring backup = sibling_path(path, L".bak");
        std::string inspection_error;
        const FileInspection primary_state = inspect_file(path, inspection_error);
        if (primary_state == FileInspection::IoFailure) {
            DeleteFileW(temporary.c_str());
            error = "Cannot safely inspect existing checkpoint: " + inspection_error;
            return false;
        }

        inspection_error.clear();
        const FileInspection backup_state = inspect_file(backup, inspection_error);
        if (backup_state == FileInspection::IoFailure) {
            DeleteFileW(temporary.c_str());
            error = "Cannot safely inspect checkpoint backup: " + inspection_error;
            return false;
        }

        // Only a validated primary may replace the backup. An incompatible or
        // corrupt primary is replaceable by an explicit save, but never becomes
        // the backup and never displaces an existing last-known-good checkpoint.
        const wchar_t* backup_name = nullptr;
        if (primary_state == FileInspection::Valid) {
            if (!DeleteFileW(backup.c_str())) {
                const DWORD code = GetLastError();
                if (code != ERROR_FILE_NOT_FOUND && code != ERROR_PATH_NOT_FOUND) {
                    DeleteFileW(temporary.c_str());
                    set_win32_error(error, "Removing stale checkpoint backup", code);
                    return false;
                }
            }
            backup_name = backup.c_str();
        } else if (backup_state == FileInspection::Valid) {
            backup_name = nullptr;
        }

        if (!ReplaceFileW(path.c_str(), temporary.c_str(), backup_name,
                          REPLACEFILE_WRITE_THROUGH, nullptr, nullptr)) {
            const DWORD code = GetLastError();
            DeleteFileW(temporary.c_str());
            set_win32_error(error, "Replacing checkpoint", code);
            return false;
        }
    }
    error.clear();
    return true;
}

} // namespace hp1native
