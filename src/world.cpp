#include "world.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <string>
#include <utility>

namespace italianwars {
namespace {

constexpr float kHalfW = kMapW * 0.5f;
constexpr float kHalfH = kMapH * 0.5f;
constexpr int kProvinceCount = 12;
constexpr int kFactionCount = 4;

const char* kProvinceNames[kProvinceCount] = {
    "Piedmont", "Lombardy", "Liguria",
    "Venetia", "Verona", "Friuli",
    "Romagna", "Tuscany", "Latium",
    "Naples", "Apulia", "Calabria",
};

const char* kSettlementNames[kProvinceCount] = {
    "Turin", "Milan", "Genoa",
    "Venice", "Verona", "Aquileia",
    "Bologna", "Florence", "Rome",
    "Naples", "Bari", "Cosenza",
};

const char* kFactionNames[kFactionCount] = {
    "France",
    "Venice",
    "Papal States",
    "Spain",
};

const char* kArmyNames[kFactionCount] = {
    "The Royal Host",
    "The Serene Host",
    "The Papal Guard",
    "The Spanish Host",
};

const Rgb kFactionColors[kFactionCount] = {
    {54, 96, 178},    // France: royal blue
    {46, 146, 132},   // Venice: sea green
    {226, 214, 176},  // Papal States: ivory and gold
    {178, 58, 52},    // Spain: crimson
};

const int kProvinceIncome[kProvinceCount] = {
    14, 18, 13,
    17, 13, 11,
    13, 15, 16,
    17, 12, 10,
};

const int kProvinceGarrison[kProvinceCount] = {
    5, 7, 4,
    7, 5, 4,
    5, 5, 7,
    7, 5, 4,
};

const int kFactionCapital[kFactionCount] = {
    1,  // France: Milan (Lombardy)
    3,  // Venice: Venice (Venetia)
    8,  // Papal States: Rome (Latium)
    9,  // Spain: Naples (Naples)
};

const int kStartingStrength[kFactionCount] = {9, 8, 8, 9};

const char* kSeasonNames[4] = {"Spring", "Summer", "Autumn", "Winter"};

std::uint32_t hash2(int x, int y, std::uint32_t seed) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + seed;
    h = (h ^ (h >> 13u)) * 1274126177u;
    return h ^ (h >> 16u);
}

float hash01(int x, int y, std::uint32_t seed) {
    return static_cast<float>(hash2(x, y, seed) & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

float sample_elevation(const World& world, float wx, float wz) {
    float fx = wx / kTileSize + kHalfW;
    float fz = wz / kTileSize + kHalfH;
    fx = std::clamp(fx, 0.0f, static_cast<float>(kMapW));
    fz = std::clamp(fz, 0.0f, static_cast<float>(kMapH));
    const int ix = std::min(static_cast<int>(fx), kMapW - 1);
    const int iz = std::min(static_cast<int>(fz), kMapH - 1);
    const float tx = fx - static_cast<float>(ix);
    const float tz = fz - static_cast<float>(iz);
    const int stride = kMapW + 1;
    const float a = world.elevation[iz * stride + ix];
    const float b = world.elevation[iz * stride + ix + 1];
    const float c = world.elevation[(iz + 1) * stride + ix];
    const float d = world.elevation[(iz + 1) * stride + ix + 1];
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * tz;
}

MapPos cell_center(int cx, int cz) {
    return {static_cast<float>(cx) + 0.5f - kHalfW, static_cast<float>(cz) + 0.5f - kHalfH};
}


// A settlement label should sit on dry ground, not in a coastal cell whose
// centre happens to fall just outside the polygon. Keep it in its own province
// and as close to the original city cell as possible.
MapPos find_settlement_spot(const World& world, int province_id, MapPos desired) {
    if (province_at(world, desired.x, desired.z) == province_id && terrain_height_at(world, desired.x, desired.z) > 0.15f) {
        return desired;
    }
    const int dcx = std::clamp(static_cast<int>(std::floor(desired.x + kHalfW)), 0, kMapW - 1);
    const int dcz = std::clamp(static_cast<int>(std::floor(desired.z + kHalfH)), 0, kMapH - 1);
    MapPos best = desired;
    float best_distance = std::numeric_limits<float>::max();
    for (int radius = 1; radius <= 28; ++radius) {
        for (int dz = -radius; dz <= radius; ++dz) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (std::abs(dx) != radius && std::abs(dz) != radius) {
                    continue;
                }
                const int cx = dcx + dx;
                const int cz = dcz + dz;
                if (cx < 0 || cz < 0 || cx >= kMapW || cz >= kMapH) {
                    continue;
                }
                if (world.province[static_cast<std::size_t>(cz * kMapW + cx)] != province_id) {
                    continue;
                }
                const MapPos centre = cell_center(cx, cz);
                if (terrain_height_at(world, centre.x, centre.z) <= 0.15f) {
                    continue;
                }
                const float distance = (centre.x - desired.x) * (centre.x - desired.x) +
                                       (centre.z - desired.z) * (centre.z - desired.z);
                if (distance < best_distance) {
                    best_distance = distance;
                    best = centre;
                }
            }
        }
        if (best_distance < std::numeric_limits<float>::max()) {
            break;
        }
    }
    return best;
}

void refresh_faction_totals(World& world) {
    for (Faction& faction : world.factions) {
        faction.income = 0;
        faction.province_count = 0;
    }
    for (const Province& province : world.provinces) {
        if (province.owner >= 0 && province.owner < static_cast<int>(world.factions.size())) {
            world.factions[static_cast<std::size_t>(province.owner)].income += province.income;
            world.factions[static_cast<std::size_t>(province.owner)].province_count += 1;
        }
    }
}

int army_of_faction(const World& world, int faction) {
    for (int i = 0; i < static_cast<int>(world.armies.size()); ++i) {
        if (world.armies[static_cast<std::size_t>(i)].faction == faction) {
            return i;
        }
    }
    return -1;
}

int find_army_in_province(const World& world, int province, int faction) {
    for (int i = 0; i < static_cast<int>(world.armies.size()); ++i) {
        const Army& army = world.armies[static_cast<std::size_t>(i)];
        if (army.faction == faction && army.province == province && army.strength > 0) {
            return i;
        }
    }
    return -1;
}

// Place the army banner next to its settlement, preferring a spot that is
// actually on land (Venice, Genoa and Naples sit on the coast).
MapPos army_spot(const World& world, int province_id) {
    if (province_id < 0 || province_id >= static_cast<int>(world.provinces.size())) {
        return {0.0f, 0.0f};
    }
    const MapPos seed = world.provinces[static_cast<std::size_t>(province_id)].seed;
    const float offsets[8][2] = {
        {2.8f, 0.0f}, {-2.8f, 0.0f}, {0.0f, 2.8f}, {0.0f, -2.8f},
        {2.0f, 2.0f}, {-2.0f, 2.0f}, {2.0f, -2.0f}, {-2.0f, -2.0f},
    };
    for (const auto& offset : offsets) {
        const float x = seed.x + offset[0];
        const float z = seed.z + offset[1];
        if (province_at(world, x, z) >= 0 && terrain_height_at(world, x, z) > 0.15f) {
            return {x, z};
        }
    }
    return seed;
}

void place_army_at_capital(World& world, Army& army) {
    const Faction& faction = world.factions[static_cast<std::size_t>(army.faction)];
    const Province& capital = world.provinces[static_cast<std::size_t>(faction.capital_province)];
    army.province = capital.id;
    army.pos = army_spot(world, capital.id);
}

// A deterministic pseudo-random roll derived from the action's state. No
// wall-clock time and no rand() inside the simulation.
float action_roll(const World& world, int salt_x, int salt_y, std::uint32_t seed) {
    return hash01(world.turn * 131 + salt_x, world.season * 17 + salt_y, seed);
}

}  // namespace

