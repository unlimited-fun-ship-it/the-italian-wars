#include "content.hpp"

#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>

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

bool read_int(const nlohmann::json& object, const char* key, int& out, std::string& error, const std::string& where) {
    if (!object.contains(key) || !object[key].is_number_integer()) {
        error = where + ": missing or non-integer field '" + key + "'";
        return false;
    }
    out = object[key].get<int>();
    return true;
}

} // namespace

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
    return scenario;
}

bool load_scenario_file(const std::string& path, ScenarioDef& out, std::string& error) {
    error.clear();
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "Could not open scenario file: " + path;
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    nlohmann::json root;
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
    ScenarioDef scenario;
    const std::string where = "scenario";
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
    if (root["powers"].size() != static_cast<std::size_t>(kScenarioPowerCount)) {
        error = "scenario: exactly " + std::to_string(kScenarioPowerCount) +
                " powers are supported in this phase (found " + std::to_string(root["powers"].size()) + ")";
        return false;
    }
    std::array<bool, 12> capital_used{};
    for (int i = 0; i < kScenarioPowerCount; ++i) {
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
        if (power.id.size() > 64) {
            error = pwhere + ": id must be at most 64 characters";
            return false;
        }
        for (const PowerDef& previous : scenario.powers) {
            if (!previous.id.empty() && previous.id == power.id) {
                error = pwhere + ": duplicate power id '" + power.id + "'";
                return false;
            }
        }
        if (power.capital_province < 0 || power.capital_province >= 12) {
            error = pwhere + ": capital_province must be 0-11";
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
        if (power.starting_provinces < 1 || power.starting_provinces > 12) {
            error = pwhere + ": starting_provinces must be 1-12";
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
        }
        scenario.powers[static_cast<std::size_t>(i)] = power;
    }
    out = std::move(scenario);
    return true;
}

} // namespace italianwars
