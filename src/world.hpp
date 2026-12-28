#pragma once

#include "content.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace italianwars {

struct MapPos {
    float x = 0.0f;
    float z = 0.0f;
};

struct Faction {
    std::string name;
    std::string army_name;
    Rgb color;
    int treasury = 0;
    int income = 0;
    int province_count = 0;
    int capital_province = 0;
};

struct Province {
    int id = -1;
    int owner = -1;
    std::string name;        // region name, e.g. Lombardy
    std::string settlement;  // city name, e.g. Milan
    MapPos seed;             // settlement position on the 3D map
    int income = 0;          // base income before buildings
    int garrison = 0;
    std::string river;       // static scenario field; "" = no river
    bool capital = false;
    // Province development. Market adds income, walls add fortification,
    // barracks enable recruitment away from the capital (and discount it).
    int market = 0;
    int walls = 0;
    int barracks = 0;
    // One project per province; build_type < 0 means nothing is being built.
    int build_type = -1;
    int build_target = 0;
    int build_turns = 0;
    // Levels for building indices 3+ (0-2 remain market/walls/barracks for
    // save compatibility); building_level()/set_building_level() hide this.
    std::vector<int> extra_buildings;
};

// A permanent character record. Armies keep a snapshot of their general's
// name/command/traits/ancillaries for the battle and panel code, but this is
// the authoritative record for family links, aging, marriage and succession.
struct Character {
    int id = -1;
    int faction = -1;
    std::string name;
    int birth_year = 1508;
    int command = 1;
    bool can_command = false;
    bool female = false;
    std::vector<std::string> traits;
    std::vector<std::string> ancillaries;
    int father_id = -1;
    int mother_id = -1;
    int spouse_id = -1;
    std::vector<int> children;
    bool alive = true;
    int death_year = 0;
};

struct Army {
    int faction = -1;
    int province = -1;       // derived from tile_x/tile_z
    int tile_x = -1;         // campaign land tile (0..map_w-1)
    int tile_z = -1;         // campaign land tile (0..map_h-1)
    std::string name;
    int strength = 0;
    int moves_left = 1;      // legacy one-province action (old API/tests)
    int movement = 0;        // tile movement points for the tile campaign
    // A general commands the army. Command (1-5) is a morale bonus in a
    // fought battle and a small modifier in auto-resolve. Generals are army
    // commanders, not separate map pieces.
    std::string general;
    int general_id = -1;
    int command = 1;
    // Snapshot of the commanding Character's traits and ancillaries. The
    // Character record is authoritative; these copies keep the panel and battle
    // code simple.
    std::vector<std::string> traits;
    std::vector<std::string> ancillaries;
    // Company roster, one count per data company type (World.company_defs).
    // Each company is ten men; their sum is strength and is capped at
    // kMaxArmyStrength.
    std::vector<int> companies;
    // The adjacent province this army is besieging, or -1. A siege is a
    // persistent commitment: the army stays in its own province and may move
    // or assault to break it.
    int siege_target = -1;
    MapPos pos;
};


struct World;

// Sum a general's trait and ancillary effects from the world's (scenario)
// definitions. Unknown names contribute nothing.
struct CharacterBonus {
    int command = 0;
    int morale = 0;
};
CharacterBonus character_bonus(const World& world, const Army& army);
int effective_command(const World& world, const Army& army);      // base command + bonuses, clamped 0-5
int battle_morale_bonus(const World& world, const Army& army);    // extra starting morale for a fought battle

const Character* character_by_id(const World& world, int id);
Character* character_by_id(World& world, int id);
int character_age(const World& world, const Character& character);
const Character* army_general_character(const World& world, const Army& army);
// Yearly character phase: deaths, command succession, marriages and births.
void advance_characters(World& world);

// v1.40: the map grid, elevation, provinces, rivers and map size come from
// data (ScenarioDef::map). World.map_w/map_h hold the active grid; elevation is
// stored at (map_w + 1) x (map_h + 1) vertices and ownership per cell.
constexpr float kTileSize = 1.0f;
constexpr float kHeightScale = 30.0f;
constexpr float kSeaLevel = 0.40f;

