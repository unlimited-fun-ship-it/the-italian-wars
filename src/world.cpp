#include "world.hpp"
#include "battle.hpp"
#include "family.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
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
    float fx = wx / kTileSize + world.map_w * 0.5f;
    float fz = wz / kTileSize + world.map_h * 0.5f;
    fx = std::clamp(fx, 0.0f, static_cast<float>(world.map_w));
    fz = std::clamp(fz, 0.0f, static_cast<float>(world.map_h));
    const int ix = std::min(static_cast<int>(fx), world.map_w - 1);
    const int iz = std::min(static_cast<int>(fz), world.map_h - 1);
    const float tx = fx - static_cast<float>(ix);
    const float tz = fz - static_cast<float>(iz);
    const int stride = world.map_w + 1;
    const float a = world.elevation[iz * stride + ix];
    const float b = world.elevation[iz * stride + ix + 1];
    const float c = world.elevation[(iz + 1) * stride + ix];
    const float d = world.elevation[(iz + 1) * stride + ix + 1];
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * tz;
}

MapPos cell_center(const World& world, int cx, int cz) {
    return {static_cast<float>(cx) + 0.5f - world.map_w * 0.5f, static_cast<float>(cz) + 0.5f - world.map_h * 0.5f};
}

}  // namespace

bool tile_in_bounds(const World& world, int x, int z) {
    return x >= 0 && z >= 0 && x < world.map_w && z < world.map_h;
}

bool tile_is_land(const World& world, int x, int z) {
    return tile_in_bounds(world, x, z) && world.province[static_cast<std::size_t>(z * world.map_w + x)] >= 0;
}

int province_at_tile(const World& world, int x, int z) {
    if (!tile_in_bounds(world, x, z)) {
        return -1;
    }
    return world.province[static_cast<std::size_t>(z * world.map_w + x)];
}

MapPos tile_center(const World& world, int x, int z) {
    return cell_center(world, x, z);
}

int army_at_tile(const World& world, int x, int z, int ignore_army) {
    for (int i = 0; i < static_cast<int>(world.armies.size()); ++i) {
        if (i == ignore_army) {
            continue;
        }
        const Army& army = world.armies[static_cast<std::size_t>(i)];
        if (army.strength > 0 && army.tile_x == x && army.tile_z == z) {
            return i;
        }
    }
    return -1;
}

bool tile_occupied(const World& world, int x, int z, int ignore_army) {
    return army_at_tile(world, x, z, ignore_army) >= 0;
}

void place_army_on_tile(World& world, Army& army, int x, int z) {
    army.tile_x = x;
    army.tile_z = z;
    army.province = province_at_tile(world, x, z);
    army.pos = tile_center(world, x, z);
}

int settlement_tile_x(const World& world, int province) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return -1;
    }
    return std::clamp(static_cast<int>(std::floor(world.provinces[static_cast<std::size_t>(province)].seed.x + (world.map_w * 0.5f))),
                      0, world.map_w - 1);
}

int settlement_tile_z(const World& world, int province) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return -1;
    }
    return std::clamp(static_cast<int>(std::floor(world.provinces[static_cast<std::size_t>(province)].seed.z + (world.map_h * 0.5f))),
                      0, world.map_h - 1);
}

bool tile_visible_to_faction(const World& world, int faction, int tile_x, int tile_z) {
    if (!tile_is_land(world, tile_x, tile_z)) {
        return false;
    }
    const int province = province_at_tile(world, tile_x, tile_z);
    if (province < 0) {
        return false;
    }
    if (world.provinces[static_cast<std::size_t>(province)].owner == faction) {
        return true;
    }
    for (const Army& army : world.armies) {
        if (army.faction != faction || army.strength <= 0) {
            continue;
        }
        if (std::abs(army.tile_x - tile_x) <= kArmyVisionRadius &&
            std::abs(army.tile_z - tile_z) <= kArmyVisionRadius) {
            return true;
        }
    }
    return false;
}

bool army_visible_to_faction(const World& world, int faction, const Army& army) {
    if (army.strength <= 0) {
        return false;
    }
    if (army.faction == faction) {
        return true;
    }
    return tile_visible_to_faction(world, faction, army.tile_x, army.tile_z);
}

unsigned long long fog_visibility_state_key(const World& world, int faction) {
    unsigned long long hash = 1469598103934665603ULL;
    auto mix = [&hash](unsigned long long value) {
        hash ^= value;
        hash *= 1099511628211ULL;
    };
    mix(static_cast<unsigned long long>(faction + 1));
    for (const Province& province : world.provinces) {
        mix(static_cast<unsigned long long>(province.owner + 1));
    }
    // Live vision depends only on the faction's own living armies and owned
    // provinces; the order of armies is stable between frames.
    for (const Army& army : world.armies) {
        if (army.faction != faction || army.strength <= 0) {
            continue;
        }
        mix(static_cast<unsigned long long>(army.tile_x + 1));
        mix(static_cast<unsigned long long>(army.tile_z + 1));
    }
    return hash;
}

std::vector<unsigned char> fog_visibility_mask(const World& world, int faction) {
    std::vector<unsigned char> mask(static_cast<std::size_t>(world.map_w * world.map_h), 1);
    for (int z = 0; z < world.map_h; ++z) {
        for (int x = 0; x < world.map_w; ++x) {
            const std::size_t index = static_cast<std::size_t>(z * world.map_w + x);
            if (world.province[index] < 0) {
                mask[index] = 1;  // sea stays visible; the water shader is untouched
            } else {
                mask[index] = tile_visible_to_faction(world, faction, x, z) ? 1 : 0;
            }
        }
    }
    return mask;
}

void refresh_explored(World& world) {
    if (world.explored.size() != static_cast<std::size_t>(world.map_w * world.map_h)) {
        world.explored.assign(static_cast<std::size_t>(world.map_w * world.map_h), 0);
    }
    for (int z = 0; z < world.map_h; ++z) {
        for (int x = 0; x < world.map_w; ++x) {
            const std::size_t index = static_cast<std::size_t>(z * world.map_w + x);
            if (world.province[index] < 0) {
                world.explored[index] = 1;
            } else if (tile_visible_to_faction(world, world.player_faction, x, z)) {
                world.explored[index] = 1;
            }
        }
    }
}

bool tile_explored(const World& world, int x, int z) {
    if (x < 0 || x >= world.map_w || z < 0 || z >= world.map_h ||
        world.explored.size() != static_cast<std::size_t>(world.map_w * world.map_h)) {
        return false;
    }
    return world.explored[static_cast<std::size_t>(z * world.map_w + x)] != 0;
}

std::vector<unsigned char> fog_overlay_mask(const World& world, int faction) {
    std::vector<unsigned char> mask(static_cast<std::size_t>(world.map_w * world.map_h), 0);
    for (int z = 0; z < world.map_h; ++z) {
        for (int x = 0; x < world.map_w; ++x) {
            const std::size_t index = static_cast<std::size_t>(z * world.map_w + x);
            if (world.province[index] < 0 || tile_visible_to_faction(world, faction, x, z)) {
                mask[index] = 2;  // live (sea stays fully visible)
            } else if (tile_explored(world, x, z)) {
                mask[index] = 1;  // remembered geography
            }
        }
    }
    return mask;
}

std::vector<int> field_battle_group(const World& world, int primary_index, int province) {
    std::vector<int> group;
    if (primary_index < 0 || primary_index >= static_cast<int>(world.armies.size())) {
        return group;
    }
    const Army& primary = world.armies[static_cast<std::size_t>(primary_index)];
    if (primary.strength <= 0) {
        return group;
    }
    group.push_back(primary_index);
    for (int i = 0; i < static_cast<int>(world.armies.size()); ++i) {
        if (i == primary_index) {
            continue;
        }
        const Army& other = world.armies[static_cast<std::size_t>(i)];
        // A settlement-tile army is the settlement's defender, reserved from
        // field battles (consistent with the AI field-target rule).
        if (other.strength > 0 && other.faction == primary.faction && other.province == province &&
            !(other.tile_x == settlement_tile_x(world, province) && other.tile_z == settlement_tile_z(world, province))) {
            group.push_back(i);
        }
    }
    return group;
}

int field_battle_group_strength(const World& world, int primary_index, int province) {
    int total = 0;
    for (int index : field_battle_group(world, primary_index, province)) {
        total += world.armies[static_cast<std::size_t>(index)].strength;
    }
    return total;
}

bool province_visible_to_faction(const World& world, int faction, int province) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return false;
    }
    if (world.provinces[static_cast<std::size_t>(province)].owner == faction) {
        return true;
    }
    for (int z = 0; z < world.map_h; ++z) {
        for (int x = 0; x < world.map_w; ++x) {
            if (province_at_tile(world, x, z) == province && tile_visible_to_faction(world, faction, x, z)) {
                return true;
            }
        }
    }
    return false;
}

bool find_free_tile_in_province(const World& world, int province, int& x, int& z) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return false;
    }
    int sx = settlement_tile_x(world, province);
    int sz = settlement_tile_z(world, province);
    if (sx < 0 || sz < 0 || province_at_tile(world, sx, sz) != province) {
        return false;
    }
    std::vector<std::pair<int, int>> queue;
    std::vector<unsigned char> seen(static_cast<std::size_t>(world.map_w * world.map_h), 0);
    queue.push_back({sx, sz});
    seen[static_cast<std::size_t>(sz * world.map_w + sx)] = 1;
    const int dx[4] = {1, -1, 0, 0};
    const int dz[4] = {0, 0, 1, -1};
    std::size_t head = 0;
    while (head < queue.size()) {
        const int cx = queue[head].first;
        const int cz = queue[head].second;
        ++head;
        if (province_at_tile(world, cx, cz) == province && !tile_occupied(world, cx, cz)) {
            x = cx;
            z = cz;
            return true;
        }
        for (int d = 0; d < 4; ++d) {
            const int nx = cx + dx[d];
            const int nz = cz + dz[d];
            if (nx < 0 || nz < 0 || nx >= world.map_w || nz >= world.map_h) {
                continue;
            }
            if (province_at_tile(world, nx, nz) != province) {
                continue;
            }
            const std::size_t index = static_cast<std::size_t>(nz * world.map_w + nx);
            if (seen[index]) {
                continue;
            }
            seen[index] = 1;
            queue.push_back({nx, nz});
        }
    }
    return false;
}