float World::elevation_at_vertex(int ix, int iz) const {
    ix = std::clamp(ix, 0, kMapW);
    iz = std::clamp(iz, 0, kMapH);
    return elevation[static_cast<std::size_t>(iz * (kMapW + 1) + ix)];
}

World make_world(int player_faction) {
    World world;

    world.elevation.resize(static_cast<std::size_t>((kMapW + 1) * (kMapH + 1)));
    for (int i = 0; i < static_cast<int>(world.elevation.size()); ++i) {
        world.elevation[static_cast<std::size_t>(i)] = static_cast<float>(kItalyElevation[i]) / 255.0f;
    }
    world.province.resize(static_cast<std::size_t>(kMapW * kMapH));
    for (int i = 0; i < static_cast<int>(world.province.size()); ++i) {
        world.province[static_cast<std::size_t>(i)] = kItalyProvince[i] == 255 ? -1 : static_cast<int>(kItalyProvince[i]);
    }

    world.provinces.resize(kProvinceCount);
    for (int i = 0; i < kProvinceCount; ++i) {
        Province& province = world.provinces[static_cast<std::size_t>(i)];
        province.id = i;
        province.owner = i / 3;
        province.name = kProvinceNames[i];
        province.settlement = kSettlementNames[i];
        province.seed = cell_center(kItalySeeds[i][0], kItalySeeds[i][1]);
        province.income = kProvinceIncome[i];
        province.garrison = kProvinceGarrison[i];
        province.capital = false;
    }
    for (Province& province : world.provinces) {
        province.seed = find_settlement_spot(world, province.id, province.seed);
    }
    for (int i = 0; i < kFactionCount; ++i) {
        world.provinces[static_cast<std::size_t>(kFactionCapital[i])].capital = true;
    }

    for (int i = 0; i < kFactionCount; ++i) {
        Faction faction;
        faction.name = kFactionNames[i];
        faction.army_name = kArmyNames[i];
        faction.color = kFactionColors[i];
        faction.treasury = 160;
        faction.capital_province = kFactionCapital[i];
        world.factions.push_back(std::move(faction));
    }

    // Land-border adjacency. Two provinces are neighbours when their cells
    // share an edge, mirroring the way armies can march across the 3D map.
    world.adjacency.assign(kProvinceCount, {});
    for (int cz = 0; cz < kMapH; ++cz) {
        for (int cx = 0; cx < kMapW; ++cx) {
            const int here = world.province[static_cast<std::size_t>(cz * kMapW + cx)];
            if (here < 0) {
                continue;
            }
            if (cx + 1 < kMapW) {
                const int other = world.province[static_cast<std::size_t>(cz * kMapW + cx + 1)];
                if (other >= 0 && other != here) {
                    world.adjacency[static_cast<std::size_t>(here)].push_back(other);
                    world.adjacency[static_cast<std::size_t>(other)].push_back(here);
                }
            }
            if (cz + 1 < kMapH) {
                const int other = world.province[static_cast<std::size_t>((cz + 1) * kMapW + cx)];
                if (other >= 0 && other != here) {
                    world.adjacency[static_cast<std::size_t>(here)].push_back(other);
                    world.adjacency[static_cast<std::size_t>(other)].push_back(here);
                }
            }
        }
    }
    for (auto& neighbours : world.adjacency) {
        std::sort(neighbours.begin(), neighbours.end());
        neighbours.erase(std::unique(neighbours.begin(), neighbours.end()), neighbours.end());
    }

    refresh_faction_totals(world);

    for (int i = 0; i < kFactionCount; ++i) {
        const int capital_id = kFactionCapital[i];
        Province& capital = world.provinces[static_cast<std::size_t>(capital_id)];
        Army army;
        army.faction = i;
        army.province = capital.id;
        army.name = kArmyNames[i];
        army.strength = kStartingStrength[i];
        army.moves_left = 1;
        army.pos = army_spot(world, capital.id);
        world.armies.push_back(std::move(army));
    }

    world.player_faction = (player_faction >= 0 && player_faction < kFactionCount) ? player_faction : 0;
    world.turn = 1;
    world.season = 0;
    world.year = 1508;
    world.result = GameResult::Ongoing;
    return world;
}