constexpr int kMusterCost = 35;
// Tile campaign: each army stands on one land tile and spends these points
// moving across tiles. A province is a region of many tiles; several armies
// (even from different factions) can be in it on different tiles.
constexpr int kArmyMovementPoints = 12;
// Player visibility: own provinces are fully visible; elsewhere a land tile is
// visible when a living army of the faction is within this Chebyshev radius.
constexpr int kArmyVisionRadius = 6;
constexpr int kMusterGain = 4;
// Legacy slots for the first three buildings; the catalogue size and each
// building's max level come from World.building_defs.
constexpr int kBuildingMarket = 0;
constexpr int kBuildingWalls = 1;
constexpr int kBuildingBarracks = 2;
constexpr int kMaxArmyStrength = 14;
constexpr int kMaxArmies = 4;  // living field armies per faction

struct PendingDefense {
    bool field = false;          // true = field defense; false = settlement defense
    int attacker = -1;
    int defender_army = -1;      // field defense: the player army attacked
    int province = -1;
    int tile_x = -1;
    int tile_z = -1;
};

enum class GameResult {
    Ongoing = 0,
    Victory = 1,
    Defeat = 2,
};

struct World {
    std::string map_id;
    std::string map_hash;
    int map_w = 0;
    int map_h = 0;
    std::vector<RiverDef> rivers;
    std::vector<float> elevation;  // (map_w + 1) * (map_h + 1) vertex heights
    std::vector<int> province;     // map_w * map_h, -1 for sea
    std::vector<float> river_depth;  // (map_w + 1) * (map_h + 1) carved channel 0..1
    std::vector<Province> provinces;
    std::vector<Faction> factions;
    std::vector<Army> armies;
    std::vector<Character> characters;
    // v1.30: data-driven building catalogue (names/costs/turns/effects/max level).
    std::vector<BuildingDef> building_defs;
    // v1.32.0: company/unit catalogue from the scenario (1-16 types).
    std::vector<CompanyDef> company_defs;
    // v1.29: data-driven character content from the scenario.
    std::vector<TraitDef> trait_defs;
    std::vector<AncillaryDef> ancillary_defs;
    std::vector<TraitRule> trait_rules;
    std::vector<std::string> male_names;
    std::vector<std::string> female_names;

    // Land-border neighbours of each province, sorted and unique.
    std::vector<std::vector<int>> adjacency;
    // Messages produced by the last AI phase, for the client to display.
    std::vector<std::string> last_events;
    // AI attacks on the player settlement queued for the player's defensive
    // choice. Not part of the save; processed immediately after the AI phase.
    std::vector<PendingDefense> pending_defenses;
    GameResult result = GameResult::Ongoing;
    std::string result_reason;

    int player_faction = 0;
    std::string campaign_id;  // scenario id; saved and checked on load
    // v1.36: player explored-memory bitmap (map_w*map_h bytes; 0/1).
    std::vector<unsigned char> explored;
    int turn = 1;
    int season = 0;  // 0 Spring, 1 Summer, 2 Autumn, 3 Winter
    int year = 1508;

    float elevation_at_vertex(int ix, int iz) const;
};

World make_world(int player_faction = 0);
// Phase 1 content: build the base campaign from a validated scenario (powers,
// names/colours, capitals, starting strengths, calendar, starting treasury).
World make_world(int player_faction, const ScenarioDef& scenario);

// Coordinates are in world units: x in [-map_w/2, map_w/2],
// z in [-map_h/2, map_h/2], y is up.
float terrain_height_at(const World& world, float x, float z);
int province_at(const World& world, float x, float z);
float river_depth_at(const World& world, float x, float z);