namespace {



// A settlement label should sit on dry ground, not in a coastal cell whose
// centre happens to fall just outside the polygon. Keep it in its own province
// and as close to the original city cell as possible.
MapPos find_settlement_spot(const World& world, int province_id, MapPos desired) {
    if (province_at(world, desired.x, desired.z) == province_id && terrain_height_at(world, desired.x, desired.z) > 0.15f) {
        return desired;
    }
    const int dcx = std::clamp(static_cast<int>(std::floor(desired.x + (world.map_w * 0.5f))), 0, world.map_w - 1);
    const int dcz = std::clamp(static_cast<int>(std::floor(desired.z + (world.map_h * 0.5f))), 0, world.map_h - 1);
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
                if (cx < 0 || cz < 0 || cx >= world.map_w || cz >= world.map_h) {
                    continue;
                }
                if (world.province[static_cast<std::size_t>(cz * world.map_w + cx)] != province_id) {
                    continue;
                }
                const MapPos centre = cell_center(world, cx, cz);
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
            world.factions[static_cast<std::size_t>(province.owner)].income += province_income(world, province.id);
            world.factions[static_cast<std::size_t>(province.owner)].province_count += 1;
        }
    }
    // Any action that changes ownership/armies calls this; keep remembered
    // geography current for headless callers and saves too. (make_world calls
    // this before explored memory is allocated, hence the size guard.)
    if (world.explored.size() == static_cast<std::size_t>(world.map_w * world.map_h)) {
        refresh_explored(world);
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
    const std::string base = world.factions[static_cast<std::size_t>(faction)].army_name;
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


void assign_character_traits(World& world, Army& army);
void assign_character_traits_to(World& world, Character& character);
bool character_is_commanding(const World& world, int character_id) {
    for (const Army& army : world.armies) {
        if (army.strength > 0 && army.general_id == character_id) {
            return true;
        }
    }
    return false;
}

void assign_character_to_army(Army& army, const Character& character) {
    army.general_id = character.id;
    army.general = character.name;
    army.command = std::clamp(character.command, 1, 5);
    army.traits = character.traits;
    army.ancillaries = character.ancillaries;
}

// Give an army the next available adult character from its faction, or create
// a Captain with Command 2 if the family has no one left.
void assign_general(World& world, Army& army) {
    if (army.faction < 0 || army.faction >= static_cast<int>(world.factions.size())) {
        army.general = "Captain";
        army.general_id = -1;
        army.command = 2;
        return;
    }
    for (const Character& candidate : world.characters) {
        if (candidate.faction != army.faction || !candidate.alive || candidate.female || !candidate.can_command) {
            continue;
        }
        if (world.year - candidate.birth_year < 18) {
            continue;
        }
        if (character_is_commanding(world, candidate.id)) {
            continue;
        }
        assign_character_to_army(army, candidate);
        return;
    }
    Character captain;
    captain.id = static_cast<int>(world.characters.size());
    captain.faction = army.faction;
    captain.name = "Captain";
    captain.birth_year = world.year - 35;
    captain.command = 2;
    captain.can_command = true;
    captain.female = false;
    captain.alive = true;
    assign_character_traits_to(world, captain);
    world.characters.push_back(std::move(captain));
    Character& stored = world.characters.back();
    assign_character_to_army(army, stored);
}

CharacterBonus character_bonus_impl(const World& world, const Army& army) {
    CharacterBonus bonus;
    for (const std::string& trait : army.traits) {
        for (const TraitDef& def : world.trait_defs) {
            if (def.name == trait) {
                bonus.command += def.command;
                bonus.morale += def.morale;
                break;
            }
        }
    }
    for (const std::string& ancillary : army.ancillaries) {
        for (const AncillaryDef& def : world.ancillary_defs) {
            if (def.name == ancillary) {
                bonus.command += def.command;
                bonus.morale += def.morale;
                break;
            }
        }
    }
    return bonus;
}

// Apply the scenario's data-driven automatic rule for a base Command value.
// No rule means no automatic traits (explicit character traits still work).
void assign_character_traits(World& world, Army& army) {
    army.traits.clear();
    army.ancillaries.clear();
    const int command = std::clamp(army.command, 1, 5);
    for (const TraitRule& rule : world.trait_rules) {
        if (rule.command == command) {
            army.traits = rule.traits;
            army.ancillaries = rule.ancillaries;
            return;
        }
    }
}

void assign_character_traits_to(World& world, Character& character) {
    Army temporary;
    temporary.command = std::clamp(character.command, 1, 5);
    assign_character_traits(world, temporary);
    character.traits = temporary.traits;
    character.ancillaries = temporary.ancillaries;
}

// Create the initial permanent cast from the period-flavoured family templates.
// Their ids match the template ids; later births/deaths append to the vector.
void seed_characters(World& world, const ScenarioDef& scenario) {
    world.characters.clear();
    world.characters.reserve(scenario.characters.size());
    for (int index = 0; index < static_cast<int>(scenario.characters.size()); ++index) {
        const CharacterDef& definition = scenario.characters[static_cast<std::size_t>(index)];
        Character character;
        character.id = index;
        character.faction = definition.faction;
        character.name = definition.name;
        // Programmatic scenarios can still supply a future birth year; clamp it
        // so a save from that world remains loadable. The JSON parser rejects it.
        character.birth_year = std::min(definition.birth_year, world.year);
        character.command = std::clamp(definition.command, 1, 5);
        character.can_command = definition.can_command;
        character.female = definition.female;
        character.father_id = definition.father;
        character.mother_id = definition.mother;
        character.spouse_id = definition.spouse;
        character.children = definition.children;
        character.alive = true;
        if (definition.has_traits) {
            character.traits = definition.traits;
        }
        if (definition.has_ancillaries) {
            character.ancillaries = definition.ancillaries;
        }
        if (!definition.has_traits || !definition.has_ancillaries) {
            Character automatic = character;
            assign_character_traits_to(world, automatic);
            if (!definition.has_traits) {
                character.traits = automatic.traits;
            }
            if (!definition.has_ancillaries) {
                character.ancillaries = automatic.ancillaries;
            }
        }
        world.characters.push_back(std::move(character));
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
    ix = std::clamp(ix, 0, map_w);
    iz = std::clamp(iz, 0, map_h);
    return elevation[static_cast<std::size_t>(iz * (map_w + 1) + ix)];
}

World make_world(int player_faction, const ScenarioDef& scenario) {
    World world;
    world.building_defs = scenario.building_types;
    world.company_defs = scenario.companies;
    world.building_defs = scenario.building_types;
    world.trait_defs = (scenario.traits_supplied || !scenario.traits.empty()) ? scenario.traits : default_trait_defs();
    world.ancillary_defs = (scenario.ancillaries_supplied || !scenario.ancillaries.empty())
                               ? scenario.ancillaries : default_ancillary_defs();
    world.trait_rules = scenario.trait_rules;
    world.male_names = scenario.male_names.empty() ? default_male_names() : scenario.male_names;
    world.female_names = scenario.female_names.empty() ? default_female_names() : scenario.female_names;

    // The campaign calendar must be set before characters and generals are
    // seeded: ages (and therefore command eligibility) depend on the year.
    world.year = scenario.year;
    world.season = scenario.season;
    world.map_id = scenario.map.id;
    world.map_hash = scenario.map.hash;
    world.rivers = scenario.map.rivers;
    world.map_w = scenario.map.width;
    world.map_h = scenario.map.height;
    world.elevation = scenario.map.elevation;
    world.province = scenario.map.province_cells;
    // v1.42: bake river channels into the terrain height and colour data. The
    // map file supplies river polylines; we smooth them and precompute a
    // per-vertex channel depth (0 outside, 1 at the centre). No separate river
    // geometry is drawn on the map.
    {
        const int stride = world.map_w + 1;
        world.river_depth.assign(static_cast<std::size_t>(stride) * static_cast<std::size_t>(world.map_h + 1), 0.0f);
        std::vector<std::vector<std::pair<float, float>>> smooth_rivers;
        for (const RiverDef& river : world.rivers) {
            if (river.points.size() < 2) {
                continue;
            }
            std::vector<std::pair<float, float>> samples;
            const std::size_t n = river.points.size();
            for (std::size_t i = 0; i + 1 < n; ++i) {
                const auto p0 = river.points[i == 0 ? 0 : i - 1];
                const auto p1 = river.points[i];
                const auto p2 = river.points[i + 1];
                const auto p3 = river.points[i + 2 < n ? i + 2 : n - 1];
                constexpr int kSteps = 10;
                for (int k = 0; k < kSteps; ++k) {
                    const float t = static_cast<float>(k) / static_cast<float>(kSteps);
                    const float t2 = t * t;
                    const float t3 = t2 * t;
                    const float x = 0.5f * ((2.0f * p1.first) + (-p0.first + p2.first) * t +
                                            (2.0f * p0.first - 5.0f * p1.first + 4.0f * p2.first - p3.first) * t2 +
                                            (-p0.first + 3.0f * p1.first - 3.0f * p2.first + p3.first) * t3);
                    const float y = 0.5f * ((2.0f * p1.second) + (-p0.second + p2.second) * t +
                                            (2.0f * p0.second - 5.0f * p1.second + 4.0f * p2.second - p3.second) * t2 +
                                            (-p0.second + 3.0f * p1.second - 3.0f * p2.second + p3.second) * t3);
                    samples.emplace_back(x, y);
                }
            }
            samples.push_back(river.points.back());
            smooth_rivers.push_back(std::move(samples));
        }
        constexpr float kHalfWidth = 1.35f;
        for (int gz = 0; gz <= world.map_h; ++gz) {
            for (int gx = 0; gx <= world.map_w; ++gx) {
                float best = 1.0e9f;
                for (const auto& samples : smooth_rivers) {
                    for (std::size_t i = 0; i + 1 < samples.size(); ++i) {
                        const float ax = samples[i].first;
                        const float az = samples[i].second;
                        const float bx = samples[i + 1].first;
                        const float bz = samples[i + 1].second;
                        const float dx = bx - ax;
                        const float dz = bz - az;
                        const float denom = dx * dx + dz * dz;
                        float t = denom > 0.000001f
                                      ? ((static_cast<float>(gx) - ax) * dx + (static_cast<float>(gz) - az) * dz) / denom
                                      : 0.0f;
                        t = std::clamp(t, 0.0f, 1.0f);
                        const float px = ax + dx * t;
                        const float pz = az + dz * t;
                        const float ddx = static_cast<float>(gx) - px;
                        const float ddz = static_cast<float>(gz) - pz;
                        best = std::min(best, ddx * ddx + ddz * ddz);
                    }
                }
                float depth = 0.0f;
                if (best < kHalfWidth * kHalfWidth) {
                    const float t = 1.0f - std::sqrt(best) / kHalfWidth;
                    depth = t * t * (3.0f - 2.0f * t);
                }
                world.river_depth[static_cast<std::size_t>(gz * stride + gx)] = depth;
            }
        }
    }

    world.provinces.resize(scenario.provinces.size());
    for (int i = 0; i < static_cast<int>(scenario.provinces.size()); ++i) {
        const ProvinceDef& definition = scenario.provinces[static_cast<std::size_t>(i)];
        Province& province = world.provinces[static_cast<std::size_t>(i)];
        province.id = i;
        province.owner = definition.owner;
        province.name = definition.name;
        province.settlement = definition.settlement;
        province.seed = cell_center(world, definition.seed_x, definition.seed_y);
        province.income = definition.income;
        province.garrison = definition.garrison;
        province.river = definition.river;
        province.market = 0;
        province.walls = 0;
        province.barracks = 0;
        province.extra_buildings.assign(world.building_defs.size() > 3 ? world.building_defs.size() - 3 : 0, 0);
        for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
            const int level = type < static_cast<int>(definition.buildings.size()) ? definition.buildings[static_cast<std::size_t>(type)] : 0;
            set_building_level(world, province, type, level);
        }
        province.capital = false;
    }
    for (Province& province : world.provinces) {
        province.seed = find_settlement_spot(world, province.id, province.seed);
    }
    for (int i = 0; i < static_cast<int>(scenario.powers.size()); ++i) {
        world.provinces[static_cast<std::size_t>(scenario.powers[static_cast<std::size_t>(i)].capital_province)].capital = true;
    }

    for (int i = 0; i < static_cast<int>(scenario.powers.size()); ++i) {
        const PowerDef& power = scenario.powers[static_cast<std::size_t>(i)];
        Faction faction;
        faction.name = power.name;
        faction.army_name = power.army_name;
        faction.color = power.color;
        faction.treasury = scenario.starting_treasury;
        faction.capital_province = power.capital_province;
        world.factions.push_back(std::move(faction));
    }

    // Land-border adjacency. Two provinces are neighbours when their cells
    // share an edge, mirroring the way armies can march across the 3D map.
    world.adjacency.assign(static_cast<int>(world.provinces.size()), {});
    for (int cz = 0; cz < world.map_h; ++cz) {
        for (int cx = 0; cx < world.map_w; ++cx) {
            const int here = world.province[static_cast<std::size_t>(cz * world.map_w + cx)];
            if (here < 0) {
                continue;
            }
            if (cx + 1 < world.map_w) {
                const int other = world.province[static_cast<std::size_t>(cz * world.map_w + cx + 1)];
                if (other >= 0 && other != here) {
                    world.adjacency[static_cast<std::size_t>(here)].push_back(other);
                    world.adjacency[static_cast<std::size_t>(other)].push_back(here);
                }
            }
            if (cz + 1 < world.map_h) {
                const int other = world.province[static_cast<std::size_t>((cz + 1) * world.map_w + cx)];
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

    seed_characters(world, scenario);
    for (int i = 0; i < static_cast<int>(scenario.powers.size()); ++i) {
        const PowerDef& power = scenario.powers[static_cast<std::size_t>(i)];
        const int capital_id = power.capital_province;
        Province& capital = world.provinces[static_cast<std::size_t>(capital_id)];
        Army army;
        army.faction = i;
        army.province = capital.id;
        army.name = power.army_name;
        army.strength = power.starting_strength;
        army.companies = default_composition(army.strength, world.company_defs);
        army.moves_left = 1;
        army.movement = kArmyMovementPoints;
        int start_x = settlement_tile_x(world, capital.id);
        int start_z = settlement_tile_z(world, capital.id);
        find_free_tile_in_province(world, capital.id, start_x, start_z);
        place_army_on_tile(world, army, start_x, start_z);
        assign_general(world, army);
        world.armies.push_back(std::move(army));
    }

    world.player_faction = (player_faction >= 0 && player_faction < static_cast<int>(world.factions.size()))
                               ? player_faction : 0;
    world.campaign_id = scenario.id;
    world.turn = 1;
    world.season = scenario.season;
    world.year = scenario.year;
    world.result = GameResult::Ongoing;
    world.explored.assign(static_cast<std::size_t>(world.map_w * world.map_h), 0);
    refresh_explored(world);
    return world;
}

World make_world(int player_faction) {
    return make_world(player_faction, default_scenario());
}

float river_depth_at(const World& world, float x, float z) {
    if (world.river_depth.empty() || world.map_w <= 0 || world.map_h <= 0) {
        return 0.0f;
    }
    float fx = x + world.map_w * 0.5f;
    float fz = z + world.map_h * 0.5f;
    fx = std::clamp(fx, 0.0f, static_cast<float>(world.map_w));
    fz = std::clamp(fz, 0.0f, static_cast<float>(world.map_h));
    const int ix = std::min(static_cast<int>(fx), world.map_w - 1);
    const int iz = std::min(static_cast<int>(fz), world.map_h - 1);
    const float tx = fx - static_cast<float>(ix);
    const float tz = fz - static_cast<float>(iz);
    const int stride = world.map_w + 1;
    const auto at = [&](int gx, int gz) {
        return world.river_depth[static_cast<std::size_t>(gz * stride + gx)];
    };
    const float a = at(ix, iz);
    const float b = at(ix + 1, iz);
    const float c = at(ix, iz + 1);
    const float d = at(ix + 1, iz + 1);
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * tz;
}

float terrain_height_at(const World& world, float x, float z) {
    const float elevation = sample_elevation(world, x, z);
    const float base = std::max(0.0f, elevation - kSeaLevel) * kHeightScale;
    const float carved = base - river_depth_at(world, x, z) * 0.62f;
    return std::max(0.04f, carved);
}

int province_at(const World& world, float x, float z) {
    const int cx = static_cast<int>(std::floor(x + (world.map_w * 0.5f)));
    const int cz = static_cast<int>(std::floor(z + (world.map_h * 0.5f)));
    if (cx < 0 || cz < 0 || cx >= world.map_w || cz >= world.map_h) {
        return -1;
    }
    return world.province[static_cast<std::size_t>(cz * world.map_w + cx)];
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

const Character* character_by_id(const World& world, int id) {
    if (id < 0) {
        return nullptr;
    }
    for (const Character& character : world.characters) {
        if (character.id == id) {
            return &character;
        }
    }
    return nullptr;
}

Character* character_by_id(World& world, int id) {
    if (id < 0) {
        return nullptr;
    }
    for (Character& character : world.characters) {
        if (character.id == id) {
            return &character;
        }
    }
    return nullptr;
}

int character_age(const World& world, const Character& character) {
    return std::max(0, world.year - character.birth_year);
}

const Character* army_general_character(const World& world, const Army& army) {
    if (const Character* character = character_by_id(world, army.general_id)) {
        return character;
    }
    for (const Character& character : world.characters) {
        if (character.faction == army.faction && character.name == army.general) {
            return &character;
        }
    }
    return nullptr;
}

CharacterBonus character_bonus(const World& world, const Army& army) {
    return character_bonus_impl(world, army);
}

int effective_command(const World& world, const Army& army) {
    return std::clamp(army.command + character_bonus_impl(world, army).command, 0, 5);
}

int battle_morale_bonus(const World& world, const Army& army) {
    return character_bonus_impl(world, army).morale;
}

const char* company_name(int type) {
    static const char* names[4] = {"Pikes", "Swords", "Crossbows", "Cavalry"};
    return (type >= 0 && type < 4) ? names[type] : "Companies";
}

const char* company_name(const World& world, int type) {
    return (type >= 0 && type < static_cast<int>(world.company_defs.size()))
               ? world.company_defs[static_cast<std::size_t>(type)].name.c_str()
               : "Companies";
}

int recruit_cost(int type) {
    static const int costs[4] = {8, 9, 9, 12};
    return (type >= 0 && type < 4) ? costs[type] : 0;
}

int recruit_cost(const World& world, int type) {
    return (type >= 0 && type < static_cast<int>(world.company_defs.size()))
               ? world.company_defs[static_cast<std::size_t>(type)].recruit_cost
               : 0;
}

int company_battle_type(const World& world, int type) {
    if (type < 0 || type >= static_cast<int>(world.company_defs.size())) {
        return 1;
    }
    const std::string& battle_type = world.company_defs[static_cast<std::size_t>(type)].battle_type;
    if (battle_type == "pikes") {
        return 0;
    }
    if (battle_type == "crossbows") {
        return 2;
    }
    if (battle_type == "cavalry") {
        return 3;
    }
    return 1;
}

std::vector<int> default_composition(int strength, const std::vector<CompanyDef>& defs) {
    const int total = std::clamp(strength, 0, kMaxArmyStrength);
    const int count = static_cast<int>(defs.size());
    std::vector<int> counts(static_cast<std::size_t>(std::max(0, count)), 0);
    if (total <= 0 || count <= 0) {
        return counts;
    }
    // Every full-strength field army starts with at least one company of each
    // arm; smaller remnants are distributed proportionally by data shares.
    const int base = count > 0 && total >= count ? 1 : 0;
    for (int& value : counts) {
        value = base;
    }
    int remaining = total - base * count;
    std::vector<float> shares(static_cast<std::size_t>(count), 0.0f);
    float share_sum = 0.0f;
    for (int i = 0; i < count; ++i) {
        shares[static_cast<std::size_t>(i)] = std::max(0.0f, defs[static_cast<std::size_t>(i)].default_share);
        share_sum += shares[static_cast<std::size_t>(i)];
    }
    if (share_sum <= 0.0f) {
        for (int i = 0; i < count; ++i) {
            shares[static_cast<std::size_t>(i)] = 1.0f;
        }
        share_sum = static_cast<float>(count);
    }
    std::vector<float> fractional(static_cast<std::size_t>(count), 0.0f);
    int allocated = 0;
    for (int i = 0; i < count; ++i) {
        const float raw = static_cast<float>(remaining) * shares[static_cast<std::size_t>(i)] / share_sum;
        const int whole = static_cast<int>(raw);
        counts[static_cast<std::size_t>(i)] += whole;
        fractional[static_cast<std::size_t>(i)] = raw - static_cast<float>(whole);
        allocated += whole;
    }
    while (allocated < remaining) {
        int best = 0;
        for (int i = 1; i < count; ++i) {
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

std::vector<int> default_composition(int strength) {
    return default_composition(strength, default_company_defs());
}

int building_max_level(const World& world, int type) {
    if (type < 0 || type >= static_cast<int>(world.building_defs.size())) {
        return 0;
    }
    return static_cast<int>(world.building_defs[static_cast<std::size_t>(type)].costs.size());
}

int building_level(const World& world, const Province& province, int type) {
    if (type < 0 || type >= static_cast<int>(world.building_defs.size())) {
        return 0;
    }
    int level = 0;
    if (type == kBuildingMarket) {
        level = province.market;
    } else if (type == kBuildingWalls) {
        level = province.walls;
    } else if (type == kBuildingBarracks) {
        level = province.barracks;
    } else {
        const std::size_t extra = static_cast<std::size_t>(type - 3);
        level = extra < province.extra_buildings.size() ? province.extra_buildings[extra] : 0;
    }
    return std::clamp(level, 0, building_max_level(world, type));
}

void set_building_level(World& world, Province& province, int type, int level) {
    if (type < 0 || type >= static_cast<int>(world.building_defs.size())) {
        return;
    }
    const int clamped = std::clamp(level, 0, building_max_level(world, type));
    if (type == kBuildingMarket) {
        province.market = clamped;
    } else if (type == kBuildingWalls) {
        province.walls = clamped;
    } else if (type == kBuildingBarracks) {
        province.barracks = clamped;
    } else {
        const std::size_t extra = static_cast<std::size_t>(type - 3);
        if (province.extra_buildings.size() < extra + 1) {
            province.extra_buildings.resize(extra + 1, 0);
        }
        province.extra_buildings[extra] = clamped;
    }
}

int province_income(const World& world, int province) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return 0;
    }
    const Province& p = world.provinces[static_cast<std::size_t>(province)];
    int income = p.income;
    for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
        income += building_level(world, p, type) * world.building_defs[static_cast<std::size_t>(type)].income_per_level;
    }
    return income;
}

int walls_bonus(const World& world, const Province& province) {
    int bonus = 0;
    for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
        bonus += building_level(world, province, type) *
                 world.building_defs[static_cast<std::size_t>(type)].defence_per_level;
    }
    return bonus;
}

int fortification_level(const World& world, const Province& province) {
    int level = 0;
    for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
        level += building_level(world, province, type) *
                 world.building_defs[static_cast<std::size_t>(type)].fortification_per_level;
    }
    return level;
}

bool reduce_fortification(World& world, Province& province) {
    int best_type = -1;
    int best_level = 0;
    for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
        if (world.building_defs[static_cast<std::size_t>(type)].fortification_per_level <= 0) {
            continue;
        }
        const int level = building_level(world, province, type);
        if (level > best_level) {
            best_level = level;
            best_type = type;
        }
    }
    if (best_type < 0) {
        return false;
    }
    set_building_level(world, province, best_type, best_level - 1);
    return true;
}

const char* building_name(const World& world, int type) {
    return (type >= 0 && type < static_cast<int>(world.building_defs.size()))
               ? world.building_defs[static_cast<std::size_t>(type)].name.c_str()
               : "Building";
}

int building_cost(const World& world, int type, int target_level) {
    if (type < 0 || type >= static_cast<int>(world.building_defs.size()) || target_level < 1 ||
        target_level > building_max_level(world, type)) {
        return 0;
    }
    return world.building_defs[static_cast<std::size_t>(type)].costs[static_cast<std::size_t>(target_level - 1)];
}

int building_turns(const World& world, int type, int target_level) {
    if (type < 0 || type >= static_cast<int>(world.building_defs.size()) || target_level < 1 ||
        target_level > building_max_level(world, type)) {
        return 0;
    }
    return world.building_defs[static_cast<std::size_t>(type)].turns[static_cast<std::size_t>(target_level - 1)];
}

int recruit_cost_at(const World& world, int province, int type) {
    int cost = recruit_cost(world, type);
    if (cost == 0 || province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return cost;
    }
    const Province& p = world.provinces[static_cast<std::size_t>(province)];
    int discount = 0;
    for (int building = 0; building < static_cast<int>(world.building_defs.size()); ++building) {
        const BuildingDef& def = world.building_defs[static_cast<std::size_t>(building)];
        discount += std::max(0, building_level(world, p, building) - 1) * def.recruitment_discount_per_level;
    }
    return std::max(4, cost - discount);
}

bool can_start_build(const World& world, int province, int faction, int type) {
    if (world.result != GameResult::Ongoing || type < 0 || type >= static_cast<int>(world.building_defs.size()) || province < 0 ||
        province >= static_cast<int>(world.provinces.size()) || faction < 0 ||
        faction >= static_cast<int>(world.factions.size())) {
        return false;
    }
    const Province& p = world.provinces[static_cast<std::size_t>(province)];
    if (p.owner != faction || p.build_type >= 0) {
        return false;
    }
    const int level = building_level(world, p, type);
    if (level >= building_max_level(world, type)) {
        return false;
    }
    return world.factions[static_cast<std::size_t>(faction)].treasury >= building_cost(world, type, level + 1);
}

std::string start_build(World& world, int province, int faction, int type) {
    if (world.result != GameResult::Ongoing) {
        return "The campaign is over.";
    }
    if (faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return "There is no such power.";
    }
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return "There is no such province.";
    }
    if (type < 0 || type >= static_cast<int>(world.building_defs.size())) {
        return "There is no such building.";
    }
    Province& p = world.provinces[static_cast<std::size_t>(province)];
    Faction& f = world.factions[static_cast<std::size_t>(faction)];
    if (p.owner != faction) {
        return "That province is not ours.";
    }
    if (p.build_type >= 0) {
        return p.settlement + " is already building " + building_name(world, p.build_type) + " " +
               std::to_string(p.build_target) + ".";
    }
    const int level = building_level(world, p, type);
    if (level >= building_max_level(world, type)) {
        return std::string(building_name(world, type)) + " is already at maximum level.";
    }
    const int target = level + 1;
    const int cost = building_cost(world, type, target);
    if (f.treasury < cost) {
        return "Not enough gold.";
    }
    f.treasury -= cost;
    p.build_type = type;
    p.build_target = target;
    p.build_turns = building_turns(world, type, target);
    return f.name + " started " + building_name(world, type) + " " + std::to_string(target) + " in " + p.settlement + ".";
}

void advance_construction(World& world) {
    for (Province& p : world.provinces) {
        if (p.build_type < 0) {
            continue;
        }
        p.build_turns -= 1;
        if (p.build_turns > 0) {
            continue;
        }
        const int type = p.build_type;
        const int level = p.build_target;
        set_building_level(world, p, type, level);
        p.build_type = -1;
        p.build_target = 0;
        p.build_turns = 0;
        world.last_events.push_back(p.settlement + " completed " + building_name(world, type) + " " +
                                    std::to_string(level) + ".");
    }
    refresh_faction_totals(world);
}

bool recruitment_enabled_at(const World& world, int province, int faction) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size()) ||
        faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return false;
    }
    const Faction& f = world.factions[static_cast<std::size_t>(faction)];
    if (province == f.capital_province) {
        return true;
    }
    const Province& p = world.provinces[static_cast<std::size_t>(province)];
    for (int building = 0; building < static_cast<int>(world.building_defs.size()); ++building) {
        const int unlock = world.building_defs[static_cast<std::size_t>(building)].recruitment_unlock_level;
        if (unlock > 0 && building_level(world, p, building) >= unlock) {
            return true;
        }
    }
    return false;
}

