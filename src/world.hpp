#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace silt {

struct Rgb {
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
};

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
};

struct Province {
    int id = -1;
    int owner = -1;
    std::string name;
    MapPos seed;      // settlement position on the 3D map
    int income = 0;
    int garrison = 0;
    bool capital = false;
};

struct Army {
    int faction = -1;
    int province = -1;
    std::string name;
    int strength = 0;
    MapPos pos;
};

// The campaign map is a fixed-size height field. Elevation is stored at
// (kMapW + 1) x (kMapH + 1) vertices and is normalised to roughly 0..1;
// kSeaLevel is the water line. Ownership is stored per cell.
constexpr int kMapW = 160;
constexpr int kMapH = 112;
constexpr float kTileSize = 1.0f;
constexpr float kHeightScale = 30.0f;
constexpr float kSeaLevel = 0.40f;

struct World {
    std::vector<float> elevation;  // (kMapW + 1) * (kMapH + 1) vertex heights
    std::vector<int> province;     // kMapW * kMapH, -1 for sea
    std::vector<Province> provinces;
    std::vector<Faction> factions;
    std::vector<Army> armies;

    int player_faction = 0;
    int turn = 1;
    int season = 0;  // 0 Flood, 1 Sowing, 2 Harvest, 3 Drought
    int year = 1;

    float elevation_at_vertex(int ix, int iz) const;
};

World make_world();

// Coordinates are in world units: x in [-kMapW/2, kMapW/2],
// z in [-kMapH/2, kMapH/2], y is up.
float terrain_height_at(const World& world, float x, float z);
int province_at(const World& world, float x, float z);

int faction_income(const World& world, int faction);
void end_turn(World& world);

const char* season_name(int season);

}  // namespace silt
