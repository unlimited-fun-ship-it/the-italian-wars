#include "world.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>

namespace silt {
namespace {

constexpr float kHalfW = kMapW * 0.5f;
constexpr float kHalfH = kMapH * 0.5f;
constexpr float kNoiseScale = 80.0f;
constexpr int kProvinceCount = 12;
constexpr int kFactionCount = 4;

const char* kProvinceNames[kProvinceCount] = {
    "Ninnu", "Ammur", "Sillu",
    "Tarkhun", "Urzah", "Kheled",
    "Ordu", "Temur", "Kharun",
    "Veyr", "Ostra", "Pelag",
};

const char* kFactionNames[kFactionCount] = {
    "Reed Court",
    "Bronze Host",
    "Wind Confederacy",
    "Salt League",
};

const char* kArmyNames[kFactionCount] = {
    "Host of the Reed",
    "The Bronze Nine",
    "Wind Riders",
    "Salt Guard",
};

const Rgb kFactionColors[kFactionCount] = {
    {62, 142, 120},   // Reed Court
    {188, 128, 44},   // Bronze Host
    {176, 78, 48},    // Wind Confederacy
    {56, 104, 164},   // Salt League
};

const int kProvinceIncome[kProvinceCount] = {
    15, 11, 10,
    14, 11, 9,
    13, 10, 9,
    16, 12, 10,
};

const int kProvinceGarrison[kProvinceCount] = {
    7, 4, 4,
    8, 5, 4,
    6, 4, 4,
    6, 5, 4,
};

const char* kSeasonNames[4] = {"Flood", "Sowing", "Harvest", "Drought"};

std::uint32_t hash2(int x, int y, std::uint32_t seed) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + seed;
    h = (h ^ (h >> 13u)) * 1274126177u;
    return h ^ (h >> 16u);
}

float hash01(int x, int y, std::uint32_t seed) {
    return static_cast<float>(hash2(x, y, seed) & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

float smooth(float t) {
    return t * t * (3.0f - 2.0f * t);
}

float value_noise(float x, float y, std::uint32_t seed) {
    const int x0 = static_cast<int>(std::floor(x));
    const int y0 = static_cast<int>(std::floor(y));
    const float fx = smooth(x - static_cast<float>(x0));
    const float fy = smooth(y - static_cast<float>(y0));
    const float a = hash01(x0, y0, seed);
    const float b = hash01(x0 + 1, y0, seed);
    const float c = hash01(x0, y0 + 1, seed);
    const float d = hash01(x0 + 1, y0 + 1, seed);
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}

float fbm(float x, float y) {
    float sum = 0.0f;
    float amplitude = 0.5f;
    float frequency = 1.0f;
    for (int octave = 0; octave < 5; ++octave) {
        sum += amplitude * value_noise(x * frequency + 31.7f * static_cast<float>(octave),
                                       y * frequency - 17.3f * static_cast<float>(octave),
                                       0xC0FFEEu + static_cast<std::uint32_t>(octave) * 977u);
        frequency *= 2.0f;
        amplitude *= 0.5f;
    }
    return sum / 0.96875f;
}

float clamp01(float v) {
    return std::clamp(v, 0.0f, 1.0f);
}

float vertex_elevation(int ix, int iz) {
    const float nx = (static_cast<float>(ix) - kHalfW) / kNoiseScale;
    const float nz = (static_cast<float>(iz) - kHalfH) / kNoiseScale;
    const float radius = std::sqrt(nx * nx + nz * nz);
    const float angle = std::atan2(nz, nx);
    const float warp = 1.0f + 0.055f * std::sin(3.0f * angle + 0.5f) + 0.025f * std::sin(5.0f * angle - 1.2f);
    const float ring = std::exp(-std::pow((radius / warp - 0.54f) / 0.28f, 2.0f));
    const float n = fbm(nx * 2.6f + 11.3f, nz * 2.6f - 4.7f);
    const float ridge = std::pow(1.0f - std::fabs(2.0f * n - 1.0f), 1.7f);
    const float e = 0.24f + 0.43f * ring + 0.20f * (n - 0.5f) + 0.12f * ring * (n - 0.5f) + 0.16f * ring * ridge;
    return clamp01(e);
}

float sample_elevation(const World& world, float wx, float wz) {
    float fx = wx / kTileSize + kHalfW;
    float fz = wz / kTileSize + kHalfH;
    fx = std::clamp(fx, 0.0f, static_cast<float>(kMapW));
    fz = std::clamp(fz, 0.0f, static_cast<float>(kMapH));
    const int ix = std::min(static_cast<int>(fx), kMapW - 1);
    const int iz = std::min(static_cast<int>(fz), kMapH - 1);
    const float tx = fx - static_cast<float>(ix);
    const float tz = fz - static_cast<float>(iz);
    const int stride = kMapW + 1;
    const float a = world.elevation[iz * stride + ix];
    const float b = world.elevation[iz * stride + ix + 1];
    const float c = world.elevation[(iz + 1) * stride + ix];
    const float d = world.elevation[(iz + 1) * stride + ix + 1];
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * tz;
}

MapPos cell_center(int cx, int cz) {
    return {static_cast<float>(cx) + 0.5f - kHalfW, static_cast<float>(cz) + 0.5f - kHalfH};
}

bool cell_is_land(const World& world, int cx, int cz) {
    if (cx < 0 || cz < 0 || cx >= kMapW || cz >= kMapH) {
        return false;
    }
    const MapPos centre = cell_center(cx, cz);
    return sample_elevation(world, centre.x, centre.z) > kSeaLevel + 0.01f;
}

MapPos find_land_near(const World& world, MapPos desired) {
    const int dcx = std::clamp(static_cast<int>(std::floor(desired.x + kHalfW)), 0, kMapW - 1);
    const int dcz = std::clamp(static_cast<int>(std::floor(desired.z + kHalfH)), 0, kMapH - 1);
    if (cell_is_land(world, dcx, dcz)) {
        return desired;
    }

    MapPos best = desired;
    float best_distance = std::numeric_limits<float>::max();
    bool found = false;
    for (int radius = 1; radius <= 26 && !found; ++radius) {
        for (int dz = -radius; dz <= radius; ++dz) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (std::abs(dx) != radius && std::abs(dz) != radius) {
                    continue;
                }
                const int cx = dcx + dx;
                const int cz = dcz + dz;
                if (!cell_is_land(world, cx, cz)) {
                    continue;
                }
                const MapPos centre = cell_center(cx, cz);
                const float distance = (centre.x - desired.x) * (centre.x - desired.x) +
                                       (centre.z - desired.z) * (centre.z - desired.z);
                if (distance < best_distance) {
                    best_distance = distance;
                    best = centre;
                    found = true;
                }
            }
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
            world.factions[static_cast<std::size_t>(province.owner)].income += province.income;
            world.factions[static_cast<std::size_t>(province.owner)].province_count += 1;
        }
    }
}

}  // namespace