std::string recruit_company(World& world, int faction, int type) {
    if (faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return "There is no such power.";
    }
    return recruit_company_at(world, world.factions[static_cast<std::size_t>(faction)].capital_province, faction, type, -1);
}

std::string recruit_company_at(World& world, int province, int faction, int type, int army_index) {
    if (world.result != GameResult::Ongoing) {
        return "The campaign is over.";
    }
    if (faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return "There is no such power.";
    }
    if (type < 0 || type >= static_cast<int>(world.company_defs.size())) {
        return "There is no such company.";
    }
    if (faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return "There is no such power.";
    }
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return "There is no such province.";
    }
    if (type < 0 || type >= static_cast<int>(world.company_defs.size())) {
        return "There is no such company.";
    }
    Faction& f = world.factions[static_cast<std::size_t>(faction)];
    Province& p = world.provinces[static_cast<std::size_t>(province)];
    if (p.owner != faction) {
        return "That province is not ours.";
    }
    if (!recruitment_enabled_at(world, province, faction)) {
        return "Recruitment needs a building that enables it outside the capital.";
    }
    int target_army = army_index;
    if (target_army < 0 || target_army >= static_cast<int>(world.armies.size()) ||
        world.armies[static_cast<std::size_t>(target_army)].faction != faction ||
        world.armies[static_cast<std::size_t>(target_army)].province != province ||
        world.armies[static_cast<std::size_t>(target_army)].strength <= 0) {
        target_army = find_army_in_province(world, province, faction);
    }
    if (target_army < 0) {
        return "No army is here to receive recruits.";
    }
    Army& army = world.armies[static_cast<std::size_t>(target_army)];
    if (army.strength >= kMaxArmyStrength) {
        return "That army is at full strength.";
    }
    const int cost = recruit_cost_at(world, province, type);
    if (f.treasury < cost) {
        return "Not enough gold.";
    }
    f.treasury -= cost;
    army.companies[static_cast<std::size_t>(type)] += 1;
    army.strength += 1;
    return f.name + " recruited " + company_name(world, type) + " at " + p.name + ".";
}

std::string retrain_army(World& world, int province, int faction, int army_index) {
    if (world.result != GameResult::Ongoing) {
        return "The campaign is over.";
    }
    if (faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return "There is no such power.";
    }
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return "There is no such province.";
    }
    if (army_index < 0 || army_index >= static_cast<int>(world.armies.size()) ||
        world.armies[static_cast<std::size_t>(army_index)].faction != faction ||
        world.armies[static_cast<std::size_t>(army_index)].province != province ||
        world.armies[static_cast<std::size_t>(army_index)].strength <= 0) {
        return "There is no army here to retrain.";
    }
    const Province& p = world.provinces[static_cast<std::size_t>(province)];
    if (p.owner != faction) {
        return "That province is not ours.";
    }
    if (!recruitment_enabled_at(world, province, faction)) {
        return "Retraining needs a building that enables recruitment outside the capital.";
    }
    Army& army = world.armies[static_cast<std::size_t>(army_index)];
    const std::vector<int> target = default_composition(army.strength, world.company_defs);
    if (army.companies == target) {
        return army.name + " is already drilled to the standard companies.";
    }
    Faction& f = world.factions[static_cast<std::size_t>(faction)];
    if (f.treasury < kRetrainCost) {
        return "Not enough gold to retrain.";
    }
    f.treasury -= kRetrainCost;
    army.companies = target;
    return army.name + " retrained to the standard companies for " + std::to_string(kRetrainCost) + " gold.";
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
    return strength + walls_bonus(world, target) + river_defence_bonus(world, province);
}

std::vector<float> campaign_battle_site(const World& world, int province) {
    std::vector<float> heights(static_cast<std::size_t>((kBattlefieldCells + 1) * (kBattlefieldCells + 1)), 1.0f);
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return heights;
    }
    const Province& target = world.provinces[static_cast<std::size_t>(province)];
    const float center_x = target.seed.x;
    const float center_z = target.seed.z;
    const float span = 19.0f;
    float low = 1.0e9f;
    float high = -1.0e9f;
    for (int iz = 0; iz <= kBattlefieldCells; ++iz) {
        for (int ix = 0; ix <= kBattlefieldCells; ++ix) {
            const float nx = static_cast<float>(ix) / static_cast<float>(kBattlefieldCells) * 2.0f - 1.0f;
            const float nz = static_cast<float>(iz) / static_cast<float>(kBattlefieldCells) * 2.0f - 1.0f;
            float x = center_x + nx * span;
            float z = center_z + nz * span;
            // Keep the site on the target province's own land: shrink a sample
            // that falls in the sea or a neighbour back toward the settlement.
            int guard = 0;
            while (province_at(world, x, z) != province && guard < 24) {
                x = center_x + (x - center_x) * 0.84f;
                z = center_z + (z - center_z) * 0.84f;
                ++guard;
            }
            const float h = terrain_height_at(world, x, z);
            heights[static_cast<std::size_t>(iz * (kBattlefieldCells + 1) + ix)] = h;
            low = std::min(low, h);
            high = std::max(high, h);
        }
    }
    const float range = high - low;
    for (float& h : heights) {
        const float normalized = range > 0.15f ? (h - low) / range : 0.5f;
        h = 1.15f + normalized * 1.95f;
    }
    return heights;
}

std::vector<float> campaign_battle_site_tile(const World& world, int tile_x, int tile_z) {
    std::vector<float> heights(static_cast<std::size_t>((kBattlefieldCells + 1) * (kBattlefieldCells + 1)), 1.15f);
    const int province = province_at_tile(world, tile_x, tile_z);
    if (province < 0) {
        return heights;
    }
    const MapPos center = tile_center(world, tile_x, tile_z);
    const float span = 10.0f;
    float low = 1.0e9f;
    float high = -1.0e9f;
    for (int iz = 0; iz <= kBattlefieldCells; ++iz) {
        for (int ix = 0; ix <= kBattlefieldCells; ++ix) {
            const float nx = static_cast<float>(ix) / static_cast<float>(kBattlefieldCells) * 2.0f - 1.0f;
            const float nz = static_cast<float>(iz) / static_cast<float>(kBattlefieldCells) * 2.0f - 1.0f;
            float x = center.x + nx * span;
            float z = center.z + nz * span;
            int guard = 0;
            while (province_at(world, x, z) != province && guard < 24) {
                x = center.x + (x - center.x) * 0.84f;
                z = center.z + (z - center.z) * 0.84f;
                ++guard;
            }
            const float h = terrain_height_at(world, x, z);
            heights[static_cast<std::size_t>(iz * (kBattlefieldCells + 1) + ix)] = h;
            low = std::min(low, h);
            high = std::max(high, h);
        }
    }
    const float range = high - low;
    for (float& h : heights) {
        const float normalized = range > 0.15f ? (h - low) / range : 0.5f;
        h = 1.15f + normalized * 1.95f;
    }
    return heights;
}

int river_defence_bonus(const World& world, int province) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return 0;
    }
    return world.provinces[static_cast<std::size_t>(province)].river.empty() ? 0 : 1;
}

