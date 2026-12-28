#include "world.hpp"
#include "battle.hpp"
#include "content.hpp"
#include "scripting.hpp"
#include "family.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Base-map dimensions for the existing test fixtures (custom maps are tested
// separately through ScenarioDef::map).
constexpr int kMapW = 160;
constexpr int kMapH = 160;

int failures = 0;

void check(bool condition, const char* expression, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAIL line %d: %s\n", line, expression);
        ++failures;
    }
}

#define CHECK(condition) check((condition), #condition, __LINE__)

bool place_army_adjacent_to_settlement(italianwars::World& world, int army_index, int province) {
    if (army_index < 0 || army_index >= static_cast<int>(world.armies.size())) {
        return false;
    }
    const int sx = italianwars::settlement_tile_x(world, province);
    const int sz = italianwars::settlement_tile_z(world, province);
    const int dx[4] = {1, -1, 0, 0};
    const int dz[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; ++d) {
        const int nx = sx + dx[d];
        const int nz = sz + dz[d];
        if (italianwars::tile_is_land(world, nx, nz) && !italianwars::tile_occupied(world, nx, nz)) {
            italianwars::place_army_on_tile(world, world.armies[static_cast<std::size_t>(army_index)], nx, nz);
            world.armies[static_cast<std::size_t>(army_index)].movement = italianwars::kArmyMovementPoints;
            world.armies[static_cast<std::size_t>(army_index)].moves_left = 1;
            return true;
        }
    }
    return false;
}

}  // namespace

