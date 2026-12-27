#include "content.hpp"
#include "family.hpp"

#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <nlohmann/json.hpp>
#include <set>
#include <sstream>
#include <vector>

namespace italianwars {
namespace {

PowerDef make_power(const char* id, const char* name, const char* army_name, const char* seat, Rgb color,
                    int capital_province, int starting_strength, const char* l1, const char* l2, const char* l3) {
    PowerDef power;
    power.id = id;
    power.name = name;
    power.army_name = army_name;
    power.seat = seat;
    power.color = color;
    power.capital_province = capital_province;
    power.starting_strength = starting_strength;
    power.starting_provinces = 3;
    power.taglines = {l1, l2, l3};
    return power;
}

ProvinceDef make_province(const char* id, const char* name, const char* settlement, const char* owner, int income,
                          int garrison, int seed_x, int seed_y, const char* river = "") {
    ProvinceDef province;
    province.id = id;
    province.name = name;
    province.settlement = settlement;
    province.owner_id = owner;
    province.income = income;
    province.garrison = garrison;
    province.seed_x = seed_x;
    province.seed_y = seed_y;
    province.river = river;
    return province;
}

BuildingDef make_building(const char* id, const char* name, const char* description, std::vector<int> costs,
                          std::vector<int> turns, int income_per_level, int defence_per_level,
                          int recruitment_discount_per_level, int fortification_per_level,
                          int recruitment_unlock_level) {
    BuildingDef building;
    building.id = id;
    building.name = name;
    building.description = description;
    building.costs = std::move(costs);
    building.turns = std::move(turns);
    building.income_per_level = income_per_level;
    building.defence_per_level = defence_per_level;
    building.recruitment_discount_per_level = recruitment_discount_per_level;
    building.fortification_per_level = fortification_per_level;
    building.recruitment_unlock_level = recruitment_unlock_level;
    return building;
}

bool read_string(const nlohmann::json& object, const char* key, std::string& out, std::string& error,
                 const std::string& where) {
    if (!object.contains(key) || !object[key].is_string()) {
        error = where + ": missing or non-string field '" + key + "'";
        return false;
    }
    out = object[key].get<std::string>();
    if (out.empty()) {
        error = where + ": field '" + key + "' must not be empty";
        return false;
    }
    return true;
}

bool read_number(const nlohmann::json& object, const char* key, float& out, std::string& error,
                 const std::string& where) {
    if (!object.contains(key) || !object[key].is_number()) {
        error = where + ": missing or non-number field '" + key + "'";
        return false;
    }
    out = object[key].get<float>();
    return true;
}

bool read_int(const nlohmann::json& object, const char* key, int& out, std::string& error, const std::string& where) {
    if (!object.contains(key) || !object[key].is_number_integer()) {
        error = where + ": missing or non-integer field '" + key + "'";
        return false;
    }
    const long long value = object[key].get<long long>();
    if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max()) {
        error = where + ": integer field '" + key + "' is out of range";
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

bool safe_identifier(const std::string& text) {
    if (text.empty() || text.size() > 64) {
        return false;
    }
    for (unsigned char c : text) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
                        c == '-' || c == '.';
        if (!ok) {
            return false;
        }
    }
    return true;
}

bool safe_save_name(const std::string& name, bool comma_unsafe) {
    for (unsigned char c : name) {
        if (c < 32 || c == '|' || c == 127) {
            return false;
        }
        if (comma_unsafe && c == ',') {
            return false;
        }
    }
    return true;
}

template <typename Def>
bool parse_effect_defs(const nlohmann::json& root, const char* key, std::vector<Def>& out, std::string& error) {
    if (!root.contains(key)) {
        return true;
    }
    if (!root[key].is_array()) {
        error = std::string("scenario: field '") + key + "' must be an array";
        return false;
    }
    out.clear();
    std::set<std::string> seen;
    const std::string list_where = key;
    for (std::size_t i = 0; i < root[key].size(); ++i) {
        const nlohmann::json& node = root[key][i];
        const std::string where = list_where + "[" + std::to_string(i) + "]";
        if (!node.is_object()) {
            error = where + ": must be an object";
            return false;
        }
        Def definition;
        if (!read_string(node, "name", definition.name, error, where)) {
            return false;
        }
        if (definition.name.size() > 64) {
            error = where + ": name must be at most 64 characters";
            return false;
        }
        if (!safe_save_name(definition.name, true)) {
            error = where + ": name must not contain commas, pipes, control characters or DEL";
            return false;
        }
        if (!seen.insert(definition.name).second) {
            error = where + ": duplicate " + std::string(key) + " name '" + definition.name + "'";
            return false;
        }
        if (node.contains("description")) {
            if (!node["description"].is_string()) {
                error = where + ": description must be a string";
                return false;
            }
            definition.description = node["description"].get<std::string>();
        }
        for (const char* effect_key : {"command", "morale"}) {
            int* target = std::string(effect_key) == "command" ? &definition.command : &definition.morale;
            if (node.contains(effect_key)) {
                if (!node[effect_key].is_number_integer()) {
                    error = where + ": " + effect_key + " must be an integer";
                    return false;
                }
                const long long value = node[effect_key].get<long long>();
                if (value < -1000000 || value > 1000000) {
                    error = where + ": " + effect_key + " is out of range";
                    return false;
                }
                *target = static_cast<int>(value);
            }
        }
        if (definition.command < -10 || definition.command > 10) {
            error = where + ": command must be -10 to 10";
            return false;
        }
        if (definition.morale < -20 || definition.morale > 20) {
            error = where + ": morale must be -20 to 20";
            return false;
        }
        out.push_back(std::move(definition));
    }
    return true;
}

bool parse_name_pools(const nlohmann::json& root, std::vector<std::string>& male, std::vector<std::string>& female,
                      std::string& error) {
    if (!root.contains("name_pools")) {
        return true;
    }
    if (!root["name_pools"].is_object()) {
        error = "scenario: field 'name_pools' must be an object";
        return false;
    }
    const nlohmann::json& pools = root["name_pools"];
    for (const char* key : {"male", "female"}) {
        std::vector<std::string>* target = std::string(key) == "male" ? &male : &female;
        if (!pools.contains(key) || !pools[key].is_array() || pools[key].empty()) {
            error = std::string("scenario: name_pools.") + key + " must be a non-empty array of strings";
            return false;
        }
        target->clear();
        for (const nlohmann::json& value : pools[key]) {
            if (!value.is_string() || value.get<std::string>().empty()) {
                error = std::string("scenario: name_pools.") + key + " entries must be non-empty strings";
                return false;
            }
            if (value.get<std::string>().size() > 64 || !safe_save_name(value.get<std::string>(), false)) {
                error = std::string("scenario: name_pools.") + key +
                        " entries must be at most 64 characters and must not contain pipes or control characters";
                return false;
            }
            target->push_back(value.get<std::string>());
        }
    }
    return true;
}

bool parse_trait_rules(const nlohmann::json& root, std::vector<TraitRule>& rules,
                       const std::vector<TraitDef>& traits, const std::vector<AncillaryDef>& ancillaries,
                       std::string& error) {
    if (!root.contains("trait_rules")) {
        return true;
    }
    if (!root["trait_rules"].is_array()) {
        error = "scenario: field 'trait_rules' must be an array";
        return false;
    }
    rules.clear();
    std::set<int> commands;
    auto known = [](const std::vector<TraitDef>& list, const std::string& name) {
        for (const TraitDef& def : list) {
            if (def.name == name) return true;
        }
        return false;
    };
    auto known_ancillary = [](const std::vector<AncillaryDef>& list, const std::string& name) {
        for (const AncillaryDef& def : list) {
            if (def.name == name) return true;
        }
        return false;
    };
    for (std::size_t i = 0; i < root["trait_rules"].size(); ++i) {
        const nlohmann::json& node = root["trait_rules"][i];
        const std::string where = "trait_rules[" + std::to_string(i) + "]";
        if (!node.is_object()) {
            error = where + ": must be an object";
            return false;
        }
        TraitRule rule;
        if (!read_int(node, "command", rule.command, error, where)) {
            return false;
        }
        if (rule.command < 1 || rule.command > 5) {
            error = where + ": command must be 1-5";
            return false;
        }
        if (!commands.insert(rule.command).second) {
            error = where + ": duplicate rule for command " + std::to_string(rule.command);
            return false;
        }
        for (const char* key : {"traits", "ancillaries"}) {
            const bool is_traits = std::string(key) == "traits";
            std::vector<std::string>* target = is_traits ? &rule.traits : &rule.ancillaries;
            if (!node.contains(key)) {
                continue;
            }
            if (!node[key].is_array()) {
                error = where + ": " + key + " must be an array";
                return false;
            }
            std::set<std::string> seen_references;
            for (const nlohmann::json& value : node[key]) {
                if (!value.is_string()) {
                    error = where + ": " + key + " entries must be strings";
                    return false;
                }
                const std::string name = value.get<std::string>();
                if (is_traits ? !known(traits, name) : !known_ancillary(ancillaries, name)) {
                    error = where + ": unknown " + std::string(key) + " name '" + name + "'";
                    return false;
                }
                if (!seen_references.insert(name).second) {
                    error = where + ": duplicate " + std::string(key) + " reference '" + name + "'";
                    return false;
                }
                target->push_back(name);
            }
        }
        rules.push_back(std::move(rule));
    }
    return true;
}

std::vector<int> parse_version(const std::string& text) {
    std::vector<int> parts;
    std::string current;
    for (char c : text) {
        if (c == '.') {
            if (current.empty()) {
                return {};
            }
            parts.push_back(std::atoi(current.c_str()));
            current.clear();
        } else if (c >= '0' && c <= '9') {
            current.push_back(c);
        } else {
            return {};
        }
    }
    if (current.empty()) {
        return {};
    }
    parts.push_back(std::atoi(current.c_str()));
    return parts;
}

} // namespace

std::vector<CompanyDef> default_company_defs() {
    std::vector<CompanyDef> companies;
    auto set = [&](const char* id, const char* name, const char* short_name, const char* unit_name,
                   const char* description, const char* battle_type, int cost, float share, float speed, float melee,
                   float ranged, float range, float reload, float morale, float charge, std::vector<float> row) {
        CompanyDef company;
        company.id = id;
        company.name = name;
        company.short_name = short_name;
        company.unit_name = unit_name;
        company.description = description;
        company.battle_type = battle_type;
        company.recruit_cost = cost;
        company.default_share = share;
        company.speed = speed;
        company.melee_dps = melee;
        company.ranged_dps = ranged;
        company.range = range;
        company.reload = reload;
        company.morale = morale;
        company.charge = charge;
        company.matchup = std::move(row);
        companies.push_back(std::move(company));
    };
    set("pikes", "Pikes", "PIKE", "Pike Block",
        "Pike companies are the backbone of a Renaissance army. Their long hedge of pikes holds off horse and breaks an enemy front; they are steady in the press but slow to manoeuvre and vulnerable to shot.",
        "pikes", 8, 0.32f, 2.5f, 1.9f, 0.0f, 0.0f, 0.0f, 88.0f, 1.0f, {1.0f, 0.92f, 1.0f, 1.75f});
    set("swords", "Swords", "SWORD", "Sword Company",
        "Sword companies are armoured men-at-arms and veteran infantry who close with the enemy and fight hand to hand. Their stout armour and heavy blades make them formidable in a melee, though they must cross the killing ground to get there.",
        "swords", 9, 0.28f, 3.2f, 2.2f, 0.0f, 0.0f, 0.0f, 83.0f, 1.05f, {1.0f, 1.0f, 1.20f, 1.0f});
    set("crossbows", "Crossbows", "CROSSBOW", "Crossbow Company",
        "Crossbow companies are professional missile troops. Their steel bows need little training and punch through mail, but reloading is slow and they cannot withstand a charge alone.",
        "crossbows", 9, 0.20f, 2.6f, 0.55f, 2.1f, 17.0f, 2.8f, 70.0f, 0.95f, {0.55f, 0.55f, 1.0f, 0.55f});
    set("cavalry", "Cavalry", "HORSE", "Horse",
        "Cavalry are mounted men-at-arms and light horsemen. Their charge can shatter a wavering line and ride down missile troops, but they are costly, few and unsuited to holding ground.",
        "cavalry", 12, 0.20f, 5.2f, 2.4f, 0.0f, 0.0f, 0.0f, 81.0f, 1.55f, {0.72f, 1.0f, 1.35f, 1.0f});
    return companies;
}

std::vector<TraitDef> default_trait_defs() {
    return {
        {"Bold", "A fiery temper in the press of battle.", 0, 4},
        {"Cautious", "Weighs the ground before committing.", 1, 0},
        {"Drillmaster", "Keeps the companies steady under fire.", 1, 0},
        {"Sickly", "A constitution that rarely keeps the saddle.", -1, 0},
        {"Pious", "The soldiers trust a God-fearing captain.", 0, 2},
    };
}

std::vector<AncillaryDef> default_ancillary_defs() {
    return {
        {"Warhorse", "A destrier bred for the charge.", 0, 3},
        {"Spyglass", "Reads the field and the enemy's order.", 1, 0},
        {"Chronicler", "Keeps a careful account of the campaign.", 1, 0},
        {"Reliquary", "A talisman carried into the line.", 0, 2},
    };
}

std::vector<TraitRule> default_trait_rules() {
    return {
        {5, {"Bold", "Drillmaster"}, {"Warhorse"}},
        {4, {"Cautious", "Bold"}, {"Spyglass"}},
        {3, {"Cautious", "Pious"}, {"Chronicler"}},
        {2, {"Sickly", "Pious"}, {"Reliquary"}},
        {1, {"Sickly"}, {"Reliquary"}},
    };
}

std::vector<std::string> default_male_names() {
    return {"Lorenzo", "Giovanni", "Federico", "Ludovico", "Pietro", "Alessandro",
            "Carlo", "Francesco", "Galeazzo", "Rinaldo", "Ottaviano", "Ercole"};
}

std::vector<std::string> default_female_names() {
    return {"Isabella", "Beatrice", "Lucrezia", "Caterina", "Bianca", "Ippolita",
            "Costanza", "Violante", "Ginevra", "Sofonisba", "Diana", "Lavinia"};
}

std::vector<CampaignInfo> discover_campaigns(const std::string& base_data_dir,
                                             const std::vector<std::string>& mod_dirs) {
    namespace fs = std::filesystem;
    std::vector<CampaignInfo> campaigns;
    auto add_file = [&](const fs::path& file) {
        std::error_code ec;
        if (!fs::is_regular_file(file, ec)) {
            return;
        }
        ScenarioDef scenario;
        std::string error;
        if (!load_scenario_file(file.string(), scenario, error)) {
            return;  // invalid campaign files are ignored here; --campaign reports unknown ids
        }
        for (CampaignInfo& existing : campaigns) {
            if (existing.id == scenario.id) {
                existing.title = scenario.title;
                existing.path = file.string();
                return;
            }
        }
        campaigns.push_back(CampaignInfo{scenario.id, scenario.title, file.string()});
    };
    auto add_directory = [&](const fs::path& directory) {
        std::error_code ec;
        if (!fs::is_directory(directory, ec)) {
            return;
        }
        std::vector<fs::path> files;
        for (const fs::directory_entry& entry : fs::directory_iterator(directory, ec)) {
            if (ec) {
                break;
            }
            if (entry.is_regular_file() && entry.path().extension() == ".json") {
                files.push_back(entry.path());
            }
        }
        std::sort(files.begin(), files.end());
        for (const fs::path& file : files) {
            add_file(file);
        }
    };
    add_file(fs::path(base_data_dir) / "italy_1508.json");
    add_directory(fs::path(base_data_dir) / "campaigns");
    for (const std::string& mod_dir : mod_dirs) {
        add_directory(fs::path(mod_dir) / "data" / "campaigns");
    }
    return campaigns;
}

std::string engine_version() {
#ifdef ITALIAN_WARS_VERSION
    return ITALIAN_WARS_VERSION;
#else
    return "0.0.0";
#endif
}

bool version_satisfies(const std::string& range, const std::string& version) {
    const std::vector<int> current = parse_version(version);
    if (current.empty() || range.empty()) {
        return false;
    }
    std::istringstream tokens(range);
    std::string token;
    bool any = false;
    while (tokens >> token) {
        any = true;
        std::string op = "=";
        std::string number = token;
        if (token.rfind(">=", 0) == 0 || token.rfind("<=", 0) == 0 || token.rfind(">", 0) == 0 ||
            token.rfind("<", 0) == 0 || token.rfind("=", 0) == 0) {
            const std::size_t op_length = (token[0] == '>' || token[0] == '<') && token.size() > 1 && token[1] == '=' ? 2 : 1;
            op = token.substr(0, op_length);
            number = token.substr(op_length);
        }
        const std::vector<int> target = parse_version(number);
        if (target.empty()) {
            return false;
        }
        const std::size_t width = std::max(current.size(), target.size());
        int compare = 0;
        for (std::size_t i = 0; i < width; ++i) {
            const int a = i < current.size() ? current[i] : 0;
            const int b = i < target.size() ? target[i] : 0;
            if (a != b) {
                compare = a < b ? -1 : 1;
                break;
            }
        }
        const bool ok = (op == ">=" && compare >= 0) || (op == "<=" && compare <= 0) || (op == ">" && compare > 0) ||
                        (op == "<" && compare < 0) || (op == "=" && compare == 0);
        if (!ok) {
            return false;
        }
    }
    return any;
}

bool load_mod_manifest(const std::string& mod_dir, ModManifest& out, std::string& error) {
    error.clear();
    namespace fs = std::filesystem;
    const fs::path directory(mod_dir);
    const fs::path manifest_path = directory / "mod.json";
    std::ifstream input(manifest_path, std::ios::binary);
    if (!input) {
        error = "Could not open mod manifest: " + manifest_path.string();
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    nlohmann::json root;
    try {
        root = nlohmann::json::parse(buffer.str());
    } catch (const std::exception& exc) {
        error = "Invalid JSON in mod.json: " + std::string(exc.what());
        return false;
    }
    if (!root.is_object()) {
        error = "mod.json must contain a JSON object.";
        return false;
    }
    ModManifest manifest;
    const std::string where = "mod.json";
    if (!read_int(root, "schema_version", manifest.schema_version, error, where)) {
        return false;
    }
    if (manifest.schema_version != 1) {
        error = "mod.json: unsupported schema_version " + std::to_string(manifest.schema_version) + " (expected 1)";
        return false;
    }
    if (!read_string(root, "id", manifest.id, error, where) || !read_string(root, "title", manifest.title, error, where) ||
        !read_string(root, "version", manifest.version, error, where) ||
        !read_string(root, "engine_version", manifest.engine_version, error, where) ||
        !read_string(root, "license", manifest.license, error, where)) {
        return false;
    }
    if (!version_satisfies(manifest.engine_version, engine_version())) {
        error = "mod.json: engine_version '" + manifest.engine_version + "' does not accept this engine (" +
                engine_version() + ")";
        return false;
    }
    // Phase 3B: dependencies/load order. Dependencies may be plain ids or
    // objects with an "id" field; load_after/load_before are ids of other mods.
    if (root.contains("dependencies")) {
        if (!root["dependencies"].is_array()) {
            error = "mod.json: field 'dependencies' must be an array";
            return false;
        }
        for (const nlohmann::json& entry : root["dependencies"]) {
            std::string id;
            if (entry.is_string()) {
                id = entry.get<std::string>();
            } else if (entry.is_object() && entry.contains("id") && entry["id"].is_string()) {
                id = entry["id"].get<std::string>();
            } else {
                error = "mod.json: dependencies entries must be mod-id strings or objects with an id";
                return false;
            }
            if (id.empty()) {
                error = "mod.json: dependency id must not be empty";
                return false;
            }
            manifest.dependencies.push_back(id);
        }
    }
    for (const char* key : {"load_after", "load_before"}) {
        if (!root.contains(key)) {
            continue;
        }
        if (!root[key].is_array()) {
            error = std::string("mod.json: field '") + key + "' must be an array";
            return false;
        }
        std::vector<std::string>& target = std::string(key) == "load_after" ? manifest.load_after : manifest.load_before;
        for (const nlohmann::json& entry : root[key]) {
            if (!entry.is_string() || entry.get<std::string>().empty()) {
                error = std::string("mod.json: '") + key + "' entries must be non-empty mod ids";
                return false;
            }
            target.push_back(entry.get<std::string>());
        }
    }
    for (const char* key : {"data", "assets", "scripts"}) {
        if (!root.contains(key)) {
            if (key == std::string("scripts")) {
                continue;  // scripts are optional
            }
            error = std::string("mod.json: missing or non-array field '") + key + "'";
            return false;
        }
        if (!root[key].is_array()) {
            error = std::string("mod.json: missing or non-array field '") + key + "'";
            return false;
        }
        for (const nlohmann::json& entry : root[key]) {
            if (!entry.is_string()) {
                error = std::string("mod.json: '") + key + "' entries must be strings";
                return false;
            }
            if (key == std::string("data")) {
                manifest.data_paths.push_back(entry.get<std::string>());
            } else if (key == std::string("assets")) {
                manifest.asset_paths.push_back(entry.get<std::string>());
            } else {
                manifest.script_paths.push_back(entry.get<std::string>());
            }
        }
    }
    if (root.contains("script_api")) {
        if (!root["script_api"].is_number_integer()) {
            error = "mod.json: script_api must be an integer";
            return false;
        }
        manifest.script_api = root["script_api"].get<int>();
        if (manifest.script_api != 1) {
            error = "mod.json: script_api " + std::to_string(manifest.script_api) + " is not supported (engine script API is 1)";
            return false;
        }
    }
    manifest.experimental = root.value("experimental", false);
    const fs::path data_dir = directory / "data";
    const fs::path scenario_path = data_dir / "scenario.json";
    if (fs::is_regular_file(scenario_path)) {
        manifest.scenario_path = scenario_path.string();
    }
    // v1.33: additive patch files, sorted by filename. A mod needs at least one
    // of: data/scenario.json, data/patches/*.json, data/campaigns/*.json.
    std::error_code scan_error;
    const fs::path patches_dir = data_dir / "patches";
    if (fs::is_directory(patches_dir, scan_error)) {
        std::vector<fs::path> files;
        for (const fs::directory_entry& entry : fs::directory_iterator(patches_dir, scan_error)) {
            if (scan_error) {
                break;
            }
            if (entry.is_regular_file() && entry.path().extension() == ".json") {
                files.push_back(entry.path());
            }
        }
        std::sort(files.begin(), files.end());
        for (const fs::path& file : files) {
            manifest.patch_paths.push_back(file.string());
        }
    }
    bool has_campaigns = false;
    const fs::path campaigns_dir = data_dir / "campaigns";
    if (fs::is_directory(campaigns_dir, scan_error)) {
        for (const fs::directory_entry& entry : fs::directory_iterator(campaigns_dir, scan_error)) {
            if (scan_error) {
                break;
            }
            if (entry.is_regular_file() && entry.path().extension() == ".json") {
                has_campaigns = true;
                break;
            }
        }
    }
    if (manifest.scenario_path.empty() && manifest.patch_paths.empty() && !has_campaigns) {
        error = "mod: needs data/scenario.json, data/patches/*.json or data/campaigns/*.json (none found in " +
                data_dir.string() + ")";
        return false;
    }
    manifest.mod_dir = directory.string();
    out = std::move(manifest);
    return true;
}

std::string resolve_asset_file(const std::string& base_root, const std::string& overlay_root,
                               const std::string& relative) {
    std::vector<std::string> overlays;
    if (!overlay_root.empty()) {
        overlays.push_back(overlay_root);
    }
    return resolve_asset_file(base_root, overlays, relative);
}

std::string resolve_asset_file(const std::string& base_root, const std::vector<std::string>& overlay_roots,
                               const std::string& relative) {
    namespace fs = std::filesystem;
    for (auto it = overlay_roots.rbegin(); it != overlay_roots.rend(); ++it) {
        if (it->empty()) {
            continue;
        }
        const fs::path candidate = fs::path(*it) / relative;
        if (fs::is_regular_file(candidate)) {
            return candidate.string();
        }
    }
    return (fs::path(base_root) / relative).string();
}

bool resolve_mod_chain(const std::vector<std::string>& mod_dirs, std::vector<ModManifest>& out,
                       std::string& error) {
    error.clear();
    namespace fs = std::filesystem;
    std::vector<ModManifest> loaded;
    std::vector<std::string> dirs;
    auto find_id = [&](const std::string& id) {
        for (std::size_t i = 0; i < loaded.size(); ++i) {
            if (loaded[i].id == id) {
                return static_cast<int>(i);
            }
        }
        return -1;
    };
    auto add_dir = [&](const std::string& directory) {
        const std::string normalized = fs::absolute(fs::path(directory)).lexically_normal().string();
        for (const std::string& known : dirs) {
            if (known == normalized) {
                return true;
            }
        }
        ModManifest manifest;
        std::string load_error;
        if (!load_mod_manifest(directory, manifest, load_error)) {
            error = load_error;
            return false;
        }
        if (find_id(manifest.id) >= 0) {
            error = "duplicate mod id '" + manifest.id + "'";
            return false;
        }
        loaded.push_back(manifest);
        dirs.push_back(normalized);
        return true;
    };
    for (const std::string& directory : mod_dirs) {
        if (!add_dir(directory)) {
            return false;
        }
    }
    // Auto-load missing dependencies from a sibling folder (same parent as the
    // mod) or ./mods/<id>. Selected mods are never reloaded by dependency id.
    for (std::size_t i = 0; i < loaded.size(); ++i) {
        const std::vector<std::string> dependencies = loaded[i].dependencies;
        for (const std::string& dependency : dependencies) {
            if (find_id(dependency) >= 0) {
                continue;
            }
            const fs::path parent = fs::path(dirs[i]).parent_path();
            const fs::path candidates[2] = {parent / dependency, fs::path("mods") / dependency};
            bool discovered = false;
            for (const fs::path& candidate : candidates) {
                if (fs::is_regular_file(candidate / "mod.json")) {
                    if (!add_dir(candidate.string())) {
                        return false;
                    }
                    discovered = true;
                    break;
                }
            }
            if (!discovered) {
                error = "mod '" + loaded[i].id + "': missing dependency '" + dependency +
                        "' (pass it with --mod or place it in a sibling folder / mods/<id>)";
                return false;
            }
        }
    }
    const int count = static_cast<int>(loaded.size());
    std::vector<std::vector<int>> edges(static_cast<std::size_t>(count));
    std::vector<int> indegree(static_cast<std::size_t>(count), 0);
    auto add_edge = [&](int from, int to) {
        if (from < 0 || to < 0 || from == to) {
            return;
        }
        edges[static_cast<std::size_t>(from)].push_back(to);
        indegree[static_cast<std::size_t>(to)]++;
    };
    for (int i = 0; i < count; ++i) {
        const ModManifest& manifest = loaded[static_cast<std::size_t>(i)];
        for (const std::string& dependency : manifest.dependencies) {
            add_edge(find_id(dependency), i);
        }
        for (const std::string& after : manifest.load_after) {
            add_edge(find_id(after), i);  // absent optional mods are ignored
        }
        for (const std::string& before : manifest.load_before) {
            add_edge(i, find_id(before));
        }
    }
    std::vector<bool> done(static_cast<std::size_t>(count), false);
    std::vector<int> order;
    order.reserve(static_cast<std::size_t>(count));
    for (int step = 0; step < count; ++step) {
        int pick = -1;
        for (int i = 0; i < count; ++i) {
            if (!done[static_cast<std::size_t>(i)] && indegree[static_cast<std::size_t>(i)] == 0) {
                pick = i;
                break;
            }
        }
        if (pick < 0) {
            error = "mod load order has a dependency/load-order cycle";
            return false;
        }
        done[static_cast<std::size_t>(pick)] = true;
        order.push_back(pick);
        for (int next : edges[static_cast<std::size_t>(pick)]) {
            indegree[static_cast<std::size_t>(next)]--;
        }
    }
    out.clear();
    out.reserve(order.size());
    for (int index : order) {
        out.push_back(loaded[static_cast<std::size_t>(index)]);
    }
    return true;
}

ScenarioDef default_scenario() {
    ScenarioDef scenario;
    scenario.schema_version = 1;
    scenario.id = "italy_1508";
    scenario.title = "The Italian Wars";
    scenario.year = 1508;
    scenario.season = 0;
    scenario.starting_treasury = 160;
    scenario.powers = {
        make_power("france", "France", "The Royal Army", "Milan", Rgb{54, 96, 178}, 1, 9,
                   "The Valois claim to Italy.", "Gendarmes, Swiss pikes", "and the finest horse."),
        make_power("venice", "Venice", "The Venetian Army", "Venice", Rgb{46, 146, 132}, 3, 8,
                   "The Serene Republic.", "Stradiots, condottieri", "and crossbow companies."),
        make_power("papal_states", "Papal States", "The Papal Guard", "Rome", Rgb{226, 214, 176}, 8, 8,
                   "The Pope's temporal power.", "Swiss Guard, pikes", "and condottieri."),
        make_power("spain", "Spain", "The Spanish Army", "Naples", Rgb{178, 58, 52}, 9, 9,
                   "Aragon's Italian inheritance.", "Tercios, light horse", "and shot."),
    };
    scenario.provinces = {
        make_province("piedmont", "Piedmont", "Turin", "france", 14, 5, 17, 37, "Po"),
        make_province("lombardy", "Lombardy", "Milan", "france", 18, 7, 36, 31, "Po"),
        make_province("liguria", "Liguria", "Genoa", "france", 13, 4, 32, 47),
        make_province("venetia", "Venetia", "Venice", "venice", 17, 7, 76, 31, "Po"),
        make_province("verona", "Verona", "Verona", "venice", 13, 5, 60, 31, "Adige"),
        make_province("friuli", "Friuli", "Aquileia", "venice", 11, 4, 90, 26, "Tagliamento"),
        make_province("romagna", "Romagna", "Bologna", "papal_states", 13, 5, 64, 46, "Reno"),
        make_province("tuscany", "Tuscany", "Florence", "papal_states", 15, 5, 63, 58, "Arno"),
        make_province("latium", "Latium", "Rome", "papal_states", 16, 7, 79, 88, "Tiber"),
        make_province("naples", "Naples", "Naples", "spain", 17, 7, 101, 105, "Volturno"),
        make_province("apulia", "Apulia", "Bari", "spain", 12, 5, 135, 101, "Ofanto"),
        make_province("calabria", "Calabria", "Cosenza", "spain", 10, 4, 127, 130, "Crati"),
    };
    for (std::size_t i = 0; i < scenario.provinces.size(); ++i) {
        for (std::size_t p = 0; p < scenario.powers.size(); ++p) {
            if (scenario.powers[p].id == scenario.provinces[i].owner_id) {
                scenario.provinces[i].owner = static_cast<int>(p);
                break;
            }
        }
    }
    {
        std::string map_error;
        load_map_def("maps/italy_1508", "", scenario.map, map_error);
    }
    scenario.building_types = {
        make_building("market", "Market", "A market adds income each turn.", {40, 80, 140}, {2, 3, 4}, 3, 0, 0, 0, 0),
        make_building("walls", "Walls", "Walls add defence and must be breached before a siege can starve the garrison.",
                      {50, 95, 160}, {2, 3, 4}, 0, 2, 0, 1, 0),
        make_building("barracks", "Barracks", "Enables recruitment away from the capital and discounts companies.",
                      {35, 75, 125}, {2, 3, 4}, 0, 0, 1, 0, 1),
    };
    for (ProvinceDef& province : scenario.provinces) {
        province.buildings.assign(scenario.building_types.size(), 0);
    }
    scenario.companies = default_company_defs();
    for (const FamilyMember& member : family_members()) {
        CharacterDef character;
        character.name = member.name;
        character.faction = member.faction;
        character.faction_id = scenario.powers[static_cast<std::size_t>(member.faction)].id;
        character.birth_year = 1508 - member.age_1508;
        character.command = member.command;
        character.can_command = member.can_command;
        character.female = member.female;
        character.father = member.father;
        character.mother = member.mother;
        character.spouse = member.spouse;
        character.children = member.children;
        scenario.characters.push_back(std::move(character));
    }
    scenario.traits = default_trait_defs();
    scenario.ancillaries = default_ancillary_defs();
    scenario.trait_rules = default_trait_rules();
    scenario.male_names = default_male_names();
    scenario.female_names = default_female_names();
    scenario.traits_supplied = true;
    scenario.ancillaries_supplied = true;
    return scenario;
}

namespace {

bool read_scenario_json(const std::string& path, nlohmann::json& root, std::string& error) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "Could not open scenario file: " + path;
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    try {
        root = nlohmann::json::parse(buffer.str());
    } catch (const std::exception& exc) {
        error = "Invalid JSON in scenario file: " + std::string(exc.what());
        return false;
    }
    if (!root.is_object()) {
        error = "Scenario file must contain a JSON object.";
        return false;
    }
    return true;
}

// Recursive patch merge: objects merge by key; arrays and scalars replace.
void merge_patch_value(nlohmann::json& base, const nlohmann::json& patch) {
    if (base.is_object() && patch.is_object()) {
        for (const auto& entry : patch.items()) {
            if (base.contains(entry.key())) {
                merge_patch_value(base[entry.key()], entry.value());
            } else {
                base[entry.key()] = entry.value();
            }
        }
    } else {
        base = patch;
    }
}

bool patch_key_of(const nlohmann::json& entry, const std::string& key_field, nlohmann::json& key, std::string& error) {
    if (!entry.is_object() || !entry.contains(key_field)) {
        error = "patch entries must be objects with a '" + key_field + "' field";
        return false;
    }
    key = entry[key_field];
    if (!key.is_string() && !key.is_number_integer()) {
        error = "patch entry '" + key_field + "' must be a string or integer";
        return false;
    }
    return true;
}

// Merge an array of entries keyed by id/name/command; new entries append,
// existing entries deep-merge field by field.
bool merge_keyed_patch(nlohmann::json& base, const nlohmann::json& patch, const std::string& key_field,
                       const std::string& where, std::string& error) {
    if (!patch.is_array()) {
        error = "patch: '" + where + "' must be an array";
        return false;
    }
    if (!base.is_array()) {
        base = nlohmann::json::array();
    }
    for (const nlohmann::json& entry : patch) {
        nlohmann::json key;
        if (!patch_key_of(entry, key_field, key, error)) {
            error = "patch: '" + where + "': " + error;
            return false;
        }
        bool merged = false;
        for (nlohmann::json& existing : base) {
            if (existing.is_object() && existing.contains(key_field) && existing[key_field] == key) {
                merge_patch_value(existing, entry);
                merged = true;
                break;
            }
        }
        if (!merged) {
            base.push_back(entry);
        }
    }
    return true;
}

} // namespace

bool parse_scenario_json(const nlohmann::json& root, ScenarioDef& out, std::string& error,
                         const std::string& base_dir = "");

namespace {

bool parse_map_color(const std::string& text, int& r, int& g, int& b) {
    if (text.size() != 7 || text[0] != '#') {
        return false;
    }
    auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    const int r1 = hex(text[1]);
    const int r2 = hex(text[2]);
    const int g1 = hex(text[3]);
    const int g2 = hex(text[4]);
    const int b1 = hex(text[5]);
    const int b2 = hex(text[6]);
    if (r1 < 0 || r2 < 0 || g1 < 0 || g2 < 0 || b1 < 0 || b2 < 0) {
        return false;
    }
    r = r1 * 16 + r2;
    g = g1 * 16 + g2;
    b = b1 * 16 + b2;
    return true;
}

std::string map_hash_hex(std::uint64_t hash) {
    char buffer[24];
    std::snprintf(buffer, sizeof(buffer), "%016llx", static_cast<unsigned long long>(hash));
    return buffer;
}

std::string map_hash(const MapDef& map) {
    std::uint64_t hash = 1469598103934665603ull;
    auto mix = [&hash](unsigned char value) {
        hash ^= value;
        hash *= 1099511628211ull;
    };
    auto mix32 = [&mix](std::uint32_t value) {
        for (int shift = 0; shift < 32; shift += 8) {
            mix(static_cast<unsigned char>((value >> shift) & 0xff));
        }
    };
    mix32(static_cast<std::uint32_t>(map.width));
    mix32(static_cast<std::uint32_t>(map.height));
    for (const std::string& id : map.province_ids) {
        mix32(static_cast<std::uint32_t>(id.size()));
        for (unsigned char c : id) mix(c);
    }
    for (const auto& colour : map.palette) {
        mix(colour[0]); mix(colour[1]); mix(colour[2]);
    }
    for (int i = 0; i < 3; ++i) mix(map.sea[static_cast<std::size_t>(i)]);
    for (const RiverDef& river : map.rivers) {
        mix32(static_cast<std::uint32_t>(river.name.size()));
        for (unsigned char c : river.name) mix(c);
        mix32(static_cast<std::uint32_t>(river.points.size()));
        for (const auto& point : river.points) {
            std::uint32_t x = 0;
            std::uint32_t y = 0;
            std::memcpy(&x, &point.first, sizeof(x));
            std::memcpy(&y, &point.second, sizeof(y));
            mix32(x); mix32(y);
        }
    }
    for (float height : map.elevation) {
        mix(static_cast<unsigned char>(std::clamp(static_cast<int>(std::lround(height * 255.0f)), 0, 255)));
    }
    for (int cell : map.province_cells) {
        mix32(static_cast<std::uint32_t>(cell + 1));
    }
    return map_hash_hex(hash);
}

// The v1.40.0 save hash was weaker (quantized cells, no ids/palette/rivers).
// Keep it only so saves written by that release still load under the same map.
std::string legacy_map_hash(const MapDef& map) {
    std::uint64_t hash = 1469598103934665603ull;
    auto mix = [&hash](unsigned char value) {
        hash ^= value;
        hash *= 1099511628211ull;
    };
    mix(static_cast<unsigned char>(map.width & 0xff));
    mix(static_cast<unsigned char>((map.width >> 8) & 0xff));
    mix(static_cast<unsigned char>(map.height & 0xff));
    mix(static_cast<unsigned char>((map.height >> 8) & 0xff));
    for (float height : map.elevation) {
        mix(static_cast<unsigned char>(std::clamp(static_cast<int>(std::lround(height * 255.0f)), 0, 255)));
    }
    for (int cell : map.province_cells) mix(static_cast<unsigned char>(cell + 1));
    return map_hash_hex(hash);
}

bool find_map_json(const std::string& reference, const std::string& base_dir, std::filesystem::path& out,
                   std::string& error) {
    namespace fs = std::filesystem;
    std::vector<fs::path> candidates;
    const fs::path ref(reference);
    if (ref.is_absolute()) {
        candidates.push_back(ref);
    } else {
        if (!base_dir.empty()) {
            candidates.push_back(fs::path(base_dir) / ref);
            if (!ref.has_parent_path() || ref.parent_path() != "..") {
                candidates.push_back(fs::path(base_dir) / ".." / ref);
            }
        }
        candidates.push_back(fs::current_path() / "assets" / "data" / ref);
        candidates.push_back(fs::current_path() / ".." / "assets" / "data" / ref);
        candidates.push_back(fs::current_path() / ".." / ".." / "assets" / "data" / ref);
        candidates.push_back(fs::current_path() / ref);
        candidates.push_back(fs::current_path() / "assets" / ref);
    }
    for (const fs::path& candidate : candidates) {
        std::error_code ec;
        fs::path file = candidate;
        if (fs::is_directory(candidate, ec)) {
            file = candidate / "map.json";
        }
        if (fs::is_regular_file(file, ec)) {
            out = file;
            return true;
        }
    }
    error = "map '" + reference + "' was not found (looked for map.json next to the scenario and under assets/data)";
    return false;
}

bool load_png_rgb(const std::filesystem::path& path, int& width, int& height, std::vector<unsigned char>& rgb,
                  std::string& error) {
    int channels = 0;
    unsigned char* pixels = stbi_load(path.string().c_str(), &width, &height, &channels, 3);
    if (pixels == nullptr) {
        error = "could not read map image '" + path.string() + "': " +
                (stbi_failure_reason() != nullptr ? stbi_failure_reason() : "unknown image error");
        return false;
    }
    rgb.assign(pixels, pixels + static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3u);
    stbi_image_free(pixels);
    return true;
}

}  // namespace

bool load_map_def(const std::string& reference, const std::string& base_dir, MapDef& out, std::string& error) {
    namespace fs = std::filesystem;
    error.clear();
    fs::path map_file;
    if (!find_map_json(reference, base_dir, map_file, error)) {
        return false;
    }
    std::ifstream input(map_file, std::ios::binary);
    if (!input) {
        error = "Could not open map file: " + map_file.string();
        return false;
    }
    nlohmann::json root;
    try {
        input >> root;
    } catch (const std::exception& exc) {
        error = "Invalid JSON in map file '" + map_file.string() + "': " + std::string(exc.what());
        return false;
    }
    if (!root.is_object()) {
        error = "Map file must contain a JSON object: " + map_file.string();
        return false;
    }
    MapDef map;
    try {
        map.id = root.value("id", map_file.parent_path().filename().string());
        map.width = root.value("width", 0);
        map.height = root.value("height", 0);
    } catch (const std::exception& exc) {
        error = "Map '" + map_file.string() + "' has an invalid header: " + exc.what();
        return false;
    }
    if (map.width < 1 || map.height < 1) {
        error = "Map '" + map_file.string() + "' must have a positive width and height";
        return false;
    }
    // No arbitrary dimension cap: only guard address-space overflow. Real
    // limits are memory and PNG/stb's own image dimension limits.
    {
        const std::size_t w = static_cast<std::size_t>(map.width);
        const std::size_t h = static_cast<std::size_t>(map.height);
        if (w > std::numeric_limits<std::size_t>::max() / h ||
            (w + 1) > std::numeric_limits<std::size_t>::max() / (h + 1) ||
            w * h > std::numeric_limits<std::size_t>::max() / 3u) {
            error = "Map '" + map_file.string() + "' dimensions are too large for this build's address space";
            return false;
        }
    }
    if (map.id.empty() || map.id.size() > 64) {
        error = "Map '" + map_file.string() + "': id must be 1-64 characters";
        return false;
    }
    for (unsigned char c : map.id) {
        if (!(c == '_' || c == '-' || c == '.' || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z'))) {
            error = "Map '" + map_file.string() + "': id may contain only letters, digits, '_', '-' or '.'";
            return false;
        }
    }
    if (!root.contains("province_ids") || !root["province_ids"].is_array() || root["province_ids"].empty()) {
        error = "Map '" + map_file.string() + "' needs a non-empty province_ids array";
        return false;
    }
    for (const auto& entry : root["province_ids"]) {
        if (!entry.is_string() || entry.get<std::string>().empty()) {
            error = "Map '" + map_file.string() + "': province_ids entries must be non-empty strings";
            return false;
        }
        const std::string id = entry.get<std::string>();
        if (std::find(map.province_ids.begin(), map.province_ids.end(), id) != map.province_ids.end()) {
            error = "Map '" + map_file.string() + "': duplicate province id '" + id + "'";
            return false;
        }
        map.province_ids.push_back(id);
    }
    if (!root.contains("palette") || !root["palette"].is_array() ||
        root["palette"].size() != map.province_ids.size()) {
        error = "Map '" + map_file.string() + "': palette must list one colour per province";
        return false;
    }
    const std::string sea_text = root.value("sea", "#000000");
    int sea_r = 0;
    int sea_g = 0;
    int sea_b = 0;
    if (!parse_map_color(sea_text, sea_r, sea_g, sea_b)) {
        error = "Map '" + map_file.string() + "': sea must be a #RRGGBB colour";
        return false;
    }
    map.sea = {static_cast<unsigned char>(sea_r), static_cast<unsigned char>(sea_g), static_cast<unsigned char>(sea_b)};
    std::vector<std::array<unsigned char, 3>>& palette = map.palette;
    for (std::size_t i = 0; i < root["palette"].size(); ++i) {
        if (!root["palette"][i].is_string()) {
            error = "Map '" + map_file.string() + "': palette entries must be #RRGGBB strings";
            return false;
        }
        int r = 0;
        int g = 0;
        int b = 0;
        if (!parse_map_color(root["palette"][i].get<std::string>(), r, g, b)) {
            error = "Map '" + map_file.string() + "': palette entries must be #RRGGBB strings";
            return false;
        }
        const std::array<unsigned char, 3> colour{static_cast<unsigned char>(r), static_cast<unsigned char>(g),
                                                  static_cast<unsigned char>(b)};
        if (colour[0] == sea_r && colour[1] == sea_g && colour[2] == sea_b) {
            error = "Map '" + map_file.string() + "': a province palette colour must differ from the sea colour";
            return false;
        }
        if (std::find(palette.begin(), palette.end(), colour) != palette.end()) {
            error = "Map '" + map_file.string() + "': duplicate palette colour";
            return false;
        }
        palette.push_back(colour);
    }
    if (!root.contains("elevation") || !root["elevation"].is_string() || !root.contains("province_map") ||
        !root["province_map"].is_string()) {
        error = "Map '" + map_file.string() + "' needs elevation and province_map image paths";
        return false;
    }
    const fs::path map_dir = map_file.parent_path();
    int ew = 0;
    int eh = 0;
    std::vector<unsigned char> elevation_rgb;
    if (!load_png_rgb(map_dir / root["elevation"].get<std::string>(), ew, eh, elevation_rgb, error)) {
        return false;
    }
    if (ew != map.width + 1 || eh != map.height + 1) {
        error = "Map '" + map_file.string() + "': elevation image must be " + std::to_string(map.width + 1) + "x" +
                std::to_string(map.height + 1) + " (one vertex more than cells)";
        return false;
    }
    map.elevation.resize(static_cast<std::size_t>(ew) * static_cast<std::size_t>(eh));
    for (std::size_t i = 0; i < map.elevation.size(); ++i) {
        map.elevation[i] = static_cast<float>(elevation_rgb[i * 3]) / 255.0f;
    }
    int pw = 0;
    int ph = 0;
    std::vector<unsigned char> province_rgb;
    if (!load_png_rgb(map_dir / root["province_map"].get<std::string>(), pw, ph, province_rgb, error)) {
        return false;
    }
    if (pw != map.width || ph != map.height) {
        error = "Map '" + map_file.string() + "': province_map image must be " + std::to_string(map.width) + "x" +
                std::to_string(map.height);
        return false;
    }
    map.province_cells.assign(static_cast<std::size_t>(pw) * static_cast<std::size_t>(ph), -1);
    std::vector<int> cell_counts(map.province_ids.size(), 0);
    for (int y = 0; y < ph; ++y) {
        for (int x = 0; x < pw; ++x) {
            const std::size_t pixel = (static_cast<std::size_t>(y) * static_cast<std::size_t>(pw) + static_cast<std::size_t>(x)) * 3u;
            const int r = province_rgb[pixel];
            const int g = province_rgb[pixel + 1];
            const int b = province_rgb[pixel + 2];
            if (r == sea_r && g == sea_g && b == sea_b) {
                continue;
            }
            int found = -1;
            for (std::size_t i = 0; i < palette.size(); ++i) {
                if (palette[i][0] == r && palette[i][1] == g && palette[i][2] == b) {
                    found = static_cast<int>(i);
                    break;
                }
            }
            if (found < 0) {
                error = "Map '" + map_file.string() + "': pixel at " + std::to_string(x) + "," + std::to_string(y) +
                        " is neither the sea colour nor a palette colour";
                return false;
            }
            map.province_cells[static_cast<std::size_t>(y) * static_cast<std::size_t>(pw) + static_cast<std::size_t>(x)] = found;
            cell_counts[static_cast<std::size_t>(found)] += 1;
        }
    }
    for (std::size_t i = 0; i < cell_counts.size(); ++i) {
        if (cell_counts[i] == 0) {
            error = "Map '" + map_file.string() + "': province '" + map.province_ids[i] + "' has no cells";
            return false;
        }
    }
    if (root.contains("rivers")) {
        if (!root["rivers"].is_array()) {
            error = "Map '" + map_file.string() + "': rivers must be an array";
            return false;
        }
        for (const auto& node : root["rivers"]) {
            if (!node.is_object() || !node.contains("name") || !node["name"].is_string() || !node.contains("points") ||
                !node["points"].is_array()) {
                error = "Map '" + map_file.string() + "': each river needs a name and a points array";
                return false;
            }
            RiverDef river;
            river.name = node["name"].get<std::string>();
            if (river.name.empty() || river.name.size() > 32) {
                error = "Map '" + map_file.string() + "': river names must be 1-32 characters";
                return false;
            }
            for (const auto& point : node["points"]) {
                if (!point.is_array() || point.size() != 2 || !point[0].is_number() || !point[1].is_number()) {
                    error = "Map '" + map_file.string() + "': river points must be [x, y] numbers";
                    return false;
                }
                river.points.emplace_back(point[0].get<float>(), point[1].get<float>());
            }
            map.rivers.push_back(std::move(river));
        }
    }
    map.hash = map_hash(map);
    map.legacy_hash = legacy_map_hash(map);
    out = std::move(map);
    return true;
}

bool load_scenario_with_patches(const std::string& path, const std::vector<std::string>& patch_paths,
                                ScenarioDef& out, std::string& error) {
    error.clear();
    nlohmann::json root;
    if (!read_scenario_json(path, root, error)) {
        return false;
    }
    static const char* keyed_sections[] = {"powers", "provinces", "building_types", "companies", "characters",
                                            "traits", "ancillaries"};
    static const char* allowed_keys[] = {"id", "title", "year", "season", "starting_treasury", "powers", "provinces",
                                          "building_types", "companies", "characters", "traits", "ancillaries",
                                          "trait_rules", "name_pools", "map"};
    std::string map_patch_dir;
    for (const std::string& patch_path : patch_paths) {
        nlohmann::json patch;
        if (!read_scenario_json(patch_path, patch, error)) {
            error = "Patch " + patch_path + ": " + error;
            return false;
        }
        for (const auto& entry : patch.items()) {
            bool allowed = false;
            for (const char* key : allowed_keys) {
                if (entry.key() == key) {
                    allowed = true;
                    break;
                }
            }
            if (!allowed) {
                error = "Patch " + patch_path + ": unknown top-level key '" + entry.key() + "'";
                return false;
            }
        }
        if (patch.contains("map") && patch["map"].is_string()) {
            map_patch_dir = std::filesystem::path(patch_path).parent_path().string();
        }
        for (const auto& entry : patch.items()) {
            const std::string& key = entry.key();
            bool keyed = false;
            for (const char* section : keyed_sections) {
                if (key == section) {
                    keyed = true;
                    break;
                }
            }
            if (keyed) {
                // A sparse object matchup on an existing company merges target
                // by target. Convert the base positional row to a target-keyed
                // object first so unspecified base values are preserved.
                if (key == "companies" && entry.value().is_array() && root.contains("companies") &&
                    root["companies"].is_array()) {
                    for (const nlohmann::json& company_patch : entry.value()) {
                        if (!company_patch.is_object() || !company_patch.contains("id") ||
                            !company_patch["id"].is_string() || !company_patch.contains("matchup") ||
                            !company_patch["matchup"].is_object()) {
                            continue;
                        }
                        for (nlohmann::json& base_company : root["companies"]) {
                            if (!base_company.is_object() || !base_company.contains("id") ||
                                base_company["id"] != company_patch["id"] || !base_company.contains("matchup") ||
                                !base_company["matchup"].is_array()) {
                                continue;
                            }
                            nlohmann::json keyed_row = nlohmann::json::object();
                            std::size_t position = 0;
                            for (const nlohmann::json& target : root["companies"]) {
                                if (!target.is_object() || !target.contains("id") || !target["id"].is_string()) {
                                    continue;
                                }
                                keyed_row[target["id"].get<std::string>()] =
                                    position < base_company["matchup"].size()
                                        ? base_company["matchup"][position] : nlohmann::json(1.0f);
                                ++position;
                            }
                            base_company["matchup"] = std::move(keyed_row);
                            break;
                        }
                    }
                }
                const std::string key_field = (key == "traits" || key == "ancillaries" || key == "characters") ? "name" : "id";
                if (!merge_keyed_patch(root[key], entry.value(), key_field, key, error)) {
                    error = "Patch " + patch_path + ": " + error;
                    return false;
                }
            } else if (key == "trait_rules") {
                if (!merge_keyed_patch(root[key], entry.value(), "command", key, error)) {
                    error = "Patch " + patch_path + ": " + error;
                    return false;
                }
            } else if (key == "name_pools") {
                if (!entry.value().is_object()) {
                    error = "Patch " + patch_path + ": name_pools must be an object";
                    return false;
                }
                if (!root.contains("name_pools") || !root["name_pools"].is_object()) {
                    root["name_pools"] = nlohmann::json::object();
                }
                for (const auto& pool : entry.value().items()) {
                    if ((pool.key() == "male" || pool.key() == "female") && pool.value().is_array()) {
                        if (!root["name_pools"].contains(pool.key()) || !root["name_pools"][pool.key()].is_array()) {
                            root["name_pools"][pool.key()] = nlohmann::json::array();
                        }
                        for (const nlohmann::json& name : pool.value()) {
                            bool exists = false;
                            for (const nlohmann::json& current : root["name_pools"][pool.key()]) {
                                if (current == name) {
                                    exists = true;
                                    break;
                                }
                            }
                            if (!exists) {
                                root["name_pools"][pool.key()].push_back(name);
                            }
                        }
                    } else {
                        merge_patch_value(root["name_pools"][pool.key()], pool.value());
                    }
                }
            } else {
                merge_patch_value(root[key], entry.value());
            }
        }
    }
    if (!map_patch_dir.empty() && root.contains("map") && root["map"].is_string()) {
        const std::filesystem::path ref = root["map"].get<std::string>();
        if (ref.is_relative()) {
            root["map"] = (std::filesystem::path(map_patch_dir) / ref).lexically_normal().string();
        }
    }
    return parse_scenario_json(root, out, error, std::filesystem::path(path).parent_path().string());
}

bool load_scenario_file(const std::string& path, ScenarioDef& out, std::string& error) {
    return load_scenario_with_patches(path, {}, out, error);
}

bool parse_scenario_json(const nlohmann::json& root, ScenarioDef& out, std::string& error,
                         const std::string& base_dir) {
    error.clear();
    ScenarioDef scenario;
    const std::string where = "scenario";
    // v1.40: map geometry and province count come from the map definition.
    std::string map_reference = "maps/italy_1508";
    if (root.contains("map")) {
        if (!root["map"].is_string() || root["map"].get<std::string>().empty()) {
            error = "scenario: map must be a non-empty reference to a map directory or map.json";
            return false;
        }
        map_reference = root["map"].get<std::string>();
    }
    if (!load_map_def(map_reference, base_dir, scenario.map, error)) {
        return false;
    }
    const int province_count = static_cast<int>(scenario.map.province_ids.size());
    if (!read_int(root, "schema_version", scenario.schema_version, error, where)) {
        return false;
    }
    if (scenario.schema_version != 1) {
        error = "scenario: unsupported schema_version " + std::to_string(scenario.schema_version) + " (expected 1)";
        return false;
    }
    if (!read_string(root, "id", scenario.id, error, where) || !read_string(root, "title", scenario.title, error, where) ||
        !read_int(root, "year", scenario.year, error, where) || !read_int(root, "season", scenario.season, error, where) ||
        !read_int(root, "starting_treasury", scenario.starting_treasury, error, where)) {
        return false;
    }
    if (!safe_identifier(scenario.id)) {
        error = "scenario: id must be 1-64 characters of letters, digits, '_', '-' or '.' (no spaces)";
        return false;
    }
    if (scenario.title.size() > 80 || !safe_save_name(scenario.title, false)) {
        error = "scenario: title must be at most 80 characters and free of pipes or control characters";
        return false;
    }
    if (scenario.year < 1) {
        error = "scenario: year must be at least 1";
        return false;
    }
    if (scenario.season < 0 || scenario.season > 3) {
        error = "scenario: season must be 0-3";
        return false;
    }
    if (scenario.starting_treasury < 0) {
        error = "scenario: starting_treasury must not be negative";
        return false;
    }
    if (!root.contains("powers") || !root["powers"].is_array()) {
        error = "scenario: missing or non-array field 'powers'";
        return false;
    }
    if (root["powers"].size() < static_cast<std::size_t>(kScenarioPowerMin)) {
        error = "scenario: powers must contain at least " + std::to_string(kScenarioPowerMin) +
                " entries (found " + std::to_string(root["powers"].size()) + ")";
        return false;
    }
    const int power_count = static_cast<int>(root["powers"].size());
    scenario.powers.clear();
    scenario.powers.reserve(static_cast<std::size_t>(power_count));
    std::vector<bool> capital_used(static_cast<std::size_t>(province_count), false);
    for (int i = 0; i < power_count; ++i) {
        const nlohmann::json& node = root["powers"][static_cast<std::size_t>(i)];
        const std::string pwhere = "powers[" + std::to_string(i) + "]";
        if (!node.is_object()) {
            error = pwhere + ": must be an object";
            return false;
        }
        PowerDef power;
        if (!read_string(node, "id", power.id, error, pwhere) || !read_string(node, "name", power.name, error, pwhere) ||
            !read_string(node, "army_name", power.army_name, error, pwhere) ||
            !read_string(node, "seat", power.seat, error, pwhere) ||
            !read_int(node, "capital_province", power.capital_province, error, pwhere) ||
            !read_int(node, "starting_strength", power.starting_strength, error, pwhere) ||
            !read_int(node, "starting_provinces", power.starting_provinces, error, pwhere)) {
            return false;
        }
        if (!safe_identifier(power.id)) {
            error = pwhere + ": id must be 1-64 characters of letters, digits, '_', '-' or '.'";
            return false;
        }
        if (power.name.size() > 64 || !safe_save_name(power.name, false)) {
            error = pwhere + ": name must be at most 64 characters and free of pipes or control characters";
            return false;
        }
        if (power.army_name.size() > 64 || !safe_save_name(power.army_name, false)) {
            error = pwhere + ": army_name must be at most 64 characters and free of pipes or control characters";
            return false;
        }
        if (power.seat.size() > 64 || !safe_save_name(power.seat, false)) {
            error = pwhere + ": seat must be at most 64 characters and free of pipes or control characters";
            return false;
        }
        for (const PowerDef& previous : scenario.powers) {
            if (!previous.id.empty() && previous.id == power.id) {
                error = pwhere + ": duplicate power id '" + power.id + "'";
                return false;
            }
        }
        if (power.capital_province < 0 || power.capital_province >= province_count) {
            error = pwhere + ": capital_province must be 0-" + std::to_string(province_count - 1);
            return false;
        }
        if (capital_used[static_cast<std::size_t>(power.capital_province)]) {
            error = pwhere + ": capital_province " + std::to_string(power.capital_province) + " is already used";
            return false;
        }
        capital_used[static_cast<std::size_t>(power.capital_province)] = true;
        if (power.starting_strength < 1 || power.starting_strength > 14) {
            error = pwhere + ": starting_strength must be 1-14";
            return false;
        }
        if (power.starting_provinces < 1 || power.starting_provinces > province_count) {
            error = pwhere + ": starting_provinces must be 1-" + std::to_string(province_count);
            return false;
        }
        if (!node.contains("color") || !node["color"].is_array() || node["color"].size() != 3) {
            error = pwhere + ": color must be an array of three integers";
            return false;
        }
        std::array<int, 3> color{};
        for (int c = 0; c < 3; ++c) {
            if (!node["color"][static_cast<std::size_t>(c)].is_number_integer()) {
                error = pwhere + ": color entries must be integers";
                return false;
            }
            color[static_cast<std::size_t>(c)] = node["color"][static_cast<std::size_t>(c)].get<int>();
            if (color[static_cast<std::size_t>(c)] < 0 || color[static_cast<std::size_t>(c)] > 255) {
                error = pwhere + ": color entries must be 0-255";
                return false;
            }
        }
        power.color = Rgb{static_cast<std::uint8_t>(color[0]), static_cast<std::uint8_t>(color[1]),
                          static_cast<std::uint8_t>(color[2])};
        if (!node.contains("taglines") || !node["taglines"].is_array() || node["taglines"].size() != 3) {
            error = pwhere + ": taglines must be an array of three strings";
            return false;
        }
        for (int t = 0; t < 3; ++t) {
            if (!node["taglines"][static_cast<std::size_t>(t)].is_string() ||
                node["taglines"][static_cast<std::size_t>(t)].get<std::string>().empty()) {
                error = pwhere + ": taglines[" + std::to_string(t) + "] must be a non-empty string";
                return false;
            }
            power.taglines[static_cast<std::size_t>(t)] = node["taglines"][static_cast<std::size_t>(t)].get<std::string>();
            if (power.taglines[static_cast<std::size_t>(t)].size() > 80 ||
                !safe_save_name(power.taglines[static_cast<std::size_t>(t)], false)) {
                error = pwhere + ": taglines[" + std::to_string(t) +
                        "] must be at most 80 characters and free of pipes or control characters";
                return false;
            }
        }
        scenario.powers.push_back(std::move(power));
    }

    // Provinces. Index = map province id; owner_id resolves to a power index.
    // Count, seed bounds and the map cell grid come from the map data files.
    if (!root.contains("provinces") || !root["provinces"].is_array()) {
        error = "scenario: missing or non-array field 'provinces'";
        return false;
    }
    if (root["provinces"].size() != static_cast<std::size_t>(province_count)) {
        error = "scenario: map '" + scenario.map.id + "' defines " + std::to_string(province_count) +
                " provinces; provinces array has " + std::to_string(root["provinces"].size()) +
                " entries (map geometry and province count are data)";
        return false;
    }
    std::vector<int> owned_counts(static_cast<std::size_t>(power_count), 0);
    scenario.provinces.assign(static_cast<std::size_t>(province_count), ProvinceDef{});
    for (int i = 0; i < province_count; ++i) {
        const nlohmann::json& node = root["provinces"][static_cast<std::size_t>(i)];
        const std::string pwhere = "provinces[" + std::to_string(i) + "]";
        if (!node.is_object()) {
            error = pwhere + ": must be an object";
            return false;
        }
        ProvinceDef province;
        if (!read_string(node, "id", province.id, error, pwhere) || !read_string(node, "name", province.name, error, pwhere) ||
            !read_string(node, "settlement", province.settlement, error, pwhere) ||
            !read_string(node, "owner", province.owner_id, error, pwhere) ||
            !read_int(node, "income", province.income, error, pwhere) ||
            !read_int(node, "garrison", province.garrison, error, pwhere)) {
            return false;
        }
        if (province.id.size() > 64) {
            error = pwhere + ": id must be at most 64 characters";
            return false;
        }
        if (i >= static_cast<int>(scenario.map.province_ids.size()) || province.id != scenario.map.province_ids[static_cast<std::size_t>(i)]) {
            error = pwhere + ": id '" + province.id + "' must match map province_ids[" + std::to_string(i) + "] ('" +
                    (i < static_cast<int>(scenario.map.province_ids.size()) ? scenario.map.province_ids[static_cast<std::size_t>(i)] : "?") + "')";
            return false;
        }
        for (int previous = 0; previous < i; ++previous) {
            if (scenario.provinces[static_cast<std::size_t>(previous)].id == province.id) {
                error = pwhere + ": duplicate province id '" + province.id + "'";
                return false;
            }
        }
        bool found_owner = false;
        for (int p = 0; p < power_count; ++p) {
            if (scenario.powers[static_cast<std::size_t>(p)].id == province.owner_id) {
                province.owner = p;
                found_owner = true;
                break;
            }
        }
        if (!found_owner) {
            error = pwhere + ": owner '" + province.owner_id + "' is not a power id";
            return false;
        }
        if (province.income < 0 || province.income > 1000) {
            error = pwhere + ": income must be 0-1000";
            return false;
        }
        if (province.garrison < 0 || province.garrison > 1000) {
            error = pwhere + ": garrison must be 0-1000";
            return false;
        }
        if (!node.contains("seed") || !node["seed"].is_array() || node["seed"].size() != 2 ||
            !node["seed"][0].is_number_integer() || !node["seed"][1].is_number_integer()) {
            error = pwhere + ": seed must be an array of two integers";
            return false;
        }
        province.seed_x = node["seed"][0].get<int>();
        province.seed_y = node["seed"][1].get<int>();
        if (province.seed_x < 0 || province.seed_x >= scenario.map.width || province.seed_y < 0 ||
            province.seed_y >= scenario.map.height) {
            error = pwhere + ": seed must be inside the " + std::to_string(scenario.map.width) + "x" +
                    std::to_string(scenario.map.height) + " map";
            return false;
        }
        if (node.contains("river")) {
            if (!node["river"].is_string()) {
                error = pwhere + ": river must be a string";
                return false;
            }
            province.river = node["river"].get<std::string>();
            if (province.river.size() > 32) {
                error = pwhere + ": river must be at most 32 characters";
                return false;
            }
        }
        if (!node.contains("buildings") || !node["buildings"].is_object()) {
            error = pwhere + ": missing or non-object field 'buildings'";
            return false;
        }
        for (const auto& entry : node["buildings"].items()) {
            if (!entry.value().is_number_integer()) {
                error = pwhere + ": buildings." + entry.key() + " must be an integer";
                return false;
            }
            const long long level = entry.value().get<long long>();
            if (level < 0 || level > 20) {
                error = pwhere + ": buildings." + entry.key() + " must be 0-20";
                return false;
            }
            province.named_buildings[entry.key()] = static_cast<int>(level);
        }
        owned_counts[static_cast<std::size_t>(province.owner)]++;
        scenario.provinces[static_cast<std::size_t>(i)] = province;
    }
    for (int p = 0; p < power_count; ++p) {
        const PowerDef& power = scenario.powers[static_cast<std::size_t>(p)];
        if (owned_counts[static_cast<std::size_t>(p)] != power.starting_provinces) {
            error = "powers[" + std::to_string(p) + "].starting_provinces is " +
                    std::to_string(power.starting_provinces) + " but the provinces assign " +
                    std::to_string(owned_counts[static_cast<std::size_t>(p)]);
            return false;
        }
        if (scenario.provinces[static_cast<std::size_t>(power.capital_province)].owner != p) {
            error = "powers[" + std::to_string(p) + "].capital_province " +
                    std::to_string(power.capital_province) + " is not owned by that power";
            return false;
        }
    }
    // v1.30: data-driven building catalogue. At least one building; each has
    // its own max level (costs/turns length, 1-20). Effect fields are optional
    // and default to 0; legacy "walls"/"barracks" records without the new
    // fields are normalised to fortification 1 / unlock level 1.
    if (!root.contains("building_types") || !root["building_types"].is_array()) {
        error = "scenario: missing or non-array field 'building_types'";
        return false;
    }
    if (root["building_types"].empty()) {
        error = "scenario: building_types must contain at least one building (any number of types)";
        return false;
    }
    scenario.building_types.clear();
    std::set<std::string> building_ids;
    for (int i = 0; i < static_cast<int>(root["building_types"].size()); ++i) {
        const nlohmann::json& node = root["building_types"][static_cast<std::size_t>(i)];
        const std::string bwhere = "building_types[" + std::to_string(i) + "]";
        if (!node.is_object()) {
            error = bwhere + ": must be an object";
            return false;
        }
        BuildingDef building;
        if (!read_string(node, "id", building.id, error, bwhere) ||
            !read_string(node, "name", building.name, error, bwhere)) {
            return false;
        }
        if (building.id.size() > 64 || !safe_save_name(building.id, true)) {
            error = bwhere + ": id must be at most 64 characters and free of commas, pipes or control characters";
            return false;
        }
        if (building.name.size() > 64 || !safe_save_name(building.name, false)) {
            error = bwhere + ": name must be at most 64 characters and free of pipes or control characters";
            return false;
        }
        if (!building_ids.insert(building.id).second) {
            error = bwhere + ": duplicate building id '" + building.id + "'";
            return false;
        }
        if (node.contains("description")) {
            if (!node["description"].is_string()) {
                error = bwhere + ": description must be a string";
                return false;
            }
            building.description = node["description"].get<std::string>();
        }
        for (const char* key : {"costs", "turns"}) {
            const bool is_costs = std::string(key) == "costs";
            if (!node.contains(key) || !node[key].is_array() || node[key].empty() || node[key].size() > 20) {
                error = bwhere + ": " + key + " must be an array of 1-20 integers";
                return false;
            }
            std::vector<int>& target = is_costs ? building.costs : building.turns;
            target.clear();
            for (const nlohmann::json& entry : node[key]) {
                if (!entry.is_number_integer()) {
                    error = bwhere + ": " + key + " entries must be integers";
                    return false;
                }
                const long long value = entry.get<long long>();
                if (is_costs && (value < 0 || value > 100000)) {
                    error = bwhere + ": costs must be 0-100000";
                    return false;
                }
                if (!is_costs && (value < 1 || value > 100)) {
                    error = bwhere + ": turns must be 1-100";
                    return false;
                }
                target.push_back(static_cast<int>(value));
            }
        }
        if (building.costs.size() != building.turns.size()) {
            error = bwhere + ": costs and turns must have the same length";
            return false;
        }
        struct EffectField { const char* key; int* target; };
        EffectField effects[] = {
            {"income_per_level", &building.income_per_level},
            {"defence_per_level", &building.defence_per_level},
            {"recruitment_discount_per_level", &building.recruitment_discount_per_level},
        };
        for (const EffectField& effect : effects) {
            if (!node.contains(effect.key)) {
                continue;
            }
            if (!node[effect.key].is_number_integer()) {
                error = bwhere + ": " + effect.key + " must be an integer";
                return false;
            }
            const long long value = node[effect.key].get<long long>();
            if (value < 0 || value > 100) {
                error = bwhere + ": " + effect.key + " must be 0-100";
                return false;
            }
            *effect.target = static_cast<int>(value);
        }
        if (node.contains("fortification_per_level")) {
            if (!node["fortification_per_level"].is_number_integer()) {
                error = bwhere + ": fortification_per_level must be an integer";
                return false;
            }
            const long long value = node["fortification_per_level"].get<long long>();
            if (value < 0 || value > 1) {
                error = bwhere + ": fortification_per_level must be 0 or 1";
                return false;
            }
            building.fortification_per_level = static_cast<int>(value);
        } else if (building.id == "walls") {
            building.fortification_per_level = 1;  // legacy v1 scenario compatibility
        }
        if (node.contains("recruitment_unlock_level")) {
            if (!node["recruitment_unlock_level"].is_number_integer()) {
                error = bwhere + ": recruitment_unlock_level must be an integer";
                return false;
            }
            const long long value = node["recruitment_unlock_level"].get<long long>();
            if (value < 0 || value > static_cast<long long>(building.costs.size())) {
                error = bwhere + ": recruitment_unlock_level must be 0 to the maximum level";
                return false;
            }
            building.recruitment_unlock_level = static_cast<int>(value);
        } else if (building.id == "barracks") {
            building.recruitment_unlock_level = 1;  // legacy v1-v29 barracks semantics (any level > 0)
        }
        scenario.building_types.push_back(std::move(building));
    }
    // Resolve each province's starting buildings against the catalogue.
    for (ProvinceDef& province : scenario.provinces) {
        province.buildings.assign(scenario.building_types.size(), 0);
        for (const auto& entry : province.named_buildings) {
            int index = -1;
            for (int b = 0; b < static_cast<int>(scenario.building_types.size()); ++b) {
                if (scenario.building_types[static_cast<std::size_t>(b)].id == entry.first) {
                    index = b;
                    break;
                }
            }
            if (index < 0) {
                error = "scenario: province " + province.id + " buildings references unknown building '" + entry.first + "'";
                return false;
            }
            const int max_level = static_cast<int>(scenario.building_types[static_cast<std::size_t>(index)].costs.size());
            if (entry.second < 0 || entry.second > max_level) {
                error = "scenario: province " + province.id + " buildings." + entry.first + " must be 0-" +
                        std::to_string(max_level);
                return false;
            }
            province.buildings[static_cast<std::size_t>(index)] = entry.second;
        }
        province.named_buildings.clear();
    }

    // v1.29: optional character-content sections. Absent traits/ancillaries
    // fall back to the built-in sets; when either is supplied the scenario owns
    // the automatic trait rules too (an absent trait_rules array means none).
    scenario.traits = default_trait_defs();
    scenario.ancillaries = default_ancillary_defs();
    scenario.traits_supplied = root.contains("traits");
    scenario.ancillaries_supplied = root.contains("ancillaries");
    scenario.trait_rules = (!root.contains("traits") && !root.contains("ancillaries"))
                               ? default_trait_rules() : std::vector<TraitRule>{};
    scenario.male_names = default_male_names();
    scenario.female_names = default_female_names();
    if (!parse_effect_defs(root, "traits", scenario.traits, error) ||
        !parse_effect_defs(root, "ancillaries", scenario.ancillaries, error) ||
        !parse_name_pools(root, scenario.male_names, scenario.female_names, error) ||
        !parse_trait_rules(root, scenario.trait_rules, scenario.traits, scenario.ancillaries, error)) {
        return false;
    }

    // Phase 2C: optional initial characters. Absent means the built-in family
    // templates (compatibility with pre-2C scenario files).
    if (!root.contains("characters")) {
        const bool base_power_layout = scenario.powers.size() == 4 && scenario.powers[0].id == "france" &&
                                       scenario.powers[1].id == "venice" && scenario.powers[2].id == "papal_states" &&
                                       scenario.powers[3].id == "spain";
        if (!base_power_layout) {
            error = "scenario: characters is required when powers are not the four base powers in base order "
                    "(the built-in family fallback only fits those four)";
            return false;
        }
        ScenarioDef fallback = default_scenario();
        scenario.characters = std::move(fallback.characters);
    } else {
        if (!root["characters"].is_array()) {
            error = "scenario: field 'characters' must be an array";
            return false;
        }
        const nlohmann::json& nodes = root["characters"];
        for (int i = 0; i < static_cast<int>(nodes.size()); ++i) {
            const nlohmann::json& node = nodes[static_cast<std::size_t>(i)];
            const std::string cwhere = "characters[" + std::to_string(i) + "]";
            if (!node.is_object()) {
                error = cwhere + ": must be an object";
                return false;
            }
            CharacterDef character;
            if (!read_string(node, "name", character.name, error, cwhere) ||
                !read_string(node, "faction", character.faction_id, error, cwhere) ||
                !read_int(node, "birth_year", character.birth_year, error, cwhere) ||
                !read_int(node, "command", character.command, error, cwhere)) {
                return false;
            }
            if (character.name.size() > 96 || !safe_save_name(character.name, false)) {
                error = cwhere + ": name must be at most 96 characters and must not contain pipes or control characters";
                return false;
            }
            bool found_faction = false;
            for (int p = 0; p < static_cast<int>(scenario.powers.size()); ++p) {
                if (scenario.powers[static_cast<std::size_t>(p)].id == character.faction_id) {
                    character.faction = p;
                    found_faction = true;
                    break;
                }
            }
            if (!found_faction) {
                error = cwhere + ": faction '" + character.faction_id + "' is not a power id";
                return false;
            }
            if (character.birth_year < 1 || character.birth_year > 3000) {
                error = cwhere + ": birth_year must be 1-3000";
                return false;
            }
            if (character.command < 0 || character.command > 5) {
                error = cwhere + ": command must be 0-5";
                return false;
            }
            for (const char* key : {"can_command", "female"}) {
                if (!node.contains(key) || !node[key].is_boolean()) {
                    error = cwhere + ": missing or non-boolean field '" + key + "'";
                    return false;
                }
            }
            character.can_command = node["can_command"].get<bool>();
            character.female = node["female"].get<bool>();
            for (const char* key : {"father", "mother", "spouse"}) {
                int* target = key == std::string("father") ? &character.father
                              : (key == std::string("mother") ? &character.mother : &character.spouse);
                if (!read_int(node, key, *target, error, cwhere)) {
                    return false;
                }
                if (*target < -1 || *target >= static_cast<int>(nodes.size()) || *target == i) {
                    error = cwhere + ": " + key + " is not a valid character index";
                    return false;
                }
            }
            if (!node.contains("children") || !node["children"].is_array()) {
                error = cwhere + ": missing or non-array field 'children'";
                return false;
            }
            for (const nlohmann::json& child : node["children"]) {
                if (!child.is_number_integer()) {
                    error = cwhere + ": children entries must be integers";
                    return false;
                }
                const int child_id = child.get<int>();
                if (child_id < 0 || child_id >= static_cast<int>(nodes.size()) || child_id == i) {
                    error = cwhere + ": children entry is not a valid character index";
                    return false;
                }
                character.children.push_back(child_id);
            }
            for (const char* key : {"traits", "ancillaries"}) {
                if (!node.contains(key)) {
                    continue;
                }
                if (!node[key].is_array()) {
                    error = cwhere + ": " + key + " must be an array";
                    return false;
                }
                const bool is_traits = std::string(key) == "traits";
                std::vector<std::string>* target = is_traits ? &character.traits : &character.ancillaries;
                std::set<std::string> seen_references;
                for (const nlohmann::json& value : node[key]) {
                    if (!value.is_string()) {
                        error = cwhere + ": " + key + " entries must be strings";
                        return false;
                    }
                    const std::string name = value.get<std::string>();
                    bool found = false;
                    if (is_traits) {
                        for (const TraitDef& def : scenario.traits) {
                            if (def.name == name) found = true;
                        }
                    } else {
                        for (const AncillaryDef& def : scenario.ancillaries) {
                            if (def.name == name) found = true;
                        }
                    }
                    if (!found) {
                        error = cwhere + ": unknown " + std::string(key) + " name '" + name + "'";
                        return false;
                    }
                    if (!seen_references.insert(name).second) {
                        error = cwhere + ": duplicate " + std::string(key) + " reference '" + name + "'";
                        return false;
                    }
                    target->push_back(name);
                }
                if (is_traits) {
                    character.has_traits = true;
                } else {
                    character.has_ancillaries = true;
                }
            }
            scenario.characters.push_back(std::move(character));
        }
    }

    for (const CharacterDef& character : scenario.characters) {
        if (character.birth_year > scenario.year) {
            error = "scenario: character '" + character.name + "' was born in " +
                    std::to_string(character.birth_year) + ", after the campaign year " +
                    std::to_string(scenario.year);
            return false;
        }
    }

    // v1.32.0: data-driven company catalogue. At least one and at most 16
    // companies; the four legacy ids are optional. Each company reuses one of
    // the four engine battle types (pikes/swords/crossbows/cavalry), while
    // names, costs, shares, stats and the N x N matchup matrix are data.
    if (!root.contains("companies")) {
        scenario.companies = default_company_defs();
    } else {
        if (!root["companies"].is_array() || root["companies"].empty()) {
            error = "scenario: companies must be a non-empty array (any number of company types)";
            return false;
        }
        const int company_count = static_cast<int>(root["companies"].size());
        struct PendingCompany {
            CompanyDef company;
            std::vector<float> matchup_array;
            std::map<std::string, float> matchup_object;
            bool matchup_is_array = false;
        };
        std::vector<PendingCompany> pending;
        pending.reserve(static_cast<std::size_t>(company_count));
        std::set<std::string> company_ids;
        float share_sum = 0.0f;
        for (int i = 0; i < company_count; ++i) {
            const nlohmann::json& node = root["companies"][static_cast<std::size_t>(i)];
            const std::string cwhere = "companies[" + std::to_string(i) + "]";
            if (!node.is_object()) {
                error = cwhere + ": must be an object";
                return false;
            }
            PendingCompany entry;
            CompanyDef& company = entry.company;
            if (!read_string(node, "id", company.id, error, cwhere) ||
                !read_string(node, "name", company.name, error, cwhere) ||
                !read_string(node, "short_name", company.short_name, error, cwhere) ||
                !read_string(node, "unit_name", company.unit_name, error, cwhere)) {
                return false;
            }
            if (!safe_identifier(company.id)) {
                error = cwhere + ": id must be 1-64 characters of letters, digits, '_', '-' or '.' (no '=' or other separators)";
                return false;
            }
            if (!company_ids.insert(company.id).second) {
                error = cwhere + ": duplicate company id '" + company.id + "'";
                return false;
            }
            if (node.contains("description")) {
                if (!node["description"].is_string()) {
                    error = cwhere + ": description must be a string";
                    return false;
                }
                company.description = node["description"].get<std::string>();
                if (company.description.size() > 1200 || !safe_save_name(company.description, false)) {
                    error = cwhere + ": description is too long or contains unsupported characters";
                    return false;
                }
            }
            if (company.name.size() > 64 || company.short_name.size() > 24 || company.unit_name.size() > 64 ||
                !safe_save_name(company.name, false) || !safe_save_name(company.short_name, false) ||
                !safe_save_name(company.unit_name, false)) {
                error = cwhere + ": name/unit_name max 64 and short_name max 24, free of pipes or control characters";
                return false;
            }
            if (node.contains("battle_type")) {
                if (!read_string(node, "battle_type", company.battle_type, error, cwhere)) {
                    return false;
                }
            } else if (company.id == "pikes" || company.id == "swords" || company.id == "crossbows" ||
                       company.id == "cavalry") {
                company.battle_type = company.id;  // legacy scenario inference
            } else {
                error = cwhere + ": battle_type is required for a non-legacy company (pikes, swords, crossbows or cavalry)";
                return false;
            }
            if (company.battle_type != "pikes" && company.battle_type != "swords" &&
                company.battle_type != "crossbows" && company.battle_type != "cavalry") {
                error = cwhere + ": battle_type must be pikes, swords, crossbows or cavalry";
                return false;
            }
            if (!read_int(node, "recruit_cost", company.recruit_cost, error, cwhere)) {
                return false;
            }
            if (company.recruit_cost < 0 || company.recruit_cost > 1000) {
                error = cwhere + ": recruit_cost must be 0-1000";
                return false;
            }
            if (!read_number(node, "default_share", company.default_share, error, cwhere)) {
                return false;
            }
            if (company.default_share < 0.0f || company.default_share > 1.0f) {
                error = cwhere + ": default_share must be 0-1";
                return false;
            }
            share_sum += company.default_share;
            struct StatField { const char* key; float* target; float low; float high; };
            StatField stats[] = {
                {"speed", &company.speed, 0.0f, 20.0f}, {"melee_dps", &company.melee_dps, 0.0f, 20.0f},
                {"ranged_dps", &company.ranged_dps, 0.0f, 20.0f}, {"range", &company.range, 0.0f, 100.0f},
                {"reload", &company.reload, 0.0f, 20.0f}, {"morale", &company.morale, 0.0f, 100.0f},
                {"charge", &company.charge, 0.0f, 5.0f},
            };
            for (const StatField& field : stats) {
                if (!read_number(node, field.key, *field.target, error, cwhere)) {
                    return false;
                }
                if (*field.target < field.low || *field.target > field.high) {
                    error = cwhere + ": " + field.key + " is outside its allowed range";
                    return false;
                }
            }
            if (!node.contains("matchup")) {
                error = cwhere + ": matchup is required (an array of N numbers or an object keyed by company id)";
                return false;
            }
            if (node["matchup"].is_array()) {
                entry.matchup_is_array = true;
                // A shorter positional row is allowed (useful when a patch adds
                // a company without rewriting every base row); missing targets
                // default to 1.0. A longer or empty row is always an error.
                if (node["matchup"].empty()) {
                    error = cwhere + ": matchup array must contain at least one entry";
                    return false;
                }
                if (static_cast<int>(node["matchup"].size()) > company_count) {
                    error = cwhere + ": matchup array must not have more entries than companies (" +
                            std::to_string(company_count) + ")";
                    return false;
                }
                for (const nlohmann::json& value : node["matchup"]) {
                    if (!value.is_number()) {
                        error = cwhere + ": matchup entries must be numbers";
                        return false;
                    }
                    const float factor = value.get<float>();
                    if (factor < 0.0f || factor > 10.0f) {
                        error = cwhere + ": matchup entries must be 0-10";
                        return false;
                    }
                    entry.matchup_array.push_back(factor);
                }
                entry.matchup_array.resize(static_cast<std::size_t>(company_count), 1.0f);
            } else if (node["matchup"].is_object()) {
                for (const auto& target : node["matchup"].items()) {
                    if (!target.value().is_number()) {
                        error = cwhere + ": matchup." + target.key() + " must be a number";
                        return false;
                    }
                    const float factor = target.value().get<float>();
                    if (factor < 0.0f || factor > 10.0f) {
                        error = cwhere + ": matchup." + target.key() + " must be 0-10";
                        return false;
                    }
                    entry.matchup_object[target.key()] = factor;
                }
            } else {
                error = cwhere + ": matchup must be an array or an object";
                return false;
            }
            pending.push_back(std::move(entry));
        }
        if (share_sum <= 0.0f) {
            error = "scenario: companies default_share values must sum to more than 0";
            return false;
        }
        std::vector<std::string> company_id_order;
        company_id_order.reserve(static_cast<std::size_t>(company_count));
        for (const PendingCompany& entry : pending) {
            company_id_order.push_back(entry.company.id);
        }
        scenario.companies.clear();
        scenario.companies.reserve(static_cast<std::size_t>(company_count));
        for (PendingCompany& entry : pending) {
            if (entry.matchup_is_array) {
                entry.company.matchup = entry.matchup_array;
            } else {
                entry.company.matchup.assign(static_cast<std::size_t>(company_count), 1.0f);
                for (const auto& target : entry.matchup_object) {
                    int index = -1;
                    for (int c = 0; c < company_count; ++c) {
                        if (company_id_order[static_cast<std::size_t>(c)] == target.first) {
                            index = c;
                            break;
                        }
                    }
                    if (index < 0) {
                        error = "companies: matchup references unknown company '" + target.first + "'";
                        return false;
                    }
                    entry.company.matchup[static_cast<std::size_t>(index)] = target.second;
                }
            }
            scenario.companies.push_back(std::move(entry.company));
        }
    }
    out = std::move(scenario);
    return true;
}

} // namespace italianwars