float terrain_height_at(const World& world, float x, float z) {
    const float elevation = sample_elevation(world, x, z);
    return std::max(0.0f, elevation - kSeaLevel) * kHeightScale;
}

int province_at(const World& world, float x, float z) {
    const int cx = static_cast<int>(std::floor(x + kHalfW));
    const int cz = static_cast<int>(std::floor(z + kHalfH));
    if (cx < 0 || cz < 0 || cx >= kMapW || cz >= kMapH) {
        return -1;
    }
    return world.province[static_cast<std::size_t>(cz * kMapW + cx)];
}

const std::vector<int>& adjacent_provinces(const World& world, int province) {
    static const std::vector<int> empty;
    if (province < 0 || province >= static_cast<int>(world.adjacency.size())) {
        return empty;
    }
    return world.adjacency[static_cast<std::size_t>(province)];
}

bool are_adjacent(const World& world, int a, int b) {
    if (a < 0 || a >= static_cast<int>(world.adjacency.size()) || b < 0) {
        return false;
    }
    const std::vector<int>& neighbours = world.adjacency[static_cast<std::size_t>(a)];
    return std::find(neighbours.begin(), neighbours.end(), b) != neighbours.end();
}

int army_at(const World& world, int province, int faction) {
    return find_army_in_province(world, province, faction);
}