int river_morale_bonus(const World& world, int province) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return 0;
    }
    return world.provinces[static_cast<std::size_t>(province)].river.empty() ? 0 : 4;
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
    // Reinforce a non-full army in the capital province if there is one;
    // only raising a new army needs the field-army limit.
    for (const Army& army : world.armies) {
        if (army.faction == faction && army.province == capital.id && army.strength > 0 &&
            army.strength < kMaxArmyStrength) {
            return true;
        }
    }
    if (living_armies(world, faction) >= kMaxArmies) {
        return false;
    }
    int free_x = 0;
    int free_z = 0;
    return find_free_tile_in_province(world, capital.id, free_x, free_z);
}

std::string muster_army(World& world, int faction) {
    if (!can_muster(world, faction)) {
        return "Muster is not available.";
    }
    Faction& f = world.factions[static_cast<std::size_t>(faction)];
    const Province& capital = world.provinces[static_cast<std::size_t>(f.capital_province)];
    for (Army& army : world.armies) {
        if (army.faction == faction && army.province == capital.id && army.strength > 0 &&
            army.strength < kMaxArmyStrength) {
            f.treasury -= kMusterCost;
            const int added = std::min(kMusterGain, kMaxArmyStrength - army.strength);
            const std::vector<int> extra = default_composition(added, world.company_defs);
            if (army.companies.size() < extra.size()) {
                army.companies.resize(extra.size(), 0);
            }
            for (std::size_t i = 0; i < extra.size(); ++i) {
                army.companies[i] += extra[i];
            }
            army.strength += added;
            evaluate_result(world);
            return f.name + " mustered reinforcements at " + capital.name + ".";
        }
    }
    int free_x = 0;
    int free_z = 0;
    if (!find_free_tile_in_province(world, capital.id, free_x, free_z)) {
        return "Muster is not available.";
    }
    Army army;
    army.faction = faction;
    army.name = next_army_name(world, faction);
    army.strength = kMusterGain;
    army.companies = default_composition(kMusterGain, world.company_defs);
    army.moves_left = 0;
    army.movement = 0;
    place_army_on_tile(world, army, free_x, free_z);
    assign_general(world, army);
    f.treasury -= kMusterCost;
    world.armies.push_back(std::move(army));
    evaluate_result(world);
    return f.name + " raised a new army at " + capital.name + ".";
}

namespace {

// Keep a company roster proportional when an army loses men. The new counts
// always sum to new_strength so the roster and strength stay in step.
void settle_companies(const World& world, Army& army, int new_strength) {
    new_strength = std::clamp(new_strength, 0, kMaxArmyStrength);
    if (new_strength <= 0) {
        army.companies.assign(world.company_defs.size(), 0);
        army.strength = 0;
        return;
    }
    int total = 0;
    for (int count : army.companies) {
        total += std::max(0, count);
    }
    if (total <= 0) {
        army.companies = default_composition(new_strength, world.company_defs);
        army.strength = new_strength;
        return;
    }
    const int company_count = static_cast<int>(world.company_defs.size());
    std::vector<int> next(static_cast<std::size_t>(company_count), 0);
    std::vector<float> fractional(static_cast<std::size_t>(company_count), 0.0f);
    int assigned = 0;
    for (int i = 0; i < company_count; ++i) {
        const float raw = static_cast<float>(std::max(0, army.companies[static_cast<std::size_t>(i)])) *
                          static_cast<float>(new_strength) / static_cast<float>(total);
        next[static_cast<std::size_t>(i)] = static_cast<int>(raw);
        fractional[static_cast<std::size_t>(i)] = raw - static_cast<float>(next[static_cast<std::size_t>(i)]);
        assigned += next[static_cast<std::size_t>(i)];
    }
    while (assigned < new_strength) {
        int best = 0;
        for (int i = 1; i < company_count; ++i) {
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
        for (int i = 1; i < company_count; ++i) {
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
        defender_index >= 0 ? effective_command(world, world.armies[static_cast<std::size_t>(defender_index)]) : 0;

    const float attack_roll = action_roll(world, attacker.faction * 7 + target_province, attacker_strength, 0xA11CEu);
    const float defense_roll = action_roll(world, target_province * 5 + old_owner, defender_strength, 0xBEEFu);
    const float loss_roll = action_roll(world, attacker.faction * 3 + target_province, old_owner, 0xC0FFEEu);
    // A good general is a modest but real advantage in the campaign's
    // deterministic auto-resolve: +2.5% per command point (0-5).
    const float attack_value = static_cast<float>(attacker_strength) * (0.80f + 0.40f * attack_roll) *
                               (1.0f + 0.025f * static_cast<float>(std::clamp(effective_command(world, attacker), 0, 5)));
    const float defense_value = static_cast<float>(defender_strength) * (0.82f + 0.40f * defense_roll) *
                                (1.0f + 0.025f * static_cast<float>(std::clamp(defender_command, 0, 5)));

    if (attack_value > defense_value) {
        const int maximum_loss = std::max(1, attacker_strength - 1);
        const int attacker_losses = std::clamp(
            static_cast<int>(std::lround(static_cast<float>(defender_strength) * (0.30f + 0.20f * loss_roll))),
            1, maximum_loss);
        settle_companies(world, attacker, attacker_strength - attacker_losses);
        if (defender_index >= 0) {
            settle_companies(world, world.armies[static_cast<std::size_t>(defender_index)], 0);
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
    settle_companies(world, attacker, attacker_strength - attacker_losses);
    if (defender_index >= 0) {
        settle_companies(world, world.armies[static_cast<std::size_t>(defender_index)], new_defender_strength);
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

    // Any move or assault ends a siege investment.
    army.siege_target = -1;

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

int defense_strength_at_tile(const World& world, int province, int tile_x, int tile_z) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return 0;
    }
    const Province& target = world.provinces[static_cast<std::size_t>(province)];
    int strength = target.garrison;
    const int defender = army_at_tile(world, tile_x, tile_z);
    if (defender >= 0 && world.armies[static_cast<std::size_t>(defender)].faction == target.owner) {
        strength += world.armies[static_cast<std::size_t>(defender)].strength;
    }
    return strength + walls_bonus(world, target) + river_defence_bonus(world, province);
}

bool army_adjacent_to_settlement(const World& world, const Army& army, int province) {
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return false;
    }
    const int sx = settlement_tile_x(world, province);
    const int sz = settlement_tile_z(world, province);
    return std::abs(army.tile_x - sx) + std::abs(army.tile_z - sz) == 1;
}

std::vector<std::pair<int, int>> tile_path(const World& world, int from_x, int from_z, int to_x, int to_z,
                                          int max_steps, int ignore_army) {
    std::vector<std::pair<int, int>> other;
    if (!tile_is_land(world, from_x, from_z) || !tile_is_land(world, to_x, to_z) || max_steps < 0) {
        return other;
    }
    other.push_back({from_x, from_z});
    if (from_x == to_x && from_z == to_z) {
        return other;
    }
    if (max_steps == 0) {
        return {};
    }
    const int cells = world.map_w * world.map_h;
    std::vector<int> parent(static_cast<std::size_t>(cells), -1);
    std::vector<int> distance(static_cast<std::size_t>(cells), -1);
    std::vector<int> queue;
    queue.reserve(static_cast<std::size_t>(cells));
    const int start = from_z * world.map_w + from_x;
    const int goal = to_z * world.map_w + to_x;
    parent[static_cast<std::size_t>(start)] = start;
    distance[static_cast<std::size_t>(start)] = 0;
    queue.push_back(start);
    const int dx[4] = {1, -1, 0, 0};
    const int dz[4] = {0, 0, 1, -1};
    std::size_t head = 0;
    bool found = false;
    while (head < queue.size()) {
        const int current = queue[head++];
        if (current == goal) {
            found = true;
            break;
        }
        const int cx = current % world.map_w;
        const int cz = current / world.map_w;
        if (distance[static_cast<std::size_t>(current)] >= max_steps) {
            continue;
        }
        for (int d = 0; d < 4; ++d) {
            const int nx = cx + dx[d];
            const int nz = cz + dz[d];
            if (!tile_is_land(world, nx, nz)) {
                continue;
            }
            const int next = nz * world.map_w + nx;
            if (parent[static_cast<std::size_t>(next)] != -1) {
                continue;
            }
            if (next != goal && army_at_tile(world, nx, nz, ignore_army) >= 0) {
                continue;
            }
            // Do not route a march through an enemy settlement tile: entering
            // it is an attack, not a free step. The destination itself may be
            // an enemy settlement (that is how a province attack is ordered).
            if (next != goal && ignore_army >= 0 && ignore_army < static_cast<int>(world.armies.size())) {
                const int mover_faction = world.armies[static_cast<std::size_t>(ignore_army)].faction;
                const int next_province = province_at_tile(world, nx, nz);
                if (next_province >= 0 && nx == settlement_tile_x(world, next_province) &&
                    nz == settlement_tile_z(world, next_province) &&
                    world.provinces[static_cast<std::size_t>(next_province)].owner != mover_faction) {
                    continue;
                }
            }
            parent[static_cast<std::size_t>(next)] = current;
            distance[static_cast<std::size_t>(next)] = distance[static_cast<std::size_t>(current)] + 1;
            queue.push_back(next);
        }
    }
    if (!found) {
        return {};
    }
    std::vector<std::pair<int, int>> path;
    int current = goal;
    while (current != start) {
        path.push_back({current % world.map_w, current / world.map_w});
        current = parent[static_cast<std::size_t>(current)];
    }
    path.push_back({from_x, from_z});
    std::reverse(path.begin(), path.end());
    return path;
}

std::string order_army_move_to_tile(World& world, int army_index, int target_x, int target_z) {
    if (world.result != GameResult::Ongoing) {
        return "The campaign is over.";
    }
    if (army_index < 0 || army_index >= static_cast<int>(world.armies.size())) {
        return "There is no such army.";
    }
    if (!tile_is_land(world, target_x, target_z)) {
        return "Armies can only march on land tiles.";
    }
    Army& army = world.armies[static_cast<std::size_t>(army_index)];
    if (army.strength <= 0) {
        return "That army is gone.";
    }
    if (army.tile_x == target_x && army.tile_z == target_z) {
        return "The army is already there.";
    }
    if (army.movement <= 0) {
        return "That army has no movement left this season.";
    }
    std::vector<std::pair<int, int>> path =
        tile_path(world, army.tile_x, army.tile_z, target_x, target_z, army.movement, army_index);
    const int target_province = province_at_tile(world, target_x, target_z);
    // v1.41: an army can always march to a neighbouring region, even from a
    // field tile and even when the border tile is farther than its seasonal
    // movement allowance. The region move spends the rest of the season.
    bool region_move = false;
    if (path.empty() && target_province >= 0 && target_province != army.province &&
        are_adjacent(world, army.province, target_province)) {
        path = tile_path(world, army.tile_x, army.tile_z, target_x, target_z, world.map_w * world.map_h, army_index);
        region_move = !path.empty();
    }
    if (path.empty()) {
        return "That tile is out of reach this season.";
    }
    const int steps = static_cast<int>(path.size()) - 1;
    Province& target = world.provinces[static_cast<std::size_t>(target_province)];
    const bool enemy_settlement = target_x == settlement_tile_x(world, target_province) &&
                                  target_z == settlement_tile_z(world, target_province) &&
                                  target.owner != army.faction;
    army.siege_target = -1;
    if (enemy_settlement) {
        army.movement = 0;
        army.moves_left = 0;
        return resolve_province_attack_tile(world, army_index, target_province);
    }
    const int other = army_at_tile(world, target_x, target_z, army_index);
    if (other >= 0) {
        if (world.armies[static_cast<std::size_t>(other)].faction == army.faction) {
            return "Another army already holds that tile.";
        }
        army.movement = 0;
        army.moves_left = 0;
        return resolve_field_battle(world, army_index, other);
    }
    place_army_on_tile(world, army, target_x, target_z);
    army.movement = region_move ? 0 : std::max(0, army.movement - steps);
    army.moves_left = army.movement > 0 ? 1 : 0;
    refresh_explored(world);
    evaluate_result(world);
    return army.name + " marched to " + target.name + ".";
}

// Allocate a side's survivor total across its group by largest remainder,
// reserving one survivor for the primary when the side has any survivors.
// This preserves the old single-army minima and guarantees a winning primary
// (or a repulsed primary defender) is never rounded out of existence.
std::vector<int> allocate_group_survivors(const World& world, const std::vector<int>& group, int target_total,
                                          int primary_index) {
    std::vector<int> result(group.size(), 0);
    if (group.empty()) {
        return result;
    }
    int strength_total = 0;
    for (int index : group) {
        strength_total += std::max(0, world.armies[static_cast<std::size_t>(index)].strength);
    }
    target_total = std::clamp(target_total, 0, strength_total);
    if (target_total <= 0) {
        return result;
    }
    if (target_total >= strength_total) {
        for (std::size_t i = 0; i < group.size(); ++i) {
            result[i] = std::max(0, world.armies[static_cast<std::size_t>(group[i])].strength);
        }
        return result;
    }
    int primary_pos = -1;
    for (std::size_t i = 0; i < group.size(); ++i) {
        if (group[i] == primary_index) {
            primary_pos = static_cast<int>(i);
            break;
        }
    }
    int remaining = target_total;
    if (primary_pos >= 0) {
        const int primary_strength = std::max(0, world.armies[static_cast<std::size_t>(primary_index)].strength);
        if (primary_strength > 0) {
            result[static_cast<std::size_t>(primary_pos)] = 1;
            --remaining;
        }
    }
    std::vector<double> fractional(group.size(), 0.0);
    for (std::size_t i = 0; i < group.size(); ++i) {
        const int strength = std::max(0, world.armies[static_cast<std::size_t>(group[i])].strength);
        const int capacity = strength - result[i];
        if (capacity <= 0 || strength_total <= 0) {
            continue;
        }
        const double raw = static_cast<double>(remaining) * static_cast<double>(strength) /
                           static_cast<double>(strength_total);
        const int add = std::min(capacity, static_cast<int>(raw));
        result[i] += add;
        fractional[i] = raw - static_cast<double>(add);
        remaining -= add;
    }
    while (remaining > 0) {
        int best = -1;
        for (std::size_t i = 0; i < group.size(); ++i) {
            const int strength = std::max(0, world.armies[static_cast<std::size_t>(group[i])].strength);
            if (result[i] >= strength) {
                continue;
            }
            if (best < 0 || fractional[i] > fractional[static_cast<std::size_t>(best)]) {
                best = static_cast<int>(i);
            }
        }
        if (best < 0) {
            break;
        }
        result[static_cast<std::size_t>(best)] += 1;
        fractional[static_cast<std::size_t>(best)] = -1.0;
        --remaining;
    }
    return result;
}

void apply_group_survivors(World& world, const std::vector<int>& group, const std::vector<int>& targets) {
    for (std::size_t i = 0; i < group.size() && i < targets.size(); ++i) {
        Army& army = world.armies[static_cast<std::size_t>(group[i])];
        if (targets[i] != army.strength) {
            settle_companies(world, army, targets[i]);
        }
    }
}

std::string resolve_field_battle(World& world, int attacker_index, int defender_index) {
    if (attacker_index < 0 || attacker_index >= static_cast<int>(world.armies.size()) ||
        defender_index < 0 || defender_index >= static_cast<int>(world.armies.size()) || attacker_index == defender_index) {
        return "There is no such battle.";
    }
    Army& attacker = world.armies[static_cast<std::size_t>(attacker_index)];
    Army& defender = world.armies[static_cast<std::size_t>(defender_index)];
    if (attacker.strength <= 0 || defender.strength <= 0 || attacker.faction == defender.faction) {
        return "There is no such battle.";
    }
    const int province_id = defender.province;
    // v1.37: every living friendly army in the battle province supports the
    // field battle on both sides. The two named armies are the primaries: the
    // attacker primary moves to the defenders' tile on victory, supporting
    // armies stay where they are; losses scale the whole side.
    const std::vector<int> attacker_group = field_battle_group(world, attacker_index, province_id);
    const std::vector<int> defender_group = field_battle_group(world, defender_index, province_id);
    int attacker_strength = 0;
    int defender_strength = 0;
    int attacker_command = 0;
    int defender_command = 0;
    for (int index : attacker_group) {
        attacker_strength += world.armies[static_cast<std::size_t>(index)].strength;
        attacker_command = std::max(attacker_command, effective_command(world, world.armies[static_cast<std::size_t>(index)]));
    }
    for (int index : defender_group) {
        defender_strength += world.armies[static_cast<std::size_t>(index)].strength;
        defender_command = std::max(defender_command, effective_command(world, world.armies[static_cast<std::size_t>(index)]));
    }
    const float attack_roll = action_roll(world, attacker.faction * 11 + attacker.province, attacker_strength, 0xF1E1Du);
    const float defense_roll = action_roll(world, defender.faction * 13 + defender.province, defender_strength, 0xF1E1Eu);
    const float loss_roll = action_roll(world, attacker.faction * 3 + defender.faction, defender_strength, 0xC0FFEEu);
    const float attack_value = static_cast<float>(attacker_strength) * (0.80f + 0.40f * attack_roll) *
                               (1.0f + 0.025f * static_cast<float>(std::clamp(attacker_command, 0, 5)));
    const float defense_value = static_cast<float>(defender_strength) * (0.82f + 0.40f * defense_roll) *
                                (1.0f + 0.025f * static_cast<float>(std::clamp(defender_command, 0, 5)));
    attacker.movement = 0;
    attacker.moves_left = 0;
    attacker.siege_target = -1;
    if (attack_value > defense_value) {
        const int attacker_losses = std::clamp(
            static_cast<int>(std::lround(static_cast<float>(defender_strength) * (0.30f + 0.20f * loss_roll))), 1,
            std::max(1, attacker_strength - 1));
        const int old_x = defender.tile_x;
        const int old_z = defender.tile_z;
        apply_group_survivors(world, defender_group, allocate_group_survivors(world, defender_group, 0, defender_index));
        apply_group_survivors(world, attacker_group,
                              allocate_group_survivors(world, attacker_group,
                                                       std::max(1, attacker_strength - attacker_losses), attacker_index));
        place_army_on_tile(world, attacker, old_x, old_z);
        evaluate_result(world);
        return world.factions[static_cast<std::size_t>(attacker.faction)].name + " defeated " +
               world.factions[static_cast<std::size_t>(defender.faction)].name + "'s army at " +
               world.provinces[static_cast<std::size_t>(province_id)].name + ".";
    }
    const int attacker_losses = std::clamp(
        static_cast<int>(std::lround(static_cast<float>(attacker_strength) * (0.45f + 0.25f * loss_roll))), 1,
        attacker_strength);
    const int defender_losses = std::clamp(
        static_cast<int>(std::lround(static_cast<float>(defender_strength) * (0.20f + 0.10f * loss_roll))), 0,
        std::max(0, defender_strength - 1));
    apply_group_survivors(world, attacker_group,
                          allocate_group_survivors(world, attacker_group,
                                                   std::max(0, attacker_strength - attacker_losses), attacker_index));
    apply_group_survivors(world, defender_group,
                          allocate_group_survivors(world, defender_group,
                                                   std::max(1, defender_strength - defender_losses), defender_index));
    evaluate_result(world);
    return world.factions[static_cast<std::size_t>(attacker.faction)].name + "'s field attack on " +
           world.factions[static_cast<std::size_t>(defender.faction)].name + "'s army was repelled.";
}

std::string resolve_province_attack_tile(World& world, int attacker_index, int target_province) {
    if (attacker_index < 0 || attacker_index >= static_cast<int>(world.armies.size()) || target_province < 0 ||
        target_province >= static_cast<int>(world.provinces.size())) {
        return "There is no such attack.";
    }
    Army& attacker = world.armies[static_cast<std::size_t>(attacker_index)];
    Province& target = world.provinces[static_cast<std::size_t>(target_province)];
    if (attacker.strength <= 0 || target.owner == attacker.faction) {
        return "There is no such attack.";
    }
    const int old_owner = target.owner;
    const std::string old_owner_name =
        world.factions[static_cast<std::size_t>(old_owner)].name;
    const int tile_x = settlement_tile_x(world, target_province);
    const int tile_z = settlement_tile_z(world, target_province);
    const int defender_index = army_at_tile(world, tile_x, tile_z);
    const int defender_army_strength = (defender_index >= 0 && world.armies[static_cast<std::size_t>(defender_index)].faction == old_owner)
                                           ? world.armies[static_cast<std::size_t>(defender_index)].strength : 0;
    const int defender_strength = defense_strength_at_tile(world, target_province, tile_x, tile_z);
    const int attacker_strength = attacker.strength;
    const int defender_command = defender_index >= 0 ? effective_command(world, world.armies[static_cast<std::size_t>(defender_index)]) : 0;
    const float attack_roll = action_roll(world, attacker.faction * 7 + target_province, attacker_strength, 0xA11CEu);
    const float defense_roll = action_roll(world, target_province * 5 + old_owner, defender_strength, 0xBEEFu);
    const float loss_roll = action_roll(world, attacker.faction * 3 + target_province, old_owner, 0xC0FFEEu);
    const float attack_value = static_cast<float>(attacker_strength) * (0.80f + 0.40f * attack_roll) *
                               (1.0f + 0.025f * static_cast<float>(std::clamp(effective_command(world, attacker), 0, 5)));
    const float defense_value = static_cast<float>(defender_strength) * (0.82f + 0.40f * defense_roll) *
                                (1.0f + 0.025f * static_cast<float>(std::clamp(defender_command, 0, 5)));
    attacker.movement = 0;
    attacker.moves_left = 0;
    attacker.siege_target = -1;
    if (attack_value > defense_value) {
        const int attacker_losses = std::clamp(
            static_cast<int>(std::lround(static_cast<float>(defender_strength) * (0.30f + 0.20f * loss_roll))), 1,
            std::max(1, attacker_strength - 1));
        settle_companies(world, attacker, attacker_strength - attacker_losses);
        if (defender_index >= 0) {
            settle_companies(world, world.armies[static_cast<std::size_t>(defender_index)], 0);
        }
        target.owner = attacker.faction;
        target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(defender_strength) * 0.14f)));
        place_army_on_tile(world, attacker, tile_x, tile_z);
        refresh_faction_totals(world);
        evaluate_result(world);
        return world.factions[static_cast<std::size_t>(attacker.faction)].name + " took " + target.name +
               " from " + old_owner_name + ".";
    }
    const int attacker_losses = std::clamp(
        static_cast<int>(std::lround(static_cast<float>(attacker_strength) * (0.45f + 0.25f * loss_roll))), 1,
        attacker_strength);
    const int defender_losses = std::clamp(
        static_cast<int>(std::lround(static_cast<float>(defender_strength) * (0.20f + 0.10f * loss_roll))), 0,
        std::max(0, defender_strength - 1));
    int remaining = defender_losses;
    int new_defender_strength = -1;
    if (defender_index >= 0) {
        Army& defender = world.armies[static_cast<std::size_t>(defender_index)];
        const int take = std::min(defender_army_strength, remaining);
        new_defender_strength = defender.strength - take;
        remaining -= take;
    }
    target.garrison = std::max(1, target.garrison - remaining);
    settle_companies(world, attacker, attacker_strength - attacker_losses);
    if (defender_index >= 0) {
        settle_companies(world, world.armies[static_cast<std::size_t>(defender_index)], new_defender_strength);
    }
    evaluate_result(world);
    std::string message = world.factions[static_cast<std::size_t>(attacker.faction)].name + "'s attack on " +
                          target.name + " was repelled.";
    if (attacker.strength <= 0) {
        message += " The army was destroyed.";
    }
    return message;
}

std::string apply_field_battle_result(World& world, int attacker_index, int defender_index, bool attacker_won,
                                      float attacker_survival, float defender_survival) {
    if (attacker_index < 0 || attacker_index >= static_cast<int>(world.armies.size()) || defender_index < 0 ||
        defender_index >= static_cast<int>(world.armies.size()) || attacker_index == defender_index) {
        return "There is no such battle.";
    }
    Army& attacker = world.armies[static_cast<std::size_t>(attacker_index)];
    Army& defender = world.armies[static_cast<std::size_t>(defender_index)];
    if (attacker.strength <= 0 || defender.strength <= 0 || attacker.faction == defender.faction) {
        return "There is no such battle.";
    }
    const int province_id = defender.province;
    const int target_x = defender.tile_x;
    const int target_z = defender.tile_z;
    const std::vector<int> attacker_group = field_battle_group(world, attacker_index, province_id);
    const std::vector<int> defender_group = field_battle_group(world, defender_index, province_id);
    int attacker_strength = 0;
    int defender_strength = 0;
    for (int index : attacker_group) {
        attacker_strength += world.armies[static_cast<std::size_t>(index)].strength;
    }
    for (int index : defender_group) {
        defender_strength += world.armies[static_cast<std::size_t>(index)].strength;
    }
    attacker.movement = 0;
    attacker.moves_left = 0;
    attacker.siege_target = -1;
    if (attacker_won) {
        const int attacker_target = std::max(1, static_cast<int>(std::lround(
            static_cast<float>(attacker_strength) * std::max(0.15f, attacker_survival))));
        apply_group_survivors(world, defender_group, allocate_group_survivors(world, defender_group, 0, defender_index));
        apply_group_survivors(world, attacker_group,
                              allocate_group_survivors(world, attacker_group, attacker_target, attacker_index));
        place_army_on_tile(world, attacker, target_x, target_z);
        evaluate_result(world);
        return world.factions[static_cast<std::size_t>(attacker.faction)].name + " won the field at " +
               world.provinces[static_cast<std::size_t>(province_id)].name + ".";
    }
    const int attacker_target = std::max(0, static_cast<int>(std::lround(
        static_cast<float>(attacker_strength) * attacker_survival)));
    const int defender_target = std::max(1, static_cast<int>(std::lround(
        static_cast<float>(defender_strength) * std::max(0.20f, defender_survival))));
    apply_group_survivors(world, defender_group,
                          allocate_group_survivors(world, defender_group, defender_target, defender_index));
    apply_group_survivors(world, attacker_group,
                          allocate_group_survivors(world, attacker_group, attacker_target, attacker_index));
    evaluate_result(world);
    return "The field attack failed at " + world.provinces[static_cast<std::size_t>(province_id)].name + ".";
}

std::string apply_province_battle_result_tile(World& world, int army_index, int target_province, bool attacker_won,
                                              float attacker_survival, float defender_survival) {
    if (army_index < 0 || army_index >= static_cast<int>(world.armies.size()) || target_province < 0 ||
        target_province >= static_cast<int>(world.provinces.size())) {
        return "There is no such battle.";
    }
    Army& army = world.armies[static_cast<std::size_t>(army_index)];
    Province& target = world.provinces[static_cast<std::size_t>(target_province)];
    if (army.strength <= 0 || target.owner == army.faction) {
        return "The province is already ours.";
    }
    const int tile_x = settlement_tile_x(world, target_province);
    const int tile_z = settlement_tile_z(world, target_province);
    const int defender_index = army_at_tile(world, tile_x, tile_z);
    const int initial_attackers = army.strength;
    const int initial_garrison = target.garrison;
    const int old_owner = target.owner;
    const int initial_defender_army = (defender_index >= 0 && world.armies[static_cast<std::size_t>(defender_index)].faction == old_owner)
                                          ? world.armies[static_cast<std::size_t>(defender_index)].strength : 0;
    army.movement = 0;
    army.moves_left = 0;
    army.siege_target = -1;
    target.owner = attacker_won ? army.faction : old_owner;
    if (attacker_won) {
        target.owner = army.faction;
        target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_garrison) *
                                                                 std::max(0.10f, defender_survival))));
        if (defender_index >= 0) {
            settle_companies(world, world.armies[static_cast<std::size_t>(defender_index)], 0);
        }
        settle_companies(world, army, std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_attackers) *
                                                                         std::max(0.15f, attacker_survival)))));
        place_army_on_tile(world, army, tile_x, tile_z);
        refresh_faction_totals(world);
        evaluate_result(world);
        return world.factions[static_cast<std::size_t>(army.faction)].name + " took " + target.name +
               " in a hard-fought battle.";
    }
    if (defender_index >= 0) {
        settle_companies(world, world.armies[static_cast<std::size_t>(defender_index)],
                         std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_defender_army) *
                                                                  std::max(0.20f, defender_survival)))));
    }
    target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_garrison) *
                                                                std::max(0.20f, defender_survival))));
    settle_companies(world, army, std::max(0, static_cast<int>(std::lround(static_cast<float>(initial_attackers) *
                                                                    attacker_survival))));
    evaluate_result(world);
    return "The attack on " + target.name + " failed.";
}

