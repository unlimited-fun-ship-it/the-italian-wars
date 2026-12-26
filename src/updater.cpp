// Original in-game auto-updater for The Italian Wars.
//
// It reads the latest public GitHub release, compares its version with the
// running build, downloads the conventional per-platform archive over HTTPS
// with the system curl, unpacks it with tar (PowerShell fallback on Windows),
// and stages it. The player has to press U on the title screen to install:
// a detached helper then waits for the game process to exit, copies the staged
// package over the install directory and starts the new executable.

#include "updater.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <process.h>
#else
#include <unistd.h>
#endif

#ifndef ITALIAN_WARS_VERSION
#define ITALIAN_WARS_VERSION "0.0.0"
#endif

namespace italianwars {
namespace {

namespace fs = std::filesystem;

std::mutex g_mutex;
UpdateStatus g_status;
bool g_started = false;
std::string g_staging_root;

#ifdef _WIN32
constexpr const char* kCurl = "curl.exe";
constexpr const char* kTar = "tar.exe";
constexpr const char* kNullDevice = "NUL";
constexpr const char* kExeName = "italian-wars.exe";
#else
constexpr const char* kCurl = "curl";
constexpr const char* kTar = "tar";
constexpr const char* kNullDevice = "/dev/null";
constexpr const char* kExeName = "italian-wars";
#endif

std::vector<int> parse_version(const std::string& raw) {
    std::string text = raw;
    if (!text.empty() && (text.front() == 'v' || text.front() == 'V')) {
        text.erase(text.begin());
    }
    if (text.empty()) {
        return {};
    }
    std::vector<int> parts;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t dot = text.find('.', start);
        const std::string token = text.substr(start, dot == std::string::npos ? std::string::npos : dot - start);
        if (token.empty() || token.size() > 6) {
            return {};
        }
        int value = 0;
        for (char c : token) {
            if (c < '0' || c > '9') {
                return {};
            }
            value = value * 10 + (c - '0');
        }
        parts.push_back(value);
        if (dot == std::string::npos) {
            break;
        }
        start = dot + 1;
    }
    return parts;
}

#ifndef _WIN32
std::string quote_unix(const std::string& text) {
    std::string out = "'";
    for (char c : text) {
        if (c == '\'') {
            out += "'\\''";
        } else {
            out += c;
        }
    }
    out += "'";
    return out;
}
#endif

#ifdef _WIN32
std::string quote_windows(const std::string& text) {
    std::string out = "\"";
    for (char c : text) {
        if (c == '"') {
            out += "\\\"";
        } else {
            out += c;
        }
    }
    out += '"';
    return out;
}
#endif

std::string quote_shell(const std::string& text) {
#ifdef _WIN32
    return quote_windows(text);
#else
    return quote_unix(text);
#endif
}

std::string run_capture(const std::string& command) {
#ifdef _WIN32
    FILE* pipe = _popen(command.c_str(), "rb");
#else
    FILE* pipe = popen(command.c_str(), "r");
#endif
    if (pipe == nullptr) {
        return {};
    }
    std::string output;
    char buffer[4096];
    for (;;) {
        const std::size_t n = std::fread(buffer, 1, sizeof(buffer), pipe);
        if (n == 0) {
            break;
        }
        output.append(buffer, n);
    }
#ifdef _WIN32
    _pclose(pipe);
#else
    pclose(pipe);
#endif
    return output;
}

std::string data_root() {
    std::error_code ec;
#ifdef _WIN32
    for (const char* variable : {"LOCALAPPDATA", "APPDATA"}) {
        const char* value = std::getenv(variable);
        if (value != nullptr && *value != '\0') {
            return (fs::path(value) / "italian-wars").string();
        }
    }
    const char* profile = std::getenv("USERPROFILE");
    if (profile != nullptr && *profile != '\0') {
        return (fs::path(profile) / "AppData" / "Local" / "italian-wars").string();
    }
#else
    const char* home = std::getenv("HOME");
    if (home != nullptr && *home != '\0') {
        return (fs::path(home) / ".local" / "share" / "italian-wars").string();
    }
#endif
    return (fs::temp_directory_path(ec) / "italian-wars").string();
}

std::string update_root() {
    return (fs::path(data_root()) / "updates").string();
}

void set_status(UpdateState state, std::string version, std::string message = {}) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_status.state = state;
    g_status.version = std::move(version);
    g_status.message = std::move(message);
}

std::string curl_common() {
    std::string text = std::string(kCurl) + " -fsSL --max-time 20 -A ";
    text += quote_shell("The-Italian-Wars-Updater/" + current_version());
    return text;
}