int defense_strength(const World& world, int province) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return 0;
    }
    const Province& target = world.provinces[static_cast<std::size_t>(province)];
    int strength = target.garrison;
    const int defender = find_army_in_province(world, province, target.owner);
    if (defender >= 0) {
        strength += world.armies[static_cast<std::size_t>(defender)].strength;
    }
    return strength;
}

int faction_income(const World& world, int faction) {
    if (faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return 0;
    }
    return world.factions[static_cast<std::size_t>(faction)].income;
}

bool can_muster(const World& world, int faction) {
    if (world.result != GameResult::Ongoing) {
        return false;
    }
    if (faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return false;
    }
    const Faction& f = world.factions[static_cast<std::size_t>(faction)];
    const Province& capital = world.provinces[static_cast<std::size_t>(f.capital_province)];
    if (capital.owner != faction) {
        return false;
    }
    const int index = army_of_faction(world, faction);
    if (index < 0) {
        return false;
    }
    const Army& army = world.armies[static_cast<std::size_t>(index)];
    if (army.strength >= kMaxArmyStrength) {
        return false;
    }
    if (army.strength > 0 && army.province != capital.id) {
        return false;
    }
    return f.treasury >= kMusterCost;
}

std::string muster_army(World& world, int faction) {
    if (!can_muster(world, faction)) {
        return "Muster is not available.";
    }
    Faction& f = world.factions[static_cast<std::size_t>(faction)];
    const Province& capital = world.provinces[static_cast<std::size_t>(f.capital_province)];
    const int index = army_of_faction(world, faction);
    Army& army = world.armies[static_cast<std::size_t>(index)];
    const bool raising = army.strength <= 0;
    if (raising) {
        place_army_at_capital(world, army);
        army.moves_left = 0;
    }
    f.treasury -= kMusterCost;
    army.strength = std::min(kMaxArmyStrength, army.strength + kMusterGain);
    evaluate_result(world);
    return raising ? f.name + " raised a new host at " + capital.name + "."
                   : f.name + " mustered reinforcements at " + capital.name + ".";
}