const std::vector<int>& adjacent_provinces(const World& world, int province);
bool are_adjacent(const World& world, int a, int b);
int army_at(const World& world, int province, int faction);
// Tile campaign helpers. An army's province is derived from its tile.
bool tile_in_bounds(const World& world, int x, int z);
bool tile_is_land(const World& world, int x, int z);
int province_at_tile(const World& world, int x, int z);
bool tile_visible_to_faction(const World& world, int faction, int tile_x, int tile_z);
bool province_visible_to_faction(const World& world, int faction, int province);
// True when a living army would be shown to the faction: its own armies and
// enemy armies standing on a tile the faction can see.
bool army_visible_to_faction(const World& world, int faction, const Army& army);
// v1.37 multi-army field battles: the primary army plus every other living
// friendly army in the battle province (attacker primary may sit outside it).
std::vector<int> field_battle_group(const World& world, int primary_index, int province);
int field_battle_group_strength(const World& world, int primary_index, int province);
// v1.35 fog overlay helpers (CPU-side, testable): a cheap state key that
// changes when the faction's live vision changes, and the 160x160 land mask
// (1 = visible land or sea, 0 = unseen land) sampled by the terrain shader.
unsigned long long fog_visibility_state_key(const World& world, int faction);
std::vector<unsigned char> fog_visibility_mask(const World& world, int faction);
// v1.36: explored memory for the player. refresh_explored marks land tiles
// currently visible; tile_explored/tile-level overlay: 2 live, 1 remembered,
// 0 unseen (sea 2). Explored memory survives save/load.
void refresh_explored(World& world);
bool tile_explored(const World& world, int x, int z);
std::vector<unsigned char> fog_overlay_mask(const World& world, int faction);
MapPos tile_center(const World& world, int x, int z);
int army_at_tile(const World& world, int x, int z, int ignore_army = -1);
bool tile_occupied(const World& world, int x, int z, int ignore_army = -1);
void place_army_on_tile(World& world, Army& army, int x, int z);
bool find_free_tile_in_province(const World& world, int province, int& x, int& z);
int settlement_tile_x(const World& world, int province);
int settlement_tile_z(const World& world, int province);
// Move across land tiles with movement points. A destination held by a
// hostile army is a field battle; an enemy settlement tile is a province
// attack; otherwise the army moves there (one army per tile).
std::string order_army_move_to_tile(World& world, int army_index, int target_x, int target_z);
// Auto-resolve a field battle between two armies on the same tile.
std::string resolve_field_battle(World& world, int attacker_index, int defender_index);
// Auto-resolve an AI/player province attack from the army's tile at the
// settlement; the defender is the owner's army standing on the settlement tile.
std::string resolve_province_attack_tile(World& world, int attacker_index, int target_province);
int defense_strength_at_tile(const World& world, int province, int tile_x, int tile_z);
// True when the army stands on a land tile adjacent (four-neighbour) to the
// province's settlement tile; siege investment and bombardment need this.
bool army_adjacent_to_settlement(const World& world, const Army& army, int province);
std::string apply_field_battle_result(World& world, int attacker_index, int defender_index, bool attacker_won,
                                      float attacker_survival, float defender_survival);
std::string apply_province_battle_result_tile(World& world, int army_index, int target_province, bool attacker_won,
                                              float attacker_survival, float defender_survival);
std::string apply_defense_battle_result(World& world, int attacker_index, int target_province, bool player_won,
                                        float attacker_survival, float defender_survival);
std::vector<std::pair<int, int>> tile_path(const World& world, int from_x, int from_z, int to_x, int to_z,
                                          int max_steps, int ignore_army = -1);
int defense_strength(const World& world, int province);
// River terrain: +1 defence in auto-resolve, +4 starting morale for the
// defender in a fought battle. Both are 0 for a province without a river.
int river_defence_bonus(const World& world, int province);
int river_morale_bonus(const World& world, int province);
// 64x64 battle-site elevation grid sampled around the province's settlement
// on target-province land only, normalised into the battle height range.
std::vector<float> campaign_battle_site(const World& world, int province);
// Same local site, but centred on a campaign tile (the tile where the
// battle takes place) and kept on that province's land.
std::vector<float> campaign_battle_site_tile(const World& world, int tile_x, int tile_z);

