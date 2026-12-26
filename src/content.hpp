#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace italianwars {

// Phase 1 content: a scenario and its four powers. Province/building/unit and
// character content remain in code for now; see docs/plans/ENGINE_PLAN.md.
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

struct ScenarioDef {
    int schema_version = 1;
    std::string id = "italy_1508";
    std::string title = "The Italian Wars";
    int year = 1508;
    int season = 0;
    int starting_treasury = 160;
    std::array<PowerDef, 4> powers{};
};

constexpr int kScenarioPowerCount = 4;

// The built-in scenario is the fallback when assets/data/italy_1508.json is
// missing or invalid. It matches the original hard-coded v1.11.0 values.
ScenarioDef default_scenario();

// Load a scenario JSON file. Validation is strict: errors name the field.
bool load_scenario_file(const std::string& path, ScenarioDef& out, std::string& error);

} // namespace italianwars