namespace {

std::string resolve_attack(World& world, int attacker_index, int target_province) {
    Army& attacker = world.armies[static_cast<std::size_t>(attacker_index)];
    Province& target = world.provinces[static_cast<std::size_t>(target_province)];
    const int old_owner = target.owner;
    const std::string old_owner_name =
        old_owner >= 0 ? world.factions[static_cast<std::size_t>(old_owner)].name : std::string("the old owners");
    const int defender_index = find_army_in_province(world, target_province, old_owner);
    const int defender_strength = defense_strength(world, target_province);
    const int attacker_strength = attacker.strength;

    const float attack_roll = action_roll(world, attacker.faction * 7 + target_province, attacker_strength, 0xA11CEu);
    const float defense_roll = action_roll(world, target_province * 5 + old_owner, defender_strength, 0xBEEFu);
    const float loss_roll = action_roll(world, attacker.faction * 3 + target_province, old_owner, 0xC0FFEEu);
    const float attack_value = static_cast<float>(attacker_strength) * (0.80f + 0.40f * attack_roll);
    const float defense_value = static_cast<float>(defender_strength) * (0.82f + 0.40f * defense_roll);

    if (attack_value > defense_value) {
        const int maximum_loss = std::max(1, attacker_strength - 1);
        const int attacker_losses = std::clamp(
            static_cast<int>(std::lround(static_cast<float>(defender_strength) * (0.30f + 0.20f * loss_roll))),
            1, maximum_loss);
        attacker.strength = attacker_strength - attacker_losses;
        if (defender_index >= 0) {
            world.armies[static_cast<std::size_t>(defender_index)].strength = 0;
        }
        target.owner = attacker.faction;
        target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(defender_strength) * 0.14f)));
        attacker.province = target.id;
        attacker.pos = army_spot(world, target.id);
        attacker.moves_left = 0;
        refresh_faction_totals(world);
        evaluate_result(world);
        return world.factions[static_cast<std::size_t>(attacker.faction)].name + " took " + target.name +
               " from " + old_owner_name + ".";
    }

    const int attacker_losses = std::clamp(
        static_cast<int>(std::lround(static_cast<float>(attacker_strength) * (0.45f + 0.25f * loss_roll))),
        1, attacker_strength);
    attacker.strength = attacker_strength - attacker_losses;
    const int defender_losses = std::clamp(
        static_cast<int>(std::lround(static_cast<float>(defender_strength) * (0.20f + 0.10f * loss_roll))),
        0, std::max(0, defender_strength - 1));
    int remaining = defender_losses;
    if (defender_index >= 0) {
        Army& defender = world.armies[static_cast<std::size_t>(defender_index)];
        const int take = std::min(defender.strength, remaining);
        defender.strength -= take;
        remaining -= take;
    }
    target.garrison = std::max(1, target.garrison - remaining);
    attacker.moves_left = 0;
    evaluate_result(world);
    std::string message = world.factions[static_cast<std::size_t>(attacker.faction)].name + "'s attack on " +
                          target.name + " was repelled.";
    if (attacker.strength <= 0) {
        message += " The host was destroyed.";
    }
    return message;
}

int choose_ai_target(const World& world, const Army& army) {
    int target = -1;
    int weakest = std::numeric_limits<int>::max();
    for (int neighbour : adjacent_provinces(world, army.province)) {
        if (world.provinces[static_cast<std::size_t>(neighbour)].owner == army.faction) {
            continue;
        }
        const int defense = defense_strength(world, neighbour);
        if (defense < weakest || (defense == weakest && neighbour < target)) {
            weakest = defense;
            target = neighbour;
        }
    }
    return target;
}

}  // namespace

std::string order_army_move(World& world, int army_index, int target_province) {
    if (world.result != GameResult::Ongoing) {
        return "The campaign is over.";
    }
    if (army_index < 0 || army_index >= static_cast<int>(world.armies.size())) {
        return "There is no such army.";
    }
    if (target_province < 0 || target_province >= static_cast<int>(world.provinces.size())) {
        return "There is no such province.";
    }
    Army& army = world.armies[static_cast<std::size_t>(army_index)];
    if (army.strength <= 0) {
        return "That army is gone.";
    }
    if (army.moves_left <= 0) {
        return "That army has already marched this season.";
    }
    if (army.province == target_province) {
        return "The army is already there.";
    }
    if (!are_adjacent(world, army.province, target_province)) {
        return "That province is not adjacent.";
    }

    Province& target = world.provinces[static_cast<std::size_t>(target_province)];
    if (target.owner == army.faction) {
        army.province = target_province;
        army.pos = army_spot(world, target_province);
        army.moves_left = 0;
        evaluate_result(world);
        return army.name + " marched to " + target.name + ".";
    }
    army.moves_left = 0;
    return resolve_attack(world, army_index, target_province);
}