float World::elevation_at_vertex(int ix, int iz) const {
    ix = std::clamp(ix, 0, kMapW);
    iz = std::clamp(iz, 0, kMapH);
    return elevation[static_cast<std::size_t>(iz * (kMapW + 1) + ix)];
}

World make_world() {
    World world;
    world.elevation.resize(static_cast<std::size_t>((kMapW + 1) * (kMapH + 1)));
    for (int iz = 0; iz <= kMapH; ++iz) {
        for (int ix = 0; ix <= kMapW; ++ix) {
            world.elevation[static_cast<std::size_t>(iz * (kMapW + 1) + ix)] = vertex_elevation(ix, iz);
        }
    }

    world.provinces.resize(kProvinceCount);
    for (int i = 0; i < kProvinceCount; ++i) {
        const float angle = -1.57079632679f + static_cast<float>(i) * 0.52359877559f;
        MapPos desired{std::cos(angle) * 43.2f, std::sin(angle) * 43.2f};
        desired = find_land_near(world, desired);
        Province& province = world.provinces[static_cast<std::size_t>(i)];
        province.id = i;
        province.owner = i / 3;
        province.name = kProvinceNames[i];
        province.seed = desired;
        province.income = kProvinceIncome[i];
        province.garrison = kProvinceGarrison[i];
        province.capital = (i % 3) == 0;
    }

    for (int i = 0; i < kFactionCount; ++i) {
        Faction faction;
        faction.name = kFactionNames[i];
        faction.army_name = kArmyNames[i];
        faction.color = kFactionColors[i];
        faction.treasury = 160;
        world.factions.push_back(std::move(faction));
    }

    world.province.assign(static_cast<std::size_t>(kMapW * kMapH), -1);
    for (int cz = 0; cz < kMapH; ++cz) {
        for (int cx = 0; cx < kMapW; ++cx) {
            const MapPos centre = cell_center(cx, cz);
            if (sample_elevation(world, centre.x, centre.z) <= kSeaLevel + 0.01f) {
                continue;
            }
            int nearest = -1;
            float nearest_distance = std::numeric_limits<float>::max();
            for (int p = 0; p < kProvinceCount; ++p) {
                const MapPos seed = world.provinces[static_cast<std::size_t>(p)].seed;
                const float dx = centre.x - seed.x;
                const float dz = centre.z - seed.z;
                const float distance = dx * dx + dz * dz;
                if (distance < nearest_distance) {
                    nearest_distance = distance;
                    nearest = p;
                }
            }
            world.province[static_cast<std::size_t>(cz * kMapW + cx)] = nearest;
        }
    }

    refresh_faction_totals(world);

    for (int i = 0; i < kFactionCount; ++i) {
        Province& capital = world.provinces[static_cast<std::size_t>(i * 3)];
        Army army;
        army.faction = i;
        army.province = capital.id;
        army.name = kArmyNames[i];
        army.strength = 8;
        army.pos = {capital.seed.x + 2.8f, capital.seed.z + 2.4f};
        world.armies.push_back(std::move(army));
    }

    world.player_faction = 0;
    world.turn = 1;
    world.season = 0;
    world.year = 1;
    return world;
}

float terrain_height_at(const World& world, float x, float z) {
    const float elevation = sample_elevation(world, x, z);
    return std::max(0.0f, elevation - kSeaLevel) * kHeightScale;
}

int province_at(const World& world, float x, float z) {
    const int cx = static_cast<int>(std::floor(x + kHalfW));
    const int cz = static_cast<int>(std::floor(z + kHalfH));
    if (cx < 0 || cz < 0 || cx >= kMapW || cz >= kMapH) {
        return -1;
    }
    return world.province[static_cast<std::size_t>(cz * kMapW + cx)];
}

int faction_income(const World& world, int faction) {
    if (faction < 0 || faction >= static_cast<int>(world.factions.size())) {
        return 0;
    }
    return world.factions[static_cast<std::size_t>(faction)].income;
}

void end_turn(World& world) {
    for (Faction& faction : world.factions) {
        faction.treasury += faction.income;
    }
    world.turn += 1;
    world.season += 1;
    if (world.season >= 4) {
        world.season = 0;
        world.year += 1;
    }
}

const char* season_name(int season) {
    return kSeasonNames[static_cast<std::size_t>(season % 4)];
}

}  // namespace silt