int main() {
    using namespace italianwars;

    // Family data is internally consistent and covers every starting general.
    {
        std::set<std::string> names;
        int roots[4] = {0, 0, 0, 0};
        int counts[4] = {0, 0, 0, 0};
        for (const FamilyMember& member : family_members()) {
            CHECK(member.faction >= 0 && member.faction < 4);
            CHECK(names.insert(member.name).second);
            ++counts[member.faction];
            if (member.father < 0 && member.mother < 0 && (member.can_command || !member.children.empty())) {
                ++roots[member.faction];
            }
            for (int child : member.children) {
                CHECK(child >= 0 && child < static_cast<int>(family_members().size()));
                if (child >= 0 && child < static_cast<int>(family_members().size())) {
                    CHECK(family_members()[static_cast<std::size_t>(child)].father == member.id);
                }
            }
        }
        for (int faction = 0; faction < 4; ++faction) {
            CHECK(counts[faction] >= 8);
            CHECK(roots[faction] == 4);
        }
        const World world = make_world();
        for (const Army& army : world.armies) {
            CHECK(!army.general.empty());
            CHECK(find_family_member(army.general) != nullptr);
        }
    }

    // Permanent character records back every starting general; army snapshots
    // mirror them and family links are valid.
    {
        World world = make_world();
        CHECK(world.characters.size() >= 30);
        for (const Army& army : world.armies) {
            CHECK(army.general_id >= 0);
            const Character* character = character_by_id(world, army.general_id);
            CHECK(character != nullptr);
            if (character != nullptr) {
                CHECK(character->name == army.general);
                CHECK(character->command == army.command);
                CHECK(character->traits == army.traits);
                CHECK(character->ancillaries == army.ancillaries);
                CHECK(character->alive);
                CHECK(character->faction == army.faction);
            }
        }
        for (const Character& character : world.characters) {
            if (character.father_id >= 0) {
                const Character* father = character_by_id(world, character.father_id);
                CHECK(father != nullptr);
                if (father != nullptr) {
                    CHECK(std::find(father->children.begin(), father->children.end(), character.id) !=
                          father->children.end());
                }
            }
            if (character.spouse_id >= 0) {
                const Character* spouse = character_by_id(world, character.spouse_id);
                CHECK(spouse != nullptr);
                if (spouse != nullptr) {
                    CHECK(spouse->spouse_id == character.id);
                }
            }
        }
    }

    // Aging out a general triggers death and command succession by an adult
    // son; the old general is retained for the family tree.
    {
        World world = make_world();
        const int old_id = world.armies[0].general_id;
        Character* old = character_by_id(world, old_id);
        CHECK(old != nullptr);
        if (old != nullptr) {
            old->birth_year = world.year - 80;
        }
        advance_characters(world);
        const Character* dead = character_by_id(world, old_id);
        CHECK(dead != nullptr);
        if (dead != nullptr) {
            CHECK(!dead->alive);
            CHECK(dead->death_year == world.year);
        }
        CHECK(world.armies[0].general_id != old_id);
        const Character* successor = character_by_id(world, world.armies[0].general_id);
        CHECK(successor != nullptr);
        if (successor != nullptr) {
            CHECK(successor->alive);
            CHECK(successor->faction == 0);
            CHECK(!successor->female);
            CHECK(world.armies[0].general == successor->name);
            CHECK(world.armies[0].traits == successor->traits);
        }
        // Deaths and successors are part of the saved character state.
        const std::string saved = serialize_world(world);
        World loaded;
        std::string error;
        CHECK(deserialize_world(saved, loaded, error));
        CHECK(error.empty());
        CHECK(loaded.armies[0].general_id == world.armies[0].general_id);
        const Character* loaded_dead = character_by_id(loaded, old_id);
        CHECK(loaded_dead != nullptr);
        if (loaded_dead != nullptr) {
            CHECK(!loaded_dead->alive);
            CHECK(loaded_dead->death_year == world.year);
        }
    }

    // An unmarried adult woman can find a husband at court, and a young
    // married couple can have children over the years.
    {
        World world = make_world();
        const Character* vittoria_before = nullptr;
        for (const Character& character : world.characters) {
            if (character.name == "Vittoria Colonna") {
                vittoria_before = &character;
                break;
            }
        }
        CHECK(vittoria_before != nullptr);
        const int vittoria_id = vittoria_before != nullptr ? vittoria_before->id : -1;
        Character* vittoria = character_by_id(world, vittoria_id);
        if (vittoria != nullptr) {
            vittoria->spouse_id = -1;
            vittoria->birth_year = world.year - 20;
        }
        advance_characters(world);
        const Character* married = character_by_id(world, vittoria_id);
        CHECK(married != nullptr);
        if (married != nullptr) {
            CHECK(married->spouse_id >= 0);
            const Character* husband = character_by_id(world, married->spouse_id);
            CHECK(husband != nullptr);
            if (husband != nullptr) {
                CHECK(husband->spouse_id == married->id);
                CHECK(!husband->female);
                CHECK(husband->faction == married->faction);
            }
        }

        const int francesco_id = [&]() {
            for (const Character& character : world.characters) {
                if (character.name == "Francesco Maria della Rovere") {
                    return character.id;
                }
            }
            return -1;
        }();
        const int eleonora_id = [&]() {
            for (const Character& character : world.characters) {
                if (character.name == "Eleonora Gonzaga") {
                    return character.id;
                }
            }
            return -1;
        }();
        CHECK(francesco_id >= 0);
        CHECK(eleonora_id >= 0);
        Character* francesco = character_by_id(world, francesco_id);
        Character* eleonora = character_by_id(world, eleonora_id);
        if (francesco != nullptr && eleonora != nullptr) {
            francesco->birth_year = world.year - 22;
            eleonora->birth_year = world.year - 20;
            francesco->children.clear();
        }
        bool born = false;
        for (int step = 0; step < 25 && !born; ++step) {
            world.year += 1;
            advance_characters(world);
            for (const Character& child : world.characters) {
                if (child.father_id == francesco_id && child.mother_id == eleonora_id) {
                    born = true;
                    break;
                }
            }
        }
        CHECK(born);
    }

    // Phase 3A mod loader: manifest + data/scenario.json validation, engine
    // version range checking, and the sample mod loading the base scenario.
    {
        CHECK(engine_version() != "0.0.0");
        CHECK(version_satisfies(">=1.0.0 <2.0.0", engine_version()));
        CHECK(!version_satisfies("<1.0.0", engine_version()));
        CHECK(version_satisfies("=1.14.0", "1.14.0"));
        CHECK(version_satisfies(">=1.0", "1.15.0"));
        CHECK(!version_satisfies("garbage", "1.15.0"));
        ModManifest manifest;
        std::string mod_error;
        const std::string sample_mod = std::string(ITALIAN_WARS_SOURCE_DIR) + "/tools/iw_examples/sample-mod";
        CHECK(load_mod_manifest(sample_mod, manifest, mod_error));
        CHECK(manifest.id == "sample-mod");
        CHECK(manifest.engine_version == ">=1.0.0 <2.0.0");
        CHECK(manifest.scenario_path.find("data/scenario.json") != std::string::npos);
        ScenarioDef mod_scenario;
        CHECK(load_scenario_file(manifest.scenario_path, mod_scenario, mod_error));
        CHECK(serialize_world(make_world(0, mod_scenario)) == serialize_world(make_world(0)));
        ModManifest missing;
        CHECK(!load_mod_manifest(std::string(ITALIAN_WARS_SOURCE_DIR) + "/tools/iw_examples/no-such-mod", missing, mod_error));
        CHECK(!load_mod_manifest(std::string(ITALIAN_WARS_SOURCE_DIR) + "/tools/iw_examples", missing, mod_error));
        // Phase 3B asset overlay: mod file wins; missing mod file falls back to base.
        {
            const std::filesystem::path base = std::filesystem::temp_directory_path() / "italian_wars_assets_base";
            const std::filesystem::path overlay = std::filesystem::temp_directory_path() / "italian_wars_assets_overlay";
            std::error_code ec;
            std::filesystem::remove_all(base, ec);
            std::filesystem::remove_all(overlay, ec);
            std::filesystem::create_directories(base / "ui");
            std::filesystem::create_directories(overlay / "ui");
            { std::ofstream(base / "ui" / "crest_france.png") << "base"; }
            { std::ofstream(overlay / "ui" / "crest_france.png") << "mod"; }
            CHECK(resolve_asset_file(base.string(), overlay.string(), "ui/crest_france.png") ==
                  (overlay / "ui" / "crest_france.png").string());
            CHECK(resolve_asset_file(base.string(), overlay.string(), "ui/wood.jpg") ==
                  (base / "ui" / "wood.jpg").string());
            CHECK(resolve_asset_file(base.string(), "", "ui/crest_france.png") ==
                  (base / "ui" / "crest_france.png").string());
            const std::filesystem::path overlay2 = std::filesystem::temp_directory_path() / "italian_wars_assets_overlay2";
            std::filesystem::remove_all(overlay2, ec);
            std::filesystem::create_directories(overlay2 / "ui");
            { std::ofstream(overlay2 / "ui" / "crest_france.png") << "mod2"; }
            CHECK(resolve_asset_file(base.string(), std::vector<std::string>{overlay.string(), overlay2.string()},
                                     "ui/crest_france.png") == (overlay2 / "ui" / "crest_france.png").string());
            CHECK(resolve_asset_file(base.string(), std::vector<std::string>{overlay.string(), overlay2.string()},
                                     "ui/wood.jpg") == (base / "ui" / "wood.jpg").string());
            std::filesystem::remove_all(overlay2, ec);
            std::filesystem::remove_all(base, ec);
            std::filesystem::remove_all(overlay, ec);
        }
        // Phase 3B load order: dependency auto-discovery, topological order,
        // explicit load_before and cycle/missing-dependency errors.
        {
            const std::filesystem::path root = std::filesystem::temp_directory_path() / "italian_wars_modchain";
            std::error_code ec;
            std::filesystem::remove_all(root, ec);
            auto make_mod = [&](const char* directory, const char* id, const std::string& extra) {
                const std::filesystem::path dir = root / directory;
                std::filesystem::create_directories(dir / "data");
                std::filesystem::create_directories(dir / "assets");
                { std::ofstream(dir / "data" / "scenario.json") << "{}"; }
                std::ofstream(dir / "mod.json")
                    << "{\"schema_version\":1,\"id\":\"" << id << "\",\"title\":\"" << id
                    << "\",\"version\":\"1.0.0\",\"engine_version\":\">=0.0.0\",\"license\":\"CC BY-NC-SA 4.0\","
                       "\"data\":[\"data\"],\"assets\":[\"assets\"]" << extra << "}";
                return dir.string();
            };
            const std::string lib = make_mod("lib", "lib", "");
            const std::string total = make_mod("total", "total", ",\"dependencies\":[\"lib\"]");
            const std::string first = make_mod("first", "first", "");
            const std::string second = make_mod("second", "second", ",\"load_before\":[\"first\"]");
            std::vector<ModManifest> chain;
            std::string chain_error;
            CHECK(resolve_mod_chain({total}, chain, chain_error));
            CHECK(chain.size() == 2);
            CHECK(chain[0].id == "lib");
            CHECK(chain[1].id == "total");
            CHECK(resolve_mod_chain({total, lib}, chain, chain_error));
            CHECK(chain.size() == 2 && chain[0].id == "lib" && chain[1].id == "total");
            CHECK(resolve_mod_chain({second, first}, chain, chain_error));
            CHECK(chain.size() == 2 && chain[0].id == "second" && chain[1].id == "first");
            const std::string cycle_a = make_mod("cycle_a", "cycle_a", ",\"dependencies\":[\"cycle_b\"]");
            const std::string cycle_b = make_mod("cycle_b", "cycle_b", ",\"dependencies\":[\"cycle_a\"]");
            CHECK(!resolve_mod_chain({cycle_a, cycle_b}, chain, chain_error));
            CHECK(chain_error.find("cycle") != std::string::npos);
            const std::string missing = make_mod("missing", "missing", ",\"dependencies\":[\"nowhere\"]");
            CHECK(!resolve_mod_chain({missing}, chain, chain_error));
            CHECK(chain_error.find("missing dependency") != std::string::npos);
            std::filesystem::remove_all(root, ec);
        }
    }

    // Phase 1 scenario data: the JSON asset loads, matches the built-in
    // fallback exactly, and a modified scenario changes the campaign powers
    // without changing the rules.
    {
        ScenarioDef builtin = default_scenario();
        ScenarioDef loaded;
        std::string error;
        const std::string scenario_path = std::string(ITALIAN_WARS_SOURCE_DIR) + "/assets/data/italy_1508.json";
        CHECK(load_scenario_file(scenario_path, loaded, error));
        CHECK(error.empty());
        CHECK(loaded.schema_version == 1);
        CHECK(loaded.id == builtin.id);
        CHECK(loaded.title == builtin.title);
        CHECK(loaded.year == builtin.year);
        CHECK(loaded.season == builtin.season);
        CHECK(loaded.starting_treasury == builtin.starting_treasury);
        for (int i = 0; i < static_cast<int>(loaded.powers.size()); ++i) {
            CHECK(loaded.powers[static_cast<std::size_t>(i)].id == builtin.powers[static_cast<std::size_t>(i)].id);
            CHECK(loaded.powers[static_cast<std::size_t>(i)].name == builtin.powers[static_cast<std::size_t>(i)].name);
            CHECK(loaded.powers[static_cast<std::size_t>(i)].army_name == builtin.powers[static_cast<std::size_t>(i)].army_name);
            CHECK(loaded.powers[static_cast<std::size_t>(i)].color.r == builtin.powers[static_cast<std::size_t>(i)].color.r);
            CHECK(loaded.powers[static_cast<std::size_t>(i)].capital_province ==
                  builtin.powers[static_cast<std::size_t>(i)].capital_province);
            CHECK(loaded.powers[static_cast<std::size_t>(i)].starting_strength ==
                  builtin.powers[static_cast<std::size_t>(i)].starting_strength);
        }
        for (int i = 0; i < static_cast<int>(loaded.provinces.size()); ++i) {
            const ProvinceDef& a = loaded.provinces[static_cast<std::size_t>(i)];
            const ProvinceDef& b = builtin.provinces[static_cast<std::size_t>(i)];
            CHECK(a.id == b.id);
            CHECK(a.name == b.name);
            CHECK(a.settlement == b.settlement);
            CHECK(a.owner_id == b.owner_id);
            CHECK(a.owner == b.owner);
            CHECK(a.income == b.income);
            CHECK(a.garrison == b.garrison);
            CHECK(a.seed_x == b.seed_x);
            CHECK(a.seed_y == b.seed_y);
            CHECK(a.buildings == b.buildings);
        }
        CHECK(loaded.building_types.size() == builtin.building_types.size());
        for (int i = 0; i < static_cast<int>(loaded.building_types.size()); ++i) {
            const BuildingDef& a = loaded.building_types[static_cast<std::size_t>(i)];
            const BuildingDef& b = builtin.building_types[static_cast<std::size_t>(i)];
            CHECK(a.id == b.id);
            CHECK(a.name == b.name);
            CHECK(a.costs == b.costs);
            CHECK(a.turns == b.turns);
            CHECK(a.income_per_level == b.income_per_level);
            CHECK(a.defence_per_level == b.defence_per_level);
            CHECK(a.recruitment_discount_per_level == b.recruitment_discount_per_level);
            CHECK(a.fortification_per_level == b.fortification_per_level);
            CHECK(a.recruitment_unlock_level == b.recruitment_unlock_level);
            CHECK(a.description == b.description);
        }
        CHECK(loaded.characters.size() == builtin.characters.size());
        CHECK(loaded.characters.size() == 45);
        for (std::size_t i = 0; i < loaded.characters.size(); ++i) {
            const CharacterDef& a = loaded.characters[i];
            const CharacterDef& b = builtin.characters[i];
            CHECK(a.name == b.name);
            CHECK(a.faction_id == b.faction_id);
            CHECK(a.faction == b.faction);
            CHECK(a.birth_year == b.birth_year);
            CHECK(a.command == b.command);
            CHECK(a.can_command == b.can_command);
            CHECK(a.female == b.female);
            CHECK(a.father == b.father);
            CHECK(a.mother == b.mother);
            CHECK(a.spouse == b.spouse);
            CHECK(a.children == b.children);
        }
        CHECK(loaded.companies.size() == 4);
        for (int i = 0; i < static_cast<int>(loaded.companies.size()); ++i) {
            const CompanyDef& a = loaded.companies[static_cast<std::size_t>(i)];
            const CompanyDef& b = builtin.companies[static_cast<std::size_t>(i)];
            CHECK(a.id == b.id);
            CHECK(a.name == b.name);
            CHECK(a.short_name == b.short_name);
            CHECK(a.unit_name == b.unit_name);
            CHECK(a.recruit_cost == b.recruit_cost);
            CHECK(a.default_share == b.default_share);
            CHECK(a.speed == b.speed);
            CHECK(a.melee_dps == b.melee_dps);
            CHECK(a.ranged_dps == b.ranged_dps);
            CHECK(a.range == b.range);
            CHECK(a.reload == b.reload);
            CHECK(a.morale == b.morale);
            CHECK(a.charge == b.charge);
            CHECK(a.matchup == b.matchup);
        }
        CHECK(serialize_world(make_world(0, loaded)) == serialize_world(make_world(0)));

        // A modded scenario can rename/re-colour a power and rename its army.
        ScenarioDef modded = loaded;
        modded.powers[0].name = "Modded France";
        modded.powers[0].army_name = "The Modded Army";
        modded.powers[0].color = Rgb{12, 34, 56};
        World modded_world = make_world(0, modded);
        CHECK(modded_world.factions[0].name == "Modded France");
        CHECK(modded_world.factions[0].army_name == "The Modded Army");
        CHECK(modded_world.armies[0].name == "The Modded Army");
        CHECK(modded_world.factions[0].color.r == 12);
        CHECK(modded_world.armies[0].strength == modded.powers[0].starting_strength);
        std::string modded_save_error;
        const std::string modded_saved = serialize_world(modded_world);
        World modded_loaded;
        CHECK(deserialize_world(modded_saved, modded_loaded, modded_save_error, &modded));
        CHECK(modded_loaded.factions[0].name == "Modded France");
        CHECK(modded_loaded.factions[0].army_name == "The Modded Army");
        CHECK(modded_loaded.armies[0].name == "The Modded Army");

        // Phase 2A: province name/settlement/income/garrison/starting buildings
        // and ownership come from data; a modified province survives save/load.
        ScenarioDef province_mod = loaded;
        province_mod.provinces[1].name = "Lombardy (Modded)";
        province_mod.provinces[1].settlement = "Milan (Modded)";
        province_mod.provinces[1].income = 30;
        province_mod.provinces[1].garrison = 11;
        province_mod.provinces[1].buildings = {2, 1, 3};
        World province_world = make_world(0, province_mod);
        CHECK(province_world.provinces[1].name == "Lombardy (Modded)");
        CHECK(province_world.provinces[1].settlement == "Milan (Modded)");
        CHECK(province_world.provinces[1].income == 30);
        CHECK(province_world.provinces[1].garrison == 11);
        CHECK(province_world.provinces[1].market == 2);
        CHECK(province_world.provinces[1].walls == 1);
        CHECK(province_world.provinces[1].barracks == 3);
        CHECK(province_world.provinces[1].owner == 0);
        std::string province_save_error;
        World province_loaded;
        CHECK(deserialize_world(serialize_world(province_world), province_loaded, province_save_error, &province_mod));
        CHECK(province_loaded.provinces[1].name == "Lombardy (Modded)");
        CHECK(province_loaded.provinces[1].settlement == "Milan (Modded)");
        CHECK(province_loaded.provinces[1].income == 30);
        CHECK(province_loaded.provinces[1].market == 2);
        CHECK(province_loaded.provinces[1].walls == 1);
        CHECK(province_loaded.provinces[1].barracks == 3);

        // Phase 2B: building names, costs/turns and per-level effects come from
        // data. Rename/rebalance all three lines and verify rules + save/load.
        ScenarioDef building_mod = loaded;
        building_mod.building_types[0].name = "Bazaar";
        building_mod.building_types[0].costs = {10, 20, 30};
        building_mod.building_types[0].turns = {1, 1, 1};
        building_mod.building_types[0].income_per_level = 5;
        building_mod.building_types[1].defence_per_level = 4;
        building_mod.building_types[2].recruitment_discount_per_level = 2;
        building_mod.provinces[1].buildings = {0, 2, 2};
        World building_world = make_world(0, building_mod);
        CHECK(std::string(building_name(building_world, 0)) == "Bazaar");
        CHECK(building_cost(building_world, 0, 1) == 10);
        CHECK(building_turns(building_world, 0, 1) == 1);
        CHECK(walls_bonus(building_world, building_world.provinces[1]) == 8);
        CHECK(province_income(building_world, 1) == loaded.provinces[1].income);
        CHECK(recruit_cost_at(building_world, 1, 0) == 6);
        CHECK(start_build(building_world, 1, 0, 0) == "France started Bazaar 1 in Milan.");
        advance_construction(building_world);
        CHECK(building_world.provinces[1].market == 1);
        CHECK(province_income(building_world, 1) == loaded.provinces[1].income + 5);
        {
            int expected_france_income = 0;
            for (const Province& province : building_world.provinces) {
                if (province.owner == 0) {
                    expected_france_income += province_income(building_world, province.id);
                }
            }
            CHECK(building_world.factions[0].income == expected_france_income);
        }
        std::string building_save_error;
        World building_loaded;
        CHECK(deserialize_world(serialize_world(building_world), building_loaded, building_save_error, &building_mod));
        CHECK(std::string(building_name(building_loaded, 0)) == "Bazaar");
        CHECK(building_cost(building_loaded, 0, 2) == 20);
        CHECK(building_loaded.provinces[1].market == 1);
        CHECK(province_income(building_loaded, 1) == loaded.provinces[1].income + 5);

        // Phase 2C: initial characters come from data; rename/re-age the first
        // character and check seeding, general assignment and save/load.
        ScenarioDef character_mod = loaded;
        character_mod.characters[0].name = "Charles the Modded";
        character_mod.characters[0].birth_year = 1470;
        character_mod.characters[0].command = 5;
        World character_world = make_world(0, character_mod);
        CHECK(character_world.characters.size() == character_mod.characters.size());
        CHECK(character_world.characters[0].name == "Charles the Modded");
        CHECK(character_world.characters[0].birth_year == 1470);
        CHECK(character_world.characters[0].command == 5);
        CHECK(character_world.armies[0].general == "Charles the Modded");
        CHECK(character_world.armies[0].general_id == 0);
        std::string character_save_error;
        World character_loaded;
        CHECK(deserialize_world(serialize_world(character_world), character_loaded, character_save_error, &character_mod));
        CHECK(character_loaded.characters[0].name == "Charles the Modded");
        CHECK(character_loaded.armies[0].general == "Charles the Modded");
        CHECK(character_loaded.armies[0].general_id == 0);

        // v1.29: data-driven character content. Custom traits/ancillaries and
        // name pools need only scenario data; explicit character traits are
        // preserved and their effects come from the scenario definitions.
        {
            CHECK(loaded.traits.size() == 5);
            CHECK(loaded.ancillaries.size() == 4);
            CHECK(loaded.trait_rules.size() == 5);
            CHECK(!loaded.male_names.empty());
            ScenarioDef trait_mod = loaded;
            trait_mod.traits.push_back({"Lucky", "Fortune favours the bold.", 1, 2});
            trait_mod.ancillaries.push_back({"Crown", "A token of royal favour.", 0, 1});
            for (TraitRule& rule : trait_mod.trait_rules) {
                if (rule.command == 4) {
                    rule.traits = {"Lucky"};
                    rule.ancillaries = {"Crown"};
                }
            }
            trait_mod.characters[0].traits = {"Lucky"};
            trait_mod.characters[0].has_traits = true;
            trait_mod.characters[0].ancillaries = {"Crown"};
            trait_mod.characters[0].has_ancillaries = true;
            trait_mod.male_names = {"Testo"};
            trait_mod.female_names = {"Testina"};
            World trait_world = make_world(0, trait_mod);
            CHECK(trait_world.armies[0].general_id == 0);
            CHECK(trait_world.armies[0].traits == std::vector<std::string>{"Lucky"});
            CHECK(trait_world.armies[0].ancillaries == std::vector<std::string>{"Crown"});
            CHECK(effective_command(trait_world, trait_world.armies[0]) == 5);
            CHECK(battle_morale_bonus(trait_world, trait_world.armies[0]) == 3);
            CHECK(trait_world.male_names == std::vector<std::string>{"Testo"});
            CHECK(trait_world.female_names == std::vector<std::string>{"Testina"});
            // Without explicit traits, the automatic command-4 rule picks the
            // new trait and ancillary.
            trait_mod.characters[0].traits = {};
            trait_mod.characters[0].ancillaries = {};
            trait_mod.characters[0].has_traits = false;
            trait_mod.characters[0].has_ancillaries = false;
            World auto_world = make_world(0, trait_mod);
            CHECK(auto_world.armies[0].traits == std::vector<std::string>{"Lucky"});
            CHECK(auto_world.armies[0].ancillaries == std::vector<std::string>{"Crown"});
            CHECK(effective_command(auto_world, auto_world.armies[0]) == 5);
            CHECK(battle_morale_bonus(auto_world, auto_world.armies[0]) == 3);
            // Explicit empty and one-sided lists survive save/load; only an
            // absent list is refilled from the automatic rule.
            trait_mod.characters[0].traits = {};
            trait_mod.characters[0].has_traits = true;
            trait_mod.characters[0].ancillaries = {};
            trait_mod.characters[0].has_ancillaries = true;
            World empty_world = make_world(0, trait_mod);
            CHECK(empty_world.armies[0].traits.empty());
            CHECK(empty_world.armies[0].ancillaries.empty());
            std::string empty_save_error;
            World empty_loaded;
            CHECK(deserialize_world(serialize_world(empty_world), empty_loaded, empty_save_error, &trait_mod));
            CHECK(empty_loaded.armies[0].traits.empty());
            CHECK(empty_loaded.armies[0].ancillaries.empty());
            trait_mod.characters[0].has_traits = true;
            trait_mod.characters[0].traits = {};
            trait_mod.characters[0].has_ancillaries = false;
            trait_mod.characters[0].ancillaries = {};
            World one_sided_world = make_world(0, trait_mod);
            CHECK(one_sided_world.armies[0].traits.empty());
            CHECK(one_sided_world.armies[0].ancillaries == std::vector<std::string>{"Crown"});
            World one_sided_loaded;
            CHECK(deserialize_world(serialize_world(one_sided_world), one_sided_loaded, empty_save_error, &trait_mod));
            CHECK(one_sided_loaded.armies[0].traits.empty());
            CHECK(one_sided_loaded.armies[0].ancillaries == std::vector<std::string>{"Crown"});
        }

        // v1.30: a fourth building with its own max level, extra-building save
        // slot, dynamic income, project completion and fortification pool.
        {
            ScenarioDef mod = loaded;
            BuildingDef cathedral;
            cathedral.id = "cathedral";
            cathedral.name = "Cathedral";
            cathedral.description = "A new building from data.";
            cathedral.costs = {60, 120, 150, 200};
            cathedral.turns = {1, 1, 2, 2};
            cathedral.income_per_level = 2;
            cathedral.defence_per_level = 1;
            mod.building_types.push_back(cathedral);
            mod.provinces[1].buildings.push_back(1);
            World mod_world = make_world(0, mod);
            CHECK(mod_world.building_defs.size() == 4);
            CHECK(building_level(mod_world, mod_world.provinces[1], 3) == 1);
            CHECK(building_max_level(mod_world, 3) == 4);
            const int base_income = mod_world.provinces[1].income;
            int expected_income = base_income;
            for (int type = 0; type < 4; ++type) {
                expected_income += building_level(mod_world, mod_world.provinces[1], type) *
                                   mod_world.building_defs[static_cast<std::size_t>(type)].income_per_level;
            }
            CHECK(province_income(mod_world, 1) == expected_income);
            CHECK(start_build(mod_world, 1, 0, 3).find("started Cathedral 2") != std::string::npos);
            advance_construction(mod_world);
            CHECK(building_level(mod_world, mod_world.provinces[1], 3) == 2);
            std::string extra_save_error;
            World mod_loaded;
            CHECK(deserialize_world(serialize_world(mod_world), mod_loaded, extra_save_error, &mod));
            CHECK(building_level(mod_loaded, mod_loaded.provinces[1], 3) == 2);
            CHECK(std::string(building_name(mod_loaded, 3)) == "Cathedral");

            BuildingDef keep;
            keep.id = "keep";
            keep.name = "Keep";
            keep.costs = {20};
            keep.turns = {1};
            keep.defence_per_level = 2;
            keep.fortification_per_level = 1;
            mod.building_types.push_back(keep);
            mod.provinces[1].buildings.push_back(1);
            World keep_world = make_world(0, mod);
            CHECK(fortification_level(keep_world, keep_world.provinces[1]) == 1);
            CHECK(building_turns(keep_world, 4, 1) == 1);
            CHECK(reduce_fortification(keep_world, keep_world.provinces[1]));
            CHECK(fortification_level(keep_world, keep_world.provinces[1]) == 0);

            // AI post-wall estimate must keep permanent defence from a
            // non-fortification building: this is a blocking-defender stall if
            // all walls_bonus (Walls + Cathedral) is subtracted.
            ScenarioDef blocked = loaded;
            BuildingDef cathedral2;
            cathedral2.id = "cathedral";
            cathedral2.name = "Cathedral";
            cathedral2.costs = {60, 120, 160, 200};
            cathedral2.turns = {2, 2, 3, 3};
            cathedral2.defence_per_level = 1;
            blocked.building_types.push_back(cathedral2);
            blocked.provinces[1].buildings.push_back(1);  // Lombardy: Walls 2, Cathedral 1
            blocked.provinces[1].garrison = 7;
            World stall_world = make_world(0, blocked);
            int venice = -1;
            for (int i = 0; i < static_cast<int>(stall_world.armies.size()); ++i) {
                if (stall_world.armies[static_cast<std::size_t>(i)].faction == 1) {
                    venice = i;
                    break;
                }
            }
            CHECK(venice >= 0);
            stall_world.armies[static_cast<std::size_t>(venice)].strength = 12;
            stall_world.armies[static_cast<std::size_t>(venice)].companies =
                default_composition(12, stall_world.company_defs);
            CHECK(place_army_adjacent_to_settlement(stall_world, venice, 1));
            run_ai_turn(stall_world, true);
            CHECK(stall_world.armies[static_cast<std::size_t>(venice)].siege_target == -1);
        }

        // v1.39: unit descriptions are data (base data and built-in fallbacks),
    // used by the client's unit detail scroll.
    CHECK(!loaded.companies.empty());
    if (!loaded.companies.empty()) {
        CHECK(loaded.companies[0].id == "pikes");
        CHECK(loaded.companies[0].description.find("Pike companies") != std::string::npos);
        for (const CompanyDef& company : default_company_defs()) {
            CHECK(!company.description.empty());
        }
    }

    // v1.38: retrain rebalances an army to the data default mix for its
        // current strength at kRetrainCost, keeping its strength.
        {
            World retrain_world = make_world(0, loaded);
            int army = -1;
            for (int i = 0; i < static_cast<int>(retrain_world.armies.size()); ++i) {
                if (retrain_world.armies[static_cast<std::size_t>(i)].faction == 0 &&
                    retrain_world.armies[static_cast<std::size_t>(i)].province == 1) {
                    army = i;
                    break;
                }
            }
            CHECK(army >= 0);
            if (army >= 0) {
                retrain_world.armies[static_cast<std::size_t>(army)].companies = {9, 0, 0, 0};
                retrain_world.factions[0].treasury = 100;
                CHECK(retrain_army(retrain_world, 1, 0, army).find("retrained") != std::string::npos);
                CHECK(retrain_world.factions[0].treasury == 100 - kRetrainCost);
                CHECK(retrain_world.armies[static_cast<std::size_t>(army)].companies ==
                      default_composition(9, retrain_world.company_defs));
                CHECK(retrain_world.armies[static_cast<std::size_t>(army)].strength == 9);
                CHECK(retrain_army(retrain_world, 1, 0, army).find("already drilled") != std::string::npos);
                retrain_world.armies[static_cast<std::size_t>(army)].companies = {9, 0, 0, 0};
                retrain_world.factions[0].treasury = 5;
                CHECK(retrain_army(retrain_world, 1, 0, army).find("Not enough gold") != std::string::npos);
            }
        }

        // v1.38 retrain boundaries: invalid ids, wrong owner, recruitment
        // disabled away from the capital, and a finished campaign.
        {
            World boundary = make_world(0, loaded);
            int army = -1;
            for (int i = 0; i < static_cast<int>(boundary.armies.size()); ++i) {
                if (boundary.armies[static_cast<std::size_t>(i)].faction == 0) {
                    army = i;
                    break;
                }
            }
            CHECK(army >= 0);
            if (army >= 0) {
                CHECK(retrain_army(boundary, 1, 99, army).find("no such power") != std::string::npos);
                CHECK(retrain_army(boundary, 99, 0, army).find("no such province") != std::string::npos);
                CHECK(retrain_army(boundary, 1, 0, 99).find("no army") != std::string::npos);
                int free_x = 0;
                int free_z = 0;
                CHECK(find_free_tile_in_province(boundary, 3, free_x, free_z));
                place_army_on_tile(boundary, boundary.armies[static_cast<std::size_t>(army)], free_x, free_z);
                CHECK(retrain_army(boundary, 3, 0, army).find("not ours") != std::string::npos);
                CHECK(find_free_tile_in_province(boundary, 0, free_x, free_z));
                place_army_on_tile(boundary, boundary.armies[static_cast<std::size_t>(army)], free_x, free_z);
                CHECK(retrain_army(boundary, 0, 0, army).find("needs a building") != std::string::npos);
                boundary.result = GameResult::Victory;
                CHECK(retrain_army(boundary, 0, 0, army).find("campaign is over") != std::string::npos);
            }
        }

        // v1.31.1: a fifth company type with its own cost/stats/share and a
        // sparse matchup row; it recruits, saves, and fights alongside the base
        // four using the engine crossbow behaviour.
        {
            ScenarioDef five = loaded;
            CompanyDef arquebusiers;
            arquebusiers.id = "arquebusiers";
            arquebusiers.name = "Arquebusiers";
            arquebusiers.short_name = "ARQUEBUS";
            arquebusiers.unit_name = "Arquebusier Company";
            arquebusiers.battle_type = "crossbows";
            arquebusiers.recruit_cost = 10;
            arquebusiers.default_share = 0.15f;
            arquebusiers.speed = 2.4f;
            arquebusiers.melee_dps = 0.6f;
            arquebusiers.ranged_dps = 2.4f;
            arquebusiers.range = 19.0f;
            arquebusiers.reload = 3.0f;
            arquebusiers.morale = 72.0f;
            arquebusiers.charge = 0.9f;
            arquebusiers.matchup = {0.5f, 0.5f, 1.0f, 0.5f, 1.0f};
            five.companies.push_back(arquebusiers);
            World five_world = make_world(0, five);
            CHECK(five_world.company_defs.size() == 5);
            CHECK(std::string(company_name(five_world, 4)) == "Arquebusiers");
            CHECK(company_battle_type(five_world, 4) == 2);
            const std::vector<int> five_roster = default_composition(10, five_world.company_defs);
            CHECK(five_roster.size() == 5);
            int five_total = 0;
            for (int count : five_roster) {
                five_total += count;
            }
            CHECK(five_total == 10);
            CHECK(five_roster[4] == 2);
            World five_muster = make_world(0, five);
            int army_index = -1;
            for (int i = 0; i < static_cast<int>(five_muster.armies.size()); ++i) {
                if (five_muster.armies[static_cast<std::size_t>(i)].faction == 0 &&
                    five_muster.armies[static_cast<std::size_t>(i)].province == 1) {
                    army_index = i;
                    break;
                }
            }
            CHECK(army_index >= 0);
            if (army_index >= 0) {
                Army& army = five_muster.armies[static_cast<std::size_t>(army_index)];
                army.strength = 7;
                army.companies = default_composition(7, five_muster.company_defs);
                five_muster.factions[0].treasury = 500;
                const int before_arq = army.companies[4];
                CHECK(recruit_company_at(five_muster, 1, 0, 4, army_index).find("Arquebusiers") != std::string::npos);
                CHECK(five_muster.armies[static_cast<std::size_t>(army_index)].companies[4] == before_arq + 1);
                CHECK(five_muster.factions[0].treasury == 490);
            }
            std::string five_error;
            World five_loaded;
            CHECK(deserialize_world(serialize_world(five_muster), five_loaded, five_error, &five));
            CHECK(five_loaded.company_defs.size() == 5);
            CHECK(five_loaded.armies[static_cast<std::size_t>(army_index)].companies.size() == 5);
            CHECK(five_loaded.armies[static_cast<std::size_t>(army_index)].companies[4] ==
                  five_muster.armies[static_cast<std::size_t>(army_index)].companies[4]);
            BattleSetup five_setup;
            five_setup.company_defs = five_world.company_defs;
            five_setup.attacker_companies = {1, 0, 0, 0, 1};
            five_setup.defender_companies = {1, 0, 0, 0, 0};
            Battle five_battle = make_battle(five_setup);
            CHECK(five_battle.units.size() == 3);
            CHECK(five_battle.units[0].type == BattleUnitType::Pikes);
            CHECK(five_battle.units[1].type == BattleUnitType::Crossbows);
            CHECK(five_battle.units[1].company == 4);
            CHECK(five_battle.units[1].name == "Arquebusier Company");
            CHECK(five_battle.company_defs[4].matchup[2] == 1.0f);

            // A malformed roster field is rejected, not silently replaced.
            std::string malformed = serialize_world(five_muster);
            const std::size_t roster_at = malformed.find("arquebusiers=");
            CHECK(roster_at != std::string::npos);
            if (roster_at != std::string::npos) {
                const std::size_t value_at = roster_at + std::string("arquebusiers=").size();
                const std::size_t comma = malformed.find_first_of(",|\n", value_at);
                malformed.replace(value_at, comma == std::string::npos ? 1 : comma - value_at, "x");
            }
            World malformed_loaded;
            CHECK(!deserialize_world(malformed, malformed_loaded, five_error, &five));
            CHECK(five_error.find("malformed army roster") != std::string::npos);

            // A legacy four-count save under a two-company catalogue keeps the
            // army's strength by rebalancing instead of shrinking it.
            ScenarioDef two = loaded;
            two.companies.resize(2);
            World base_world = make_world(0, loaded);
            const std::string base_save = serialize_world(base_world);
            CHECK(base_save.find("infantry=") == std::string::npos);
            World two_loaded;
            std::string two_error;
            CHECK(deserialize_world(base_save, two_loaded, two_error, &two));
            CHECK(two_loaded.company_defs.size() == 2);
            bool checked_two_army = false;
            for (const Army& army : two_loaded.armies) {
                int two_total = 0;
                for (int count : army.companies) {
                    two_total += count;
                }
                CHECK(two_total == army.strength);
                if (army.strength == 9) {
                    checked_two_army = true;
                    CHECK(army.companies.size() == 2);
                }
            }
            CHECK(checked_two_army);

            // Recruitment UI and rules share one helper: any unlocking building
            // outside the capital enables it, not only the legacy Barracks slot.
            World recruit_world = make_world(0, loaded);
            CHECK(recruitment_enabled_at(recruit_world, 1, 0));
            CHECK(!recruitment_enabled_at(recruit_world, 2, 0));
            set_building_level(recruit_world, recruit_world.provinces[2], kBuildingBarracks, 1);
            CHECK(recruitment_enabled_at(recruit_world, 2, 0));
        }

        // Phase 2D: company names/costs/roster shares/battle stats/matchups.
        ScenarioDef roster_mod = loaded;
        roster_mod.companies[0].name = "Landsknechts";
        roster_mod.companies[0].short_name = "LANDSKNECHT";
        roster_mod.companies[0].unit_name = "Pike Wall";
        roster_mod.companies[0].recruit_cost = 20;
        roster_mod.companies[0].default_share = 0.45f;
        roster_mod.companies[1].default_share = 0.25f;
        roster_mod.companies[2].default_share = 0.12f;
        roster_mod.companies[3].default_share = 0.18f;
        roster_mod.companies[0].morale = 95.0f;
        roster_mod.companies[0].matchup[3] = 2.5f;
        World roster_world = make_world(0, roster_mod);
        CHECK(std::string(company_name(roster_world, 0)) == "Landsknechts");
        CHECK(recruit_cost(roster_world, 0) == 20);
        CHECK(recruit_cost_at(roster_world, 1, 0) == 20);
        CHECK((default_composition(8, roster_world.company_defs) == std::vector<int>{3, 2, 1, 2}));
        BattleSetup roster_setup;
        roster_setup.company_defs = roster_world.company_defs;
        roster_setup.attacker_companies = {1, 0, 0, 0};
        roster_setup.defender_companies = {0, 0, 0, 1};
        Battle roster_battle = make_battle(roster_setup);
        CHECK(std::string(battle_unit_type_name(roster_battle, BattleUnitType::Pikes)) == "Landsknechts");
        CHECK(roster_battle.units.size() == 2);
        CHECK(roster_battle.units[0].name == "Pike Wall");
        CHECK(roster_battle.units[0].morale == 95.0f);
        CHECK(roster_battle.company_defs[0].matchup[3] == 2.5f);
        std::string roster_save_error;
        World roster_loaded;
        CHECK(deserialize_world(serialize_world(roster_world), roster_loaded, roster_save_error, &roster_mod));
        CHECK(std::string(company_name(roster_loaded, 0)) == "Landsknechts");
        CHECK(recruit_cost(roster_loaded, 0) == 20);

        // Invalid scenarios are rejected with a field-related message.
        {
            const std::filesystem::path temp = std::filesystem::temp_directory_path() / "italian_wars_bad_scenario.json";
            std::ifstream input(scenario_path);
            std::ostringstream buffer;
            buffer << input.rdbuf();
            std::string text = buffer.str();
            const std::string needle = "\"capital_province\": 1";
            const std::size_t at = text.find(needle);
            CHECK(at != std::string::npos);
            if (at != std::string::npos) {
                text.replace(at, needle.size(), "\"capital_province\": 99");
            }
            {
                std::ofstream output(temp);
                output << text;
            }
            ScenarioDef bad;
            CHECK(!load_scenario_file(temp.string(), bad, error));
            CHECK(error.find("capital_province") != std::string::npos);
            std::error_code remove_error;
            std::filesystem::remove(temp, remove_error);
        }
        {
            const std::filesystem::path temp = std::filesystem::temp_directory_path() / "italian_wars_bad_province.json";
            std::ifstream input(scenario_path);
            std::ostringstream buffer;
            buffer << input.rdbuf();
            std::string text = buffer.str();
            const std::string needle = "\"owner\": \"france\"";
            const std::size_t at = text.find(needle);
            CHECK(at != std::string::npos);
            if (at != std::string::npos) {
                text.replace(at, needle.size(), "\"owner\": \"nowhere\"");
            }
            {
                std::ofstream output(temp);
                output << text;
            }
            ScenarioDef bad;
            CHECK(!load_scenario_file(temp.string(), bad, error));
            CHECK(error.find("owner") != std::string::npos);
            std::error_code remove_error;
            std::filesystem::remove(temp, remove_error);
        }
        {
            const std::filesystem::path temp = std::filesystem::temp_directory_path() / "italian_wars_bad_building.json";
            std::ifstream input(scenario_path);
            std::ostringstream buffer;
            buffer << input.rdbuf();
            std::string text = buffer.str();
            const std::string needle = "\"id\": \"market\"";
            const std::size_t at = text.find(needle);
            CHECK(at != std::string::npos);
            if (at != std::string::npos) {
                text.replace(at, needle.size(), "\"id\": \"bazaar\"");
            }
            {
                std::ofstream output(temp);
                output << text;
            }
            ScenarioDef bad;
            CHECK(!load_scenario_file(temp.string(), bad, error));
            CHECK(error.find("unknown building 'market'") != std::string::npos);
            std::error_code remove_error;
            std::filesystem::remove(temp, remove_error);
        }
        {
            const std::filesystem::path temp = std::filesystem::temp_directory_path() / "italian_wars_bad_character.json";
            std::ifstream input(scenario_path);
            std::ostringstream buffer;
            buffer << input.rdbuf();
            std::string text = buffer.str();
            const std::string faction_text = "\"faction\": \"france\"";
            const std::size_t fat = text.find(faction_text, text.find("\"characters\""));
            CHECK(fat != std::string::npos);
            if (fat != std::string::npos) {
                text.replace(fat, faction_text.size(), "\"faction\": \"nowhere\"");
            }
            {
                std::ofstream output(temp);
                output << text;
            }
            ScenarioDef bad;
            CHECK(!load_scenario_file(temp.string(), bad, error));
            CHECK(error.find("faction") != std::string::npos);
            std::error_code remove_error;
            std::filesystem::remove(temp, remove_error);
        }
        {
            const std::filesystem::path temp = std::filesystem::temp_directory_path() / "italian_wars_bad_company.json";
            std::ifstream input(scenario_path);
            std::ostringstream buffer;
            buffer << input.rdbuf();
            std::string text = buffer.str();
            const std::string needle = "\"id\": \"pikes\"";
            const std::size_t at = text.find(needle, text.find("\"companies\""));
            CHECK(at != std::string::npos);
            if (at != std::string::npos) {
                text.replace(at, needle.size(), "\"id\": \"infantry\"");
            }
            {
                std::ofstream output(temp);
                output << text;
            }
            ScenarioDef renamed;
            CHECK(load_scenario_file(temp.string(), renamed, error));
            CHECK(renamed.companies[0].id == "infantry");
            CHECK(renamed.companies[0].battle_type == "pikes");
            // A four-company catalogue that is not the legacy four ids writes
            // the id-map roster; a save from it is rejected under the base ids.
            World renamed_world = make_world(0, renamed);
            const std::string renamed_save = serialize_world(renamed_world);
            CHECK(renamed_save.find("infantry=") != std::string::npos);
            World renamed_loaded;
            std::string renamed_error;
            CHECK(deserialize_world(renamed_save, renamed_loaded, renamed_error, &renamed));
            CHECK(renamed_loaded.company_defs[0].id == "infantry");
            World wrong_catalogue;
            CHECK(!deserialize_world(renamed_save, wrong_catalogue, renamed_error, &loaded));
            CHECK(renamed_error.find("unknown company 'infantry'") != std::string::npos);
            std::error_code remove_error;
            std::filesystem::remove(temp, remove_error);
        }
        // v1.33: additive content patch on the base scenario. A patch-only mod
        // needs no full scenario copy; arrays merge by id/name/command, base
        // positional matchup rows may stay shorter than the new company count.
        {
            const std::filesystem::path patch_path =
                std::filesystem::temp_directory_path() / "italian_wars_addon_patch.json";
            {
                std::ofstream output(patch_path);
                output << R"JSON({
  "companies": [{"id":"pikes","matchup":{"cavalry":2.0}}, {"id":"arquebusiers","name":"Arquebusiers","short_name":"ARQUEBUS","unit_name":"Arquebusier Company","battle_type":"crossbows","recruit_cost":10,"default_share":0.15,"speed":2.4,"melee_dps":0.6,"ranged_dps":2.4,"range":19.0,"reload":3.0,"morale":72.0,"charge":0.9,"matchup":{"pikes":0.5,"swords":0.5,"crossbows":1.0,"cavalry":0.5}}],
  "traits": [{"name":"Firebrand","description":"A patch-added trait.","command":1,"morale":2}],
  "building_types": [{"id":"cathedral","name":"Cathedral","description":"Patch-added.","costs":[60,120,160,200],"turns":[2,2,3,3],"income_per_level":2,"defence_per_level":1,"recruitment_discount_per_level":0,"fortification_per_level":0,"recruitment_unlock_level":0}],
  "name_pools": {"male":["Ascanio"]},
  "provinces": [{"id":"lombardy","buildings":{"cathedral":1}}]
})JSON";
            }
            ScenarioDef patched;
            CHECK(load_scenario_with_patches(scenario_path, {patch_path.string()}, patched, error));
            CHECK(patched.companies.size() == 5);
            CHECK(patched.companies[4].id == "arquebusiers");
            CHECK(patched.companies[0].matchup.size() == 5);
            CHECK(patched.companies[0].matchup[4] == 1.0f);
            CHECK(patched.companies[4].matchup[0] == 0.5f);
            // A sparse object matchup patch on an existing company merges with
            // the base positional row instead of replacing it.
            CHECK(patched.companies[0].matchup[1] == 0.92f);
            CHECK(patched.companies[0].matchup[3] == 2.0f);
            CHECK(patched.companies[0].matchup[4] == 1.0f);
            bool found_firebrand = false;
            for (const TraitDef& trait : patched.traits) {
                found_firebrand = found_firebrand || trait.name == "Firebrand";
            }
            CHECK(found_firebrand);
            CHECK(patched.male_names.size() == 13);
            CHECK(patched.male_names.back() == "Ascanio");
            CHECK(patched.building_types.size() == 4);
            CHECK(patched.building_types[3].id == "cathedral");
            CHECK(patched.provinces[1].buildings.size() == 4);
            CHECK(patched.provinces[1].buildings[3] == 1);
            World patched_world = make_world(0, patched);
            CHECK(patched_world.company_defs.size() == 5);
            CHECK(building_level(patched_world, patched_world.provinces[1], 3) == 1);
            // Unknown patch keys are rejected instead of silently ignored.
            {
                std::ofstream output(patch_path);
                output << R"JSON({"bogus": 1})JSON";
            }
            ScenarioDef bad_patch;
            CHECK(!load_scenario_with_patches(scenario_path, {patch_path.string()}, bad_patch, error));
            CHECK(error.find("unknown top-level key 'bogus'") != std::string::npos);
            std::error_code remove_error;
            std::filesystem::remove(patch_path, remove_error);
        }
        ScenarioDef missing;
        CHECK(!load_scenario_file((std::filesystem::temp_directory_path() / "no-such-scenario.json").string(),
                                  missing, error));
    }

    // v1.40: a custom map (24x18 cells), nine provinces and nine powers with
    // explicit characters. Map geometry, province count, power count and map
    // size are data; saves carry the map identity and reject a mismatch.
    {
        const std::string small_path = std::string(ITALIAN_WARS_SOURCE_DIR) + "/tests/data/small_test.json";
        ScenarioDef small;
        std::string small_error;
        CHECK(load_scenario_file(small_path, small, small_error));
        CHECK(small.map.id == "small_map");
        CHECK(small.map.width == 25);
        CHECK(small.map.height == 19);
        CHECK(small.map.province_ids.size() == 9);
        CHECK(small.map.elevation.size() == static_cast<std::size_t>(26 * 20));
        CHECK(small.powers.size() == 9);
        CHECK(small.provinces.size() == 9);
        ScenarioDef small_again;
        CHECK(load_scenario_file(small_path, small_again, small_error));
        CHECK(small_again.map.hash == small.map.hash);
        World small_world = make_world(0, small);
        CHECK(small_world.map_w == 25);
        CHECK(small_world.map_h == 19);
        CHECK(small_world.provinces.size() == 9);
        CHECK(small_world.factions.size() == 9);
        CHECK(small_world.armies.size() == 9);
        CHECK(small_world.province.size() == static_cast<std::size_t>(25 * 19));
        CHECK(small_world.elevation.size() == static_cast<std::size_t>(26 * 20));
        const std::string small_save = serialize_world(small_world);
        CHECK(small_save.find("map small_map 25 19 9 ") != std::string::npos);
        World small_loaded;
        CHECK(deserialize_world(small_save, small_loaded, small_error, &small));
        CHECK(small_loaded.map_w == 25 && small_loaded.map_h == 19);
        CHECK(small_loaded.provinces.size() == 9 && small_loaded.factions.size() == 9);
        CHECK(small_loaded.map_hash == small.map.hash);
        CHECK(small_loaded.explored.size() == static_cast<std::size_t>(25 * 19));
        CHECK(small_save.find("explored ") != std::string::npos);
        World round_trip;
        CHECK(deserialize_world(serialize_world(small_loaded), round_trip, small_error, &small));
        CHECK(round_trip.explored == small_loaded.explored);
        // A save from this map must not load under the base Italy map.
        std::string swapped = small_save;
        const std::size_t map_at = swapped.find("map small_map ");
        if (map_at != std::string::npos) {
            const std::size_t line_end = swapped.find('\n', map_at);
            swapped.replace(map_at, line_end - map_at, "map small_map 25 19 9 0000000000000000");
        }
        World wrong_map;
        CHECK(!deserialize_world(swapped, wrong_map, small_error, &small));
        CHECK(small_error.find("Save was made for map") != std::string::npos);
        // A save written by v1.40.0 carries the older weak map hash; it must
        // still load under the same map while new saves use the strong hash.
        {
            std::string legacy = small_save;
            const std::size_t at = legacy.find("map small_map 25 19 9 ");
            if (at != std::string::npos) {
                const std::size_t end = legacy.find('\n', at);
                legacy.replace(at, end - at, "map small_map 25 19 9 " + small.map.legacy_hash);
            }
            World legacy_loaded;
            CHECK(deserialize_world(legacy, legacy_loaded, small_error, &small));
            CHECK(legacy_loaded.map_w == 25 && legacy_loaded.provinces.size() == 9);
        }
        // An old save without the map line still loads under the active map.
        std::string no_map_line = small_save;
        const std::size_t map_line = no_map_line.find("map small_map ");
        if (map_line != std::string::npos) {
            const std::size_t end = no_map_line.find('\n', map_line);
            no_map_line.erase(map_line, end - map_line + 1);
        }
        World old_small;
        CHECK(deserialize_world(no_map_line, old_small, small_error, &small));
        CHECK(old_small.map_w == 25 && old_small.provinces.size() == 9);
        // v1.40.1 review regressions: province bounds are dynamic (>=12 map and
        // a power owning 13 provinces work; a capital outside a 9-province map
        // is rejected before it can index out of bounds).
        {
            const std::string large_path = std::string(ITALIAN_WARS_SOURCE_DIR) + "/tests/data/large_test.json";
            ScenarioDef large;
            std::string large_error;
            CHECK(load_scenario_file(large_path, large, large_error));
            CHECK(large.map.width == 14 && large.map.province_ids.size() == 14);
            CHECK(large.powers.size() == 2);
            CHECK(large.powers[0].starting_provinces == 13);
            CHECK(large.powers[1].capital_province == 13);
            World large_world = make_world(0, large);
            CHECK(large_world.provinces.size() == 14);
            CHECK(large_world.provinces[13].owner == 1);
            int red_count = 0;
            for (const Province& province : large_world.provinces) {
                if (province.owner == 0) ++red_count;
            }
            CHECK(red_count == 13);
            const std::string large_save = serialize_world(large_world);
            CHECK(large_save.find("map large_map 14 6 14 ") != std::string::npos);
            World large_loaded;
            CHECK(deserialize_world(large_save, large_loaded, large_error, &large));
            CHECK(large_loaded.provinces.size() == 14 && large_loaded.factions[1].capital_province == 13);
        }
        {
            const std::filesystem::path bad_cap =
                std::filesystem::temp_directory_path() / "italian_wars_bad_capital.json";
            std::ifstream input(small_path);
            std::ostringstream buffer;
            buffer << input.rdbuf();
            std::string text = buffer.str();
            const std::string map_needle = "\"map\": \"small_map\"";
            const std::size_t map_at = text.find(map_needle);
            CHECK(map_at != std::string::npos);
            if (map_at != std::string::npos) {
                text.replace(map_at, map_needle.size(),
                             "\"map\": \"" + std::string(ITALIAN_WARS_SOURCE_DIR) + "/tests/data/small_map\"");
            }
            const std::string needle = "\"capital_province\": 0";
            const std::size_t at = text.find(needle);
            CHECK(at != std::string::npos);
            if (at != std::string::npos) {
                text.replace(at, needle.size(), "\"capital_province\": 9");
            }
            std::ofstream output(bad_cap);
            output << text;
            ScenarioDef bad;
            CHECK(!load_scenario_file(bad_cap.string(), bad, small_error));
            CHECK(small_error.find("capital_province must be 0-8") != std::string::npos);
            std::error_code remove_error;
            std::filesystem::remove(bad_cap, remove_error);
        }
        // Map id must be a safe identifier; the map hash covers province ids.
        {
            const std::filesystem::path map_copy =
                std::filesystem::temp_directory_path() / "italian_wars_map_copy";
            std::error_code ec;
            std::filesystem::remove_all(map_copy, ec);
            std::filesystem::create_directories(map_copy, ec);
            for (const char* name : {"map.json", "elevation.png", "provinces.png"}) {
                std::filesystem::copy_file(std::filesystem::path(ITALIAN_WARS_SOURCE_DIR) / "tests" / "data" / "small_map" / name,
                                           map_copy / name, std::filesystem::copy_options::overwrite_existing, ec);
            }
            MapDef original;
            CHECK(load_map_def(map_copy.string(), "", original, small_error));
            std::string map_text;
            {
                std::ifstream map_input(map_copy / "map.json");
                std::ostringstream map_buffer;
                map_buffer << map_input.rdbuf();
                map_text = map_buffer.str();
            }
            std::string bad_text = map_text;
            const std::string id_needle = "\"id\": \"small_map\"";
            const std::size_t id_at = bad_text.find(id_needle);
            CHECK(id_at != std::string::npos);
            if (id_at != std::string::npos) {
                bad_text.replace(id_at, id_needle.size(), "\"id\": \"bad id\"");
            }
            std::ofstream(map_copy / "map.json") << bad_text;
            MapDef bad_id;
            CHECK(!load_map_def(map_copy.string(), "", bad_id, small_error));
            CHECK(small_error.find("id may contain only") != std::string::npos);
            std::string renamed_text = map_text;
            const std::string province_needle = "\"p0\"";
            const std::size_t p_at = renamed_text.find(province_needle);
            CHECK(p_at != std::string::npos);
            if (p_at != std::string::npos) {
                renamed_text.replace(p_at, province_needle.size(), "\"renamed_p0\"");
            }
            std::ofstream(map_copy / "map.json") << renamed_text;
            MapDef renamed;
            CHECK(load_map_def(map_copy.string(), "", renamed, small_error));
            CHECK(renamed.hash != original.hash);
            std::filesystem::remove_all(map_copy, ec);
        }
        // A patch-supplied map reference resolves relative to the patch file.
        {
            const std::filesystem::path patch_dir =
                std::filesystem::temp_directory_path() / "italian_wars_patch_map_mod";
            std::error_code ec;
            std::filesystem::remove_all(patch_dir, ec);
            std::filesystem::create_directories(patch_dir / "maps" / "small_map", ec);
            for (const char* name : {"map.json", "elevation.png", "provinces.png"}) {
                std::filesystem::copy_file(std::filesystem::path(ITALIAN_WARS_SOURCE_DIR) / "tests" / "data" / "small_map" / name,
                                           patch_dir / "maps" / "small_map" / name,
                                           std::filesystem::copy_options::overwrite_existing, ec);
            }
            const std::filesystem::path patch_file = patch_dir / "map_patch.json";
            std::ofstream(patch_file) << R"JSON({"map": "maps/small_map"})JSON";
            ScenarioDef patched_small;
            CHECK(load_scenario_with_patches(small_path, {patch_file.string()}, patched_small, small_error));
            CHECK(patched_small.map.id == "small_map");
            CHECK(patched_small.map.province_ids.size() == 9);
            std::filesystem::remove_all(patch_dir, ec);
        }

        // A missing map file is a clear load error, not a crash or an empty map.
        {
            const std::filesystem::path bad_scenario =
                std::filesystem::temp_directory_path() / "italian_wars_bad_map_ref.json";
            std::ifstream input(small_path);
            std::ostringstream buffer;
            buffer << input.rdbuf();
            std::string text = buffer.str();
            const std::string needle = "\"map\": \"small_map\"";
            const std::size_t at = text.find(needle);
            CHECK(at != std::string::npos);
            if (at != std::string::npos) {
                text.replace(at, needle.size(), "\"map\": \"no_such_map\"");
            }
            std::ofstream output(bad_scenario);
            output << text;
            ScenarioDef bad;
            CHECK(!load_scenario_file(bad_scenario.string(), bad, small_error));
            CHECK(small_error.find("was not found") != std::string::npos);
            std::error_code remove_error;
            std::filesystem::remove(bad_scenario, remove_error);
        }
    }

    // Phase 3C scripting: embedded Squirrel, sandbox base library only, the
    // small read/action API and event hooks. Script state is not saved.
    {
        const std::filesystem::path temp = std::filesystem::temp_directory_path() / "italian_wars_script_test.nut";
        {
            std::ofstream script(temp);
            script << "function on_scenario_start() {\n"
                   << "  send_message(\"start \" + get_turn() + \" \" + get_faction_name(0) + \" api \" + get_api_version());\n"
                   << "  send_message(\"season \" + get_season_name() + \" year \" + get_year());\n"
                   << "  if (\"file\" in getroottable()) send_message(\"UNSAFE_FILE\");\n"
                   << "  add_treasury(0, 7);\n"
                   << "}\n"
                   << "function on_turn_end() { send_message(\"turn \" + get_turn() + \" owner \" + get_province_owner(0)); }\n";
        }
        ScriptEngine engine;
        std::string script_error;
        CHECK(engine.initialize(script_error));
        CHECK(script_error.empty());
        CHECK(engine.load_script_file(temp.string(), script_error));
        CHECK(script_error.empty());
        World script_world = make_world(0);
        const int treasury_before = script_world.factions[0].treasury;
        CHECK(engine.run_scenario_start(script_world, script_error));
        CHECK(script_error.empty());
        CHECK(script_world.factions[0].treasury == treasury_before + 7);
        CHECK(script_world.last_events.size() >= 2);
        CHECK(script_world.last_events[script_world.last_events.size() - 2] ==
              "start 1 France api " + std::to_string(ScriptEngine::kApiVersion));
        CHECK(script_world.last_events.back() == "season Spring year 1508");
        for (const std::string& event : script_world.last_events) {
            CHECK(event != "UNSAFE_FILE");
        }
        CHECK(engine.run_turn_end(script_world, script_error));
        CHECK(script_error.empty());
        CHECK(script_world.last_events.back() == "turn 1 owner 0");
        CHECK(engine.run_hook("on_missing_hook", script_world, script_error));
        CHECK(script_error.find("not a function") == std::string::npos);  // missing hooks are a no-op
        std::error_code ec;
        std::filesystem::remove(temp, ec);
    }
    // Runtime errors and the step budget must not hang the game.
    {
        const std::filesystem::path loop_path = std::filesystem::temp_directory_path() / "italian_wars_script_loop.nut";
        {
            std::ofstream script(loop_path);
            script << "function on_scenario_start() { while (true) {} }\n";
        }
        ScriptEngine loop_engine;
        std::string loop_error;
        CHECK(loop_engine.initialize(loop_error));
        CHECK(loop_engine.load_script_file(loop_path.string(), loop_error));
        World loop_world = make_world(0);
        CHECK(!loop_engine.run_scenario_start(loop_world, loop_error));
        CHECK(loop_error.find("budget") != std::string::npos);
        std::error_code ec;
        std::filesystem::remove(loop_path, ec);
    }

    const World first = make_world();
    const World second = make_world();

    CHECK(first.provinces.size() == 12);
    CHECK(first.factions.size() == 4);
    CHECK(first.armies.size() == 4);
    CHECK(first.adjacency.size() == 12);
    CHECK(first.province.size() == static_cast<std::size_t>(first.map_w * first.map_h));
    CHECK(first.elevation.size() == static_cast<std::size_t>((first.map_w + 1) * (first.map_h + 1)));
    CHECK(first.elevation == second.elevation);
    CHECK(first.province == second.province);
    CHECK(first.result == GameResult::Ongoing);
    CHECK(first.year == 1508);
    CHECK(std::string(season_name(first.season)) == "Spring");
    CHECK(first.turn == 1);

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
    CHECK(land_cells > 4000);
    for (int province = 0; province < 12; ++province) {
        CHECK(cells_per_province[province] > 150);
        CHECK(first.provinces[static_cast<std::size_t>(province)].owner == province / 3);
    }
    for (int faction = 0; faction < 4; ++faction) {
        CHECK(cells_per_faction[faction] > 800);
    }

    const int expected_capitals[4] = {1, 3, 8, 9};
    for (int province = 0; province < 12; ++province) {
        const Province& p = first.provinces[static_cast<std::size_t>(province)];
        CHECK(terrain_height_at(first, p.seed.x, p.seed.z) > 0.05f);
        CHECK(province_at(first, p.seed.x, p.seed.z) == province);
        CHECK(std::isfinite(p.seed.x));
        CHECK(std::isfinite(p.seed.z));
        CHECK(!p.name.empty());
        CHECK(!p.settlement.empty());
        bool expected_capital = false;
        for (int capital : expected_capitals) {
            expected_capital = expected_capital || capital == province;
        }
        CHECK(p.capital == expected_capital);
    }

    for (int faction = 0; faction < 4; ++faction) {
        const Faction& f = first.factions[static_cast<std::size_t>(faction)];
        CHECK(f.province_count == 3);
        CHECK(f.income > 0);
        CHECK(faction_income(first, faction) == f.income);
        CHECK(f.treasury == 160);
        CHECK(f.capital_province == expected_capitals[faction]);
    }
    CHECK(first.player_faction == 0);
    CHECK(first.factions[0].name == "France");
    CHECK(first.factions[1].name == "Venice");
    CHECK(first.factions[2].name == "Papal States");
    CHECK(first.factions[3].name == "Spain");

    for (int i = 0; i < 4; ++i) {
        CHECK(first.armies[static_cast<std::size_t>(i)].faction == i);
        const Province& capital = first.provinces[static_cast<std::size_t>(expected_capitals[i])];
        CHECK(first.armies[static_cast<std::size_t>(i)].province == capital.id);
        CHECK(first.armies[static_cast<std::size_t>(i)].moves_left == 1);
        CHECK(!first.armies[static_cast<std::size_t>(i)].general.empty());
        CHECK(first.armies[static_cast<std::size_t>(i)].command >= 1);
        CHECK(first.armies[static_cast<std::size_t>(i)].command <= 5);
        CHECK(!first.armies[static_cast<std::size_t>(i)].traits.empty());
        CHECK(!first.armies[static_cast<std::size_t>(i)].ancillaries.empty());
        CHECK(effective_command(first, first.armies[static_cast<std::size_t>(i)]) >= 0);
        CHECK(effective_command(first, first.armies[static_cast<std::size_t>(i)]) <= 5);
        CHECK(battle_morale_bonus(first, first.armies[static_cast<std::size_t>(i)]) > 0);
    }

    // The Italian mainland is one connected province graph, and adjacency is
    // symmetric.
    for (int province = 0; province < 12; ++province) {
        CHECK(!first.adjacency[static_cast<std::size_t>(province)].empty());
        CHECK(are_adjacent(first, province, province) == false);
        for (int neighbour : first.adjacency[static_cast<std::size_t>(province)]) {
            CHECK(neighbour != province);
            CHECK(are_adjacent(first, neighbour, province));
        }
    }
    {
        std::set<int> visited;
        std::vector<int> queue{1};
        while (!queue.empty()) {
            const int here = queue.back();
            queue.pop_back();
            if (!visited.insert(here).second) {
                continue;
            }
            for (int neighbour : first.adjacency[static_cast<std::size_t>(here)]) {
                queue.push_back(neighbour);
            }
        }
        CHECK(visited.size() == 12);
    }
    CHECK(are_adjacent(first, 1, 4));  // Milan and Verona
    CHECK(are_adjacent(first, 8, 9));  // Rome and Naples

    World after = first;
    const int before_income = after.factions[0].income;
    const int before_treasury = after.factions[0].treasury;
    end_turn(after);
    CHECK(after.turn == 2);
    CHECK(after.season == 1);
    CHECK(after.year == 1508);
    CHECK(after.factions[0].treasury == before_treasury + before_income);
    CHECK(after.armies[0].moves_left == 1);
    end_turn(after);
    end_turn(after);
    CHECK(after.season == 3);
    CHECK(after.year == 1508);
    end_turn(after);
    CHECK(after.season == 0);
    CHECK(after.year == 1509);
    CHECK(after.turn == 5);

    // Sea, out-of-bounds and distant coordinates are harmless.
    CHECK(province_at(first, -75.0f, 0.0f) == -1);
    CHECK(province_at(first, 100000.0f, 100000.0f) == -1);
    CHECK(terrain_height_at(first, 100000.0f, 100000.0f) >= 0.0f);

    // Movement uses the adjacency graph and one move per season.
    {
        World world = make_world();
        int own_neighbour = -1;
        for (int neighbour : world.adjacency[1]) {
            if (world.provinces[static_cast<std::size_t>(neighbour)].owner == world.provinces[1].owner) {
                own_neighbour = neighbour;
                break;
            }
        }
        CHECK(own_neighbour >= 0);
        const std::string message = order_army_move(world, 0, own_neighbour);
        CHECK(!message.empty());
        CHECK(world.armies[0].province == own_neighbour);
        CHECK(world.armies[0].moves_left == 0);
        const int province_before = world.armies[0].province;
        for (int neighbour : world.adjacency[province_before]) {
            order_army_move(world, 0, neighbour);
            CHECK(world.armies[0].province == province_before);
            break;
        }
        end_turn(world);
        CHECK(world.armies[0].moves_left == 1);
    }

    // A strong attack from Milan on a weak Venetian border province takes it.
    {
        World world = make_world();
        int target = -1;
        for (int neighbour : world.adjacency[1]) {
            if (world.provinces[static_cast<std::size_t>(neighbour)].owner != 0) {
                target = neighbour;
                break;
            }
        }
        CHECK(target >= 0);
        world.armies[0].strength = 13;
        world.provinces[static_cast<std::size_t>(target)].garrison = 2;
        const std::string message = order_army_move(world, 0, target);
        CHECK(!message.empty());
        CHECK(world.provinces[static_cast<std::size_t>(target)].owner == 0);
        CHECK(world.armies[0].province == target);
        CHECK(world.armies[0].moves_left == 0);
        CHECK(world.armies[0].strength > 0);
        CHECK(world.factions[0].province_count == 4);
        CHECK(world.provinces[static_cast<std::size_t>(target)].garrison >= 1);
    }

    // Starting rosters cover every arm and sum to strength.
    {
        World world = make_world();
        for (const Army& army : world.armies) {
            int total = 0;
            for (int count : army.companies) {
                CHECK(count > 0);
                total += count;
            }
            CHECK(total == army.strength);
            CHECK(army.companies == default_composition(army.strength));
        }
        CHECK((default_composition(4) == std::vector<int>{1, 1, 1, 1}));
        CHECK((default_composition(8) == std::vector<int>{2, 2, 2, 2}));
        int total = 0;
        for (int count : default_composition(9)) {
            total += count;
        }
        CHECK(total == 9);
    }

    // Muster at the capital costs gold, raises strength and respects the cap.
    {
        World world = make_world();
        world.factions[0].treasury = 100;
        world.armies[0].strength = 9;
        CHECK(can_muster(world, 0));
        const std::string message = muster_army(world, 0);
        CHECK(!message.empty());
        CHECK(world.armies[0].strength == 13);
        CHECK(world.factions[0].treasury == 100 - kMusterCost);
        CHECK(can_muster(world, 0));
        muster_army(world, 0);
        CHECK(world.armies[0].strength == kMaxArmyStrength);
        int reinforced_total = 0;
        for (int count : world.armies[0].companies) {
            reinforced_total += count;
        }
        CHECK(reinforced_total == kMaxArmyStrength);
        CHECK(!can_muster(world, 0));
    }

    // Recruiting individual companies at the capital uses the roster, costs
    // gold and respects the cap; errors do not spend gold.
    {
        World world = make_world();
        world.factions[0].treasury = 100;
        const std::vector<int> before = world.armies[0].companies;
        CHECK(recruit_cost(0) == 8);
        CHECK(recruit_cost(1) == 9);
        CHECK(recruit_cost(2) == 9);
        CHECK(recruit_cost(3) == 12);
        const std::string recruit_message = recruit_company(world, 0, 0);
        CHECK(!recruit_message.empty());
        CHECK(world.armies[0].companies[0] == before[0] + 1);
        CHECK(world.armies[0].strength == 10);
        CHECK(world.factions[0].treasury == 92);
        recruit_company(world, 0, 3);
        CHECK(world.armies[0].companies[3] == before[3] + 1);
        CHECK(world.armies[0].strength == 11);
        CHECK(world.factions[0].treasury == 80);
        int total = 0;
        for (int count : world.armies[0].companies) {
            total += count;
        }
        CHECK(total == world.armies[0].strength);

        world.factions[0].treasury = 0;
        const std::string poor_message = recruit_company(world, 0, 1);
        CHECK(!poor_message.empty());
        CHECK(world.armies[0].strength == 11);

        world.factions[0].treasury = 1000;
        world.armies[0].strength = kMaxArmyStrength;
        world.armies[0].companies = default_composition(kMaxArmyStrength);
        const std::string full_message = recruit_company(world, 0, 2);
        CHECK(!full_message.empty());
        CHECK(world.armies[0].strength == kMaxArmyStrength);
        CHECK(world.factions[0].treasury == 1000);

        // No army at the capital means no recruitment.
        int neighbour = -1;
        for (int candidate : world.adjacency[1]) {
            if (world.provinces[static_cast<std::size_t>(candidate)].owner == 0) {
                neighbour = candidate;
                break;
            }
        }
        CHECK(neighbour >= 0);
        world.armies[0].strength = 9;
        world.armies[0].companies = default_composition(9);
        order_army_move(world, 0, neighbour);
        const std::string no_army_message = recruit_company(world, 0, 0);
        CHECK(!no_army_message.empty());
    }

    // Buildings: one project per province, paid up front, completed after the
    // listed turns; markets add income, walls add defence.
    {
        World world = make_world();
        world.factions[0].treasury = 200;
        const int base_income = province_income(world, 1);
        CHECK(can_start_build(world, 1, 0, kBuildingMarket));
        const std::string start_message = start_build(world, 1, 0, kBuildingMarket);
        CHECK(!start_message.empty());
        CHECK(world.factions[0].treasury == 160);
        CHECK(world.provinces[1].build_type == kBuildingMarket);
        CHECK(world.provinces[1].build_target == 1);
        CHECK(world.provinces[1].build_turns == 2);
        CHECK(!can_start_build(world, 1, 0, kBuildingWalls));
        CHECK(!start_build(world, 1, 0, kBuildingWalls).empty());
        advance_construction(world);
        CHECK(world.provinces[1].market == 0);
        CHECK(world.provinces[1].build_turns == 1);
        advance_construction(world);
        CHECK(world.provinces[1].market == 1);
        CHECK(world.provinces[1].build_type == -1);
        CHECK(world.provinces[1].build_turns == 0);
        CHECK(province_income(world, 1) == base_income + 3);
        // The faction total is recomputed, so compare against the provinces.
        int expected_income = 0;
        for (const Province& province : world.provinces) {
            if (province.owner == 0) {
                expected_income += province_income(world, province.id);
            }
        }
        CHECK(world.factions[0].income == expected_income);

        // Walls add two defence per level and do not change the base garrison.
        world.factions[0].treasury = 500;
        const int defence_before = defense_strength(world, 1);
        CHECK(can_start_build(world, 1, 0, kBuildingWalls));
        start_build(world, 1, 0, kBuildingWalls);
        advance_construction(world);
        advance_construction(world);
        CHECK(world.provinces[1].walls == 1);
        CHECK(defense_strength(world, 1) == defence_before + 2);
        CHECK(walls_bonus(world, world.provinces[1]) == 2);
    }

    // Barracks allow recruitment in a non-capital province; higher levels
    // discount the company cost.
    {
        World world = make_world();
        world.factions[0].treasury = 500;
        int province = -1;
        for (const Province& candidate : world.provinces) {
            if (candidate.owner == 0 && !candidate.capital) {
                province = candidate.id;
                break;
            }
        }
        CHECK(province >= 0);
        if (province >= 0) {
            world.armies[0].province = province;
            world.armies[0].pos = world.provinces[static_cast<std::size_t>(province)].seed;
            // Without a barracks, recruitment outside the capital is refused.
            CHECK(!recruit_company_at(world, province, 0, 0).empty());
            CHECK(world.factions[0].treasury == 500);
            CHECK(can_start_build(world, province, 0, kBuildingBarracks));
            start_build(world, province, 0, kBuildingBarracks);
            advance_construction(world);
            advance_construction(world);
            CHECK(world.provinces[static_cast<std::size_t>(province)].barracks == 1);
            const int treasury_before = world.factions[0].treasury;
            const std::string recruit_message = recruit_company_at(world, province, 0, 0);
            CHECK(!recruit_message.empty());
            CHECK(world.factions[0].treasury == treasury_before - recruit_cost(0));
            CHECK(world.armies[0].strength == 10);
            CHECK(world.provinces[static_cast<std::size_t>(province)].barracks == 1);
            CHECK(recruit_cost_at(world, province, 0) == recruit_cost(0));

            // Barracks level 2 discounts every company by 1 (minimum 4).
            world.factions[0].treasury = 500;
            start_build(world, province, 0, kBuildingBarracks);
            advance_construction(world);
            advance_construction(world);
            advance_construction(world);
            CHECK(world.provinces[static_cast<std::size_t>(province)].barracks == 2);
            CHECK(recruit_cost_at(world, province, 0) == recruit_cost(0) - 1);
            CHECK(recruit_cost_at(world, province, 3) == recruit_cost(3) - 1);
        }
    }

    // The AI turn is deterministic and produces reportable events.
    {
        World world_a = make_world();
        World world_b = make_world();
        run_ai_turn(world_a);
        run_ai_turn(world_b);
        CHECK(world_a.last_events == world_b.last_events);
        CHECK(world_a.province == world_b.province);
        CHECK(!world_a.last_events.empty());
        CHECK(world_a.result == GameResult::Ongoing || world_a.result == GameResult::Defeat);
    }

    // The AI reinforces a garrisoned capital and starts a construction
    // project when it can afford one; all armies hold so no battles interfere.
    {
        World world = make_world(3);
        for (Army& army : world.armies) {
            army.moves_left = 0;
            army.movement = 0;
        }
        world.factions[0].treasury = 200;
        const int france_strength = world.armies[0].strength;
        run_ai_turn(world);
        CHECK(world.armies[0].faction == 0);
        CHECK(world.armies[0].strength == france_strength + kMusterGain);
        bool france_project = false;
        for (const Province& province : world.provinces) {
            if (province.owner == 0 && (province.build_type >= 0 || province.market > 0 || province.walls > 0 ||
                                        province.barracks > 0)) {
                france_project = true;
            }
        }
        CHECK(france_project);
    }

    // Victory and defeat conditions.
    {
        World world = make_world();
        for (int province : {3, 8, 9}) {
            world.provinces[static_cast<std::size_t>(province)].owner = 0;
        }
        evaluate_result(world);
        CHECK(world.result == GameResult::Victory);
        CHECK(!world.result_reason.empty());
    }
    {
        World world = make_world();
        world.provinces[1].owner = 1;
        evaluate_result(world);
        CHECK(world.result == GameResult::Defeat);
        CHECK(!world.result_reason.empty());
    }

    // Field armies: move the only army off the capital, raise a second one,
    // reinforce it, and refuse to stack two armies in the same province.
    {
        World world = make_world();
        int own_neighbour = -1;
        for (int neighbour : world.adjacency[1]) {
            if (world.provinces[static_cast<std::size_t>(neighbour)].owner == 0) {
                own_neighbour = neighbour;
                break;
            }
        }
        CHECK(own_neighbour >= 0);
        const std::string move_message = order_army_move(world, 0, own_neighbour);
        CHECK(!move_message.empty());
        CHECK(world.armies.size() == 4);
        CHECK(can_muster(world, 0));
        const int treasury_before = world.factions[0].treasury;
        const std::string raise_message = muster_army(world, 0);
        CHECK(!raise_message.empty());
        CHECK(world.armies.size() == 5);
        CHECK(world.factions[0].treasury == treasury_before - kMusterCost);
        const Army& new_army = world.armies.back();
        CHECK(new_army.faction == 0);
        CHECK(new_army.province == world.factions[0].capital_province);
        CHECK(new_army.strength == kMusterGain);
        CHECK((new_army.companies == std::vector<int>{1, 1, 1, 1}));
        CHECK(new_army.moves_left == 0);
        CHECK(new_army.name == "The Royal Army II");
        CHECK(!new_army.general.empty());
        CHECK(new_army.general != world.armies[0].general);
        CHECK(new_army.command >= 1 && new_army.command <= 5);
        CHECK(find_family_member(new_army.general) != nullptr);
        CHECK(can_muster(world, 0));
        const std::string reinforce_message = muster_army(world, 0);
        CHECK(!reinforce_message.empty());
        CHECK(world.armies.back().strength == kMusterGain * 2);
        int reinforced_total = 0;
        for (int count : world.armies.back().companies) {
            reinforced_total += count;
        }
        CHECK(reinforced_total == kMusterGain * 2);
        CHECK(world.armies.size() == 5);

        // End the season, then try to march the new army onto the first one.
        end_turn(world);
        const std::string stack_message = order_army_move(world, static_cast<int>(world.armies.size()) - 1, own_neighbour);
        CHECK(!stack_message.empty());
        CHECK(world.armies.back().province == world.factions[0].capital_province);

        // Save/load keeps every army, its name and its state.
        world.armies.back().moves_left = 0;
        const std::string serialized = serialize_world(world);
        World loaded;
        std::string error;
        CHECK(deserialize_world(serialized, loaded, error));
        CHECK(loaded.armies.size() == 5);
        CHECK(loaded.armies.back().name == "The Royal Army II");
        CHECK(loaded.armies.back().strength == kMusterGain * 2);
        CHECK(loaded.armies.back().moves_left == 0);
        CHECK(loaded.armies.back().general == world.armies.back().general);
        CHECK(loaded.armies.back().command == world.armies.back().command);
        CHECK(loaded.armies[0].general == world.armies[0].general);
        CHECK(loaded.armies[0].traits == world.armies[0].traits);
        CHECK(loaded.armies[0].ancillaries == world.armies[0].ancillaries);
        CHECK(!world.armies[0].traits.empty());
        CHECK(!world.armies[0].ancillaries.empty());
        CHECK(serialize_world(loaded) == serialized);

        // v1.31: campaign registry + campaign identity in saves. The base
        // campaign stays 1508; a second data campaign starts in 1512.
        {
            const std::string data_dir = std::string(ITALIAN_WARS_SOURCE_DIR) + "/assets/data";
            const std::vector<CampaignInfo> campaigns = discover_campaigns(data_dir, {});
            bool found_1508 = false;
            bool found_1512 = false;
            for (const CampaignInfo& campaign : campaigns) {
                found_1508 = found_1508 || campaign.id == "italy_1508";
                found_1512 = found_1512 || campaign.id == "italy_1512";
            }
            CHECK(found_1508);
            CHECK(found_1512);
            ScenarioDef campaign_1512;
            std::string campaign_error;
            std::string campaign_path;
            for (const CampaignInfo& campaign : campaigns) {
                if (campaign.id == "italy_1512") {
                    campaign_path = campaign.path;
                }
            }
            CHECK(!campaign_path.empty());
            CHECK(load_scenario_file(campaign_path, campaign_1512, campaign_error));
            CHECK(campaign_1512.id == "italy_1512");
            CHECK(campaign_1512.year == 1512);
            CHECK(campaign_1512.title == "The War of the League of Cambrai");
            World campaign_world = make_world(0, campaign_1512);
            CHECK(campaign_world.year == 1512);
            CHECK(campaign_world.campaign_id == "italy_1512");
            const std::string campaign_save = serialize_world(campaign_world);
            CHECK(campaign_save.find("campaign italy_1512\n") != std::string::npos);
            World campaign_loaded;
            CHECK(deserialize_world(campaign_save, campaign_loaded, campaign_error, &campaign_1512));
            CHECK(campaign_loaded.year == 1512);
            CHECK(campaign_loaded.campaign_id == "italy_1512");
            ScenarioDef base_scenario = default_scenario();
            World wrong_loaded;
            CHECK(!deserialize_world(campaign_save, wrong_loaded, campaign_error, &base_scenario));
            CHECK(campaign_error.find("campaign 'italy_1512'") != std::string::npos);
            // A save without a campaign line (older format) still loads under
            // the active scenario.
            const std::size_t campaign_line = campaign_save.find("campaign italy_1512\n");
            std::string legacy_text = campaign_save;
            if (campaign_line != std::string::npos) {
                legacy_text.erase(campaign_line, std::string("campaign italy_1512\n").size());
            }
            World legacy_loaded;
            CHECK(deserialize_world(legacy_text, legacy_loaded, campaign_error, &base_scenario));
            CHECK(legacy_loaded.campaign_id == "italy_1508");

            // v1.34: a five-power campaign. The Duchy of Milan is a fifth
            // power, France's capital moves to Piedmont, and the campaign year
            // must drive character ages during make_world (otherwise the new
            // power's adult commander would be treated as a child and skipped).
            ScenarioDef campaign_1521;
            std::string campaign_1521_path;
            for (const CampaignInfo& campaign : campaigns) {
                CHECK(campaign.id != "italy_1521" || !campaign.path.empty());
                if (campaign.id == "italy_1521") {
                    campaign_1521_path = campaign.path;
                }
            }
            CHECK(!campaign_1521_path.empty());
            CHECK(load_scenario_file(campaign_1521_path, campaign_1521, campaign_error));
            CHECK(campaign_1521.powers.size() == 5);
            CHECK(campaign_1521.powers[4].id == "milan");
            World five_power_world = make_world(4, campaign_1521);
            CHECK(five_power_world.factions.size() == 5);
            CHECK(five_power_world.player_faction == 4);
            CHECK(five_power_world.year == 1521);
            CHECK(five_power_world.armies.size() == 5);
            CHECK(five_power_world.armies[4].faction == 4);
            CHECK(five_power_world.armies[4].general == "Francesco Sforza");
            CHECK(five_power_world.provinces[1].owner == 4);
            std::string five_power_save = serialize_world(five_power_world);
            World five_power_loaded;
            CHECK(deserialize_world(five_power_save, five_power_loaded, campaign_error, &campaign_1521));
            CHECK(five_power_loaded.factions.size() == 5);
            CHECK(five_power_loaded.player_faction == 4);
            CHECK(five_power_loaded.armies[4].general == "Francesco Sforza");
            World five_power_wrong;
            CHECK(!deserialize_world(five_power_save, five_power_wrong, campaign_error, &base_scenario));
            CHECK(campaign_error.find("Save belongs to campaign 'italy_1521'") != std::string::npos);

            // A campaign start before a character's birth year is rejected at
            // load time (otherwise its save could never be reloaded).
            const std::filesystem::path bad_campaign =
                std::filesystem::temp_directory_path() / "italian_wars_bad_campaign.json";
            {
                std::ifstream input(campaign_path);
                std::ostringstream buffer;
                buffer << input.rdbuf();
                std::string text = buffer.str();
                const std::string year_needle = "\"year\": 1512";
                const std::size_t at = text.find(year_needle);
                CHECK(at != std::string::npos);
                if (at != std::string::npos) {
                    text.replace(at, year_needle.size(), "\"year\": 1494");
                }
                std::ofstream output(bad_campaign);
                output << text;
            }
            ScenarioDef bad_loaded;
            CHECK(!load_scenario_file(bad_campaign.string(), bad_loaded, campaign_error));
            CHECK(campaign_error.find("after the campaign year") != std::string::npos);
            std::error_code remove_error;
            std::filesystem::remove(bad_campaign, remove_error);
        }

        // A version-2 save (named armies, no general fields) still loads and
        // receives generals from the faction pool.
        {
            std::istringstream v3_stream(serialized);
            std::string v2_line;
            std::string v2_text;
            bool v2_first = true;
            while (std::getline(v3_stream, v2_line)) {
                if (v2_first) {
                    v2_text += "ITALIAN_WARS_SAVE 2\n";
                    v2_first = false;
                    continue;
                }
                if (v2_line.rfind("army ", 0) == 0) {
                    std::istringstream row(v2_line);
                    std::string key;
                    int faction = 0, strength = 0, province = 0, moves = 0, command = 0;
                    row >> key >> faction >> strength >> province >> moves >> command;
                    std::string rest;
                    std::getline(row, rest);
                    if (!rest.empty() && rest.front() == ' ') {
                        rest.erase(rest.begin());
                    }
                    const std::size_t separator = rest.find('|');
                    if (separator != std::string::npos) {
                        rest.erase(separator);
                    }
                    v2_line = "army " + std::to_string(faction) + " " + std::to_string(strength) + " " +
                              std::to_string(province) + " " + std::to_string(moves) + " " + rest;
                }
                v2_text += v2_line + "\n";
            }
            World v2_loaded;
            CHECK(deserialize_world(v2_text, v2_loaded, error));
            CHECK(error.empty());
            CHECK(v2_loaded.armies.size() == world.armies.size());
            CHECK(!v2_loaded.armies.back().general.empty());
            CHECK(v2_loaded.armies.back().name == "The Royal Army II");
            CHECK(!v2_loaded.armies.back().traits.empty());
            CHECK(!v2_loaded.armies.back().ancillaries.empty());
        }

        // A version-3 save (generals and command, but no traits/ancillaries)
        // still loads; character details are assigned.
        {
            std::istringstream v4_stream(serialized);
            std::string v3_line;
            std::string v3_text;
            bool v3_first = true;
            while (std::getline(v4_stream, v3_line)) {
                if (v3_first) {
                    v3_text += "ITALIAN_WARS_SAVE 3\n";
                    v3_first = false;
                    continue;
                }
                if (v3_line.rfind("army ", 0) == 0) {
                    const std::size_t first_pipe = v3_line.find('|');
                    const std::size_t second_pipe = first_pipe == std::string::npos ? std::string::npos
                                                                                    : v3_line.find('|', first_pipe + 1);
                    if (second_pipe != std::string::npos) {
                        v3_line.erase(second_pipe);
                    }
                }
                v3_text += v3_line + "\n";
            }
            World v3_loaded;
            CHECK(deserialize_world(v3_text, v3_loaded, error));
            CHECK(error.empty());
            CHECK(v3_loaded.armies.size() == world.armies.size());
            CHECK(v3_loaded.armies.back().general == world.armies.back().general);
            CHECK(!v3_loaded.armies.back().traits.empty());
            CHECK(!v3_loaded.armies.back().ancillaries.empty());
        }

        // A version-6 save (permanent characters, no building fields) still
        // loads; buildings start at zero and characters are preserved.
        {
            std::istringstream v7_stream(serialized);
            std::string v6_line;
            std::string v6_text;
            bool v6_first = true;
            while (std::getline(v7_stream, v6_line)) {
                if (v6_first) {
                    v6_text += "ITALIAN_WARS_SAVE 6\n";
                    v6_first = false;
                    continue;
                }
                if (v6_line.rfind("province ", 0) == 0) {
                    std::istringstream province_row(v6_line);
                    std::string key;
                    int id = 0, owner = 0, garrison = 0;
                    province_row >> key >> id >> owner >> garrison;
                    v6_line = "province " + std::to_string(id) + " " + std::to_string(owner) + " " +
                              std::to_string(garrison);
                }
                v6_text += v6_line + "\n";
            }
            World v6_loaded;
            CHECK(deserialize_world(v6_text, v6_loaded, error));
            CHECK(error.empty());
            CHECK(v6_loaded.armies.size() == world.armies.size());
            CHECK(v6_loaded.characters.size() == world.characters.size());
            CHECK(v6_loaded.armies[0].general_id == world.armies[0].general_id);
            CHECK(v6_loaded.provinces[1].market == 0);
            CHECK(v6_loaded.provinces[1].build_type == -1);
            CHECK(v6_loaded.provinces[1].garrison == world.provinces[1].garrison);
        }

        // A version-5 save (character snapshots and rosters, but no permanent
        // character records) still loads; characters are seeded and linked by
        // name, and the saved rosters are preserved.
        {
            std::istringstream v6_stream(serialized);
            std::string v5_line;
            std::string v5_text;
            bool v5_first = true;
            while (std::getline(v6_stream, v5_line)) {
                if (v5_first) {
                    v5_text += "ITALIAN_WARS_SAVE 5\n";
                    v5_first = false;
                    continue;
                }
                if (v5_line.rfind("character ", 0) == 0) {
                    continue;
                }
                if (v5_line.rfind("army ", 0) == 0) {
                    const std::size_t last_pipe = v5_line.rfind('|');
                    if (last_pipe != std::string::npos) {
                        v5_line.erase(last_pipe);
                    }
                }
                v5_text += v5_line + "\n";
            }
            World v5_loaded;
            CHECK(deserialize_world(v5_text, v5_loaded, error));
            CHECK(error.empty());
            CHECK(v5_loaded.armies.size() == world.armies.size());
            CHECK(v5_loaded.armies.back().general == world.armies.back().general);
            CHECK(v5_loaded.armies[0].general_id >= 0);
            CHECK(v5_loaded.armies[0].companies == world.armies[0].companies);
            CHECK(v5_loaded.characters.size() >= 30);
        }

        // A version-4 save (character details, no company rosters) still
        // loads; companies are derived from strength.
        {
            std::istringstream v6_stream(serialized);
            std::string v4_line;
            std::string v4_text;
            bool v4_first = true;
            while (std::getline(v6_stream, v4_line)) {
                if (v4_first) {
                    v4_text += "ITALIAN_WARS_SAVE 4\n";
                    v4_first = false;
                    continue;
                }
                if (v4_line.rfind("character ", 0) == 0) {
                    continue;
                }
                if (v4_line.rfind("army ", 0) == 0) {
                    for (int drop = 0; drop < 2; ++drop) {
                        const std::size_t last_pipe = v4_line.rfind('|');
                        if (last_pipe != std::string::npos) {
                            v4_line.erase(last_pipe);
                        }
                    }
                }
                v4_text += v4_line + "\n";
            }
            World v4_loaded;
            CHECK(deserialize_world(v4_text, v4_loaded, error));
            CHECK(error.empty());
            CHECK(v4_loaded.armies.size() == world.armies.size());
            CHECK(v4_loaded.armies.back().general == world.armies.back().general);
            CHECK(v4_loaded.armies[0].traits == world.armies[0].traits);
            CHECK(v4_loaded.armies[0].companies == default_composition(world.armies[0].strength));
        }

        // A version-1 save (four nameless armies) still loads.
        std::istringstream old_format(serialized);
        std::string line;
        std::string v1_text;
        bool first_line = true;
        while (std::getline(old_format, line)) {
            if (first_line) {
                v1_text += "ITALIAN_WARS_SAVE 1\n";
                first_line = false;
                continue;
            }
            if (line.rfind("army ", 0) == 0) {
                if (line.find("The Royal Army II") != std::string::npos) {
                    continue;  // v1 had one army per faction
                }
                const std::size_t name_pos = line.find(" The Royal Army");
                if (name_pos != std::string::npos) {
                    line.erase(name_pos);
                }
                const std::size_t serene_pos = line.find(" The Venetian Army");
                if (serene_pos != std::string::npos) {
                    line.erase(serene_pos);
                }
                const std::size_t papal_pos = line.find(" The Papal Guard");
                if (papal_pos != std::string::npos) {
                    line.erase(papal_pos);
                }
                const std::size_t spanish_pos = line.find(" The Spanish Army");
                if (spanish_pos != std::string::npos) {
                    line.erase(spanish_pos);
                }
            }
            v1_text += line + "\n";
        }
        World old_loaded;
        CHECK(deserialize_world(v1_text, old_loaded, error));
        CHECK(old_loaded.armies.size() == 4);
        CHECK(old_loaded.player_faction == 0);
    }

    // AI siege use: an AI army already adjacent to a walled enemy settlement
    // that is not strong enough to assault invests it when the siege can
    // finish; with no blocking defender it progresses to capture. A settlement
    // held by a defender the AI cannot beat even after the Walls fall is not
    // invested (the old test setup was exactly that unwinnable stall).
    {
        World w = make_world();
        int venice_army = -1;
        for (int i = 0; i < static_cast<int>(w.armies.size()); ++i) {
            if (w.armies[static_cast<std::size_t>(i)].faction == 1) {
                venice_army = i;
                break;
            }
        }
        CHECK(venice_army >= 0);
        int target = -1;
        for (const Province& province : w.provinces) {
            if (province.owner == 2 && province.id != w.factions[2].capital_province) {
                target = province.id;
                break;
            }
        }
        CHECK(target >= 0);
        w.provinces[static_cast<std::size_t>(target)].walls = 2;
        w.provinces[static_cast<std::size_t>(target)].garrison = 2;
        w.armies[static_cast<std::size_t>(venice_army)].strength = 3;
        w.armies[static_cast<std::size_t>(venice_army)].companies = default_composition(3, w.company_defs);
        CHECK(place_army_adjacent_to_settlement(w, venice_army, target));
        run_ai_turn(w, true);
        CHECK(w.armies[static_cast<std::size_t>(venice_army)].siege_target == target);
        bool saw_invested = false;
        for (const std::string& event : w.last_events) {
            if (event.find("invested") != std::string::npos) {
                saw_invested = true;
            }
        }
        CHECK(saw_invested);
        bool captured = false;
        for (int turn = 0; turn < 10 && !captured; ++turn) {
            run_ai_turn(w, true);
            advance_sieges(w);
            captured = w.provinces[static_cast<std::size_t>(target)].owner == 1;
        }
        CHECK(captured);
    }
    {
        World w = make_world();
        int venice_army = -1;
        for (int i = 0; i < static_cast<int>(w.armies.size()); ++i) {
            if (w.armies[static_cast<std::size_t>(i)].faction == 1) {
                venice_army = i;
                break;
            }
        }
        CHECK(venice_army >= 0);
        const int target = w.factions[0].capital_province;
        w.provinces[static_cast<std::size_t>(target)].walls = 2;
        w.provinces[static_cast<std::size_t>(target)].garrison = 7;
        w.armies[static_cast<std::size_t>(venice_army)].strength = 5;
        w.armies[static_cast<std::size_t>(venice_army)].companies = default_composition(5, w.company_defs);
        CHECK(place_army_adjacent_to_settlement(w, venice_army, target));
        run_ai_turn(w, true);
        CHECK(w.armies[static_cast<std::size_t>(venice_army)].siege_target == -1);
        CHECK(w.provinces[static_cast<std::size_t>(target)].owner == 0);
        CHECK(w.provinces[static_cast<std::size_t>(target)].walls == 2);
    }

    // Bombardment and siege investment need a tile adjacent to the settlement:
    // an army further away is refused without spending movement.
    {
        World far = make_world();
        int target = -1;
        for (int neighbour : far.adjacency[1]) {
            if (far.provinces[static_cast<std::size_t>(neighbour)].owner == 1) {
                target = neighbour;
                break;
            }
        }
        CHECK(target >= 0);
        far.provinces[static_cast<std::size_t>(target)].walls = 2;
        const int sx = settlement_tile_x(far, target);
        const int sz = settlement_tile_z(far, target);
        bool placed = false;
        for (int z = 0; z < kMapH && !placed; ++z) {
            for (int x = 0; x < kMapW && !placed; ++x) {
                if (tile_is_land(far, x, z) && province_at_tile(far, x, z) == far.armies[0].province &&
                    !tile_occupied(far, x, z) && std::abs(x - sx) + std::abs(z - sz) > 1) {
                    place_army_on_tile(far, far.armies[0], x, z);
                    placed = true;
                }
            }
        }
        CHECK(placed);
        CHECK(!army_adjacent_to_settlement(far, far.armies[0], target));
        CHECK(!bombard_walls(far, 0, target).empty());
        CHECK(!begin_siege(far, 0, target).empty());
        CHECK(far.provinces[static_cast<std::size_t>(target)].walls == 2);
        CHECK(far.armies[0].movement == kArmyMovementPoints);
        CHECK(far.armies[0].siege_target == -1);
    }

    // Siege first slice: bombardment spends the army's move, lowers the
    // target's walls, does not capture or fight, and makes the next assault
    // easier; it cannot be used on a province without walls.
    {
        World world = make_world();
        int target = -1;
        for (int neighbour : world.adjacency[1]) {
            if (world.provinces[static_cast<std::size_t>(neighbour)].owner == 1) {
                target = neighbour;
                break;
            }
        }
        CHECK(target >= 0);
        world.provinces[static_cast<std::size_t>(target)].walls = 2;
        CHECK(place_army_adjacent_to_settlement(world, 0, target));
        const int owner_before = world.provinces[static_cast<std::size_t>(target)].owner;
        const int defence_before = defense_strength(world, target);
        const int army_strength_before = world.armies[0].strength;
        const std::string message = bombard_walls(world, 0, target);
        CHECK(!message.empty());
        CHECK(world.provinces[static_cast<std::size_t>(target)].walls == 1);
        CHECK(world.provinces[static_cast<std::size_t>(target)].owner == owner_before);
        CHECK(world.armies[0].strength == army_strength_before);
        CHECK(world.armies[0].moves_left == 0);
        CHECK(world.armies[0].movement == 0);
        CHECK(defense_strength(world, target) == defence_before - 2);
        // No move left: cannot bombard again this season.
        CHECK(!bombard_walls(world, 0, target).empty());
        world.armies[0].movement = kArmyMovementPoints;
        world.armies[0].moves_left = 1;
        bombard_walls(world, 0, target);
        CHECK(world.provinces[static_cast<std::size_t>(target)].walls == 0);
        world.armies[0].movement = kArmyMovementPoints;
        world.armies[0].moves_left = 1;
        CHECK(!bombard_walls(world, 0, target).empty());  // no walls left
    }

    // Persistent sieges: investing reduces walls each season, then starves
    // the garrison; with no defending army the province surrenders and the
    // besieger moves in. Moving away breaks the investment.
    {
        World world = make_world();
        int target = -1;
        for (int neighbour : world.adjacency[1]) {
            if (world.provinces[static_cast<std::size_t>(neighbour)].owner == 1) {
                target = neighbour;
                break;
            }
        }
        CHECK(target >= 0);
        world.provinces[static_cast<std::size_t>(target)].walls = 1;
        world.provinces[static_cast<std::size_t>(target)].garrison = 2;
        CHECK(place_army_adjacent_to_settlement(world, 0, target));
        CHECK(begin_siege(world, 0, target).find("invested") != std::string::npos);
        CHECK(world.armies[0].siege_target == target);
        CHECK(world.armies[0].moves_left == 0);
        CHECK(world.armies[0].movement == 0);
        advance_sieges(world);
        CHECK(world.provinces[static_cast<std::size_t>(target)].walls == 0);
        CHECK(world.provinces[static_cast<std::size_t>(target)].garrison == 2);
        CHECK(world.provinces[static_cast<std::size_t>(target)].owner == 1);
        advance_sieges(world);
        CHECK(world.provinces[static_cast<std::size_t>(target)].garrison == 1);
        CHECK(world.provinces[static_cast<std::size_t>(target)].owner == 1);
        advance_sieges(world);
        CHECK(world.provinces[static_cast<std::size_t>(target)].garrison == 1);  // surrender keeps one guardsman
        CHECK(world.provinces[static_cast<std::size_t>(target)].owner == 0);
        CHECK(world.armies[0].province == target);
        CHECK(world.armies[0].tile_x == settlement_tile_x(world, target));
        CHECK(world.armies[0].tile_z == settlement_tile_z(world, target));
        CHECK(world.armies[0].siege_target == -1);
        CHECK(world.armies[0].strength >= 1);

        // Moving away ends a siege investment.
        World leaving = make_world();
        int leave_target = -1;
        int own_neighbour = -1;
        for (int neighbour : leaving.adjacency[1]) {
            if (leaving.provinces[static_cast<std::size_t>(neighbour)].owner == 1 && leave_target < 0) {
                leave_target = neighbour;
            }
            if (leaving.provinces[static_cast<std::size_t>(neighbour)].owner == 0 && own_neighbour < 0) {
                own_neighbour = neighbour;
            }
        }
        CHECK(leave_target >= 0);
        CHECK(own_neighbour >= 0);
        leaving.provinces[static_cast<std::size_t>(leave_target)].walls = 2;
        leaving.provinces[static_cast<std::size_t>(leave_target)].garrison = 3;
        CHECK(place_army_adjacent_to_settlement(leaving, 0, leave_target));
        begin_siege(leaving, 0, leave_target);
        CHECK(leaving.armies[0].siege_target == leave_target);
        leaving.armies[0].movement = kArmyMovementPoints;
        leaving.armies[0].moves_left = 1;
        int away_x = 0;
        int away_z = 0;
        CHECK(find_free_tile_in_province(leaving, own_neighbour, away_x, away_z));
        leaving.armies[0].movement = 1000;  // a test-only long season: exercise the real move order
        CHECK(!order_army_move_to_tile(leaving, 0, away_x, away_z).empty());
        CHECK(leaving.armies[0].siege_target == -1);
        CHECK(leaving.armies[0].province == own_neighbour);

        // A siege state survives save/load, and a v7 save without the field
        // still loads with no siege.
        World saved_world = make_world();
        int saved_target = -1;
        for (int neighbour : saved_world.adjacency[1]) {
            if (saved_world.provinces[static_cast<std::size_t>(neighbour)].owner == 1) {
                saved_target = neighbour;
                break;
            }
        }
        saved_world.provinces[static_cast<std::size_t>(saved_target)].walls = 2;
        CHECK(place_army_adjacent_to_settlement(saved_world, 0, saved_target));
        begin_siege(saved_world, 0, saved_target);
        const std::string v8_text = serialize_world(saved_world);
        CHECK(v8_text.rfind("ITALIAN_WARS_SAVE 8", 0) == 0);
        World v8_loaded;
        std::string error;
        CHECK(deserialize_world(v8_text, v8_loaded, error));
        CHECK(error.empty());
        CHECK(v8_loaded.armies[0].siege_target == saved_target);
        {
            std::istringstream v8_stream(v8_text);
            std::string v7_line;
            std::string v7_text;
            bool first = true;
            while (std::getline(v8_stream, v7_line)) {
                if (first) {
                    v7_text += "ITALIAN_WARS_SAVE 7\n";
                    first = false;
                    continue;
                }
                if (v7_line.rfind("army ", 0) == 0) {
                    // v7 has no tile/movement fields and no siege target.
                    for (int extra = 0; extra < 4; ++extra) {
                        const std::size_t last_pipe = v7_line.rfind('|');
                        if (last_pipe != std::string::npos) {
                            v7_line.erase(last_pipe);
                        }
                    }
                }
                v7_text += v7_line + "\n";
            }
            World v7_loaded;
            CHECK(deserialize_world(v7_text, v7_loaded, error));
            CHECK(error.empty());
            CHECK(v7_loaded.armies[0].siege_target == -1);
            CHECK(v7_loaded.armies[0].general_id == saved_world.armies[0].general_id);
        }
        CHECK(!begin_siege(saved_world, 0, saved_target).empty());  // no move left this season
        saved_world.armies[0].movement = kArmyMovementPoints;
        saved_world.armies[0].moves_left = 1;
        saved_world.armies[0].siege_target = -1;
        CHECK(begin_siege(saved_world, 0, saved_target).find("invested") != std::string::npos);
    }

    // Attacking ends the attacker's existing siege (fought field, auto field and
    // auto province); a defender attacked in the field keeps its own siege if
    // it survives. A save whose siege target is now owned by the besieger does
    // not restore the investment.
    {
        World w = make_world();
        int target = -1;
        for (int neighbour : w.adjacency[1]) {
            if (w.provinces[static_cast<std::size_t>(neighbour)].owner == 1) {
                target = neighbour;
                break;
            }
        }
        CHECK(target >= 0);
        int ai = -1;
        for (int i = 0; i < static_cast<int>(w.armies.size()); ++i) {
            if (w.armies[static_cast<std::size_t>(i)].faction == 1) {
                ai = i;
                break;
            }
        }
        CHECK(ai >= 0);
        int fx = -1;
        int fz = -1;
        for (int z = 0; z < kMapH && fx < 0; ++z) {
            for (int x = 0; x < kMapW && fx < 0; ++x) {
                const int np = province_at_tile(w, x, z);
                if (np >= 0 && tile_is_land(w, x, z) && !tile_occupied(w, x, z) &&
                    !(x == settlement_tile_x(w, np) && z == settlement_tile_z(w, np))) {
                    fx = x;
                    fz = z;
                }
            }
        }
        CHECK(fx >= 0);
        w.provinces[static_cast<std::size_t>(target)].walls = 2;
        CHECK(place_army_adjacent_to_settlement(w, 0, target));
        w.armies[0].strength = kMaxArmyStrength;
        w.armies[0].companies = default_composition(kMaxArmyStrength, w.company_defs);
        place_army_on_tile(w, w.armies[static_cast<std::size_t>(ai)], fx, fz);
        w.armies[static_cast<std::size_t>(ai)].strength = 1;
        w.armies[static_cast<std::size_t>(ai)].companies = default_composition(1, w.company_defs);
        w.armies[static_cast<std::size_t>(ai)].movement = 12;
        CHECK(begin_siege(w, 0, target).find("invested") != std::string::npos);
        CHECK(w.armies[0].siege_target == target);
        // The field battle is auto-resolved for the AI attacker; the player is
        // the defender and must keep the siege if the army survives.
        const int siege_target_before = w.armies[0].siege_target;
        resolve_field_battle(w, ai, 0);
        if (w.armies[0].strength > 0) {
            CHECK(w.armies[0].siege_target == siege_target_before);
        }
    }
    {
        World w = make_world();
        int target = -1;
        for (int neighbour : w.adjacency[1]) {
            if (w.provinces[static_cast<std::size_t>(neighbour)].owner == 1) {
                target = neighbour;
                break;
            }
        }
        CHECK(target >= 0);
        w.provinces[static_cast<std::size_t>(target)].walls = 2;
        CHECK(place_army_adjacent_to_settlement(w, 0, target));
        CHECK(begin_siege(w, 0, target).find("invested") != std::string::npos);
        CHECK(w.armies[0].siege_target == target);
        resolve_province_attack_tile(w, 0, target);
        CHECK(w.armies[0].siege_target == -1);
    }
    {
        World w = make_world();
        int target = -1;
        for (int neighbour : w.adjacency[1]) {
            if (w.provinces[static_cast<std::size_t>(neighbour)].owner == 1) {
                target = neighbour;
                break;
            }
        }
        CHECK(target >= 0);
        w.provinces[static_cast<std::size_t>(target)].walls = 2;
        CHECK(place_army_adjacent_to_settlement(w, 0, target));
        CHECK(begin_siege(w, 0, target).find("invested") != std::string::npos);
        w.provinces[static_cast<std::size_t>(target)].owner = 0;  // a friendly army took it before End Turn
        World loaded;
        std::string error;
        CHECK(deserialize_world(serialize_world(w), loaded, error));
        CHECK(error.empty());
        CHECK(loaded.armies[0].siege_target == -1);
    }

    // 3D-battle results are applied back to the campaign without using the
    // auto-resolve formula: a win captures the province, a loss leaves it held.
    {
        World world = make_world();
        int target = -1;
        for (int neighbour : world.adjacency[1]) {
            if (world.provinces[static_cast<std::size_t>(neighbour)].owner == 1) {
                target = neighbour;
                break;
            }
        }
        CHECK(target >= 0);
        world.armies[0].strength = 9;
        const std::string message = apply_battle_result(world, 0, target, true, 0.55f, 0.0f);
        CHECK(!message.empty());
        CHECK(world.provinces[static_cast<std::size_t>(target)].owner == 0);
        CHECK(world.armies[0].province == target);
        CHECK(world.armies[0].moves_left == 0);
        CHECK(world.armies[0].strength >= 1 && world.armies[0].strength <= 9);
        int roster_total = 0;
        for (int count : world.armies[0].companies) {
            roster_total += count;
        }
        CHECK(roster_total == world.armies[0].strength);
        CHECK(world.factions[1].province_count == 2);
        CHECK(world.factions[0].province_count == 4);
        CHECK(world.provinces[static_cast<std::size_t>(target)].garrison >= 1);
    }
    {
        World world = make_world();
        int target = -1;
        for (int neighbour : world.adjacency[1]) {
            if (world.provinces[static_cast<std::size_t>(neighbour)].owner == 1) {
                target = neighbour;
                break;
            }
        }
        CHECK(target >= 0);
        const int owner_before = world.provinces[static_cast<std::size_t>(target)].owner;
        const int army_before = world.armies[0].strength;
        const int defender_before = world.armies[1].strength;
        const std::string message = apply_battle_result(world, 0, target, false, 0.50f, 0.70f);
        CHECK(!message.empty());
        CHECK(world.provinces[static_cast<std::size_t>(target)].owner == owner_before);
        CHECK(world.armies[0].province == 1);
        CHECK(world.armies[0].moves_left == 0);
        CHECK(world.armies[0].strength <= army_before);
        CHECK(world.armies[1].strength <= defender_before);
        int attacker_total = 0;
        int defender_total = 0;
        for (int count : world.armies[0].companies) {
            attacker_total += count;
        }
        for (int count : world.armies[1].companies) {
            defender_total += count;
        }
        CHECK(attacker_total == world.armies[0].strength);
        CHECK(defender_total == world.armies[1].strength);
        CHECK(world.provinces[static_cast<std::size_t>(target)].garrison >= 1);
    }

    // Every power can be the player, with its own capital and win/loss
    // conditions.
    for (int faction = 0; faction < 4; ++faction) {
        World world = make_world(faction);
        CHECK(world.player_faction == faction);
        const int capital = world.factions[static_cast<std::size_t>(faction)].capital_province;
        CHECK(world.provinces[static_cast<std::size_t>(capital)].owner == faction);
        CHECK(world.armies[static_cast<std::size_t>(faction)].province == capital);
        evaluate_result(world);
        CHECK(world.result == GameResult::Ongoing);

        World winning = make_world(faction);
        for (int other = 0; other < 4; ++other) {
            if (other == faction) {
                continue;
            }
            winning.provinces[static_cast<std::size_t>(winning.factions[static_cast<std::size_t>(other)].capital_province)].owner = faction;
        }
        evaluate_result(winning);
        CHECK(winning.result == GameResult::Victory);
        CHECK(winning.result_reason.find(world.factions[static_cast<std::size_t>(faction)].name) != std::string::npos);

        World losing = make_world(faction);
        losing.provinces[static_cast<std::size_t>(capital)].owner = (faction + 1) % 4;
        evaluate_result(losing);
        CHECK(losing.result == GameResult::Defeat);
    }

    // A non-French player faction can be created and saved.
    {
        World world = make_world(2);
        CHECK(world.player_faction == 2);
        CHECK(world.factions[2].name == "Papal States");
        CHECK(world.armies[2].province == 8);
        CHECK(world.result == GameResult::Ongoing);
        make_world(99);
        CHECK(world.player_faction == 2);
    }

    // An AI that loses its last field army can raise a replacement at its
    // capital; an AI with a living army does not raise a second army.
    {
        World world = make_world();
        int enemy_army = -1;
        for (int i = 0; i < static_cast<int>(world.armies.size()); ++i) {
            if (world.armies[static_cast<std::size_t>(i)].faction == 1) {
                enemy_army = i;
                break;
            }
        }
        CHECK(enemy_army >= 0);
        world.armies[static_cast<std::size_t>(enemy_army)].strength = 0;
        run_ai_turn(world);
        bool raised = false;
        for (const std::string& event : world.last_events) {
            if (event.find("raised a new army") != std::string::npos) {
                raised = true;
            }
        }
        CHECK(raised);
        CHECK(world.armies.size() == 5);
        CHECK(world.armies.back().faction == 1);
        CHECK(world.armies.back().province == world.factions[1].capital_province);
    }

    // Save/load round-trip preserves campaign state; static world data is
    // rebuilt from the same map and faction tables.
    {
        World world = make_world(3);
        CHECK(world.player_faction == 3);
        world.turn = 7;
        world.season = 2;
        world.year = 1509;
        world.factions[3].treasury = 77;
        world.provinces[4].owner = 3;
        world.provinces[4].garrison = 2;
        world.provinces[4].market = 2;
        world.provinces[4].walls = 1;
        world.provinces[4].barracks = 2;
        world.provinces[4].build_type = kBuildingMarket;
        world.provinces[4].build_target = 3;
        world.provinces[4].build_turns = 2;
        world.armies[0].strength = 4;
        world.armies[0].companies = default_composition(4);
        world.armies[0].province = 10;
        world.armies[0].moves_left = 0;

        const std::string serialized = serialize_world(world);
        World loaded;
        std::string error;
        CHECK(deserialize_world(serialized, loaded, error));
        CHECK(error.empty());
        CHECK(loaded.player_faction == world.player_faction);
        CHECK(loaded.turn == world.turn);
        CHECK(loaded.season == world.season);
        CHECK(loaded.year == world.year);
        CHECK(loaded.result == world.result);
        CHECK(loaded.factions[3].treasury == 77);
        CHECK(loaded.provinces[4].owner == 3);
        CHECK(loaded.provinces[4].garrison == 2);
        CHECK(loaded.provinces[4].market == 2);
        CHECK(loaded.provinces[4].walls == 1);
        CHECK(loaded.provinces[4].barracks == 2);
        CHECK(loaded.provinces[4].build_type == kBuildingMarket);
        CHECK(loaded.provinces[4].build_target == 3);
        CHECK(loaded.provinces[4].build_turns == 2);
        CHECK(loaded.armies[0].strength == 4);
        CHECK(loaded.armies[0].province == 10);
        CHECK(loaded.armies[0].moves_left == 0);
        CHECK(loaded.factions[3].province_count == 4);
        int expected_income = 0;
        for (const Province& province : world.provinces) {
            if (province.owner == 3) {
                expected_income += province_income(world, province.id);
            }
        }
        CHECK(loaded.factions[3].income == expected_income);
        CHECK(serialize_world(loaded) == serialized);

        const std::filesystem::path path = std::filesystem::temp_directory_path() / "italian_wars_test_save.txt";
        CHECK(save_world_file(world, path.string(), error));
        World from_file;
        CHECK(load_world_file(from_file, path.string(), error));
        CHECK(from_file.turn == 7);
        CHECK(from_file.armies[0].province == 10);
        std::error_code remove_error;
        std::filesystem::remove(path, remove_error);

        // A completed campaign's result and reason survive the round-trip.
        World finished = make_world();
        finished.result = GameResult::Victory;
        finished.result_reason = "Test victory.";
        World finished_loaded;
        CHECK(deserialize_world(serialize_world(finished), finished_loaded, error));
        CHECK(finished_loaded.result == GameResult::Victory);
        CHECK(finished_loaded.result_reason == "Test victory.");
    }

    // Rivers: a static scenario field; +1 defence in auto-resolve and +4
    // starting morale for a fought battle's defender, with no river = 0.
    {
        World river_world = make_world();
        CHECK(river_world.provinces[1].river == "Po");
        CHECK(river_world.provinces[2].river.empty());
        CHECK(river_defence_bonus(river_world, 1) == 1);
        CHECK(river_defence_bonus(river_world, 2) == 0);
        CHECK(river_morale_bonus(river_world, 1) == 4);
        CHECK(river_morale_bonus(river_world, 2) == 0);
        ScenarioDef dry = default_scenario();
        for (ProvinceDef& province : dry.provinces) {
            province.river.clear();
        }
        World dry_world = make_world(0, dry);
        CHECK(dry_world.provinces[1].river.empty());
        CHECK(defense_strength(river_world, 1) == defense_strength(dry_world, 1) + 1);
        CHECK(defense_strength(river_world, 2) == defense_strength(dry_world, 2));
    }

    // Campaign battle sites: every land province produces a normalised local
    // 64x64 site grid, and no site is a flat all-sea field.
    {
        World site_world = make_world();
        for (int province = 0; province < static_cast<int>(site_world.provinces.size()); ++province) {
            const std::vector<float> site = campaign_battle_site(site_world, province);
            CHECK(site.size() == static_cast<std::size_t>((kBattlefieldCells + 1) * (kBattlefieldCells + 1)));
            float low = site.empty() ? 0.0f : site.front();
            float high = low;
            bool finite = true;
            for (float height : site) {
                if (!std::isfinite(height)) {
                    finite = false;
                }
                low = std::min(low, height);
                high = std::max(high, height);
            }
            CHECK(finite);
            CHECK(low >= 1.14f);
            CHECK(high <= 3.11f);
            CHECK(high - low > 0.5f);
        }
    }

    // Tile campaign: armies stand on land tiles, one per tile; a province can
    // hold several armies (and multiple factions) on different tiles. A newly
    // mustered army joins the capital province on a free tile.
    {
        World tile_world = make_world();
        for (const Army& army : tile_world.armies) {
            CHECK(tile_is_land(tile_world, army.tile_x, army.tile_z));
            CHECK(province_at_tile(tile_world, army.tile_x, army.tile_z) == army.province);
            CHECK(army.movement == kArmyMovementPoints);
            CHECK(army_at_tile(tile_world, army.tile_x, army.tile_z) >= 0);
        }
        Army& first = tile_world.armies[0];
        first.strength = kMaxArmyStrength;
        first.companies = default_composition(kMaxArmyStrength, tile_world.company_defs);
        tile_world.factions[0].treasury = 200;
        CHECK(can_muster(tile_world, 0));
        const int before = static_cast<int>(tile_world.armies.size());
        const std::string muster_message = muster_army(tile_world, 0);
        CHECK(!muster_message.empty());
        CHECK(static_cast<int>(tile_world.armies.size()) == before + 1);
        const Army& second = tile_world.armies.back();
        CHECK(second.faction == 0);
        CHECK(second.province == tile_world.factions[0].capital_province);
        CHECK(second.tile_x != first.tile_x || second.tile_z != first.tile_z);
        CHECK(tile_is_land(tile_world, second.tile_x, second.tile_z));

        // A tile move spends movement points and leaves the army on the new
        // tile; one army per tile means the occupied destination is refused.
        Army& mover = tile_world.armies[0];
        int target_x = -1;
        int target_z = -1;
        for (int dx = -1; dx <= 1 && target_x < 0; ++dx) {
            for (int dz = -1; dz <= 1 && target_x < 0; ++dz) {
                const int nx = mover.tile_x + dx;
                const int nz = mover.tile_z + dz;
                if ((dx != 0 || dz != 0) && tile_is_land(tile_world, nx, nz) &&
                    province_at_tile(tile_world, nx, nz) == mover.province && !tile_occupied(tile_world, nx, nz)) {
                    target_x = nx;
                    target_z = nz;
                }
            }
        }
        CHECK(target_x >= 0 && target_z >= 0);
        const int old_movement = mover.movement;
        const std::string move_message = order_army_move_to_tile(tile_world, 0, target_x, target_z);
        CHECK(!move_message.empty());
        CHECK(mover.tile_x == target_x && mover.tile_z == target_z);
        CHECK(mover.movement < old_movement);
    }

    // Field battle: two armies on tiles; the winner takes the defender's tile,
    // and the province owner does not change.
    {
        World field_world = make_world();
        const int victim_index = army_at(field_world, 1, field_world.provinces[1].owner);
        Army challenger;
        challenger.faction = 1;
        challenger.strength = 9;
        challenger.companies = default_composition(9, field_world.company_defs);
        challenger.movement = 0;
        int fx = field_world.armies[0].tile_x;
        int fz = field_world.armies[0].tile_z;
        bool placed = false;
        for (int dx = -3; dx <= 3 && !placed; ++dx) {
            for (int dz = -3; dz <= 3 && !placed; ++dz) {
                const int nx = fx + dx;
                const int nz = fz + dz;
                if (tile_is_land(field_world, nx, nz) && !tile_occupied(field_world, nx, nz) &&
                    province_at_tile(field_world, nx, nz) == field_world.armies[0].province) {
                    place_army_on_tile(field_world, challenger, nx, nz);
                    placed = true;
                }
            }
        }
        CHECK(placed);
        field_world.armies.push_back(challenger);
        const int challenger_index = static_cast<int>(field_world.armies.size()) - 1;
        field_world.armies[static_cast<std::size_t>(challenger_index)].strength = 9;
        field_world.armies[static_cast<std::size_t>(challenger_index)].companies =
            default_composition(9, field_world.company_defs);
        field_world.armies[static_cast<std::size_t>(victim_index)].strength = 1;
        field_world.armies[static_cast<std::size_t>(victim_index)].companies =
            default_composition(1, field_world.company_defs);
        const int old_owner = field_world.provinces[1].owner;
        const int victim_x = field_world.armies[static_cast<std::size_t>(victim_index)].tile_x;
        const int victim_z = field_world.armies[static_cast<std::size_t>(victim_index)].tile_z;
        const std::string battle_message = resolve_field_battle(field_world, challenger_index, victim_index);
        CHECK(!battle_message.empty());
        CHECK(field_world.armies[static_cast<std::size_t>(victim_index)].strength == 0);
        CHECK(field_world.armies[static_cast<std::size_t>(challenger_index)].tile_x == victim_x);
        CHECK(field_world.armies[static_cast<std::size_t>(challenger_index)].tile_z == victim_z);
        CHECK(field_world.provinces[1].owner == old_owner);
    }

    // v1.37 multi-army field battles: every living friendly army in the battle
    // province joins the primary army on both sides. The primary attacker
    // moves onto the defenders' tile on victory; supporting armies stay put.
    {
        World w = make_world();
        int france = -1;
        int spain = -1;
        for (int i = 0; i < static_cast<int>(w.armies.size()); ++i) {
            if (w.armies[static_cast<std::size_t>(i)].faction == 0) france = i;
            if (w.armies[static_cast<std::size_t>(i)].faction == 3) spain = i;
        }
        CHECK(france >= 0 && spain >= 0);
        w.armies[static_cast<std::size_t>(france)].strength = 3;
        w.armies[static_cast<std::size_t>(france)].companies = default_composition(3, w.company_defs);
        Army support;
        support.faction = 0;
        support.province = 1;
        support.name = "French Support";
        support.strength = 2;
        support.companies = default_composition(2, w.company_defs);
        int support_x = 0;
        int support_z = 0;
        CHECK(find_free_tile_in_province(w, 1, support_x, support_z));
        place_army_on_tile(w, support, support_x, support_z);
        w.armies.push_back(std::move(support));
        const int support_index = static_cast<int>(w.armies.size()) - 1;
        CHECK(field_battle_group_strength(w, france, 1) == 5);
        const std::vector<int> group = field_battle_group(w, france, 1);
        CHECK(group.size() == 2);
        int spain_x = 0;
        int spain_z = 0;
        CHECK(find_free_tile_in_province(w, 1, spain_x, spain_z));
        place_army_on_tile(w, w.armies[static_cast<std::size_t>(spain)], spain_x, spain_z);
        w.armies[static_cast<std::size_t>(spain)].strength = 14;
        w.armies[static_cast<std::size_t>(spain)].companies = default_composition(14, w.company_defs);
        CHECK(field_battle_group_strength(w, spain, 1) == 14);
        const std::string field_message = resolve_field_battle(w, spain, france);
        CHECK(field_message.find("defeated") != std::string::npos);
        CHECK(w.armies[static_cast<std::size_t>(france)].strength == 0);
        CHECK(w.armies[static_cast<std::size_t>(support_index)].strength == 0);
        CHECK(w.armies[static_cast<std::size_t>(spain)].strength > 0);
        CHECK(w.armies[static_cast<std::size_t>(spain)].province == 1);

        // Attacker support: two French armies in Venice; the primary wins and
        // moves onto Venice's tile, the supporting army stays on its own tile.
        World attackers = make_world();
        int venice = -1;
        int france_primary = -1;
        for (int i = 0; i < static_cast<int>(attackers.armies.size()); ++i) {
            if (attackers.armies[static_cast<std::size_t>(i)].faction == 1) venice = i;
            if (attackers.armies[static_cast<std::size_t>(i)].faction == 0) france_primary = i;
        }
        CHECK(venice >= 0 && france_primary >= 0);
        attackers.armies[static_cast<std::size_t>(venice)].strength = 2;
        attackers.armies[static_cast<std::size_t>(venice)].companies = default_composition(2, attackers.company_defs);
        Army wing;
        wing.faction = 0;
        wing.province = 3;
        wing.name = "French Wing";
        wing.strength = 3;
        wing.companies = default_composition(3, attackers.company_defs);
        int wing_x = 0;
        int wing_z = 0;
        CHECK(find_free_tile_in_province(attackers, 3, wing_x, wing_z));
        place_army_on_tile(attackers, wing, wing_x, wing_z);
        attackers.armies.push_back(std::move(wing));
        const int wing_index = static_cast<int>(attackers.armies.size()) - 1;
        attackers.armies[static_cast<std::size_t>(france_primary)].strength = 6;
        attackers.armies[static_cast<std::size_t>(france_primary)].companies = default_composition(6, attackers.company_defs);
        int primary_x = 0;
        int primary_z = 0;
        CHECK(find_free_tile_in_province(attackers, 3, primary_x, primary_z));
        place_army_on_tile(attackers, attackers.armies[static_cast<std::size_t>(france_primary)], primary_x, primary_z);
        const int venice_x = attackers.armies[static_cast<std::size_t>(venice)].tile_x;
        const int venice_z = attackers.armies[static_cast<std::size_t>(venice)].tile_z;
        CHECK(field_battle_group_strength(attackers, france_primary, 3) == 9);
        const std::string attack_message = resolve_field_battle(attackers, france_primary, venice);
        CHECK(attack_message.find("defeated") != std::string::npos);
        CHECK(attackers.armies[static_cast<std::size_t>(venice)].strength == 0);
        CHECK(attackers.armies[static_cast<std::size_t>(france_primary)].tile_x == venice_x);
        CHECK(attackers.armies[static_cast<std::size_t>(france_primary)].tile_z == venice_z);
        CHECK(attackers.armies[static_cast<std::size_t>(wing_index)].strength > 0);
        CHECK(attackers.armies[static_cast<std::size_t>(wing_index)].tile_x == wing_x);
        CHECK(attackers.armies[static_cast<std::size_t>(wing_index)].tile_z == wing_z);
    }

    // v1.37 survivor allocation and settlement-tile reservation:
    // - A winning primary attacker of strength 2 with 0.15 survival still keeps
    //   one survivor and occupies the defender's tile (old minimum-1 rule).
    // - A settlement-tile army is reserved from field support: a field battle
    //   in the same province does not pull it in or destroy it.
    {
        World fought = make_world();
        int france = -1;
        int spain = -1;
        for (int i = 0; i < static_cast<int>(fought.armies.size()); ++i) {
            if (fought.armies[static_cast<std::size_t>(i)].faction == 0) france = i;
            if (fought.armies[static_cast<std::size_t>(i)].faction == 3) spain = i;
        }
        CHECK(france >= 0 && spain >= 0);
        fought.armies[static_cast<std::size_t>(france)].strength = 2;
        fought.armies[static_cast<std::size_t>(france)].companies = default_composition(2, fought.company_defs);
        fought.armies[static_cast<std::size_t>(spain)].strength = 1;
        fought.armies[static_cast<std::size_t>(spain)].companies = default_composition(1, fought.company_defs);
        int spain_x = 0;
        int spain_z = 0;
        CHECK(find_free_tile_in_province(fought, 1, spain_x, spain_z));
        place_army_on_tile(fought, fought.armies[static_cast<std::size_t>(spain)], spain_x, spain_z);
        apply_field_battle_result(fought, france, spain, true, 0.15f, 0.0f);
        CHECK(fought.armies[static_cast<std::size_t>(france)].strength >= 1);
        CHECK(fought.armies[static_cast<std::size_t>(france)].tile_x == spain_x);
        CHECK(fought.armies[static_cast<std::size_t>(france)].tile_z == spain_z);
        CHECK(fought.armies[static_cast<std::size_t>(spain)].strength == 0);

        // Venetian settlement army stays out of a field battle against a
        // second Venetian field army in the same province.
        World reserve = make_world();
        int venice = -1;
        int france2 = -1;
        for (int i = 0; i < static_cast<int>(reserve.armies.size()); ++i) {
            if (reserve.armies[static_cast<std::size_t>(i)].faction == 1) venice = i;
            if (reserve.armies[static_cast<std::size_t>(i)].faction == 0) france2 = i;
        }
        CHECK(venice >= 0 && france2 >= 0);
        reserve.armies[static_cast<std::size_t>(venice)].strength = 3;
        reserve.armies[static_cast<std::size_t>(venice)].companies = default_composition(3, reserve.company_defs);
        Army field_army;
        field_army.faction = 1;
        field_army.province = 3;
        field_army.name = "Venetian Field Army";
        field_army.strength = 2;
        field_army.companies = default_composition(2, reserve.company_defs);
        int field_x = 0;
        int field_z = 0;
        CHECK(find_free_tile_in_province(reserve, 3, field_x, field_z));
        place_army_on_tile(reserve, field_army, field_x, field_z);
        reserve.armies.push_back(std::move(field_army));
        const int field_index = static_cast<int>(reserve.armies.size()) - 1;
        CHECK(field_battle_group_strength(reserve, field_index, 3) == 2);  // settlement army excluded
        reserve.armies[static_cast<std::size_t>(france2)].strength = 7;
        reserve.armies[static_cast<std::size_t>(france2)].companies = default_composition(7, reserve.company_defs);
        int france_x = 0;
        int france_z = 0;
        CHECK(find_free_tile_in_province(reserve, 3, france_x, france_z));
        place_army_on_tile(reserve, reserve.armies[static_cast<std::size_t>(france2)], france_x, france_z);
        resolve_field_battle(reserve, france2, field_index);
        CHECK(reserve.armies[static_cast<std::size_t>(field_index)].strength == 0);
        CHECK(reserve.armies[static_cast<std::size_t>(venice)].strength == 3);
    }

    // v1.41: an army in a field tile can march into a neighbouring region even
    // when the border tile is farther than its remaining movement; the region
    // move spends the rest of the season.
    {
        World march = make_world();
        int army = -1;
        for (int i = 0; i < static_cast<int>(march.armies.size()); ++i) {
            if (march.armies[static_cast<std::size_t>(i)].faction == 0) {
                army = i;
                break;
            }
        }
        CHECK(army >= 0);
        if (army >= 0) {
            // Put the army on a field tile first (not its settlement tile).
            int field_x = 0;
            int field_z = 0;
            CHECK(find_free_tile_in_province(march, 1, field_x, field_z));
            place_army_on_tile(march, march.armies[static_cast<std::size_t>(army)], field_x, field_z);
            march.armies[static_cast<std::size_t>(army)].movement = 12;
            int target_province = -1;
            int target_x = -1;
            int target_z = -1;
            for (int candidate : adjacent_provinces(march, 1)) {
                bool found = false;
                for (int z = 0; z < march.map_h && !found; ++z) {
                    for (int x = 0; x < march.map_w && !found; ++x) {
                        if (province_at_tile(march, x, z) != candidate || !tile_is_land(march, x, z) ||
                            tile_occupied(march, x, z)) {
                            continue;
                        }
                        if (x == settlement_tile_x(march, candidate) && z == settlement_tile_z(march, candidate)) {
                            continue;
                        }
                        if (!tile_path(march, march.armies[static_cast<std::size_t>(army)].tile_x,
                                       march.armies[static_cast<std::size_t>(army)].tile_z, x, z, 12, army).empty()) {
                            continue;
                        }
                        if (tile_path(march, march.armies[static_cast<std::size_t>(army)].tile_x,
                                      march.armies[static_cast<std::size_t>(army)].tile_z, x, z,
                                      march.map_w * march.map_h, army).empty()) {
                            continue;
                        }
                        target_province = candidate;
                        target_x = x;
                        target_z = z;
                        found = true;
                    }
                }
                if (found) {
                    break;
                }
            }
            CHECK(target_province >= 0);
            if (target_province >= 0) {
                const std::string message = order_army_move_to_tile(march, army, target_x, target_z);
                CHECK(message.find("marched") != std::string::npos);
                CHECK(march.armies[static_cast<std::size_t>(army)].tile_x == target_x);
                CHECK(march.armies[static_cast<std::size_t>(army)].tile_z == target_z);
                CHECK(march.armies[static_cast<std::size_t>(army)].province == target_province);
                CHECK(march.armies[static_cast<std::size_t>(army)].movement == 0);
            }
        }
    }

    // Fog of war (first slice): own provinces are fully visible; enemy land
    // and armies are hidden until a living player army is within six tiles.
    {
        World w = make_world();
        const int own = w.factions[0].capital_province;
        CHECK(tile_visible_to_faction(w, 0, settlement_tile_x(w, own), settlement_tile_z(w, own)));
        CHECK(province_visible_to_faction(w, 0, own));
        const int spain = w.factions[3].capital_province;
        CHECK(!province_visible_to_faction(w, 0, spain));
        int spain_army = -1;
        for (int i = 0; i < static_cast<int>(w.armies.size()); ++i) {
            if (w.armies[static_cast<std::size_t>(i)].faction == 3) {
                spain_army = i;
                break;
            }
        }
        CHECK(spain_army >= 0);
        CHECK(army_visible_to_faction(w, 0, w.armies[0]));  // own army always shown
        CHECK(!army_visible_to_faction(w, 0, w.armies[static_cast<std::size_t>(spain_army)]));
        CHECK(!tile_visible_to_faction(w, 0, w.armies[static_cast<std::size_t>(spain_army)].tile_x,
                                       w.armies[static_cast<std::size_t>(spain_army)].tile_z));
        const int sx = settlement_tile_x(w, spain);
        const int sz = settlement_tile_z(w, spain);
        int near_x = -1;
        int near_z = -1;
        for (int radius = 1; radius <= 3 && near_x < 0; ++radius) {
            for (int dx = -radius; dx <= radius && near_x < 0; ++dx) {
                for (int dz = -radius; dz <= radius && near_x < 0; ++dz) {
                    const int nx = sx + dx;
                    const int nz = sz + dz;
                    if (tile_is_land(w, nx, nz) && !tile_occupied(w, nx, nz)) {
                        near_x = nx;
                        near_z = nz;
                    }
                }
            }
        }
        CHECK(near_x >= 0 && near_z >= 0);
        place_army_on_tile(w, w.armies[0], near_x, near_z);
        CHECK(tile_visible_to_faction(w, 0, sx, sz));
        CHECK(province_visible_to_faction(w, 0, spain));
        CHECK(tile_visible_to_faction(w, 0, w.armies[static_cast<std::size_t>(spain_army)].tile_x,
                                      w.armies[static_cast<std::size_t>(spain_army)].tile_z));
        CHECK(tile_visible_to_faction(w, 0, near_x, near_z));  // an army sees its own tile
        CHECK(army_visible_to_faction(w, 0, w.armies[static_cast<std::size_t>(spain_army)]));
        for (int z = 0; z < kMapH; ++z) {
            for (int x = 0; x < kMapW; ++x) {
                if (!tile_is_land(w, x, z)) {
                    CHECK(!tile_visible_to_faction(w, 0, x, z));  // sea is never visible
                    z = kMapH;
                    break;
                }
            }
        }
        w.armies[static_cast<std::size_t>(spain_army)].strength = 0;
        CHECK(!army_visible_to_faction(w, 0, w.armies[static_cast<std::size_t>(spain_army)]));  // dead armies are not shown
        // A far-away enemy province is still unseen: France's own army now sits
        // in Spain, so pick another power's capital (Papal States) far from it.
        const int papal = w.factions[2].capital_province;
        CHECK(!province_visible_to_faction(w, 0, papal));

        // v1.35 fog overlay state helpers: the cheap state key changes when
        // live vision changes; the 160x160 mask is 1 for visible land/sea and
        // 0 for unseen land at the same settlement-tile predicate as towns.
        World fog_world = make_world();
        const unsigned long long key0 = fog_visibility_state_key(fog_world, 0);
        std::vector<unsigned char> mask = fog_visibility_mask(fog_world, 0);
        CHECK(mask.size() == static_cast<std::size_t>(kMapW * kMapH));
        CHECK(mask[static_cast<std::size_t>(settlement_tile_z(fog_world, 1) * kMapW + settlement_tile_x(fog_world, 1))] == 1);
        const int spanish_capital = fog_world.factions[3].capital_province;
        const int spanish_x = settlement_tile_x(fog_world, spanish_capital);
        const int spanish_z = settlement_tile_z(fog_world, spanish_capital);
        CHECK(mask[static_cast<std::size_t>(spanish_z * kMapW + spanish_x)] == 0);
        bool sea_is_visible = false;
        for (int z = 0; z < kMapH && !sea_is_visible; ++z) {
            for (int x = 0; x < kMapW; ++x) {
                if (!tile_is_land(fog_world, x, z)) {
                    sea_is_visible = mask[static_cast<std::size_t>(z * kMapW + x)] == 1;
                    break;
                }
            }
        }
        CHECK(sea_is_visible);
        // Move the player's army next to Spain: key and mask both change.
        int fog_near_x = -1;
        int fog_near_z = -1;
        for (int radius = 1; radius <= 3 && fog_near_x < 0; ++radius) {
            for (int dx = -radius; dx <= radius && fog_near_x < 0; ++dx) {
                for (int dz = -radius; dz <= radius && fog_near_x < 0; ++dz) {
                    const int nx = spanish_x + dx;
                    const int nz = spanish_z + dz;
                    if (tile_is_land(fog_world, nx, nz) && !tile_occupied(fog_world, nx, nz)) {
                        fog_near_x = nx;
                        fog_near_z = nz;
                    }
                }
            }
        }
        CHECK(fog_near_x >= 0 && fog_near_z >= 0);
        place_army_on_tile(fog_world, fog_world.armies[0], fog_near_x, fog_near_z);
        CHECK(fog_visibility_state_key(fog_world, 0) != key0);
        mask = fog_visibility_mask(fog_world, 0);
        CHECK(mask[static_cast<std::size_t>(spanish_z * kMapW + spanish_x)] == 1);
        // Ownership change and player change both invalidate the key.
        const unsigned long long key_after_move = fog_visibility_state_key(fog_world, 0);
        fog_world.provinces[static_cast<std::size_t>(spanish_capital)].owner = 0;
        CHECK(fog_visibility_state_key(fog_world, 0) != key_after_move);
        CHECK(fog_visibility_state_key(fog_world, 1) != fog_visibility_state_key(fog_world, 0));
        // A save/load round-trip derives the same key.
        World fog_loaded;
        std::string fog_error;
        CHECK(deserialize_world(serialize_world(fog_world), fog_loaded, fog_error));
        CHECK(fog_visibility_state_key(fog_loaded, 0) == fog_visibility_state_key(fog_world, 0));

        // v1.36 explored memory: a tile seen once stays dimly known after the
        // army leaves; the overlay mask has 2 live / 1 remembered / 0 unseen.
        World memory = make_world();
        const int memory_start_x = memory.armies[0].tile_x;
        const int memory_start_z = memory.armies[0].tile_z;
        CHECK(!tile_explored(memory, spanish_x, spanish_z));
        CHECK(fog_overlay_mask(memory, 0)[static_cast<std::size_t>(spanish_z * kMapW + spanish_x)] == 0);
        int memory_near_x = -1;
        int memory_near_z = -1;
        for (int radius = 1; radius <= 3 && memory_near_x < 0; ++radius) {
            for (int dx = -radius; dx <= radius && memory_near_x < 0; ++dx) {
                for (int dz = -radius; dz <= radius && memory_near_x < 0; ++dz) {
                    const int nx = spanish_x + dx;
                    const int nz = spanish_z + dz;
                    if (tile_is_land(memory, nx, nz) && !tile_occupied(memory, nx, nz)) {
                        memory_near_x = nx;
                        memory_near_z = nz;
                    }
                }
            }
        }
        CHECK(memory_near_x >= 0 && memory_near_z >= 0);
        place_army_on_tile(memory, memory.armies[0], memory_near_x, memory_near_z);
        refresh_explored(memory);
        CHECK(tile_explored(memory, spanish_x, spanish_z));
        CHECK(fog_overlay_mask(memory, 0)[static_cast<std::size_t>(spanish_z * kMapW + spanish_x)] == 2);
        place_army_on_tile(memory, memory.armies[0], memory_start_x, memory_start_z);
        refresh_explored(memory);
        CHECK(tile_explored(memory, spanish_x, spanish_z));
        CHECK(!tile_visible_to_faction(memory, 0, spanish_x, spanish_z));
        CHECK(fog_overlay_mask(memory, 0)[static_cast<std::size_t>(spanish_z * kMapW + spanish_x)] == 1);
        const std::string memory_save = serialize_world(memory);
        CHECK(memory_save.find("explored ") != std::string::npos);
        World memory_loaded;
        CHECK(deserialize_world(memory_save, memory_loaded, fog_error));
        CHECK(tile_explored(memory_loaded, spanish_x, spanish_z));
        CHECK(fog_overlay_mask(memory_loaded, 0)[static_cast<std::size_t>(spanish_z * kMapW + spanish_x)] == 1);
        CHECK(fog_visibility_state_key(memory_loaded, 0) == fog_visibility_state_key(memory, 0));
        // An old save without the explored line derives memory from live vision.
        const std::size_t explored_line = memory_save.find("explored ");
        const std::size_t explored_end = memory_save.find('\n', explored_line);
        if (explored_line != std::string::npos && explored_end != std::string::npos) {
            std::string old_save = memory_save;
            old_save.erase(explored_line, explored_end - explored_line + 1);
            World old_loaded;
            CHECK(deserialize_world(old_save, old_loaded, fog_error));
            CHECK(!tile_explored(old_loaded, spanish_x, spanish_z));
            // Old saves still remember what is live for the loaded army/capital.
            const int old_own = old_loaded.factions[0].capital_province;
            CHECK(tile_explored(old_loaded, settlement_tile_x(old_loaded, old_own),
                                settlement_tile_z(old_loaded, old_own)));

            // Malformed explored fields are explicit errors, not silently absent.
            auto replace_line = [&](const std::string& from, const std::string& to) {
                std::string text = memory_save;
                const std::size_t at = text.find(from);
                if (at != std::string::npos) {
                    text.replace(at, from.size(), to);
                }
                return text;
            };
            const std::string explored_line_now = memory_save.substr(explored_line, explored_end - explored_line);
            World bad_explored;
            CHECK(!deserialize_world(replace_line(explored_line_now, "explored"), bad_explored, fog_error));
            CHECK(fog_error.find("malformed explored-memory") != std::string::npos);
            CHECK(!deserialize_world(replace_line(explored_line_now, "explored ab"), bad_explored, fog_error));
            CHECK(fog_error.find("malformed explored-memory") != std::string::npos);
            {
                std::string bad_hex = memory_save;
                const std::size_t hex_at = explored_line + std::string("explored ").size();
                bad_hex[hex_at] = 'z';
                CHECK(!deserialize_world(bad_hex, bad_explored, fog_error));
                CHECK(fog_error.find("malformed explored-memory") != std::string::npos);
            }
            CHECK(!deserialize_world(replace_line(explored_line_now, explored_line_now + " junk"), bad_explored, fog_error));
            CHECK(fog_error.find("malformed explored-memory") != std::string::npos);
            const std::string duplicate = memory_save.substr(0, explored_end + 1) + explored_line_now + "\n" +
                                          memory_save.substr(explored_end + 1);
            CHECK(!deserialize_world(duplicate, bad_explored, fog_error));
            CHECK(fog_error.find("duplicate explored-memory") != std::string::npos);
        }
    }

    // Muster still reinforces a depleted army at the capital when the power
    // already has its four field armies; only raising a new army is capped.
    {
        World w = make_world();
        auto living = [&w]() {
            int count = 0;
            for (const Army& army : w.armies) {
                if (army.faction == 0 && army.strength > 0) {
                    ++count;
                }
            }
            return count;
        };
        w.armies[0].strength = 5;
        w.armies[0].companies = default_composition(5, w.company_defs);
        while (living() < kMaxArmies) {
            Army extra;
            extra.faction = 0;
            extra.province = w.factions[0].capital_province;
            extra.strength = kMaxArmyStrength;
            extra.companies = default_composition(kMaxArmyStrength, w.company_defs);
            w.armies.push_back(extra);
        }
        CHECK(living() == kMaxArmies);
        CHECK(can_muster(w, 0));
        w.factions[0].treasury = 200;
        const std::string message = muster_army(w, 0);
        CHECK(message.find("reinforcements") != std::string::npos);
        CHECK(w.armies[0].strength > 5);
    }

    // Recruitment reinforces the selected army, not merely the first friendly
    // army in the province, and the tile/movement state round-trips a save.
    {
        World w = make_world();
        Army second;
        second.faction = 0;
        const int recruit_capital = w.factions[0].capital_province;
        second.province = recruit_capital;
        second.strength = 1;
        second.companies = default_composition(1, w.company_defs);
        int sx = 0;
        int sz = 0;
        CHECK(find_free_tile_in_province(w, recruit_capital, sx, sz));
        second.movement = 7;
        place_army_on_tile(w, second, sx, sz);
        w.armies.push_back(second);
        const int second_index = static_cast<int>(w.armies.size()) - 1;
        w.armies[0].strength = kMaxArmyStrength;
        w.armies[0].companies = default_composition(kMaxArmyStrength, w.company_defs);
        w.factions[0].treasury = 200;
        const std::string recruit_message = recruit_company_at(w, recruit_capital, 0, 0, second_index);
        CHECK(recruit_message.find("recruited") != std::string::npos);
        CHECK(w.armies[static_cast<std::size_t>(second_index)].strength == 2);
        CHECK(w.armies[0].strength == kMaxArmyStrength);

        World save_world = make_world();
        save_world.armies[0].movement = 7;
        const int saved_x = save_world.armies[0].tile_x;
        const int saved_z = save_world.armies[0].tile_z;
        World loaded;
        std::string error;
        CHECK(deserialize_world(serialize_world(save_world), loaded, error));
        CHECK(error.empty());
        CHECK(loaded.armies[0].tile_x == saved_x);
        CHECK(loaded.armies[0].tile_z == saved_z);
        CHECK(loaded.armies[0].movement == 7);
        CHECK(loaded.armies[0].province == save_world.armies[0].province);
    }

    // Regression: a field army on a non-settlement tile that shares only its
    // x or only its z coordinate with the settlement tile is still a field
    // target (the settlement-tile exclusion must require both coordinates).
    {
        World w = make_world();
        const int venice_army = army_at(w, w.factions[1].capital_province, 1);
        CHECK(venice_army >= 0);
        const int vp = w.factions[1].capital_province;
        const int sx = settlement_tile_x(w, vp);
        const int sz = settlement_tile_z(w, vp);
        const Army& va = w.armies[static_cast<std::size_t>(venice_army)];
        int fx = -1;
        int fz = -1;
        for (int radius = 1; radius <= 8 && fx < 0; ++radius) {
            for (int dx = -radius; dx <= radius && fx < 0; ++dx) {
                for (int dz = -radius; dz <= radius && fx < 0; ++dz) {
                    const int nx = sx + dx;
                    const int nz = sz + dz;
                    if (!(nx == sx || nz == sz) || (nx == sx && nz == sz)) {
                        continue;
                    }
                    const int np = province_at_tile(w, nx, nz);
                    if (np != vp || tile_occupied(w, nx, nz) ||
                        (nx == settlement_tile_x(w, np) && nz == settlement_tile_z(w, np))) {
                        continue;
                    }
                    if (tile_path(w, va.tile_x, va.tile_z, nx, nz, 12, venice_army).empty()) {
                        continue;
                    }
                    fx = nx;
                    fz = nz;
                }
            }
        }
        CHECK(fx >= 0 && fz >= 0);
        w.armies[0].strength = 2;
        w.armies[0].companies = default_composition(2, w.company_defs);
        place_army_on_tile(w, w.armies[0], fx, fz);
        w.armies[static_cast<std::size_t>(venice_army)].strength = 12;
        w.armies[static_cast<std::size_t>(venice_army)].companies = default_composition(12, w.company_defs);
        w.armies[static_cast<std::size_t>(venice_army)].movement = 12;
        run_ai_turn(w, true);
        bool queued = false;
        for (const PendingDefense& p : w.pending_defenses) {
            if (p.field && p.defender_army == 0) {
                queued = true;
            }
        }
        CHECK(queued);
    }

    // AI field attack: an AI army next to a player army in the field queues a
    // field defense (not a settlement defense); auto-resolving it is a field
    // battle and never changes province ownership.
    {
        World field_world = make_world();
        int venice_army = -1;
        for (int i = 0; i < static_cast<int>(field_world.armies.size()); ++i) {
            if (field_world.armies[static_cast<std::size_t>(i)].faction == 1) {
                venice_army = i;
                break;
            }
        }
        CHECK(venice_army >= 0);
        const Army& venice_army_ref = field_world.armies[static_cast<std::size_t>(venice_army)];
        int field_x = -1;
        int field_z = -1;
        for (int radius = 1; radius <= 3 && field_x < 0; ++radius) {
            for (int dx = -radius; dx <= radius && field_x < 0; ++dx) {
                for (int dz = -radius; dz <= radius && field_x < 0; ++dz) {
                    const int nx = venice_army_ref.tile_x + dx;
                    const int nz = venice_army_ref.tile_z + dz;
                    const int np = province_at_tile(field_world, nx, nz);
                    if (np < 0 || tile_occupied(field_world, nx, nz) ||
                        (nx == settlement_tile_x(field_world, np) && nz == settlement_tile_z(field_world, np))) {
                        continue;
                    }
                    // Must be reachable by the AI in one season (and pathable).
                    if (tile_path(field_world, venice_army_ref.tile_x, venice_army_ref.tile_z, nx, nz, 12,
                                  venice_army).empty()) {
                        continue;
                    }
                    field_x = nx;
                    field_z = nz;
                }
            }
        }
        CHECK(field_x >= 0 && field_z >= 0);
        field_world.armies[0].strength = 2;
        field_world.armies[0].companies = default_composition(2, field_world.company_defs);
        place_army_on_tile(field_world, field_world.armies[0], field_x, field_z);
        const int player_field_province = field_world.armies[0].province;
        field_world.armies[static_cast<std::size_t>(venice_army)].strength = 12;
        field_world.armies[static_cast<std::size_t>(venice_army)].companies =
            default_composition(12, field_world.company_defs);
        field_world.armies[static_cast<std::size_t>(venice_army)].movement = 12;
        run_ai_turn(field_world, true);
        bool queued_field_defense = false;
        PendingDefense defense;
        for (const PendingDefense& candidate : field_world.pending_defenses) {
            if (candidate.field && candidate.defender_army == 0) {
                queued_field_defense = true;
                defense = candidate;
                break;
            }
        }
        CHECK(queued_field_defense);
        if (queued_field_defense) {
            const int old_owner = field_world.provinces[static_cast<std::size_t>(player_field_province)].owner;
            const std::string message =
                resolve_field_battle(field_world, defense.attacker, defense.defender_army);
            CHECK(!message.empty());
            CHECK(field_world.provinces[static_cast<std::size_t>(player_field_province)].owner == old_owner);
            CHECK(field_world.armies[0].strength == 0);
            CHECK(field_world.armies[static_cast<std::size_t>(defense.attacker)].tile_x == field_x);
            CHECK(field_world.armies[static_cast<std::size_t>(defense.attacker)].tile_z == field_z);
        }
    }

    // Malformed saves are rejected rather than partially applied.
    // Malformed saves are rejected rather than partially applied.
    {
        World loaded;
        std::string error;
        CHECK(!deserialize_world("not a save", loaded, error));
        CHECK(!error.empty());
        World world = make_world();
        std::string text = serialize_world(world);
        const std::size_t position = text.find("province");
        if (position != std::string::npos) {
            text.erase(position, 8);
            CHECK(!deserialize_world(text, loaded, error));
        }
    }

    if (failures == 0) {
        std::printf("world_tests: all checks passed (land cells: %d)\n", land_cells);
        return EXIT_SUCCESS;
    }
    std::fprintf(stderr, "world_tests: %d failure(s)\n", failures);
    return EXIT_FAILURE;
}