std::string apply_battle_result(World& world, int army_index, int target_province,
                                bool attacker_won, float attacker_survival, float defender_survival) {
    if (world.result != GameResult::Ongoing) {
        return "The campaign is over.";
    }
    if (army_index < 0 || army_index >= static_cast<int>(world.armies.size())) {
        return "There is no such army.";
    }
    if (target_province < 0 || target_province >= static_cast<int>(world.provinces.size())) {
        return "There is no such province.";
    }
    Army& army = world.armies[static_cast<std::size_t>(army_index)];
    Province& target = world.provinces[static_cast<std::size_t>(target_province)];
    if (army.strength <= 0) {
        return "That army is gone.";
    }
    if (target.owner == army.faction) {
        return "The province is already ours.";
    }
    if (!are_adjacent(world, army.province, target_province)) {
        return "That province is not adjacent.";
    }

    const float attacker_ratio = std::clamp(attacker_survival, 0.0f, 1.0f);
    const float defender_ratio = std::clamp(defender_survival, 0.0f, 1.0f);
    const int initial_attackers = army.strength;
    const int initial_garrison = target.garrison;
    const int old_owner = target.owner;
    const int defender_index = find_army_in_province(world, target_province, old_owner);
    const int initial_defender_army =
        defender_index >= 0 ? world.armies[static_cast<std::size_t>(defender_index)].strength : 0;

    army.moves_left = 0;
    if (attacker_won) {
        target.owner = army.faction;
        target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_garrison) *
                                                                 std::max(0.10f, defender_ratio))));
        if (defender_index >= 0) {
            world.armies[static_cast<std::size_t>(defender_index)].strength = 0;
        }
        army.strength = std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_attackers) *
                                                                  std::max(0.15f, attacker_ratio))));
        army.province = target.id;
        army.pos = army_spot(world, target.id);
        refresh_faction_totals(world);
        evaluate_result(world);
        return world.factions[static_cast<std::size_t>(army.faction)].name + " took " + target.name +
               " in a hard-fought battle.";
    }

    if (defender_index >= 0) {
        world.armies[static_cast<std::size_t>(defender_index)].strength =
            std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_defender_army) *
                                                      std::max(0.20f, defender_ratio))));
    }
    target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_garrison) *
                                                                std::max(0.20f, defender_ratio))));
    army.strength = std::max(0, static_cast<int>(std::lround(static_cast<float>(initial_attackers) * attacker_ratio)));
    evaluate_result(world);
    std::string message = world.factions[static_cast<std::size_t>(army.faction)].name + "'s attack on " +
                          target.name + " was repelled.";
    if (army.strength <= 0) {
        message += " The host was destroyed.";
    }
    return message;
}

void evaluate_result(World& world) {
    if (world.result != GameResult::Ongoing) {
        return;
    }
    if (world.player_faction < 0 || world.player_faction >= static_cast<int>(world.factions.size())) {
        return;
    }
    const Faction& player = world.factions[static_cast<std::size_t>(world.player_faction)];
    const Province& capital = world.provinces[static_cast<std::size_t>(player.capital_province)];
    if (capital.owner != world.player_faction) {
        world.result = GameResult::Defeat;
        world.result_reason = capital.name + " has fallen. " + player.name + " has lost Italy.";
        return;
    }
    bool all_enemy_capitals = true;
    for (int faction = 0; faction < static_cast<int>(world.factions.size()); ++faction) {
        if (faction == world.player_faction) {
            continue;
        }
        const Province& enemy_capital = world.provinces[static_cast<std::size_t>(world.factions[static_cast<std::size_t>(faction)].capital_province)];
        if (enemy_capital.owner != world.player_faction) {
            all_enemy_capitals = false;
            break;
        }
    }
    if (all_enemy_capitals) {
        world.result = GameResult::Victory;
        world.result_reason = "Venice, Rome and Naples are yours. Italy answers to France.";
    }
}