bool fetch_latest_version(std::string& version) {
    const std::string url = std::string("https://api.github.com/repos/") + kUpdateRepository + "/releases/latest";
    const std::string command = curl_common() + " " + quote_shell(url) + " 2>" + kNullDevice;
    const std::string json = run_capture(command);
    return !json.empty() && parse_latest_tag(json, version);
}

bool download_file(const std::string& url, const fs::path& file) {
    std::error_code ec;
    if (!file.parent_path().empty()) {
        fs::create_directories(file.parent_path(), ec);
        if (ec) {
            return false;
        }
    }
    const std::string command = std::string(kCurl) + " -fsSL --retry 2 --max-time 300 -o " + quote_shell(file.string()) +
                                " " + quote_shell(url) + " 2>" + kNullDevice;
    if (std::system(command.c_str()) != 0) {
        return false;
    }
    const std::uintmax_t size = fs::file_size(file, ec);
    return !ec && size > 0;
}

bool extract_archive(const fs::path& archive, const fs::path& destination) {
    std::error_code ec;
    fs::create_directories(destination, ec);
    if (ec) {
        return false;
    }
    const std::string tar_command = std::string(kTar) + " -xf " + quote_shell(archive.string()) + " -C " +
                                    quote_shell(destination.string()) + " 2>" + kNullDevice;
    if (std::system(tar_command.c_str()) == 0) {
        return true;
    }
#ifdef _WIN32
    // Windows 10+ ships tar.exe; fall back to PowerShell's Expand-Archive if
    // the zip is the only thing available.
    auto ps_quote = [](const std::string& value) {
        std::string out;
        for (char c : value) {
            out += c;
            if (c == '\'') {
                out += '\'';
            }
        }
        return out;
    };
    const std::string ps_command = "powershell.exe -NoProfile -ExecutionPolicy Bypass -Command " +
                                   quote_windows("Expand-Archive -LiteralPath '" + ps_quote(archive.string()) +
                                                 "' -DestinationPath '" + ps_quote(destination.string()) + "' -Force") +
                                   " 2>" + kNullDevice;
    return std::system(ps_command.c_str()) == 0;
#else
    return false;
#endif
}

std::string find_package_root(const fs::path& staging) {
    std::error_code ec;
    for (const fs::directory_entry& entry : fs::directory_iterator(staging, ec)) {
        if (ec) {
            break;
        }
        if (!entry.is_directory(ec) || ec) {
            continue;
        }
        if (fs::exists(entry.path() / "assets", ec) && fs::exists(entry.path() / kExeName, ec)) {
            return entry.path().string();
        }
    }
    return {};
}

bool download_and_stage(const std::string& version, std::string& package_root) {
    const fs::path root = fs::path(update_root()) / ("v" + version);
    std::error_code ec;
    fs::remove_all(root, ec);
    const fs::path staging = root / "staging";
    fs::create_directories(staging, ec);
    if (ec) {
        return false;
    }
    const std::string asset = release_asset_name(version, platform_name());
    const fs::path archive = root / asset;
    const std::string url = release_download_url(version, platform_name());
    if (!download_file(url, archive)) {
        return false;
    }
    if (!extract_archive(archive, staging)) {
        return false;
    }
    package_root = find_package_root(staging);
    return !package_root.empty();
}

void update_worker() {
    try {
        std::string latest;
        if (!fetch_latest_version(latest)) {
            set_status(UpdateState::Failed, {}, "Could not check for updates.");
            return;
        }
        if (compare_versions(latest, current_version()) <= 0) {
            set_status(UpdateState::UpToDate, latest);
            return;
        }
        set_status(UpdateState::Downloading, latest);
        std::string package_root;
        if (!download_and_stage(latest, package_root)) {
            set_status(UpdateState::Failed, latest, "Could not download the update.");
            return;
        }
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            g_staging_root = package_root;
            g_status.state = UpdateState::Ready;
            g_status.version = latest;
        }
    } catch (...) {
        set_status(UpdateState::Failed, {}, "Update failed.");
    }
}

bool copy_helper_script(const fs::path& script, const std::string& content) {
    std::error_code ec;
    fs::create_directories(script.parent_path(), ec);
    if (ec) {
        return false;
    }
    std::ofstream output(script, std::ios::binary | std::ios::trunc);
    if (!output) {
        return false;
    }
    output << content;
    return static_cast<bool>(output);
}

} // namespace

std::string current_version() {
    return ITALIAN_WARS_VERSION;
}

std::string platform_name() {
#ifdef _WIN32
    return "windows-x86_64";
#else
    return "linux-x86_64";
#endif
}

