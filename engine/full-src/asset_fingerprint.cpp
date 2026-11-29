#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>

#include "asset_fingerprint.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace hp1native {
namespace {

constexpr wchar_t kExeRelativePath[] = L"extracted\\disc\\EURO1.GAM";
constexpr wchar_t kWadRelativePath[] = L"extracted\\archive\\T1L1M001.WAD";
constexpr char kExpectedExe[] = "40acb339706bb15b5b50f4c0c1707a589e93835c2bf4f158490c57251e1d8133";
constexpr char kExpectedWad[] = "cf77b688d73ab4771137e4de9710513d85ef9ab37cc01cdb0afa8ee4f18cfcbc";
constexpr std::uint64_t kExpectedExeSize = 432128;
constexpr std::uint64_t kExpectedWadSize = 14229504;
constexpr DWORD kReadChunkSize = 64 * 1024;

class ScopedHandle {
public:
    explicit ScopedHandle(HANDLE value = INVALID_HANDLE_VALUE) : value_(value) {}
    ~ScopedHandle() { if (value_ != INVALID_HANDLE_VALUE) CloseHandle(value_); }
    ScopedHandle(const ScopedHandle&) = delete;
    ScopedHandle& operator=(const ScopedHandle&) = delete;
    HANDLE get() const { return value_; }

private:
    HANDLE value_;
};

class ScopedAlgorithm {
public:
    explicit ScopedAlgorithm(BCRYPT_ALG_HANDLE value = nullptr) : value_(value) {}
    ~ScopedAlgorithm() { if (value_) BCryptCloseAlgorithmProvider(value_, 0); }
    ScopedAlgorithm(const ScopedAlgorithm&) = delete;
    ScopedAlgorithm& operator=(const ScopedAlgorithm&) = delete;
    BCRYPT_ALG_HANDLE get() const { return value_; }

private:
    BCRYPT_ALG_HANDLE value_;
};

class ScopedHash {
public:
    explicit ScopedHash(BCRYPT_HASH_HANDLE value = nullptr) : value_(value) {}
    ~ScopedHash() { if (value_) BCryptDestroyHash(value_); }
    ScopedHash(const ScopedHash&) = delete;
    ScopedHash& operator=(const ScopedHash&) = delete;
    BCRYPT_HASH_HANDLE get() const { return value_; }

private:
    BCRYPT_HASH_HANDLE value_;
};

std::string ntstatus_text(const char* action, NTSTATUS status) {
    std::ostringstream out;
    out << action << " failed (Windows crypto status 0x" << std::hex
        << static_cast<std::uint32_t>(status) << ')';
    return out.str();
}

bool hash_file(const std::filesystem::path& path, std::uint64_t expected_size,
               const char* label, const char*& expected_hash, std::string& error) {
    ScopedHandle file(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
                                  nullptr));
    if (file.get() == INVALID_HANDLE_VALUE) {
        const DWORD code = GetLastError();
        std::ostringstream out;
        out << "Cannot open " << label << " (Windows error " << code << ')';
        error = out.str();
        return false;
    }

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file.get(), &size)) {
        const DWORD code = GetLastError();
        std::ostringstream out;
        out << "Cannot read " << label << " size (Windows error " << code << ')';
        error = out.str();
        return false;
    }
    if (size.QuadPart < 0 || static_cast<std::uint64_t>(size.QuadPart) != expected_size) {
        std::ostringstream out;
        out << label << " size mismatch (expected " << expected_size << " bytes, got ";
        if (size.QuadPart < 0) out << "invalid size)";
        else out << static_cast<std::uint64_t>(size.QuadPart) << " bytes)";
        error = out.str();
        return false;
    }

    BCRYPT_ALG_HANDLE raw_algorithm = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&raw_algorithm, BCRYPT_SHA256_ALGORITHM,
                                                   nullptr, 0);
    if (status < 0) {
        error = ntstatus_text("Opening SHA-256 provider", status);
        return false;
    }
    ScopedAlgorithm algorithm(raw_algorithm);

    DWORD object_size = 0;
    DWORD bytes_copied = 0;
    status = BCryptGetProperty(algorithm.get(), BCRYPT_OBJECT_LENGTH,
                               reinterpret_cast<PUCHAR>(&object_size), sizeof(object_size),
                               &bytes_copied, 0);
    if (status < 0 || bytes_copied != sizeof(object_size) || object_size == 0) {
        error = status < 0 ? ntstatus_text("Reading SHA-256 provider properties", status)
                           : "SHA-256 provider returned an invalid hash object size";
        return false;
    }
    std::vector<UCHAR> hash_object(object_size);

    BCRYPT_HASH_HANDLE raw_hash = nullptr;
    status = BCryptCreateHash(algorithm.get(), &raw_hash, hash_object.data(), object_size,
                              nullptr, 0, 0);
    if (status < 0) {
        error = ntstatus_text("Creating SHA-256 hash", status);
        return false;
    }
    ScopedHash hash(raw_hash);

    std::array<UCHAR, kReadChunkSize> buffer{};
    std::uint64_t total = 0;
    while (total < expected_size) {
        const DWORD request = static_cast<DWORD>(std::min<std::uint64_t>(
            buffer.size(), expected_size - total));
        DWORD read = 0;
        if (!ReadFile(file.get(), buffer.data(), request, &read, nullptr)) {
            const DWORD code = GetLastError();
            std::ostringstream out;
            out << "Cannot read " << label << " (Windows error " << code << ')';
            error = out.str();
            return false;
        }
        if (read == 0) {
            error = std::string(label) + " ended before its expected size";
            return false;
        }
        status = BCryptHashData(hash.get(), buffer.data(), read, 0);
        if (status < 0) {
            error = ntstatus_text("Updating SHA-256 hash", status);
            return false;
        }
        total += read;
    }

    UCHAR digest[32]{};
    status = BCryptFinishHash(hash.get(), digest, sizeof(digest), 0);
    if (status < 0) {
        error = ntstatus_text("Finishing SHA-256 hash", status);
        return false;
    }
    static constexpr char hex[] = "0123456789abcdef";
    std::string actual;
    actual.reserve(sizeof(digest) * 2);
    for (const UCHAR byte : digest) {
        actual.push_back(hex[byte >> 4]);
        actual.push_back(hex[byte & 0x0f]);
    }
    if (actual != expected_hash) {
        error = std::string(label) + " SHA-256 mismatch (got " + actual + ')';
        return false;
    }
    return true;
}

} // namespace

bool verify_checkpoint_assets(const std::filesystem::path& workspace_root,
                              std::string& error) {
    error.clear();
    const char* expected = kExpectedExe;
    if (!hash_file(workspace_root / kExeRelativePath, kExpectedExeSize,
                   "EURO1.GAM", expected, error)) {
        return false;
    }
    expected = kExpectedWad;
    if (!hash_file(workspace_root / kWadRelativePath, kExpectedWadSize,
                   "T1L1M001.WAD", expected, error)) {
        return false;
    }
    return true;
}

} // namespace hp1native