void run_ai_turn(World& world) {
    world.last_events.clear();
    if (world.result != GameResult::Ongoing) {
        return;
    }

    for (int faction = 0; faction < static_cast<int>(world.factions.size()); ++faction) {
        if (faction == world.player_faction) {
            continue;
        }
        if (world.result != GameResult::Ongoing) {
            break;
        }
        const int army_index = army_of_faction(world, faction);
        if (army_index < 0) {
            continue;
        }
        Army& army = world.armies[static_cast<std::size_t>(army_index)];
        if (army.strength <= 0) {
            if (can_muster(world, faction)) {
                const std::string event = muster_army(world, faction);
                if (!event.empty()) {
                    world.last_events.push_back(event);
                }
            }
            continue;
        }
        if (army.moves_left <= 0) {
            continue;
        }
        const int target = choose_ai_target(world, army);
        if (target < 0) {
            continue;
        }
        // A cautious AI: attack when the match-up is reasonable, otherwise
        // hold its ground for a better season.
        const int defense = defense_strength(world, target);
        if (army.strength * 10 >= defense * 7) {
            const std::string event = order_army_move(world, army_index, target);
            if (!event.empty()) {
                world.last_events.push_back(event);
            }
        }
    }
    evaluate_result(world);
}

void end_turn(World& world) {
    for (Faction& faction : world.factions) {
        faction.treasury += faction.income;
    }
    for (Army& army : world.armies) {
        army.moves_left = 1;
    }
    world.turn += 1;
    world.season += 1;
    if (world.season >= 4) {
        world.season = 0;
        world.year += 1;
    }
    evaluate_result(world);
}

void play_turn(World& world) {
    if (world.result != GameResult::Ongoing) {
        return;
    }
    run_ai_turn(world);
    end_turn(world);
}

const char* season_name(int season) {
    return kSeasonNames[static_cast<std::size_t>(season % 4)];
}


// Save format v1:
//   ITALIAN_WARS_SAVE 1
//   player <faction> / turn / season / year / result / reason <text>
//   treasury <t0> ... <t3>
//   province <id> <owner> <garrison>          (12 lines)
//   army <faction> <strength> <province> <moves> (4 lines)
std::string serialize_world(const World& world) {
    std::ostringstream out;
    out << "ITALIAN_WARS_SAVE 1\n";
    out << "player " << world.player_faction << "\n";
    out << "turn " << world.turn << "\n";
    out << "season " << world.season << "\n";
    out << "year " << world.year << "\n";
    out << "result " << static_cast<int>(world.result) << "\n";
    out << "reason " << world.result_reason << "\n";
    out << "treasury";
    for (const Faction& faction : world.factions) {
        out << ' ' << faction.treasury;
    }
    out << "\n";
    for (const Province& province : world.provinces) {
        out << "province " << province.id << ' ' << province.owner << ' ' << province.garrison << "\n";
    }
    for (const Army& army : world.armies) {
        out << "army " << army.faction << ' ' << army.strength << ' ' << army.province << ' ' << army.moves_left << "\n";
    }
    return out.str();
}