int faction_income(const World& world, int faction);
bool can_muster(const World& world, int faction);

// Construction and province economy.
int province_income(const World& world, int province);
int walls_bonus(const World& world, const Province& province);
int building_level(const World& world, const Province& province, int type);
void set_building_level(World& world, Province& province, int type, int level);
int building_max_level(const World& world, int type);
int fortification_level(const World& world, const Province& province);
bool reduce_fortification(World& world, Province& province);
int building_cost(const World& world, int type, int target_level);
int building_turns(const World& world, int type, int target_level);
const char* building_name(const World& world, int type);
bool can_start_build(const World& world, int province, int faction, int type);
std::string start_build(World& world, int province, int faction, int type);
void advance_construction(World& world);
std::string muster_army(World& world, int faction);

// Recruitment / unit rosters. Company types are indices into World.company_defs.
std::vector<int> default_composition(int strength);
std::vector<int> default_composition(int strength, const std::vector<CompanyDef>& defs);
int recruit_cost(int type);
int recruit_cost(const World& world, int type);
int recruit_cost_at(const World& world, int province, int type);
// Shared rules/UI check: the capital always allows recruitment; elsewhere any
// building whose level reaches its recruitment_unlock_level unlocks it.
bool recruitment_enabled_at(const World& world, int province, int faction);
const char* company_name(int type);
const char* company_name(const World& world, int type);
// Engine battle type index (0 pikes, 1 swords, 2 crossbows, 3 cavalry) for a
// data company; unknown types fall back to swords.
int company_battle_type(const World& world, int type);
std::string recruit_company(World& world, int faction, int type);
std::string recruit_company_at(World& world, int province, int faction, int type, int army_index = -1);
// v1.38: retrain an army in place to the catalogue's default company mix for
// its current strength (same strength, no new companies); costs kRetrainCost.
constexpr int kRetrainCost = 25;
std::string retrain_army(World& world, int province, int faction, int army_index);

// Move the army to an adjacent province. If the target is owned by another
// faction, resolve an auto-battle. Returns a player-facing message; an empty
// message means nothing happened.
std::string order_army_move(World& world, int army_index, int target_province);

// Siege first slice: spend the army's move bombarding a walled adjacent
// province. Each bombardment lowers its Walls level by one (no battle, no
// capture); storm the province when the walls are down.
std::string bombard_walls(World& world, int army_index, int target_province);

// Persistent siege: invest in an adjacent enemy province with walls. The army
// stays in place; each end of turn the siege reduces walls (then garrison).
// When walls and garrison are gone and no defending army remains, the
// province surrenders and the besieger occupies it. Moving or attacking
// breaks the siege.
std::string begin_siege(World& world, int army_index, int target_province);
void advance_sieges(World& world);

// Apply the result of a player-fought 3D battle. The player is always the
// attacker. Survival fractions describe the effective (non-routing) men left
// as a fraction of the side's starting men.
std::string apply_battle_result(World& world, int army_index, int target_province,
                                bool attacker_won, float attacker_survival, float defender_survival);

void evaluate_result(World& world);
// Resolve the AI turn and collect its messages in world.last_events.
void run_ai_turn(World& world, bool defer_player_attacks = false);
// AI phase followed by income, season advance and movement reset.
void play_turn(World& world);
// Income, season advance and movement reset without the AI phase.
void end_turn(World& world);

const char* season_name(int season);

// Campaign save/load. The format is a small versioned text format; static
// world data (map, names, colours, incomes) is not stored in the file.
std::string serialize_world(const World& world);
bool deserialize_world(const std::string& text, World& out, std::string& error,
                       const ScenarioDef* scenario = nullptr);
bool save_world_file(const World& world, const std::string& path, std::string& error);
bool load_world_file(World& world, const std::string& path, std::string& error,
                     const ScenarioDef* scenario = nullptr);

}  // namespace italianwars