int compare_versions(const std::string& a, const std::string& b) {
    const std::vector<int> left = parse_version(a);
    const std::vector<int> right = parse_version(b);
    if (left.empty() || right.empty()) {
        return a < b ? -1 : (a > b ? 1 : 0);
    }
    const std::size_t count = std::max(left.size(), right.size());
    for (std::size_t i = 0; i < count; ++i) {
        const int l = i < left.size() ? left[i] : 0;
        const int r = i < right.size() ? right[i] : 0;
        if (l != r) {
            return l < r ? -1 : 1;
        }
    }
    return 0;
}

bool parse_latest_tag(const std::string& json, std::string& version_out) {
    const std::size_t key = json.find("\"tag_name\"");
    if (key == std::string::npos) {
        return false;
    }
    const std::size_t colon = json.find(':', key);
    if (colon == std::string::npos) {
        return false;
    }
    const std::size_t open = json.find('"', colon + 1);
    if (open == std::string::npos) {
        return false;
    }
    const std::size_t close = json.find('"', open + 1);
    if (close == std::string::npos || close == open + 1) {
        return false;
    }
    std::string tag = json.substr(open + 1, close - open - 1);
    if (!tag.empty() && (tag.front() == 'v' || tag.front() == 'V')) {
        tag.erase(tag.begin());
    }
    if (parse_version(tag).empty()) {
        return false;
    }
    version_out = tag;
    return true;
}

std::string release_asset_name(const std::string& version, const std::string& platform) {
    const std::string extension = platform.rfind("windows", 0) == 0 ? ".zip" : ".tar.gz";
    return "italian-wars-" + version + "-" + platform + extension;
}

std::string release_download_url(const std::string& version, const std::string& platform) {
    return std::string("https://github.com/") + kUpdateRepository + "/releases/download/v" + version + "/" +
           release_asset_name(version, platform);
}

std::string release_page_url(const std::string& version) {
    return std::string("https://github.com/") + kUpdateRepository + "/releases/tag/v" + version;
}

void begin_update_check() {
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (g_started) {
            return;
        }
        g_started = true;
        g_status = UpdateStatus{UpdateState::Checking, {}, {}};
    }
    std::thread(update_worker).detach();
}

UpdateStatus update_status() {
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_status;
}

bool apply_ready_update(const std::string& install_dir) {
    std::string staging;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (g_status.state != UpdateState::Ready || g_staging_root.empty()) {
            return false;
        }
        staging = g_staging_root;
    }
    std::error_code ec;
    fs::path install = fs::weakly_canonical(fs::path(install_dir), ec);
    if (ec || install.empty()) {
        install = fs::path(install_dir);
    }
    if (!fs::exists(fs::path(staging) / "assets", ec) || !fs::exists(install / kExeName, ec)) {
        return false;
    }
    const fs::path helper_dir = fs::path(update_root()) / "helper";
#ifdef _WIN32
    const fs::path script = helper_dir / "apply-update.ps1";
    const std::string content =
        "param([int]$GamePid, [string]$Staging, [string]$Install)\n"
        "while (Get-Process -Id $GamePid -ErrorAction SilentlyContinue) { Start-Sleep -Milliseconds 500 }\n"
        "Copy-Item -Path (Join-Path $Staging '*') -Destination $Install -Recurse -Force\n"
        "Start-Process -FilePath (Join-Path $Install 'italian-wars.exe') -WorkingDirectory $Install\n";
    if (!copy_helper_script(script, content)) {
        return false;
    }
    const std::string command = "powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File " +
                                quote_windows(script.string()) + " -GamePid " + std::to_string(GetCurrentProcessId()) +
                                " -Staging " + quote_windows(staging) + " -Install " + quote_windows(install.string());
    std::vector<char> mutable_command(command.begin(), command.end());
    mutable_command.push_back('\0');
    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    const BOOL created = CreateProcessA(nullptr, mutable_command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                                        nullptr, &startup, &process);
    if (!created) {
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
#else
    const fs::path script = helper_dir / "apply-update.sh";
    const std::string content =
        "#!/bin/sh\n"
        "while kill -0 \"$1\" 2>/dev/null; do sleep 0.4; done\n"
        "cp -a \"$2/.\" \"$3/\" || exit 1\n"
        "cd \"$3\" || exit 1\n"
        "exec ./italian-wars\n";
    if (!copy_helper_script(script, content)) {
        return false;
    }
    fs::permissions(script, fs::perms::owner_exec | fs::perms::owner_read | fs::perms::owner_write,
                    fs::perm_options::add, ec);
    const std::string command = "setsid sh " + quote_shell(script.string()) + " " + std::to_string(static_cast<long long>(getpid())) +
                                " " + quote_shell(staging) + " " + quote_shell(install.string()) +
                                " >/dev/null 2>&1 &";
    return std::system(command.c_str()) == 0;
#endif
}

} // namespace italianwars