std::string apply_defense_battle_result(World& world, int attacker_index, int target_province, bool player_won,
                                        float attacker_survival, float defender_survival) {
    if (attacker_index < 0 || attacker_index >= static_cast<int>(world.armies.size()) || target_province < 0 ||
        target_province >= static_cast<int>(world.provinces.size())) {
        return "There is no such battle.";
    }
    Army& attacker = world.armies[static_cast<std::size_t>(attacker_index)];
    Province& target = world.provinces[static_cast<std::size_t>(target_province)];
    if (attacker.strength <= 0) {
        return "That attacking army is gone.";
    }
    const int tile_x = settlement_tile_x(world, target_province);
    const int tile_z = settlement_tile_z(world, target_province);
    const int defender_index = army_at_tile(world, tile_x, tile_z);
    const int initial_attackers = attacker.strength;
    const int initial_garrison = target.garrison;
    const int initial_defender_army = (defender_index >= 0 && world.armies[static_cast<std::size_t>(defender_index)].faction == target.owner)
                                          ? world.armies[static_cast<std::size_t>(defender_index)].strength : 0;
    attacker.movement = 0;
    attacker.moves_left = 0;
    if (player_won) {
        settle_companies(world, attacker, std::max(0, static_cast<int>(std::lround(static_cast<float>(initial_attackers) *
                                                                             attacker_survival))));
        if (defender_index >= 0) {
            settle_companies(world, world.armies[static_cast<std::size_t>(defender_index)],
                             std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_defender_army) *
                                                                      std::max(0.20f, defender_survival)))));
        }
        target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_garrison) *
                                                                    std::max(0.20f, defender_survival))));
        evaluate_result(world);
        return "The defense of " + target.name + " held.";
    }
    target.owner = attacker.faction;
    target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_garrison) *
                                                               std::max(0.10f, defender_survival))));
    if (defender_index >= 0) {
        settle_companies(world, world.armies[static_cast<std::size_t>(defender_index)], 0);
    }
    settle_companies(world, attacker, std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_attackers) *
                                                                         std::max(0.15f, attacker_survival)))));
    place_army_on_tile(world, attacker, tile_x, tile_z);
    refresh_faction_totals(world);
    evaluate_result(world);
    return target.name + " fell to " + world.factions[static_cast<std::size_t>(attacker.faction)].name + ".";
}

