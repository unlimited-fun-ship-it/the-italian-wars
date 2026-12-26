#include "world.hpp"
#include "family.hpp"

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
    "The Royal Army",
    "The Venetian Army",
    "The Papal Guard",
    "The Spanish Army",
};

struct CharacterEffectDef {
    const char* name;
    int command;
    int morale;
};

const CharacterEffectDef kTraitEffects[] = {
    {"Bold", 0, 4},
    {"Cautious", 1, 0},
    {"Drillmaster", 1, 0},
    {"Sickly", -1, 0},
    {"Pious", 0, 2},
};

const CharacterEffectDef kAncillaryEffects[] = {
    {"Warhorse", 0, 3},
    {"Spyglass", 1, 0},
    {"Chronicler", 1, 0},
    {"Reliquary", 0, 2},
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

std::string roman_numeral(int number) {
    static const std::pair<int, const char*> table[] = {
        {10, "X"}, {9, "IX"}, {5, "V"}, {4, "IV"}, {1, "I"},
    };
    std::string out;
    for (const auto& entry : table) {
        while (number >= entry.first) {
            out += entry.second;
            number -= entry.first;
        }
    }
    return out.empty() ? "I" : out;
}

// New armies at a capital get a numbered name so they remain distinguishable.
std::string next_army_name(const World& world, int faction) {
    const std::string base = kArmyNames[faction];
    int count = 0;
    for (const Army& army : world.armies) {
        if (army.faction == faction) {
            ++count;
        }
    }
    if (count == 0) {
        return base;
    }
    return base + " " + roman_numeral(count + 1);
}

bool general_name_used(const World& world, const std::string& name) {
    if (name.empty()) {
        return false;
    }
    for (const Army& army : world.armies) {
        if (army.general == name) {
            return true;
        }
    }
    return false;
}

// Give an army the next unused general from its faction's pool. If every
// historical name is already in service, a Captain with Command 2 takes over.
void assign_general(const World& world, Army& army) {
    if (army.faction < 0 || army.faction >= kFactionCount) {
        army.general = "Captain";
        army.command = 2;
        return;
    }
    for (const FamilyMember& candidate : family_members()) {
        if (candidate.faction == army.faction && candidate.can_command && !general_name_used(world, candidate.name)) {
            army.general = candidate.name;
            army.command = std::clamp(candidate.command, 1, 5);
            return;
        }
    }
    army.general = "Captain";
    army.command = 2;
}

void add_effect(const CharacterEffectDef* table, std::size_t count, const std::string& name, int& command, int& morale) {
    for (std::size_t i = 0; i < count; ++i) {
        if (name == table[i].name) {
            command += table[i].command;
            morale += table[i].morale;
            return;
        }
    }
}

CharacterBonus character_bonus_impl(const Army& army) {
    CharacterBonus bonus;
    for (const std::string& trait : army.traits) {
        add_effect(kTraitEffects, std::size(kTraitEffects), trait, bonus.command, bonus.morale);
    }
    for (const std::string& ancillary : army.ancillaries) {
        add_effect(kAncillaryEffects, std::size(kAncillaryEffects), ancillary, bonus.command, bonus.morale);
    }
    return bonus;
}

// Deterministic starting traits/ancillaries, based on the general's base
// Command. A strong commander gets Bold/Drillmaster and a warhorse; a weaker
// one may be Sickly. Family and aging will build on these characters later.
void assign_character_traits(Army& army) {
    army.traits.clear();
    army.ancillaries.clear();
    const int command = std::clamp(army.command, 1, 5);
    if (command >= 5) {
        army.traits = {"Bold", "Drillmaster"};
        army.ancillaries = {"Warhorse"};
    } else if (command == 4) {
        army.traits = {"Cautious", "Bold"};
        army.ancillaries = {"Spyglass"};
    } else if (command == 3) {
        army.traits = {"Cautious", "Pious"};
        army.ancillaries = {"Chronicler"};
    } else if (command == 2) {
        army.traits = {"Sickly", "Pious"};
        army.ancillaries = {"Reliquary"};
    } else {
        army.traits = {"Sickly"};
        army.ancillaries = {"Reliquary"};
    }
}

int living_armies(const World& world, int faction) {
    int count = 0;
    for (const Army& army : world.armies) {
        if (army.faction == faction && army.strength > 0) {
            ++count;
        }
    }
    return count;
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
        army.companies = default_composition(army.strength);
        army.moves_left = 1;
        army.pos = army_spot(world, capital.id);
        assign_general(world, army);
        assign_character_traits(army);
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

CharacterBonus character_bonus(const Army& army) {
    return character_bonus_impl(army);
}

int effective_command(const Army& army) {
    return std::clamp(army.command + character_bonus_impl(army).command, 0, 5);
}

int battle_morale_bonus(const Army& army) {
    return character_bonus_impl(army).morale;
}

const char* company_name(int type) {
    static const char* names[4] = {"Pikes", "Swords", "Crossbows", "Cavalry"};
    return (type >= 0 && type < 4) ? names[type] : "Companies";
}

int recruit_cost(int type) {
    return (type >= 0 && type < kCompanyCount) ? kRecruitCosts[static_cast<std::size_t>(type)] : 0;
}

std::array<int, 4> default_composition(int strength) {
    const int total = std::clamp(strength, 0, kMaxArmyStrength);
    std::array<int, 4> counts = {0, 0, 0, 0};
    if (total <= 0) {
        return counts;
    }
    // Every full-strength field army starts with at least one company of each
    // arm; smaller remnants are distributed proportionally.
    const int base = total >= kCompanyCount ? 1 : 0;
    for (int& count : counts) {
        count = base;
    }
    int remaining = total - base * kCompanyCount;
    const float shares[4] = {0.32f, 0.28f, 0.20f, 0.20f};
    std::array<float, 4> fractional = {0.0f, 0.0f, 0.0f, 0.0f};
    int allocated = 0;
    for (int i = 0; i < 4; ++i) {
        const float raw = static_cast<float>(remaining) * shares[i];
        const int whole = static_cast<int>(raw);
        counts[static_cast<std::size_t>(i)] += whole;
        fractional[static_cast<std::size_t>(i)] = raw - static_cast<float>(whole);
        allocated += whole;
    }
    while (allocated < remaining) {
        int best = 0;
        for (int i = 1; i < 4; ++i) {
            if (fractional[static_cast<std::size_t>(i)] > fractional[static_cast<std::size_t>(best)]) {
                best = i;
            }
        }
        counts[static_cast<std::size_t>(best)] += 1;
        fractional[static_cast<std::size_t>(best)] = -1.0f;
        ++allocated;
    }
    return counts;
}

std::string recruit_company(World& world, int faction, int type) {
    if (world.result != GameResult::Ongoing) {
        return "The campaign is over.";
    }
    if (faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return "There is no such power.";
    }
    if (type < 0 || type >= kCompanyCount) {
        return "There is no such company.";
    }
    Faction& f = world.factions[static_cast<std::size_t>(faction)];
    const Province& capital = world.provinces[static_cast<std::size_t>(f.capital_province)];
    if (capital.owner != faction) {
        return "The capital is not ours.";
    }
    const int army_index = find_army_in_province(world, capital.id, faction);
    if (army_index < 0) {
        return "No army is at the capital to receive recruits.";
    }
    Army& army = world.armies[static_cast<std::size_t>(army_index)];
    if (army.strength >= kMaxArmyStrength) {
        return "That army is at full strength.";
    }
    const int cost = recruit_cost(type);
    if (f.treasury < cost) {
        return "Not enough gold.";
    }
    f.treasury -= cost;
    army.companies[static_cast<std::size_t>(type)] += 1;
    army.strength += 1;
    return f.name + " recruited " + company_name(type) + " at " + capital.name + ".";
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
    if (f.treasury < kMusterCost) {
        return false;
    }
    const int at_capital = find_army_in_province(world, capital.id, faction);
    if (at_capital >= 0) {
        // Reinforce the army standing at the capital.
        return world.armies[static_cast<std::size_t>(at_capital)].strength < kMaxArmyStrength;
    }
    // The capital is free: raise a new army if the faction is under its
    // field-army limit.
    return living_armies(world, faction) < kMaxArmies;
}

std::string muster_army(World& world, int faction) {
    if (!can_muster(world, faction)) {
        return "Muster is not available.";
    }
    Faction& f = world.factions[static_cast<std::size_t>(faction)];
    const Province& capital = world.provinces[static_cast<std::size_t>(f.capital_province)];
    const int at_capital = find_army_in_province(world, capital.id, faction);
    if (at_capital >= 0) {
        Army& army = world.armies[static_cast<std::size_t>(at_capital)];
        f.treasury -= kMusterCost;
        const int added = std::min(kMusterGain, kMaxArmyStrength - army.strength);
        const std::array<int, 4> extra = default_composition(added);
        for (int i = 0; i < 4; ++i) {
            army.companies[static_cast<std::size_t>(i)] += extra[static_cast<std::size_t>(i)];
        }
        army.strength += added;
        evaluate_result(world);
        return f.name + " mustered reinforcements at " + capital.name + ".";
    }
    Army army;
    army.faction = faction;
    army.province = capital.id;
    army.name = next_army_name(world, faction);
    army.strength = kMusterGain;
    army.companies = default_composition(kMusterGain);
    army.moves_left = 0;
    army.pos = army_spot(world, capital.id);
    assign_general(world, army);
    assign_character_traits(army);
    f.treasury -= kMusterCost;
    world.armies.push_back(std::move(army));
    evaluate_result(world);
    return f.name + " raised a new army at " + capital.name + ".";
}

namespace {

// Keep a company roster proportional when an army loses men. The new counts
// always sum to new_strength so the roster and strength stay in step.
void settle_companies(Army& army, int new_strength) {
    new_strength = std::clamp(new_strength, 0, kMaxArmyStrength);
    if (new_strength <= 0) {
        army.companies = {0, 0, 0, 0};
        army.strength = 0;
        return;
    }
    int total = 0;
    for (int count : army.companies) {
        total += std::max(0, count);
    }
    if (total <= 0) {
        army.companies = default_composition(new_strength);
        army.strength = new_strength;
        return;
    }
    std::array<int, 4> next = {0, 0, 0, 0};
    std::array<float, 4> fractional = {0.0f, 0.0f, 0.0f, 0.0f};
    int assigned = 0;
    for (int i = 0; i < 4; ++i) {
        const float raw = static_cast<float>(std::max(0, army.companies[static_cast<std::size_t>(i)])) *
                          static_cast<float>(new_strength) / static_cast<float>(total);
        next[static_cast<std::size_t>(i)] = static_cast<int>(raw);
        fractional[static_cast<std::size_t>(i)] = raw - static_cast<float>(next[static_cast<std::size_t>(i)]);
        assigned += next[static_cast<std::size_t>(i)];
    }
    while (assigned < new_strength) {
        int best = 0;
        for (int i = 1; i < 4; ++i) {
            if (fractional[static_cast<std::size_t>(i)] > fractional[static_cast<std::size_t>(best)]) {
                best = i;
            }
        }
        next[static_cast<std::size_t>(best)] += 1;
        fractional[static_cast<std::size_t>(best)] = -1.0f;
        ++assigned;
    }
    while (assigned > new_strength) {
        int best = 0;
        for (int i = 1; i < 4; ++i) {
            if (next[static_cast<std::size_t>(i)] > next[static_cast<std::size_t>(best)]) {
                best = i;
            }
        }
        if (next[static_cast<std::size_t>(best)] <= 0) {
            break;
        }
        next[static_cast<std::size_t>(best)] -= 1;
        --assigned;
    }
    army.companies = next;
    army.strength = new_strength;
}

std::string resolve_attack(World& world, int attacker_index, int target_province) {
    Army& attacker = world.armies[static_cast<std::size_t>(attacker_index)];
    Province& target = world.provinces[static_cast<std::size_t>(target_province)];
    const int old_owner = target.owner;
    const std::string old_owner_name =
        old_owner >= 0 ? world.factions[static_cast<std::size_t>(old_owner)].name : std::string("the old owners");
    const int defender_index = find_army_in_province(world, target_province, old_owner);
    const int defender_strength = defense_strength(world, target_province);
    const int attacker_strength = attacker.strength;
    const int defender_command =
        defender_index >= 0 ? effective_command(world.armies[static_cast<std::size_t>(defender_index)]) : 0;

    const float attack_roll = action_roll(world, attacker.faction * 7 + target_province, attacker_strength, 0xA11CEu);
    const float defense_roll = action_roll(world, target_province * 5 + old_owner, defender_strength, 0xBEEFu);
    const float loss_roll = action_roll(world, attacker.faction * 3 + target_province, old_owner, 0xC0FFEEu);
    // A good general is a modest but real advantage in the campaign's
    // deterministic auto-resolve: +2.5% per command point (0-5).
    const float attack_value = static_cast<float>(attacker_strength) * (0.80f + 0.40f * attack_roll) *
                               (1.0f + 0.025f * static_cast<float>(std::clamp(effective_command(attacker), 0, 5)));
    const float defense_value = static_cast<float>(defender_strength) * (0.82f + 0.40f * defense_roll) *
                                (1.0f + 0.025f * static_cast<float>(std::clamp(defender_command, 0, 5)));

    if (attack_value > defense_value) {
        const int maximum_loss = std::max(1, attacker_strength - 1);
        const int attacker_losses = std::clamp(
            static_cast<int>(std::lround(static_cast<float>(defender_strength) * (0.30f + 0.20f * loss_roll))),
            1, maximum_loss);
        settle_companies(attacker, attacker_strength - attacker_losses);
        if (defender_index >= 0) {
            settle_companies(world.armies[static_cast<std::size_t>(defender_index)], 0);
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
    const int defender_losses = std::clamp(
        static_cast<int>(std::lround(static_cast<float>(defender_strength) * (0.20f + 0.10f * loss_roll))),
        0, std::max(0, defender_strength - 1));
    int remaining = defender_losses;
    int new_defender_strength = -1;
    if (defender_index >= 0) {
        Army& defender = world.armies[static_cast<std::size_t>(defender_index)];
        const int take = std::min(defender.strength, remaining);
        new_defender_strength = defender.strength - take;
        remaining -= take;
    }
    target.garrison = std::max(1, target.garrison - remaining);
    settle_companies(attacker, attacker_strength - attacker_losses);
    if (defender_index >= 0) {
        settle_companies(world.armies[static_cast<std::size_t>(defender_index)], new_defender_strength);
    }
    attacker.moves_left = 0;
    evaluate_result(world);
    std::string message = world.factions[static_cast<std::size_t>(attacker.faction)].name + "'s attack on " +
                          target.name + " was repelled.";
    if (attacker.strength <= 0) {
        message += " The army was destroyed.";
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
        const int other = find_army_in_province(world, target_province, army.faction);
        if (other >= 0 && other != army_index) {
            return "Another army already holds " + target.name + ".";
        }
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
            settle_companies(world.armies[static_cast<std::size_t>(defender_index)], 0);
        }
        settle_companies(army, std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_attackers) *
                                                                         std::max(0.15f, attacker_ratio)))));
        army.province = target.id;
        army.pos = army_spot(world, target.id);
        refresh_faction_totals(world);
        evaluate_result(world);
        return world.factions[static_cast<std::size_t>(army.faction)].name + " took " + target.name +
               " in a hard-fought battle.";
    }

    if (defender_index >= 0) {
        Army& defender = world.armies[static_cast<std::size_t>(defender_index)];
        settle_companies(defender, std::max(1, static_cast<int>(std::lround(
            static_cast<float>(initial_defender_army) * std::max(0.20f, defender_ratio)))));
    }
    target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_garrison) *
                                                                std::max(0.20f, defender_ratio))));
    settle_companies(army, std::max(0, static_cast<int>(std::lround(static_cast<float>(initial_attackers) *
                                                                    attacker_ratio))));
    evaluate_result(world);
    std::string message = world.factions[static_cast<std::size_t>(army.faction)].name + "'s attack on " +
                          target.name + " was repelled.";
    if (army.strength <= 0) {
        message += " The army was destroyed.";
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
        std::string enemy_names;
        for (int faction = 0; faction < static_cast<int>(world.factions.size()); ++faction) {
            if (faction == world.player_faction) {
                continue;
            }
            const Province& enemy_capital =
                world.provinces[static_cast<std::size_t>(world.factions[static_cast<std::size_t>(faction)].capital_province)];
            if (!enemy_names.empty()) {
                enemy_names += ", ";
            }
            enemy_names += enemy_capital.name;
        }
        world.result_reason = player.name + " holds " + enemy_names + ". Italy answers to " + player.name + ".";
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
        std::vector<int> indices;
        for (int i = 0; i < static_cast<int>(world.armies.size()); ++i) {
            if (world.armies[static_cast<std::size_t>(i)].faction == faction) {
                indices.push_back(i);
            }
        }
        for (int army_index : indices) {
            if (world.result != GameResult::Ongoing) {
                break;
            }
            if (army_index < 0 || army_index >= static_cast<int>(world.armies.size())) {
                continue;
            }
            Army& army = world.armies[static_cast<std::size_t>(army_index)];
            if (army.strength <= 0 || army.moves_left <= 0) {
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
        // Only replace a faction that has lost its last field army; an AI
        // with a living army does not raise a second army proactively.
        if (world.result == GameResult::Ongoing && living_armies(world, faction) == 0 && can_muster(world, faction)) {
            const std::string event = muster_army(world, faction);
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


// Save format v5:
//   ITALIAN_WARS_SAVE 5
//   player <faction> / turn / season / year / result / reason <text>
//   treasury <t0> ... <t3>
//   province <id> <owner> <garrison>          (12 lines)
//   army <faction> <strength> <province> <moves> <command> <name>|<general>|<traits>|<ancillaries>|<pikes>,<swords>,<crossbows>,<cavalry>
// Trait/ancillary names and company counts are comma-separated inside their
// pipe field. Versions 1-4 are still accepted on load; missing generals,
// character details and company rosters are assigned from the pools/defaults.
std::string serialize_world(const World& world) {
    std::ostringstream out;
    out << "ITALIAN_WARS_SAVE 5\n";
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
        auto joined = [](const std::vector<std::string>& values) {
            std::string text;
            for (std::size_t i = 0; i < values.size(); ++i) {
                if (i != 0) {
                    text += ',';
                }
                text += values[i];
            }
            return text;
        };
        std::string companies;
        for (int i = 0; i < kCompanyCount; ++i) {
            if (i != 0) {
                companies += ',';
            }
            companies += std::to_string(std::max(0, army.companies[static_cast<std::size_t>(i)]));
        }
        out << "army " << army.faction << ' ' << army.strength << ' ' << army.province << ' ' << army.moves_left
            << ' ' << std::clamp(army.command, 1, 5) << ' ' << army.name << '|' << army.general << '|'
            << joined(army.traits) << '|' << joined(army.ancillaries) << '|' << companies << "\n";
    }
    return out.str();
}

bool deserialize_world(const std::string& text, World& out, std::string& error) {
    std::istringstream input(text);
    std::string line;
    if (!std::getline(input, line)) {
        error = "Not an Italian Wars save file.";
        return false;
    }
    int save_version = 0;
    if (line == "ITALIAN_WARS_SAVE 1") {
        save_version = 1;
    } else if (line == "ITALIAN_WARS_SAVE 2") {
        save_version = 2;
    } else if (line == "ITALIAN_WARS_SAVE 3") {
        save_version = 3;
    } else if (line == "ITALIAN_WARS_SAVE 4") {
        save_version = 4;
    } else if (line == "ITALIAN_WARS_SAVE 5") {
        save_version = 5;
    } else {
        error = "Not an Italian Wars save file (expected ITALIAN_WARS_SAVE 1 to 5).";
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
    struct ArmySave {
        int faction;
        int strength;
        int province;
        int moves;
        int command;
        std::string name;
        std::string general;
        std::vector<std::string> traits;
        std::vector<std::string> ancillaries;
        std::array<int, 4> companies = {0, 0, 0, 0};
        bool has_companies = false;
    };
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
            if (save_version >= 3) {
                if (!(row >> save.command)) {
                    error = "Malformed army line.";
                    return false;
                }
                save.command = std::clamp(save.command, 1, 5);
            } else {
                save.command = 1;
            }
            if (save_version >= 2) {
                std::string rest;
                std::getline(row, rest);
                if (!rest.empty() && rest.front() == ' ') {
                    rest.erase(rest.begin());
                }
                if (save_version >= 4) {
                    std::vector<std::string> fields;
                    std::size_t start = 0;
                    while (start <= rest.size()) {
                        const std::size_t separator = rest.find('|', start);
                        fields.push_back(rest.substr(start, separator == std::string::npos ? std::string::npos : separator - start));
                        if (separator == std::string::npos) {
                            break;
                        }
                        start = separator + 1;
                    }
                    if (!fields.empty()) {
                        save.name = fields[0];
                    }
                    if (fields.size() >= 2) {
                        save.general = fields[1];
                    }
                    auto split_list = [](const std::string& text) {
                        std::vector<std::string> values;
                        std::size_t at = 0;
                        while (at <= text.size()) {
                            const std::size_t comma = text.find(',', at);
                            const std::string value = text.substr(at, comma == std::string::npos ? std::string::npos : comma - at);
                            if (!value.empty()) {
                                values.push_back(value);
                            }
                            if (comma == std::string::npos) {
                                break;
                            }
                            at = comma + 1;
                        }
                        return values;
                    };
                    if (fields.size() >= 3) {
                        save.traits = split_list(fields[2]);
                    }
                    if (fields.size() >= 4) {
                        save.ancillaries = split_list(fields[3]);
                    }
                    if (fields.size() >= 5) {
                        const std::vector<std::string> values = split_list(fields[4]);
                        if (values.size() == 4) {
                            bool valid = true;
                            for (std::size_t c = 0; c < 4; ++c) {
                                try {
                                    save.companies[c] = std::clamp(std::stoi(values[c]), 0, kMaxArmyStrength);
                                } catch (...) {
                                    valid = false;
                                    break;
                                }
                            }
                            save.has_companies = valid;
                        }
                    }
                } else if (save_version == 3) {
                    const std::size_t separator = rest.rfind('|');
                    if (separator == std::string::npos) {
                        save.name = rest;
                    } else {
                        save.name = rest.substr(0, separator);
                        save.general = rest.substr(separator + 1);
                    }
                } else {
                    save.name = rest;
                }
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
    if (save_version == 1 && armies.size() != static_cast<std::size_t>(kFactionCount)) {
        error = "Save file has the wrong number of armies.";
        return false;
    }
    if (save_version >= 2 && armies.size() > 64) {
        error = "Save file has too many armies.";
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
    world.armies.clear();
    world.armies.reserve(armies.size());
    for (const ArmySave& save : armies) {
        if (save.faction < 0 || save.faction >= kFactionCount) {
            error = "Save file has an invalid army faction.";
            return false;
        }
        if (save.province < 0 || save.province >= kProvinceCount) {
            error = "Save file has an invalid army province.";
            return false;
        }
        Army army;
        army.faction = save.faction;
        army.province = save.province;
        army.strength = std::clamp(save.strength, 0, kMaxArmyStrength);
        army.moves_left = std::clamp(save.moves, 0, 1);
        army.name = save.name.empty() ? kArmyNames[save.faction] : save.name;
        army.general = save.general;
        army.command = std::clamp(save.command, 1, 5);
        army.traits = save.traits;
        army.ancillaries = save.ancillaries;
        if (save.has_companies) {
            army.companies = save.companies;
            int company_total = 0;
            for (int count : army.companies) {
                company_total += count;
            }
            if (company_total != army.strength) {
                // Keep the roster authoritative if a hand-edited save has a
                // mismatched total: clamp strength to the companies present.
                army.strength = std::clamp(company_total, 0, kMaxArmyStrength);
            }
        } else {
            army.companies = default_composition(army.strength);
        }
        if (army.general.empty()) {
            assign_general(world, army);
        }
        if (army.traits.empty() && army.ancillaries.empty()) {
            assign_character_traits(army);
        }
        army.pos = army_spot(world, save.province);
        world.armies.push_back(std::move(army));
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