bool deserialize_world(const std::string& text, World& out, std::string& error) {
    std::istringstream input(text);
    std::string line;
    if (!std::getline(input, line) || line != "ITALIAN_WARS_SAVE 1") {
        error = "Not an Italian Wars save file (expected ITALIAN_WARS_SAVE 1).";
        return false;
    }

    int player = 0;
    int turn = 1;
    int season = 0;
    int year = 1508;
    int result = 0;
    std::string reason;
    std::vector<int> treasuries;
    struct ProvinceSave { int id; int owner; int garrison; };
    std::vector<ProvinceSave> provinces;
    struct ArmySave { int faction; int strength; int province; int moves; };
    std::vector<ArmySave> armies;

    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        std::istringstream row(line);
        std::string key;
        row >> key;
        if (key == "player") {
            row >> player;
        } else if (key == "turn") {
            row >> turn;
        } else if (key == "season") {
            row >> season;
        } else if (key == "year") {
            row >> year;
        } else if (key == "result") {
            row >> result;
        } else if (key == "reason") {
            std::string rest;
            std::getline(row, rest);
            if (!rest.empty() && rest.front() == ' ') {
                rest.erase(rest.begin());
            }
            reason = rest;
        } else if (key == "treasury") {
            int value = 0;
            while (row >> value) {
                treasuries.push_back(value);
            }
        } else if (key == "province") {
            ProvinceSave save{};
            if (!(row >> save.id >> save.owner >> save.garrison)) {
                error = "Malformed province line.";
                return false;
            }
            provinces.push_back(save);
        } else if (key == "army") {
            ArmySave save{};
            if (!(row >> save.faction >> save.strength >> save.province >> save.moves)) {
                error = "Malformed army line.";
                return false;
            }
            armies.push_back(save);
        } else {
            error = "Unknown save-file key: " + key;
            return false;
        }
    }

    if (player < 0 || player >= kFactionCount) {
        error = "Save file has an invalid player faction.";
        return false;
    }
    if (turn < 1 || season < 0 || season > 3 || year < 1) {
        error = "Save file has an invalid calendar.";
        return false;
    }
    if (result < 0 || result > 2) {
        error = "Save file has an invalid result.";
        return false;
    }
    if (treasuries.size() != static_cast<std::size_t>(kFactionCount)) {
        error = "Save file has the wrong number of treasuries.";
        return false;
    }
    if (provinces.size() != static_cast<std::size_t>(kProvinceCount)) {
        error = "Save file has the wrong number of provinces.";
        return false;
    }
    if (armies.size() != static_cast<std::size_t>(kFactionCount)) {
        error = "Save file has the wrong number of armies.";
        return false;
    }

    World world = make_world(player);
    for (std::size_t i = 0; i < treasuries.size(); ++i) {
        world.factions[i].treasury = std::max(0, treasuries[i]);
    }
    for (const ProvinceSave& save : provinces) {
        if (save.id < 0 || save.id >= kProvinceCount) {
            error = "Save file has an invalid province id.";
            return false;
        }
        if (save.owner < 0 || save.owner >= kFactionCount) {
            error = "Save file has an invalid province owner.";
            return false;
        }
        Province& province = world.provinces[static_cast<std::size_t>(save.id)];
        province.owner = save.owner;
        province.garrison = std::max(1, save.garrison);
    }
    for (const ArmySave& save : armies) {
        if (save.faction < 0 || save.faction >= kFactionCount) {
            error = "Save file has an invalid army faction.";
            return false;
        }
        if (save.province < 0 || save.province >= kProvinceCount) {
            error = "Save file has an invalid army province.";
            return false;
        }
        Army& army = world.armies[static_cast<std::size_t>(save.faction)];
        army.province = save.province;
        army.strength = std::clamp(save.strength, 0, kMaxArmyStrength);
        army.moves_left = std::clamp(save.moves, 0, 1);
        army.pos = army_spot(world, save.province);
    }
    refresh_faction_totals(world);
    world.player_faction = player;
    world.turn = turn;
    world.season = season;
    world.year = year;
    world.result = static_cast<GameResult>(result);
    world.result_reason = reason;
    if (world.result == GameResult::Ongoing) {
        evaluate_result(world);
    }
    out = std::move(world);
    error.clear();
    return true;
}

bool save_world_file(const World& world, const std::string& path, std::string& error) {
    const std::filesystem::path file(path);
    std::error_code ec;
    if (!file.parent_path().empty()) {
        std::filesystem::create_directories(file.parent_path(), ec);
        if (ec) {
            error = "Could not create the save directory: " + ec.message();
            return false;
        }
    }
    std::ofstream output(file, std::ios::binary | std::ios::trunc);
    if (!output) {
        error = "Could not open the save file for writing: " + path;
        return false;
    }
    output << serialize_world(world);
    if (!output) {
        error = "Could not write the save file: " + path;
        return false;
    }
    error.clear();
    return true;
}

bool load_world_file(World& world, const std::string& path, std::string& error) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "No saved campaign found at: " + path;
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    World loaded;
    if (!deserialize_world(buffer.str(), loaded, error)) {
        return false;
    }
    world = std::move(loaded);
    error.clear();
    return true;
}

}  // namespace italianwars