std::string bombard_walls(World& world, int army_index, int target_province) {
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
    if (army.movement <= 0) {
        return "That army has already marched this season.";
    }
    if (target.owner == army.faction) {
        return "The province is already ours.";
    }
    if (!army_adjacent_to_settlement(world, army, target_province)) {
        return "That army is not adjacent to the settlement.";
    }
    if (fortification_level(world, target) <= 0) {
        return "There are no walls to bombard.";
    }
    army.movement = 0;
    army.moves_left = 0;
    reduce_fortification(world, target);
    std::string message = army.name + " bombarded " + target.name + "; its fortification is now " +
                          std::to_string(fortification_level(world, target)) + ".";
    if (fortification_level(world, target) == 0) {
        message += " The walls are breached - storm the province next.";
    }
    return message;
}

std::string begin_siege(World& world, int army_index, int target_province) {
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
    if (army.movement <= 0) {
        return "That army has already marched this season.";
    }
    if (target.owner == army.faction) {
        return "The province is already ours.";
    }
    if (!army_adjacent_to_settlement(world, army, target_province)) {
        return "That army is not adjacent to the settlement.";
    }
    if (fortification_level(world, target) <= 0) {
        return "That province has no walls; storm it directly.";
    }
    army.movement = 0;
    army.moves_left = 0;
    army.siege_target = target_province;
    return army.name + " has invested " + target.name + ". The siege will reduce its walls each season.";
}

