#pragma once

#include <vector>

namespace italianwars {

// Stylised rivers for the Release 1 Italy map, in map-grid coordinates
// (0..160, y down), drawn over the same 160x160 grid as the terrain. These
// are original, simplified courses for the game's Italy, not a hydrographic
// survey; a later data-driven map can replace them with per-scenario data.
struct RiverPoint {
    float x = 0.0f;
    float y = 0.0f;
};

struct RiverDef {
    const char* name = "";
    std::vector<RiverPoint> points;
};

inline const std::vector<RiverDef>& italy_rivers() {
    static const std::vector<RiverDef> rivers = {
        {"Po", {{18, 40}, {34, 38}, {46, 39}, {58, 42}, {70, 44}, {78, 40}}},
        {"Adige", {{49, 16}, {56, 22}, {64, 27}, {71, 31}, {77, 36}}},
        {"Reno", {{56, 40}, {62, 43}, {69, 46}, {74, 48}}},
        {"Tagliamento", {{82, 13}, {88, 18}, {90, 20}, {92, 23}, {92, 25}, {94, 26}}},
        {"Arno", {{49, 53}, {56, 56}, {63, 59}, {69, 63}, {74, 68}}},
        {"Tiber", {{72, 68}, {75, 77}, {78, 86}, {82, 94}, {88, 98}}},
        {"Volturno", {{105, 93}, {103, 100}, {101, 104}, {100, 105}}},
        {"Ofanto", {{121, 89}, {124, 91}, {126, 92}}},
        {"Crati", {{124, 124}, {126, 131}, {129, 136}}},
    };
    return rivers;
}

}  // namespace italianwars
