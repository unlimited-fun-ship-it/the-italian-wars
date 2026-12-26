#pragma once

#include <string>

namespace italianwars {

// Release feed. The repository is public; the updater only reads the latest
// published GitHub release and downloads its conventional platform archive.
inline constexpr const char* kUpdateRepository = "unlimited-fun-ship-it/the-italian-wars";

std::string current_version();
std::string platform_name(); // "linux-x86_64" or "windows-x86_64"

int compare_versions(const std::string& a, const std::string& b);
bool parse_latest_tag(const std::string& json, std::string& version_out);
std::string release_asset_name(const std::string& version, const std::string& platform);
std::string release_download_url(const std::string& version, const std::string& platform);
std::string release_page_url(const std::string& version);

enum class UpdateState {
    Idle,
    Checking,
    Downloading,
    Ready,
    UpToDate,
    Failed,
};

struct UpdateStatus {
    UpdateState state = UpdateState::Idle;
    std::string version;
    std::string message;
};

// Start one background update check (idempotent). It reads the latest release
// tag, and if it is newer downloads and unpacks the platform archive into the
// per-user update directory, ready for apply_ready_update().
void begin_update_check();
UpdateStatus update_status();

// Launch the detached helper that waits for this process to exit, copies the
// staged package over install_dir, and starts the new version. Returns false
// if there is nothing staged or the helper could not be launched.
bool apply_ready_update(const std::string& install_dir);

} // namespace italianwars
