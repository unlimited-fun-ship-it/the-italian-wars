#include "updater.hpp"

#include <cstdio>
#include <string>

namespace {

int failures = 0;

void check(bool condition, const char* expression, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAIL line %d: %s\n", line, expression);
        ++failures;
    }
}

#define CHECK(condition) check((condition), #condition, __LINE__)

} // namespace

using namespace italianwars;

int main() {
    // Version ordering, including multi-digit parts and missing components.
    CHECK(compare_versions("1.0.1", "1.0.2") < 0);
    CHECK(compare_versions("1.0.2", "1.0.2") == 0);
    CHECK(compare_versions("v1.0.2", "1.0.2") == 0);
    CHECK(compare_versions("1.10.0", "1.9.9") > 0);
    CHECK(compare_versions("1.0", "1.0.0") == 0);
    CHECK(compare_versions("2.0.0", "1.99.99") > 0);
    CHECK(compare_versions("1.0.2", "1.0.1") > 0);

    // Release JSON parsing and validation.
    std::string version;
    CHECK(parse_latest_tag(R"({"url":"x","tag_name":"v1.2.3","name":"Release"})", version));
    CHECK(version == "1.2.3");
    CHECK(parse_latest_tag(R"({"tag_name": "v2.0.0"})", version));
    CHECK(version == "2.0.0");
    CHECK(!parse_latest_tag(R"({"name":"no tag here"})", version));
    CHECK(!parse_latest_tag(R"({"tag_name":"nightly"})", version));
    CHECK(!parse_latest_tag(R"({"tag_name":"v1.0.2; rm -rf /"})", version));
    CHECK(!parse_latest_tag(R"({"tag_name":""})", version));
    CHECK(!parse_latest_tag(R"({"tag_name":"v1..2"})", version));

    // Release asset conventions used by the release workflow.
    CHECK(release_asset_name("1.2.3", "linux-x86_64") == "italian-wars-1.2.3-linux-x86_64.tar.gz");
    CHECK(release_asset_name("1.2.3", "windows-x86_64") == "italian-wars-1.2.3-windows-x86_64.zip");
    CHECK(release_download_url("1.2.3", "linux-x86_64") ==
          "https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/download/v1.2.3/italian-wars-1.2.3-linux-x86_64.tar.gz");
    CHECK(release_download_url("1.2.3", "windows-x86_64") ==
          "https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/download/v1.2.3/italian-wars-1.2.3-windows-x86_64.zip");
    CHECK(release_page_url("1.2.3") == "https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.2.3");

    // The running version is the CMake project version (or the test override).
    CHECK(!current_version().empty());
    CHECK(platform_name() == "linux-x86_64" || platform_name() == "windows-x86_64");

    if (failures == 0) {
        std::printf("updater tests passed\n");
    }
    return failures == 0 ? 0 : 1;
}
