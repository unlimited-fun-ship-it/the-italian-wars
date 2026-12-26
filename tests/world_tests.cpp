#include "world.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

int failures = 0;

void check(bool condition, const char* expression, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAIL line %d: %s\n", line, expression);
        ++failures;
    }
}

#define CHECK(condition) check((condition), #condition, __LINE__)

}  // namespace

int main() {
    using namespace silt;

    const World first = make_world();
    const World second = make_world();

    CHECK(first.provinces.size() == 12);
    CHECK(first.factions.size() == 4);
    CHECK(first.province.size() == static_cast<std::size_t>(kMapW * kMapH));
    CHECK(first.elevation.size() == static_cast<std::size_t>((kMapW + 1) * (kMapH + 1)));
    CHECK(first.elevation == second.elevation);
    CHECK(first.province == second.province);

    int land_cells = 0;
    int cells_per_province[12] = {};
    int cells_per_faction[4] = {};
    for (int cz = 0; cz < kMapH; ++cz) {
        for (int cx = 0; cx < kMapW; ++cx) {
            const int province = first.province[static_cast<std::size_t>(cz * kMapW + cx)];
            if (province < 0) {
                continue;
            }
            CHECK(province < 12);
            ++land_cells;
            ++cells_per_province[province];
            ++cells_per_faction[province / 3];
        }
    }
    CHECK(land_cells > 2500);
    for (int province = 0; province < 12; ++province) {
        CHECK(cells_per_province[province] > 120);
        CHECK(first.provinces[static_cast<std::size_t>(province)].owner == province / 3);
    }
    for (int faction = 0; faction < 4; ++faction) {
        CHECK(cells_per_faction[faction] > 500);
    }

    for (int province = 0; province < 12; ++province) {
        const Province& p = first.provinces[static_cast<std::size_t>(province)];
        CHECK(terrain_height_at(first, p.seed.x, p.seed.z) > 0.05f);
        CHECK(province_at(first, p.seed.x, p.seed.z) == province);
        CHECK(std::isfinite(p.seed.x));
        CHECK(std::isfinite(p.seed.z));
    }

    for (int faction = 0; faction < 4; ++faction) {
        const Faction& f = first.factions[static_cast<std::size_t>(faction)];
        CHECK(f.province_count == 3);
        CHECK(f.income > 0);
        CHECK(faction_income(first, faction) == f.income);
        CHECK(f.treasury == 160);
    }

    CHECK(first.player_faction == 0);
    CHECK(first.turn == 1);
    CHECK(first.season == 0);
    CHECK(first.year == 1);
    CHECK(first.armies.size() == 4);
    for (int i = 0; i < 4; ++i) {
        CHECK(first.armies[static_cast<std::size_t>(i)].faction == i);
        const Province& capital = first.provinces[static_cast<std::size_t>(i * 3)];
        CHECK(capital.capital);
        CHECK(first.armies[static_cast<std::size_t>(i)].province == capital.id);
    }

    World after = first;
    const int before_income = after.factions[0].income;
    const int before_treasury = after.factions[0].treasury;
    end_turn(after);
    CHECK(after.turn == 2);
    CHECK(after.season == 1);
    CHECK(after.year == 1);
    CHECK(after.factions[0].treasury == before_treasury + before_income);
    end_turn(after);
    end_turn(after);
    CHECK(after.season == 3);
    CHECK(after.year == 1);
    end_turn(after);
    CHECK(after.season == 0);
    CHECK(after.year == 2);
    CHECK(after.turn == 5);

    // The sea is sea, and out-of-bounds lookups are harmless.
    CHECK(province_at(first, 0.0f, 0.0f) == -1);
    CHECK(province_at(first, 100000.0f, 100000.0f) == -1);
    CHECK(terrain_height_at(first, 100000.0f, 100000.0f) >= 0.0f);

    if (failures == 0) {
        std::printf("world_tests: all checks passed (land cells: %d)\n", land_cells);
        return EXIT_SUCCESS;
    }
    std::fprintf(stderr, "world_tests: %d failure(s)\n", failures);
    return EXIT_FAILURE;
}
