#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace italianwars {

// Scenario content: a scenario, its four powers, its twelve provinces and
// (Phase 2B) the three building lines' costs/turns/effects. Company rosters and
// character tables remain in code for now; see docs/plans/ENGINE_PLAN.md.
struct Rgb {
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
};

struct PowerDef {
    std::string id;
    std::string name;
    std::string army_name;
    std::string seat;
    Rgb color;
    int capital_province = 0;
    int starting_strength = 9;
    int starting_provinces = 3;
    std::array<std::string, 3> taglines{};
};

// Phase 2A: province definitions. The index into ScenarioDef::provinces is
// the map province id (0-11); the string id is the stable content key. Seeds
// are map cell coordinates (the 3D map geometry itself remains generated).
struct ProvinceDef {
    std::string id;
    std::string name;
    std::string settlement;
    std::string owner_id;     // stable power id from ScenarioDef::powers
    int owner = 0;            // resolved power index
    int income = 0;
    int garrison = 0;
    int seed_x = 0;
    int seed_y = 0;
    // Optional river name running through this province (at most 32 chars; "" = none). A river adds
    // +1 defence in auto-resolve and +4 starting morale to a fought battle's
    // defender; it is static scenario content, not saved state.
    std::string river;
    // Starting development, in the same order as ScenarioDef::building_types.
    // The parser fills named_buildings from JSON, then resolves it into this
    // vector after the building catalogue has been read.
    std::vector<int> buildings;
    std::map<std::string, int> named_buildings;
};

// Phase 2D: the four company types stay in their runtime order (pikes, swords,
// crossbows, cavalry). A scenario can set their names/costs, default roster
// shares, battle stats and the 4x4 attacker-vs-target matchup matrix.
struct CompanyDef {
    std::string id;
    std::string name;       // e.g. Pikes (panel/recruit tooltip)
    std::string short_name; // e.g. PIKE (recruit button)
    std::string unit_name;  // e.g. Pike Block (battlefield)
    std::string description;  // optional; shown in the unit detail scroll
    int recruit_cost = 0;
    float default_share = 0.0f;
    float speed = 2.5f;
    float melee_dps = 2.0f;
    float ranged_dps = 0.0f;
    float range = 0.0f;
    float reload = 0.0f;
    float morale = 82.0f;
    float charge = 1.0f;
    // v1.32.0: engine battle behaviour/presentation for this unit. Any number
    // of data units may share one of the four engine battle types.
    std::string battle_type = "swords";  // pikes | swords | crossbows | cavalry
    // This company's multiplier against each target company, row-major N x N.
    std::vector<float> matchup;
};

// v1.30: data-driven building catalogue. Any number of buildings (at least
// one), each with its own max level (costs.size(), 1-20). Effect fields are an
// engine-owned vocabulary: income, defence, recruitment discount/unlock and
// fortification (the wall pool used by bombardment/siege). The first three
// buildings map onto the legacy market/walls/barracks fields and the v8 save
// slots; extra buildings are saved in order after them.
struct BuildingDef {
    std::string id;
    std::string name;
    std::string description;
    std::vector<int> costs;
    std::vector<int> turns;
    int income_per_level = 0;
    int defence_per_level = 0;
    int recruitment_discount_per_level = 0;
    int fortification_per_level = 0;
    int recruitment_unlock_level = 0;
};

// Data-driven traits and ancillaries: name, optional description and the
// command/morale effects applied by character_bonus. New entries need only
// scenario JSON; the engine looks effects up by name.
struct TraitDef {
    std::string name;
    std::string description;
    int command = 0;
    int morale = 0;
};

struct AncillaryDef {
    std::string name;
    std::string description;
    int command = 0;
    int morale = 0;
};

// Automatic starting-trait rule for one base Command value (1-5): used for
// characters without explicit traits and for Captains/births.
struct TraitRule {
    int command = 1;
    std::vector<std::string> traits;
    std::vector<std::string> ancillaries;
};

// Phase 2C: initial characters. The index is the runtime Character id; links
// are indexes into this array. Traits/ancillaries can be given explicitly;
// otherwise the scenario trait_rules supply them. A scenario without a
// characters array keeps using the built-in family templates.
struct CharacterDef {
    std::string name;
    std::string faction_id;
    int faction = 0;
    int birth_year = 1500;
    int command = 1;
    bool can_command = false;
    bool female = false;
    int father = -1;
    int mother = -1;
    int spouse = -1;
    std::vector<int> children;
    std::vector<std::string> traits;
    std::vector<std::string> ancillaries;
    bool has_traits = false;
    bool has_ancillaries = false;
};

// v1.40: map geometry is data. The map files (JSON plus PNG grids) define
// the grid size, cell elevation, cell-to-province mapping, palette and rivers;
// provinces and powers are no longer fixed counts.
struct RiverDef {
    std::string name;
    std::vector<std::pair<float, float>> points;
};

struct MapDef {
    std::string id;
    int width = 0;
    int height = 0;
    std::vector<std::string> province_ids;
    std::vector<float> elevation;   // (width + 1) * (height + 1) vertex heights, 0..1
    std::vector<int> province_cells;  // width * height; -1 = sea
    std::vector<RiverDef> rivers;
    std::vector<std::array<unsigned char, 3>> palette;
    std::array<unsigned char, 3> sea{0, 0, 0};
    std::string hash;               // strong content hash for save identity
    std::string legacy_hash;        // v1.40.0 hash, accepted for old saves
};

