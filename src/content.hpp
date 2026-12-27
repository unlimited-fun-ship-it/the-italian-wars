#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace italianwars {

// Scenario content: a scenario, its four powers and (Phase 2A) its twelve
// provinces. Building definitions, companies and character tables remain in
// code for now; see docs/plans/ENGINE_PLAN.md.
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
    // Starting development, in the same order as the runtime province fields:
    // market, walls, barracks.
    std::array<int, 3> buildings{0, 0, 0};
};

struct ScenarioDef {
    int schema_version = 1;
    std::string id = "italy_1508";
    std::string title = "The Italian Wars";
    int year = 1508;
    int season = 0;
    int starting_treasury = 160;
    std::array<PowerDef, 4> powers{};
    std::array<ProvinceDef, 12> provinces{};
};

constexpr int kScenarioPowerCount = 4;
constexpr int kScenarioProvinceCount = 12;

// The built-in scenario is the fallback when assets/data/italy_1508.json is
// missing or invalid. It matches the original hard-coded v1.11.0 values.
ScenarioDef default_scenario();

// Load a scenario JSON file. Validation is strict: errors name the field.
bool load_scenario_file(const std::string& path, ScenarioDef& out, std::string& error);

} // namespace italianwars