void advance_sieges(World& world) {
    for (std::size_t index = 0; index < world.armies.size(); ++index) {
        Army& army = world.armies[index];
        if (army.siege_target < 0) {
            continue;
        }
        if (army.strength <= 0 || army.siege_target >= static_cast<int>(world.provinces.size())) {
            army.siege_target = -1;
            continue;
        }
        Province& target = world.provinces[static_cast<std::size_t>(army.siege_target)];
        if (target.owner == army.faction || !army_adjacent_to_settlement(world, army, target.id)) {
            army.siege_target = -1;
            continue;
        }
        if (fortification_level(world, target) > 0) {
            reduce_fortification(world, target);
            if (fortification_level(world, target) > 0) {
                world.last_events.push_back("The siege of " + target.name + " reduces its fortification to " +
                                            std::to_string(fortification_level(world, target)) + ".");
            } else {
                world.last_events.push_back("The walls of " + target.name + " are breached.");
            }
            continue;
        }
        // Starve the garrison once the walls are down.
        if (target.garrison > 0) {
            target.garrison -= 1;
            world.last_events.push_back("The siege of " + target.name + " starves the garrison to " +
                                        std::to_string(target.garrison) + ".");
        }
        const int defender = find_army_in_province(world, target.id, target.owner);
        if (target.garrison <= 0 && defender < 0) {
            const int old_owner = target.owner;
            target.owner = army.faction;
            target.garrison = 1;
            army.siege_target = -1;
            place_army_on_tile(world, army, settlement_tile_x(world, target.id), settlement_tile_z(world, target.id));
            army.movement = 0;
            army.moves_left = 0;
            refresh_faction_totals(world);
            world.last_events.push_back(target.name + " surrendered to " +
                                        world.factions[static_cast<std::size_t>(army.faction)].name + " after " +
                                        "the siege. " +
                                        (old_owner >= 0 ? world.factions[static_cast<std::size_t>(old_owner)].name
                                                        : std::string("The old owners")) +
                                        " loses the province.");
        }
    }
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
    army.siege_target = -1;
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
            settle_companies(world, world.armies[static_cast<std::size_t>(defender_index)], 0);
        }
        settle_companies(world, army, std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_attackers) *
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
        settle_companies(world, defender, std::max(1, static_cast<int>(std::lround(
            static_cast<float>(initial_defender_army) * std::max(0.20f, defender_ratio)))));
    }
    target.garrison = std::max(1, static_cast<int>(std::lround(static_cast<float>(initial_garrison) *
                                                                std::max(0.20f, defender_ratio))));
    settle_companies(world, army, std::max(0, static_cast<int>(std::lround(static_cast<float>(initial_attackers) *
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

namespace {

std::uint32_t mix3(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    std::uint32_t h = a * 374761393u + b * 668265263u + c * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

int lifespan_of(const Character& character) {
    return 62 + ((character.id * 7 + 3) % 21);
}

std::string last_name_of(const std::string& name) {
    const std::size_t space = name.rfind(' ');
    return space == std::string::npos ? name : name.substr(space + 1);
}

std::string unique_name(const World& world, int faction, const std::string& base) {
    auto exists = [&](const std::string& candidate) {
        for (const Character& character : world.characters) {
            if (character.faction == faction && character.name == candidate) {
                return true;
            }
        }
        return false;
    };
    if (!exists(base)) {
        return base;
    }
    for (int suffix = 2; suffix < 100; ++suffix) {
        const std::string candidate = base + " " + std::to_string(suffix);
        if (!exists(candidate)) {
            return candidate;
        }
    }
    return base;
}

bool near_related(const Character& a, const Character& b) {
    if (a.id == b.id) {
        return true;
    }
    if ((a.father_id >= 0 && (a.father_id == b.id || a.father_id == b.father_id)) ||
        (a.mother_id >= 0 && (a.mother_id == b.id || a.mother_id == b.mother_id)) ||
        (b.father_id >= 0 && b.father_id == a.id) || (b.mother_id >= 0 && b.mother_id == a.id)) {
        return true;
    }
    return false;
}

bool spouse_alive(const World& world, const Character& character) {
    if (character.spouse_id < 0) {
        return false;
    }
    const Character* spouse = character_by_id(world, character.spouse_id);
    return spouse != nullptr && spouse->alive;
}

void marry(World& world, Character& a, Character& b) {
    a.spouse_id = b.id;
    b.spouse_id = a.id;
    world.last_events.push_back(a.name + " married " + b.name + ".");
}

}  // namespace

void advance_characters(World& world) {
    const int year = world.year;
    for (Character& character : world.characters) {
        if (!character.alive) {
            continue;
        }
        const int age = year - character.birth_year;
        if (age >= lifespan_of(character)) {
            character.alive = false;
            character.death_year = year;
            world.last_events.push_back(character.name + " died at the age of " + std::to_string(age) + ".");
        }
    }

    // A dead commander is replaced at once, preferring an adult son.
    for (Army& army : world.armies) {
        if (army.strength <= 0 || army.general_id < 0) {
            continue;
        }
        const Character* old_general = character_by_id(world, army.general_id);
        if (old_general != nullptr && old_general->alive) {
            continue;
        }
        const std::string old_name = army.general;
        bool replaced = false;
        if (old_general != nullptr) {
            for (int child_id : old_general->children) {
                const Character* child = character_by_id(world, child_id);
                if (child == nullptr || !child->alive || child->female || !child->can_command ||
                    year - child->birth_year < 18 || character_is_commanding(world, child->id)) {
                    continue;
                }
                assign_character_to_army(army, *child);
                replaced = true;
                break;
            }
        }
        if (!replaced) {
            assign_general(world, army);
        }
        world.last_events.push_back(old_name + " was succeeded in command of " + army.name + " by " + army.general + ".");
    }

    // Unmarried adults may find a match within their own power's court.
    for (std::size_t i = 0; i < world.characters.size(); ++i) {
        Character& man = world.characters[i];
        if (!man.alive || man.female || (man.spouse_id >= 0 && spouse_alive(world, man))) {
            continue;
        }
        const int male_age = year - man.birth_year;
        if (male_age < 18 || male_age > 50) {
            continue;
        }
        for (std::size_t j = 0; j < world.characters.size(); ++j) {
            Character& woman = world.characters[j];
            if (&woman == &man || !woman.alive || !woman.female || woman.faction != man.faction) {
                continue;
            }
            if (woman.spouse_id >= 0 && spouse_alive(world, woman)) {
                continue;
            }
            const int female_age = year - woman.birth_year;
            if (female_age < 18 || female_age > 45 || near_related(man, woman)) {
                continue;
            }
            marry(world, man, woman);
            break;
        }
    }

    // Married couples may have children; the child joins the permanent cast.
    int births = 0;
    const std::size_t count = world.characters.size();
    for (std::size_t i = 0; i < count && births < 3 && world.characters.size() < 100; ++i) {
        const Character& father = world.characters[i];
        if (!father.alive || father.female || father.spouse_id < 0) {
            continue;
        }
        const Character* mother = character_by_id(world, father.spouse_id);
        if (mother == nullptr || !mother->alive || !mother->female) {
            continue;
        }
        const int mother_age = year - mother->birth_year;
        if (mother_age < 18 || mother_age > 40 || father.children.size() >= 6) {
            continue;
        }
        if (mix3(static_cast<std::uint32_t>(year), static_cast<std::uint32_t>(father.id), 0x9E3779B9u) % 100u >= 20u) {
            continue;
        }
        Character child;
        child.id = static_cast<int>(world.characters.size());
        child.faction = father.faction;
        child.female = (mix3(static_cast<std::uint32_t>(year), static_cast<std::uint32_t>(mother->id), 0x51ED270Bu) & 1u) != 0;
        const std::vector<std::string>& pool = child.female ? world.female_names : world.male_names;
        const std::string first = pool.empty() ? std::string("Child")
                                               : pool[mix3(static_cast<std::uint32_t>(year),
                                                           static_cast<std::uint32_t>(father.id), 7u) %
                                                     pool.size()];
        child.name = unique_name(world, child.faction, first + " " + last_name_of(father.name));
        child.birth_year = year;
        child.command = 1 + static_cast<int>(mix3(static_cast<std::uint32_t>(year), static_cast<std::uint32_t>(father.id), 11u) % 3u);
        child.can_command = !child.female;
        child.father_id = father.id;
        child.mother_id = mother->id;
        child.alive = true;
        const int father_id = father.id;
        const int mother_id = mother->id;
        const std::string father_name = father.name;
        const std::string mother_name = mother->name;
        assign_character_traits_to(world, child);
        world.characters.push_back(std::move(child));
        const Character& stored = world.characters.back();
        world.characters[static_cast<std::size_t>(father_id)].children.push_back(stored.id);
        world.characters[static_cast<std::size_t>(mother_id)].children.push_back(stored.id);
        world.last_events.push_back("A " + std::string(stored.female ? "daughter" : "son") + ", " + stored.name +
                                    ", was born to " + father_name + " and " + mother_name + ".");
        ++births;
    }
}

void run_ai_turn(World& world, bool defer_player_attacks) {
    world.last_events.clear();
    world.pending_defenses.clear();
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
            if (army.strength <= 0 || army.movement <= 0) {
                continue;
            }
            // Tile AI: choose the nearest reachable enemy settlement or enemy
            // field army. Field armies standing on a settlement tile are
            // handled by the settlement target (moving there is a province
            // attack, not a field battle).
            int target_province = -1;
            int target_army = -1;
            int target_x = -1;
            int target_z = -1;
            bool target_field = false;
            std::vector<std::pair<int, int>> best_path;
            for (const Province& province : world.provinces) {
                if (province.owner == faction) {
                    continue;
                }
                const int sx = settlement_tile_x(world, province.id);
                const int sz = settlement_tile_z(world, province.id);
                const std::vector<std::pair<int, int>> path =
                    tile_path(world, army.tile_x, army.tile_z, sx, sz, 100000, army_index);
                if (path.empty()) {
                    continue;
                }
                if (target_province < 0 || path.size() < best_path.size()) {
                    target_province = province.id;
                    target_army = -1;
                    target_x = sx;
                    target_z = sz;
                    target_field = false;
                    best_path = path;
                }
            }
            for (int other_index = 0; other_index < static_cast<int>(world.armies.size()); ++other_index) {
                if (other_index == army_index) {
                    continue;
                }
                const Army& other = world.armies[static_cast<std::size_t>(other_index)];
                if (other.strength <= 0 || other.faction == army.faction) {
                    continue;
                }
                const int other_province = province_at_tile(world, other.tile_x, other.tile_z);
                if (other_province < 0 || (other.tile_x == settlement_tile_x(world, other_province) &&
                                           other.tile_z == settlement_tile_z(world, other_province))) {
                    continue;
                }
                const std::vector<std::pair<int, int>> path =
                    tile_path(world, army.tile_x, army.tile_z, other.tile_x, other.tile_z, 100000, army_index);
                if (path.empty()) {
                    continue;
                }
                if (target_province < 0 || path.size() < best_path.size()) {
                    target_province = other_province;
                    target_army = other_index;
                    target_x = other.tile_x;
                    target_z = other.tile_z;
                    target_field = true;
                    best_path = path;
                }
            }
            if (target_province < 0 || best_path.size() < 2) {
                continue;
            }
            const int steps = static_cast<int>(best_path.size()) - 1;
            const int defense = target_field
                ? field_battle_group_strength(world, target_army, target_province)
                : defense_strength_at_tile(world, target_province, target_x, target_z);
            const bool strong_enough = target_field ? army.strength * 10 >= defense * 9
                                                     : army.strength * 10 >= defense * 7;
            const int target_walls = target_field
                ? 0
                : fortification_level(world, world.provinces[static_cast<std::size_t>(target_province)]);
            if (steps <= army.movement && strong_enough) {
                const bool player_target = target_field
                    ? world.armies[static_cast<std::size_t>(target_army)].faction == world.player_faction
                    : world.provinces[static_cast<std::size_t>(target_province)].owner == world.player_faction;
                if (player_target && defer_player_attacks) {
                    PendingDefense pending;
                    pending.field = target_field;
                    pending.attacker = army_index;
                    pending.defender_army = target_field ? target_army : -1;
                    pending.province = target_province;
                    pending.tile_x = target_x;
                    pending.tile_z = target_z;
                    world.pending_defenses.push_back(pending);
                    army.movement = 0;
                    army.moves_left = 0;
                    army.siege_target = -1;
                } else {
                    const std::string event = order_army_move_to_tile(world, army_index, target_x, target_z);
                    if (!event.empty()) {
                        world.last_events.push_back(event);
                    }
                }
            } else {
                // A cautious AI that is already adjacent to a walled enemy
                // settlement and not strong enough to assault invests it
                // instead. The siege then progresses on End Turn; AI still
                // never bombards and never uses the player's DEFENSE prompt.
                if (!target_field && steps == 1 && !strong_enough && target_walls > 0 &&
                    army.siege_target != target_province) {
                    // Do not invest a settlement defended by an army the AI
                    // cannot beat even with the walls gone: such a siege can
                    // never starve the defender out and the AI would sit
                    // there forever. With no blocking defender, or with a
                    // defender the AI can beat once the walls fall, investing
                    // can finish (surrender or a later assault).
                    const int settlement_tile_x_ = settlement_tile_x(world, target_province);
                    const int settlement_tile_z_ = settlement_tile_z(world, target_province);
                    const int defender_index = army_at_tile(world, settlement_tile_x_, settlement_tile_z_);
                    const bool blocking_defender = defender_index >= 0 &&
                        world.armies[static_cast<std::size_t>(defender_index)].faction ==
                            world.provinces[static_cast<std::size_t>(target_province)].owner;
                    // Only fortification defence disappears when the walls
                    // fall; defence from non-fortification buildings remains.
                    int removable_defence = 0;
                    for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
                        const BuildingDef& def = world.building_defs[static_cast<std::size_t>(type)];
                        if (def.fortification_per_level > 0) {
                            removable_defence += building_level(world, world.provinces[static_cast<std::size_t>(target_province)], type) *
                                                 def.defence_per_level;
                        }
                    }
                    const int defense_after_walls =
                        defense_strength_at_tile(world, target_province, settlement_tile_x_, settlement_tile_z_) -
                        removable_defence;
                    const bool can_break_after_walls =
                        !blocking_defender || defense_after_walls <= 0 ||
                        army.strength * 10 >= defense_after_walls * 7;
                    if (can_break_after_walls) {
                        const std::string event = begin_siege(world, army_index, target_province);
                        if (!event.empty()) {
                            world.last_events.push_back(event);
                        }
                        continue;
                    }
                }
                int advance = std::min(army.movement, steps);
                if (advance >= steps) {
                    // Not strong enough to attack: stop on the approach, never
                    // step onto the target tile and trigger an unintended
                    // attack.
                    advance = std::max(0, steps - 1);
                }
                // Do not stop on an enemy settlement tile while merely
                // advancing: stepping there would trigger an unintended
                // attack (and, against the player, bypass the defense prompt).
                while (advance > 0) {
                    const std::pair<int, int> candidate = best_path[static_cast<std::size_t>(advance)];
                    const int candidate_province = province_at_tile(world, candidate.first, candidate.second);
                    const bool enemy_settlement = candidate_province >= 0 &&
                        candidate.first == settlement_tile_x(world, candidate_province) &&
                        candidate.second == settlement_tile_z(world, candidate_province) &&
                        world.provinces[static_cast<std::size_t>(candidate_province)].owner != faction;
                    if (!enemy_settlement) {
                        break;
                    }
                    --advance;
                }
                if (advance > 0) {
                    const std::pair<int, int> step = best_path[static_cast<std::size_t>(advance)];
                    const std::string event = order_army_move_to_tile(world, army_index, step.first, step.second);
                    if (!event.empty()) {
                        world.last_events.push_back(event);
                    }
                }
            }
        }
        if (world.result != GameResult::Ongoing) {
            break;
        }
        const Faction& ai = world.factions[static_cast<std::size_t>(faction)];
        // The AI keeps its field armies up to strength at the capital, and a
        // wealthy AI may raise a second army proactively.
        const bool army_at_capital = army_at(world, ai.capital_province, faction) >= 0;
        if (can_muster(world, faction) &&
            (army_at_capital || (living_armies(world, faction) < 2 &&
                                 ai.treasury >= kMusterCost + 80))) {
            const std::string event = muster_army(world, faction);
            if (!event.empty()) {
                world.last_events.push_back(event);
            }
        } else if (living_armies(world, faction) == 0 && can_muster(world, faction)) {
            const std::string event = muster_army(world, faction);
            if (!event.empty()) {
                world.last_events.push_back(event);
            }
        }
        // One construction project per AI power per turn, keeping a reserve
        // for mustering. It prefers its capital, then other owned provinces.
        if (world.result == GameResult::Ongoing) {
            std::vector<int> owned;
            owned.push_back(ai.capital_province);
            for (const Province& province : world.provinces) {
                if (province.owner == faction && province.id != ai.capital_province) {
                    owned.push_back(province.id);
                }
            }
            for (int province_id : owned) {
                Province& province = world.provinces[static_cast<std::size_t>(province_id)];
                if (province.owner != faction || province.build_type >= 0) {
                    continue;
                }
                int type = -1;
                int best_level = 0;
                const int treasury = world.factions[static_cast<std::size_t>(faction)].treasury;
                for (int i = 0; i < static_cast<int>(world.building_defs.size()); ++i) {
                    const int level = building_level(world, province, i);
                    if (level >= building_max_level(world, i)) {
                        continue;
                    }
                    if (treasury < building_cost(world, i, level + 1) + 40) {
                        continue;  // try the next affordable candidate, not just the cheapest-level one
                    }
                    if (type < 0 || level < best_level) {
                        type = i;
                        best_level = level;
                    }
                }
                if (type < 0) {
                    continue;
                }
                const std::string event = start_build(world, province_id, faction, type);
                if (!event.empty()) {
                    world.last_events.push_back(event);
                }
                break;
            }
        }
    }
    evaluate_result(world);
}

void end_turn(World& world) {
    for (Faction& faction : world.factions) {
        faction.treasury += faction.income;
    }
    advance_construction(world);
    advance_sieges(world);
    for (Army& army : world.armies) {
        army.moves_left = 1;
        army.movement = kArmyMovementPoints;
    }
    world.turn += 1;
    world.season += 1;
    if (world.season >= 4) {
        world.season = 0;
        world.year += 1;
        advance_characters(world);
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


// Save format v8:
//   ITALIAN_WARS_SAVE 8
//   player <faction> / turn / season / year / result / reason <text>
//   treasury <t0> ... <t3>
//   province <id> <owner> <garrison> <market> <walls> <barracks> <build_type> <build_target> <build_turns>
//   character <id> <faction> <birth_year> <command> <can_command> <female> <alive> <death_year> <father> <mother> <spouse> <name>|<traits>|<ancillaries>|<children>
//   army <faction> <strength> <province> <moves> <command> <name>|<general>|<traits>|<ancillaries>|<pikes>,<swords>,<crossbows>,<cavalry>|<general_id>|<siege_target>
// Character/army name, trait, ancillary, company and child lists use comma
// separators inside their pipe fields. Versions 1-5 are still accepted on
// load; missing characters, generals, details, buildings and rosters are
// reconstructed.
std::string serialize_world(const World& world) {
    std::ostringstream out;
    out << "ITALIAN_WARS_SAVE 8\n";
    out << "campaign " << (world.campaign_id.empty() ? "italy_1508" : world.campaign_id) << "\n";
    if (world.map_w > 0 && world.map_h > 0) {
        out << "map " << (world.map_id.empty() ? "custom" : world.map_id) << ' ' << world.map_w << ' ' << world.map_h << ' '
            << world.provinces.size() << ' ' << (world.map_hash.empty() ? "0" : world.map_hash) << "\n";
    }
    out << "player " << world.player_faction << "\n";
    if (world.explored.size() == static_cast<std::size_t>(world.map_w * world.map_h)) {
        // Save remembered geography plus anything currently live, so a save
        // written between actions (or by a headless caller) never loses cells
        // the player can see right now.
        out << "explored ";
        const int cells = world.map_w * world.map_h;
        const int bytes = (cells + 7) / 8;
        for (int byte = 0; byte < bytes; ++byte) {
            unsigned int value = 0;
            for (int bit = 0; bit < 8; ++bit) {
                const int cell_index = byte * 8 + bit;
                if (cell_index >= cells) {
                    continue;
                }
                const std::size_t cell = static_cast<std::size_t>(cell_index);
                bool explored = world.explored[cell] != 0;
                if (!explored) {
                    const int x = static_cast<int>(cell % static_cast<std::size_t>(world.map_w));
                    const int z = static_cast<int>(cell / static_cast<std::size_t>(world.map_w));
                    explored = world.province[cell] < 0 || tile_visible_to_faction(world, world.player_faction, x, z);
                }
                value |= (explored ? 1u : 0u) << bit;
            }
            static const char* hex = "0123456789abcdef";
            out << hex[(value >> 4) & 0x0f] << hex[value & 0x0f];
        }
        out << "\n";
    }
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
        out << "province " << province.id << ' ' << province.owner << ' ' << province.garrison << ' '
            << province.market << ' ' << province.walls << ' ' << province.barracks << ' ' << province.build_type << ' '
            << province.build_target << ' ' << province.build_turns;
        if (world.building_defs.size() > 3) {
            out << ' ';
            for (std::size_t i = 3; i < world.building_defs.size(); ++i) {
                if (i > 3) {
                    out << ',';
                }
                out << building_level(world, province, static_cast<int>(i));
            }
        }
        out << "\n";
    }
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
    auto joined_ints = [](const std::vector<int>& values) {
        std::string text;
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (i != 0) {
                text += ',';
            }
            text += std::to_string(values[i]);
        }
        return text;
    };
    for (const Character& character : world.characters) {
        out << "character " << character.id << ' ' << character.faction << ' ' << character.birth_year << ' '
            << std::clamp(character.command, 1, 5) << ' ' << (character.can_command ? 1 : 0) << ' '
            << (character.female ? 1 : 0) << ' ' << (character.alive ? 1 : 0) << ' ' << character.death_year << ' '
            << character.father_id << ' ' << character.mother_id << ' ' << character.spouse_id << ' ' << character.name
            << '|' << joined(character.traits) << '|' << joined(character.ancillaries) << '|'
            << joined_ints(character.children) << "\n";
    }
    for (const Army& army : world.armies) {
        const int company_count = static_cast<int>(world.company_defs.size());
        std::string companies;
        for (int i = 0; i < std::min(4, company_count); ++i) {
            if (i != 0) {
                companies += ',';
            }
            companies += std::to_string(std::max(0, army.companies[static_cast<std::size_t>(i)]));
        }
        const bool legacy_company_catalogue =
            company_count == 4 && world.company_defs[0].id == "pikes" && world.company_defs[1].id == "swords" &&
            world.company_defs[2].id == "crossbows" && world.company_defs[3].id == "cavalry";
        std::string roster;
        if (!legacy_company_catalogue) {
            for (int i = 0; i < company_count; ++i) {
                if (i != 0) {
                    roster += ',';
                }
                roster += world.company_defs[static_cast<std::size_t>(i)].id + '=' +
                          std::to_string(std::max(0, army.companies[static_cast<std::size_t>(i)]));
            }
        }
        // Keep old/legacy in-memory edits (province set directly without a
        // tile) serialisable: if the tile no longer agrees with the province,
        // store the province settlement tile instead.
        int tile_x = army.tile_x;
        int tile_z = army.tile_z;
        if (!tile_is_land(world, tile_x, tile_z) || province_at_tile(world, tile_x, tile_z) != army.province) {
            tile_x = settlement_tile_x(world, army.province);
            tile_z = settlement_tile_z(world, army.province);
        }
        out << "army " << army.faction << ' ' << army.strength << ' ' << army.province << ' ' << army.moves_left
            << ' ' << std::clamp(army.command, 1, 5) << ' ' << army.name << '|' << army.general << '|'
            << joined(army.traits) << '|' << joined(army.ancillaries) << '|' << companies << '|' << army.general_id
            << '|' << army.siege_target << '|' << tile_x << '|' << tile_z << '|' << army.movement;
        if (!legacy_company_catalogue) {
            out << '|' << roster;
        }
        out << "\n";
    }
    return out.str();
}

bool deserialize_world(const std::string& text, World& out, std::string& error, const ScenarioDef* scenario) {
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
    } else if (line == "ITALIAN_WARS_SAVE 6") {
        save_version = 6;
    } else if (line == "ITALIAN_WARS_SAVE 7") {
        save_version = 7;
    } else if (line == "ITALIAN_WARS_SAVE 8") {
        save_version = 8;
    } else {
        error = "Not an Italian Wars save file (expected ITALIAN_WARS_SAVE 1 to 8).";
        return false;
    }

    int player = 0;
    std::string campaign;
    std::string save_map_id;
    std::string save_map_hash;
    int save_map_w = 0;
    int save_map_h = 0;
    int save_map_count = 0;
    bool has_map_identity = false;
    std::string explored_hex;
    bool has_explored = false;
    int turn = 1;
    int season = 0;
    int year = 1508;
    int result = 0;
    std::string reason;
    std::vector<int> treasuries;
    struct ProvinceSave {
        int id;
        int owner;
        int garrison;
        int market = 0;
        int walls = 0;
        int barracks = 0;
        int build_type = -1;
        int build_target = 0;
        int build_turns = 0;
        std::vector<int> extra_buildings;
    };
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
        bool has_traits_field = false;
        bool has_ancillaries_field = false;
        std::array<int, 4> companies = {0, 0, 0, 0};
        bool has_companies = false;
        std::map<std::string, int> roster;
        bool has_roster = false;
        int general_id = -1;
        bool has_general_id = false;
        int siege_target = -1;
        bool has_siege_target = false;
        int tile_x = -1;
        int tile_z = -1;
        int movement = -1;
        bool has_tile = false;
        bool has_movement = false;
    };
    std::vector<ArmySave> armies;
    struct CharacterSave {
        int id;
        int faction;
        int birth_year;
        int command;
        bool can_command;
        bool female;
        bool alive;
        int death_year;
        int father;
        int mother;
        int spouse;
        std::string name;
        std::vector<std::string> traits;
        std::vector<std::string> ancillaries;
        bool has_traits_field = false;
        bool has_ancillaries_field = false;
        std::vector<int> children;
    };
    std::vector<CharacterSave> character_saves;

    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        std::istringstream row(line);
        std::string key;
        row >> key;
        if (key == "player") {
            row >> player;
        } else if (key == "campaign") {
            row >> campaign;
        } else if (key == "map") {
            if (has_map_identity) {
                error = "Save file has a duplicate map field.";
                return false;
            }
            std::string extra;
            if (!(row >> save_map_id >> save_map_w >> save_map_h >> save_map_count >> save_map_hash) || (row >> extra)) {
                error = "Save file has a malformed map field.";
                return false;
            }
            has_map_identity = true;
        } else if (key == "explored") {
            if (has_explored) {
                error = "Save file has a duplicate explored-memory field.";
                return false;
            }
            std::string extra;
            if (!(row >> explored_hex) || (row >> extra)) {
                error = "Save file has a malformed explored-memory field.";
                return false;
            }
            has_explored = true;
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
            if (save_version >= 7) {
                if (!(row >> save.market >> save.walls >> save.barracks >> save.build_type >> save.build_target >>
                      save.build_turns)) {
                    error = "Malformed province line.";
                    return false;
                }
                std::string extra;
                if (row >> extra) {
                    std::string current;
                    std::istringstream extra_stream(extra);
                    while (std::getline(extra_stream, current, ',')) {
                        try {
                            save.extra_buildings.push_back(std::stoi(current));
                        } catch (...) {
                            error = "Malformed extra building line.";
                            return false;
                        }
                    }
                }
            }
            provinces.push_back(save);
        } else if (key == "character") {
            CharacterSave save{};
            int can_command = 0;
            int female = 0;
            int alive = 0;
            if (!(row >> save.id >> save.faction >> save.birth_year >> save.command >> can_command >> female >> alive >>
                  save.death_year >> save.father >> save.mother >> save.spouse)) {
                error = "Malformed character line.";
                return false;
            }
            save.can_command = can_command != 0;
            save.female = female != 0;
            save.alive = alive != 0;
            save.command = std::clamp(save.command, 1, 5);
            std::string rest;
            std::getline(row, rest);
            if (!rest.empty() && rest.front() == ' ') {
                rest.erase(rest.begin());
            }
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
            if (fields.size() < 4) {
                error = "Malformed character line.";
                return false;
            }
            save.name = fields[0];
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
            save.has_traits_field = fields.size() >= 2;
            save.has_ancillaries_field = fields.size() >= 3;
            save.traits = fields.size() >= 2 ? split_list(fields[1]) : std::vector<std::string>{};
            save.ancillaries = fields.size() >= 3 ? split_list(fields[2]) : std::vector<std::string>{};
            for (const std::string& value : split_list(fields[3])) {
                try {
                    save.children.push_back(std::stoi(value));
                } catch (...) {
                    error = "Malformed character children list.";
                    return false;
                }
            }
            character_saves.push_back(std::move(save));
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
                    save.has_traits_field = fields.size() >= 3;
                    save.has_ancillaries_field = fields.size() >= 4;
                    if (save.has_traits_field) {
                        save.traits = split_list(fields[2]);
                    }
                    if (save.has_ancillaries_field) {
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
                    if (fields.size() >= 6) {
                        try {
                            save.general_id = std::stoi(fields[5]);
                            save.has_general_id = save.general_id >= 0;
                        } catch (...) {
                            save.general_id = -1;
                        }
                    }
                    if (fields.size() >= 7) {
                        try {
                            save.siege_target = std::stoi(fields[6]);
                            save.has_siege_target = save.siege_target >= 0;
                        } catch (...) {
                            save.siege_target = -1;
                        }
                    }
                    if (fields.size() >= 10) {
                        try {
                            save.tile_x = std::stoi(fields[7]);
                            save.tile_z = std::stoi(fields[8]);
                            save.movement = std::stoi(fields[9]);
                            save.has_tile = save.tile_x >= 0 && save.tile_z >= 0;
                            save.has_movement = true;
                        } catch (...) {
                            save.has_tile = false;
                            save.has_movement = false;
                        }
                    }
                    if (fields.size() >= 11 && !fields[10].empty()) {
                        std::size_t at = 0;
                        while (at <= fields[10].size()) {
                            const std::size_t comma = fields[10].find(',', at);
                            const std::string pair = fields[10].substr(at, comma == std::string::npos ? std::string::npos : comma - at);
                            const std::size_t equals = pair.find('=');
                            bool valid = equals != std::string::npos && equals > 0 && equals + 1 < pair.size();
                            if (valid) {
                                const std::string id = pair.substr(0, equals);
                                const std::string value = pair.substr(equals + 1);
                                if (value.find_first_not_of("0123456789") != std::string::npos || save.roster.count(id) != 0) {
                                    valid = false;
                                } else {
                                    try {
                                        std::size_t consumed = 0;
                                        const int count = std::stoi(value, &consumed);
                                        if (consumed != value.size() || count < 0 || count > kMaxArmyStrength) {
                                            valid = false;
                                        } else {
                                            save.roster[id] = count;
                                        }
                                    } catch (...) {
                                        valid = false;
                                    }
                                }
                            }
                            if (!valid) {
                                error = "Save file has a malformed army roster field.";
                                return false;
                            }
                            if (comma == std::string::npos) {
                                break;
                            }
                            at = comma + 1;
                        }
                        save.has_roster = true;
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

    const ScenarioDef& active_scenario = scenario != nullptr ? *scenario : default_scenario();
    if (!campaign.empty() && campaign != active_scenario.id) {
        error = "Save belongs to campaign '" + campaign + "'; active campaign is '" + active_scenario.id + "'.";
        return false;
    }
    if (has_map_identity) {
        if (save_map_id != active_scenario.map.id || save_map_w != active_scenario.map.width ||
            save_map_h != active_scenario.map.height ||
            save_map_count != static_cast<int>(active_scenario.provinces.size()) ||
            (!active_scenario.map.hash.empty() && save_map_hash != active_scenario.map.hash &&
             save_map_hash != active_scenario.map.legacy_hash)) {
            error = "Save was made for map '" + save_map_id + "' (" + std::to_string(save_map_w) + "x" +
                    std::to_string(save_map_h) + ", " + std::to_string(save_map_count) + " provinces), but the active map is '" +
                    active_scenario.map.id + "' (" + std::to_string(active_scenario.map.width) + "x" +
                    std::to_string(active_scenario.map.height) + ", " + std::to_string(active_scenario.provinces.size()) +
                    " provinces).";
            return false;
        }
    }
    const std::size_t power_count = active_scenario.powers.size();
    if (player < 0 || player >= static_cast<int>(power_count)) {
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
    if (treasuries.size() != power_count) {
        error = "Save file has the wrong number of treasuries.";
        return false;
    }
    if (provinces.size() != active_scenario.provinces.size()) {
        error = "Save file has the wrong number of provinces.";
        return false;
    }
    if (save_version == 1 && armies.size() != power_count) {
        error = "Save file has the wrong number of armies.";
        return false;
    }
    if (save_version >= 2 && armies.size() > 64) {
        error = "Save file has too many armies.";
        return false;
    }

    World world = make_world(player, active_scenario);
    if (has_explored) {
        const std::size_t cells = static_cast<std::size_t>(world.map_w * world.map_h);
        const std::size_t bytes = (cells + 7) / 8;
        if (explored_hex.size() != bytes * 2) {
            error = "Save file has a malformed explored-memory field.";
            return false;
        }
        std::vector<unsigned char> explored(cells, 0);
        auto hex_value = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        for (std::size_t byte = 0; byte < bytes; ++byte) {
            const int high = hex_value(explored_hex[byte * 2]);
            const int low = hex_value(explored_hex[byte * 2 + 1]);
            if (high < 0 || low < 0) {
                error = "Save file has a malformed explored-memory field.";
                return false;
            }
            const unsigned int value = static_cast<unsigned int>((high << 4) | low);
            for (int bit = 0; bit < 8; ++bit) {
                const std::size_t cell = byte * 8 + static_cast<std::size_t>(bit);
                if (cell < cells) {
                    explored[cell] = (value >> bit) & 1u;
                }
            }
        }
        world.explored = std::move(explored);
    }
    for (std::size_t i = 0; i < treasuries.size(); ++i) {
        world.factions[i].treasury = std::max(0, treasuries[i]);
    }
    for (const ProvinceSave& save : provinces) {
        if (save.id < 0 || save.id >= static_cast<int>(world.provinces.size())) {
            error = "Save file has an invalid province id.";
            return false;
        }
        if (save.owner < 0 || save.owner >= static_cast<int>(world.factions.size())) {
            error = "Save file has an invalid province owner.";
            return false;
        }
        Province& province = world.provinces[static_cast<std::size_t>(save.id)];
        province.owner = save.owner;
        province.garrison = std::max(1, save.garrison);
        if (save_version >= 7) {
            for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
                int level = 0;
                if (type == kBuildingMarket) {
                    level = save.market;
                } else if (type == kBuildingWalls) {
                    level = save.walls;
                } else if (type == kBuildingBarracks) {
                    level = save.barracks;
                } else {
                    const std::size_t extra = static_cast<std::size_t>(type - 3);
                    level = extra < save.extra_buildings.size() ? save.extra_buildings[extra] : 0;
                }
                set_building_level(world, province, type, level);
            }
            if (save.build_type >= 0 && save.build_type < static_cast<int>(world.building_defs.size())) {
                province.build_type = save.build_type;
                province.build_target = std::clamp(save.build_target, 1, building_max_level(world, save.build_type));
                province.build_turns = std::clamp(save.build_turns, 1, 10);
            } else {
                province.build_type = -1;
                province.build_target = 0;
                province.build_turns = 0;
            }
        }
    }
    if (save_version >= 6) {
        if (character_saves.empty()) {
            error = "Save file has no character records.";
            return false;
        }
        world.characters.clear();
        world.characters.reserve(character_saves.size());
        for (std::size_t i = 0; i < character_saves.size(); ++i) {
            const CharacterSave& save = character_saves[i];
            if (save.id != static_cast<int>(i) || save.faction < 0 || save.faction >= static_cast<int>(world.factions.size()) ||
                save.birth_year < 1 || save.birth_year > year) {
                error = "Save file has an invalid character record.";
                return false;
            }
            Character character;
            character.id = save.id;
            character.faction = save.faction;
            character.name = save.name.empty() ? "Unknown" : save.name;
            character.birth_year = save.birth_year;
            character.command = std::clamp(save.command, 1, 5);
            character.can_command = save.can_command;
            character.female = save.female;
            character.alive = save.alive;
            character.death_year = save.death_year;
            character.father_id = save.father;
            character.mother_id = save.mother;
            character.spouse_id = save.spouse;
            character.children = save.children;
            character.traits = save.traits;
            character.ancillaries = save.ancillaries;
            if ((!save.has_traits_field && character.traits.empty()) ||
                (!save.has_ancillaries_field && character.ancillaries.empty())) {
                Character automatic = character;
                assign_character_traits_to(world, automatic);
                if (!save.has_traits_field && character.traits.empty()) {
                    character.traits = automatic.traits;
                }
                if (!save.has_ancillaries_field && character.ancillaries.empty()) {
                    character.ancillaries = automatic.ancillaries;
                }
            }
            world.characters.push_back(std::move(character));
        }
    }

    world.armies.clear();
    world.armies.reserve(armies.size());
    for (const ArmySave& save : armies) {
        if (save.faction < 0 || save.faction >= static_cast<int>(world.factions.size())) {
            error = "Save file has an invalid army faction.";
            return false;
        }
        if (save.province < 0 || save.province >= static_cast<int>(world.provinces.size())) {
            error = "Save file has an invalid army province.";
            return false;
        }
        Army army;
        army.faction = save.faction;
        army.province = save.province;
        army.strength = std::clamp(save.strength, 0, kMaxArmyStrength);
        army.moves_left = std::clamp(save.moves, 0, 1);
        army.name = save.name.empty() ? world.factions[static_cast<std::size_t>(save.faction)].army_name : save.name;
        army.general = save.general;
        army.general_id = save.has_general_id ? save.general_id : -1;
        army.command = std::clamp(save.command, 1, 5);
        army.traits = save.traits;
        army.ancillaries = save.ancillaries;

        Character* linked = nullptr;
        if (save_version >= 6) {
            linked = character_by_id(world, save.general_id);
            if (linked == nullptr && !save.general.empty()) {
                for (Character& character : world.characters) {
                    if (character.faction == save.faction && character.name == save.general) {
                        linked = &character;
                        break;
                    }
                }
            }
            if (linked != nullptr) {
                assign_character_to_army(army, *linked);
            } else if (save.general.empty()) {
                assign_general(world, army);
            }
        } else if (army.general.empty()) {
            assign_general(world, army);
        } else {
            for (Character& character : world.characters) {
                if (character.faction == save.faction && character.name == save.general) {
                    linked = &character;
                    break;
                }
            }
            if (linked != nullptr) {
                // Older saves did not have character records; preserve their
                // saved general details on the matching seeded character.
                linked->command = army.command;
                linked->traits = army.traits;
                linked->ancillaries = army.ancillaries;
                if (linked->traits.empty() && linked->ancillaries.empty()) {
                    assign_character_traits_to(world, *linked);
                }
                assign_character_to_army(army, *linked);
            } else {
                // A custom/Captain name from an old save becomes a character.
                Character character;
                character.id = static_cast<int>(world.characters.size());
                character.faction = save.faction;
                character.name = army.general;
                character.birth_year = world.year - 35;
                character.command = army.command;
                character.can_command = true;
                character.traits = army.traits;
                character.ancillaries = army.ancillaries;
                if ((!save.has_traits_field && character.traits.empty()) ||
                    (!save.has_ancillaries_field && character.ancillaries.empty())) {
                    Character automatic = character;
                    assign_character_traits_to(world, automatic);
                    if (!save.has_traits_field && character.traits.empty()) {
                        character.traits = automatic.traits;
                    }
                    if (!save.has_ancillaries_field && character.ancillaries.empty()) {
                        character.ancillaries = automatic.ancillaries;
                    }
                }
                world.characters.push_back(std::move(character));
                army.general_id = static_cast<int>(world.characters.size()) - 1;
            }
        }
        if ((!save.has_traits_field && army.traits.empty()) ||
            (!save.has_ancillaries_field && army.ancillaries.empty())) {
            Army automatic;
            automatic.command = army.command;
            assign_character_traits(world, automatic);
            if (!save.has_traits_field && army.traits.empty()) {
                army.traits = automatic.traits;
            }
            if (!save.has_ancillaries_field && army.ancillaries.empty()) {
                army.ancillaries = automatic.ancillaries;
            }
        }
        if (save.has_roster) {
            std::vector<int> counts(world.company_defs.size(), 0);
            for (const auto& entry : save.roster) {
                int index = -1;
                for (int c = 0; c < static_cast<int>(world.company_defs.size()); ++c) {
                    if (world.company_defs[static_cast<std::size_t>(c)].id == entry.first) {
                        index = c;
                        break;
                    }
                }
                if (index < 0) {
                    error = "Save roster references unknown company '" + entry.first + "'.";
                    return false;
                }
                counts[static_cast<std::size_t>(index)] = entry.second;
            }
            army.companies = std::move(counts);
        } else if (save.has_companies) {
            army.companies.assign(world.company_defs.size(), 0);
            for (int c = 0; c < std::min(4, static_cast<int>(world.company_defs.size())); ++c) {
                army.companies[static_cast<std::size_t>(c)] = save.companies[static_cast<std::size_t>(c)];
            }
        } else {
            army.companies = default_composition(army.strength, world.company_defs);
        }
        {
            int company_total = 0;
            for (int count : army.companies) {
                company_total += count;
            }
            if (company_total != army.strength) {
                if (save.has_companies && !save.has_roster && world.company_defs.size() < 4) {
                    // A legacy four-count save under a smaller catalogue cannot
                    // hold all four counts; rebalance the saved strength across
                    // the types that exist instead of silently shrinking.
                    army.companies = default_composition(army.strength, world.company_defs);
                } else {
                    // Keep the roster authoritative if a hand-edited save has a
                    // mismatched total: clamp strength to the companies present.
                    army.strength = std::clamp(company_total, 0, kMaxArmyStrength);
                }
            }
        }
        if (save.has_tile && tile_is_land(world, save.tile_x, save.tile_z)) {
            if (tile_occupied(world, save.tile_x, save.tile_z)) {
                error = "Army tile is occupied by another army.";
                return false;
            }
            place_army_on_tile(world, army, save.tile_x, save.tile_z);
        } else {
            int init_x = settlement_tile_x(world, save.province);
            int init_z = settlement_tile_z(world, save.province);
            if (!find_free_tile_in_province(world, save.province, init_x, init_z)) {
                error = "No free tile for an army in its province.";
                return false;
            }
            place_army_on_tile(world, army, init_x, init_z);
        }
        army.movement = save.has_movement ? std::clamp(save.movement, 0, kArmyMovementPoints) : kArmyMovementPoints;
        // A siege investment needs the army's tile, so validate it only after
        // the tile has been established.
        if (save.has_siege_target && save.siege_target >= 0 && save.siege_target < static_cast<int>(world.provinces.size()) &&
            world.provinces[static_cast<std::size_t>(save.siege_target)].owner != army.faction &&
            army_adjacent_to_settlement(world, army, save.siege_target)) {
            army.siege_target = save.siege_target;
        }
        world.armies.push_back(std::move(army));
    }
    world.player_faction = player;
    refresh_faction_totals(world);
    refresh_explored(world);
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

bool load_world_file(World& world, const std::string& path, std::string& error, const ScenarioDef* scenario) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "No saved campaign found at: " + path;
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    World loaded;
    if (!deserialize_world(buffer.str(), loaded, error, scenario)) {
        return false;
    }
    world = std::move(loaded);
    error.clear();
    return true;
}

}  // namespace italianwars