struct ScenarioDef {
    int schema_version = 1;
    std::string id = "italy_1508";
    std::string title = "The Italian Wars";
    int year = 1508;
    int season = 0;
    int starting_treasury = 160;
    std::vector<PowerDef> powers;
    std::vector<ProvinceDef> provinces;
    MapDef map;
    std::vector<BuildingDef> building_types;
    std::vector<CharacterDef> characters;
    std::vector<CompanyDef> companies;
    // v1.29: data-driven character content. Empty vectors in a programmatic
    // ScenarioDef fall back to the built-in defaults in make_world.
    std::vector<TraitDef> traits;
    std::vector<AncillaryDef> ancillaries;
    std::vector<TraitRule> trait_rules;
    std::vector<std::string> male_names;
    std::vector<std::string> female_names;
    // Presence flags: an explicit empty traits/ancillaries array means "none",
    // while an absent section falls back to the built-in definitions.
    bool traits_supplied = false;
    bool ancillaries_supplied = false;
};

constexpr int kScenarioPowerMin = 2;  // at least two sides; no upper cap

// Built-in/base company definitions (also the fallback for old scenario files).
std::vector<CompanyDef> default_company_defs();
// Built-in fallbacks for scenarios without trait/ancillary/name-pool sections.
std::vector<TraitDef> default_trait_defs();
std::vector<AncillaryDef> default_ancillary_defs();
std::vector<TraitRule> default_trait_rules();
std::vector<std::string> default_male_names();
std::vector<std::string> default_female_names();

// Phase 3A: a data-only mod pack. A mod is a directory with mod.json and
// data/scenario.json, or additive data/patches/*.json / data/campaigns/*.json.
// Dependencies/load order are supported by resolve_mod_chain below.
struct ModManifest {
    int schema_version = 1;
    std::string id;
    std::string title;
    std::string version;
    std::string engine_version;
    std::string license;
    std::string mod_dir;
    std::string scenario_path;  // may be empty for patch-only / campaign-only mods
    std::vector<std::string> patch_paths;  // v1.33: data/patches/*.json, sorted
    std::vector<std::string> data_paths;
    std::vector<std::string> asset_paths;
    std::vector<std::string> script_paths;
    std::vector<std::string> dependencies;
    std::vector<std::string> load_after;
    std::vector<std::string> load_before;
    int script_api = 1;
    bool experimental = false;
};

// Phase 3B: resolve a set of mods into load order. Dependencies are loaded
// automatically from a sibling folder (same parent directory as the mod, by
// dependency id) if they were not passed explicitly; dependencies and
// load_after/load_before edges are honoured. Full-scenario mods: the caller
// uses the last mod's data/scenario.json; every selected/auto-loaded mod has a
// complete scenario. Dependencies/load order must not form a cycle.
bool resolve_mod_chain(const std::vector<std::string>& mod_dirs, std::vector<ModManifest>& out,
                       std::string& error);

std::string engine_version();

// Space-separated semver range tokens, e.g. ">=1.15.0 <2.0.0" or "=1.15.0".
bool version_satisfies(const std::string& range, const std::string& version);

// Load and validate mod.json, check the engine-version range and require
// data/scenario.json. Does not load assets/scripts or merge dependencies.
bool load_mod_manifest(const std::string& mod_dir, ModManifest& out, std::string& error);

// Phase 3B asset overlay: return the mod's copy of a relative asset path when it
// exists, otherwise the base asset path. Base/overlay may be empty or relative.
std::string resolve_asset_file(const std::string& base_root, const std::string& overlay_root,
                               const std::string& relative);
// Layered version: overlay_roots are in load order; later roots win.
std::string resolve_asset_file(const std::string& base_root, const std::vector<std::string>& overlay_roots,
                               const std::string& relative);

// v1.31: campaign registry. The base campaign is data/italy_1508.json; further
// campaigns are the JSON files under data/campaigns/ (base and each loaded mod
// in load order). A later pack's file replaces an earlier campaign with the
// same id. Discovery is sorted by filename within each directory.
struct CampaignInfo {
    std::string id;
    std::string title;
    std::string path;
};
std::vector<CampaignInfo> discover_campaigns(const std::string& base_data_dir,
                                             const std::vector<std::string>& mod_dirs);

// The built-in scenario is the fallback when assets/data/italy_1508.json is
// missing or invalid. It matches the original hard-coded v1.11.0 values.
ScenarioDef default_scenario();

// Load a scenario JSON file. Validation is strict: errors name the field.
bool load_scenario_file(const std::string& path, ScenarioDef& out, std::string& error);
// Load a map definition (JSON + PNG grids) from a path/directory. Used by the
// scenario loader and by tools/tests; search roots include the path itself,
// ./assets/data, and the scenario directory for relative references.
bool load_map_def(const std::string& reference, const std::string& base_dir, MapDef& out, std::string& error);
// v1.33: load a scenario and apply additive content patches (data/patches/*.json
// on mods) in order. Patch arrays of entries merge by id/name/command; new
// entries append; other values replace. Character entries merge by name.
bool load_scenario_with_patches(const std::string& path, const std::vector<std::string>& patch_paths,
                                ScenarioDef& out, std::string& error);

} // namespace italianwars
