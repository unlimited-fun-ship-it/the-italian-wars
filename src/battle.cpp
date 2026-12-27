#include "battle.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>

namespace italianwars {
namespace {

constexpr int kCells = 64;
constexpr float kHalfExtent = 32.0f;

float smoothstep(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

std::uint32_t hash2(int x, int y, std::uint32_t seed) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + seed;
    h = (h ^ (h >> 13u)) * 1274126177u;
    return h ^ (h >> 16u);
}

float hash01(int x, int y, std::uint32_t seed) {
    return static_cast<float>(hash2(x, y, seed) & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

float value_noise(float x, float y, std::uint32_t seed) {
    const int x0 = static_cast<int>(std::floor(x));
    const int y0 = static_cast<int>(std::floor(y));
    const float fx = smoothstep(x - static_cast<float>(x0));
    const float fy = smoothstep(y - static_cast<float>(y0));
    const float a = hash01(x0, y0, seed);
    const float b = hash01(x0 + 1, y0, seed);
    const float c = hash01(x0, y0 + 1, seed);
    const float d = hash01(x0 + 1, y0 + 1, seed);
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}

float fbm(float x, float y, std::uint32_t seed) {
    float total = 0.0f;
    float amplitude = 0.5f;
    float frequency = 1.0f;
    for (int octave = 0; octave < 4; ++octave) {
        total += amplitude * value_noise(x * frequency + static_cast<float>(octave) * 17.3f,
                                         y * frequency - static_cast<float>(octave) * 9.7f,
                                         seed + static_cast<std::uint32_t>(octave) * 977u);
        frequency *= 2.0f;
        amplitude *= 0.5f;
    }
    return total / 0.9375f;
}

Battlefield make_field(std::uint32_t seed) {
    Battlefield field;
    field.cells = kCells;
    field.half_extent = kHalfExtent;
    field.elevation.resize(static_cast<std::size_t>((kCells + 1) * (kCells + 1)));
    for (int iz = 0; iz <= kCells; ++iz) {
        for (int ix = 0; ix <= kCells; ++ix) {
            const float x = static_cast<float>(ix) / static_cast<float>(kCells) * 2.0f - 1.0f;
            const float z = static_cast<float>(iz) / static_cast<float>(kCells) * 2.0f - 1.0f;
            const float base = fbm(x * 2.3f + static_cast<float>(seed & 0xFFu) * 0.13f, z * 2.3f - 4.7f, seed);
            // A gentle central rise and two shoulders; units stay readable.
            const float ridge = 0.8f * std::exp(-(z - 0.05f) * (z - 0.05f) * 10.0f) * (0.35f + 0.65f * std::abs(std::sin(x * 2.2f + 0.4f)));
            field.elevation[static_cast<std::size_t>(iz * (kCells + 1) + ix)] = 1.0f + 2.4f * base + ridge;
        }
    }
    return field;
}

struct UnitStats {
    float speed = 2.5f;
    float melee_dps = 2.0f;
    float ranged_dps = 0.0f;
    float range = 17.0f;
    float reload = 2.8f;
    float morale = 82.0f;
    float charge = 1.0f;
};

UnitStats stats_for(const std::vector<CompanyDef>& defs, int company) {
    if (company < 0 || company >= static_cast<int>(defs.size())) {
        return {};
    }
    const CompanyDef& def = defs[static_cast<std::size_t>(company)];
    return UnitStats{def.speed, def.melee_dps, def.ranged_dps, def.range, def.reload, def.morale, def.charge};
}

const char* unit_type_label(const std::vector<CompanyDef>& defs, int company) {
    if (company < 0 || company >= static_cast<int>(defs.size()) || defs[static_cast<std::size_t>(company)].name.empty()) {
        return "Unit";
    }
    return defs[static_cast<std::size_t>(company)].name.c_str();
}

const char* unit_name(const std::vector<CompanyDef>& defs, int company) {
    if (company < 0 || company >= static_cast<int>(defs.size()) ||
        defs[static_cast<std::size_t>(company)].unit_name.empty()) {
        return "Company";
    }
    return defs[static_cast<std::size_t>(company)].unit_name.c_str();
}

float distance_between(const BattleUnit& a, const BattleUnit& b) {
    return std::hypot(a.x - b.x, a.z - b.z);
}

bool is_active(const BattleUnit& unit) {
    return !unit.destroyed && !unit.routing && unit.men > 0.5f;
}

float active_men(const Battle& battle, BattleSide side) {
    float total = 0.0f;
    for (const BattleUnit& unit : battle.units) {
        if (unit.side == side && is_active(unit)) {
            total += unit.men;
        }
    }
    return total;
}

bool unit_exists(const Battle& battle, int id) {
    return id >= 0 && id < static_cast<int>(battle.units.size());
}

// 1.0 from the front, ~1.18 from a flank, ~1.4 from the rear.
float flank_factor(const BattleUnit& attacker, const BattleUnit& target) {
    const float dx = attacker.x - target.x;
    const float dz = attacker.z - target.z;
    const float length = std::hypot(dx, dz);
    if (length < 0.001f) {
        return 1.0f;
    }
    const float facing_x = std::sin(target.facing);
    const float facing_z = std::cos(target.facing);
    const float dot = (dx * facing_x + dz * facing_z) / length;
    if (dot > 0.35f) {
        return 1.0f;
    }
    if (dot < -0.35f) {
        return 1.4f;
    }
    return 1.18f;
}

float matchup_factor(const Battle& battle, int attacker_company, int target_company) {
    if (attacker_company < 0 || target_company < 0 ||
        attacker_company >= static_cast<int>(battle.company_defs.size()) ||
        target_company >= static_cast<int>(battle.company_defs.size())) {
        return 1.0f;
    }
    const std::vector<float>& row = battle.company_defs[static_cast<std::size_t>(attacker_company)].matchup;
    if (target_company >= static_cast<int>(row.size())) {
        return 1.0f;
    }
    return row[static_cast<std::size_t>(target_company)];
}

void apply_damage(BattleUnit& target, float damage, bool flanked) {
    if (!is_active(target) || target.destroyed) {
        return;
    }
    damage = std::max(0.0f, damage);
    target.men = std::max(0.0f, target.men - damage);
    target.morale -= damage * 4.6f * (flanked ? 1.25f : 1.0f);
    if (target.morale <= 0.0f) {
        target.morale = 0.0f;
        target.routing = true;
        target.target_unit = -1;
        target.has_move_order = false;
        target.rout_timer = 0.0f;
    }
    if (target.men <= 0.5f) {
        target.men = 0.0f;
        target.destroyed = true;
        target.routing = false;
        target.target_unit = -1;
        target.has_move_order = false;
    }
}

std::pair<int, float> choose_target(const Battle& battle, const BattleUnit& self, float max_distance) {
    int best = -1;
    float best_distance = max_distance;
    for (const BattleUnit& other : battle.units) {
        if (other.side == self.side || other.destroyed || other.routing || other.men <= 0.5f) {
            continue;
        }
        const float d = distance_between(self, other);
        if (d < best_distance) {
            best_distance = d;
            best = other.id;
        }
    }
    return {best, best_distance};
}

void face_towards(BattleUnit& unit, float x, float z) {
    const float dx = x - unit.x;
    const float dz = z - unit.z;
    if (std::fabs(dx) + std::fabs(dz) > 0.0001f) {
        unit.facing = std::atan2(dx, dz);
    }
}

bool move_towards(BattleUnit& unit, float target_x, float target_z, float speed, float dt, float stop_distance, const Battlefield& field) {
    const float dx = target_x - unit.x;
    const float dz = target_z - unit.z;
    const float distance = std::hypot(dx, dz);
    if (distance <= stop_distance || distance < 0.001f) {
        return true;
    }
    const float step = std::min(distance - stop_distance, speed * dt);
    const float nx = unit.x + dx / distance * step;
    const float nz = unit.z + dz / distance * step;
    // Extreme slopes slow a formation; the heightfield is gentle, so this is
    // a small effect and mostly visual.
    const float slope = std::fabs(field.height_at(nx, nz) - field.height_at(unit.x, unit.z)) / std::max(step, 0.0001f);
    const float slope_scale = std::clamp(0.72f + 0.28f / (1.0f + slope * 0.8f), 0.72f, 1.0f);
    unit.x = std::clamp(unit.x + dx / distance * step * slope_scale, -kHalfExtent + 1.0f, kHalfExtent - 1.0f);
    unit.z = std::clamp(unit.z + dz / distance * step * slope_scale, -kHalfExtent + 1.0f, kHalfExtent - 1.0f);
    face_towards(unit, target_x, target_z);
    return false;
}

}  // namespace

float Battlefield::height_at(float x, float z) const {
    if (elevation.empty()) {
        return 0.0f;
    }
    const float fx = std::clamp((x + half_extent) / (half_extent * 2.0f), 0.0f, 1.0f) * static_cast<float>(cells);
    const float fz = std::clamp((z + half_extent) / (half_extent * 2.0f), 0.0f, 1.0f) * static_cast<float>(cells);
    const int ix = std::min(static_cast<int>(fx), cells - 1);
    const int iz = std::min(static_cast<int>(fz), cells - 1);
    const float tx = fx - static_cast<float>(ix);
    const float tz = fz - static_cast<float>(iz);
    const int stride = cells + 1;
    const float a = elevation[static_cast<std::size_t>(iz * stride + ix)];
    const float b = elevation[static_cast<std::size_t>(iz * stride + ix + 1)];
    const float c = elevation[static_cast<std::size_t>((iz + 1) * stride + ix)];
    const float d = elevation[static_cast<std::size_t>((iz + 1) * stride + ix + 1)];
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * tz;
}

Battle make_battle(const BattleSetup& setup) {
    Battle battle;
    battle.company_defs = setup.company_defs;
    battle.seed = setup.seed;
    battle.field = make_field(setup.seed);
    if (setup.site_elevation.size() ==
        static_cast<std::size_t>((kBattlefieldCells + 1) * (kBattlefieldCells + 1))) {
        battle.field.cells = kBattlefieldCells;
        battle.field.half_extent = kBattlefieldHalfExtent;
        battle.field.elevation = setup.site_elevation;
    }
    battle.field.river = setup.site_river;

    const float attacker_men = static_cast<float>(std::clamp(setup.attacker_strength, 1, 40)) * 10.0f;
    const float defender_men = static_cast<float>(std::clamp(setup.defender_strength, 1, 40)) * 10.0f;

    const auto battle_type_for = [](const std::string& name) {
        if (name == "pikes") {
            return BattleUnitType::Pikes;
        }
        if (name == "crossbows") {
            return BattleUnitType::Crossbows;
        }
        if (name == "cavalry") {
            return BattleUnitType::Cavalry;
        }
        return BattleUnitType::Swords;
    };
    const int company_count = static_cast<int>(battle.company_defs.size());
    // Campaign battles use each army's real company roster (one company = ten
    // men). If a roster is absent, fall back to the data default shares.
    const auto men_by_company = [&](const std::vector<int>& companies, float total_men) {
        std::vector<float> result(static_cast<std::size_t>(std::max(0, company_count)), 0.0f);
        int company_total = 0;
        for (int count : companies) {
            company_total += std::max(0, count);
        }
        if (company_total > 0) {
            for (int i = 0; i < company_count && i < static_cast<int>(companies.size()); ++i) {
                result[static_cast<std::size_t>(i)] = static_cast<float>(std::max(0, companies[static_cast<std::size_t>(i)])) * 10.0f;
            }
        } else if (company_count > 0) {
            float share_sum = 0.0f;
            for (const CompanyDef& def : battle.company_defs) {
                share_sum += std::max(0.0f, def.default_share);
            }
            for (int i = 0; i < company_count; ++i) {
                const float share = share_sum > 0.0f
                    ? std::max(0.0f, battle.company_defs[static_cast<std::size_t>(i)].default_share) / share_sum
                    : 1.0f / static_cast<float>(company_count);
                result[static_cast<std::size_t>(i)] = std::round(total_men * share);
            }
        }
        return result;
    };
    const std::vector<float> attacker_unit_men = men_by_company(setup.attacker_companies, attacker_men);
    const std::vector<float> defender_unit_men = men_by_company(setup.defender_companies, defender_men);
    battle.initial_player_men = 0.0f;
    battle.initial_enemy_men = 0.0f;
    for (float men : attacker_unit_men) {
        battle.initial_player_men += men;
    }
    for (float men : defender_unit_men) {
        battle.initial_enemy_men += men;
    }
    const auto position_x = [&](int index) {
        if (company_count <= 1) {
            return 0.0f;
        }
        if (company_count == 4) {
            return -12.0f + 8.0f * static_cast<float>(index);
        }
        return -16.0f + 32.0f * static_cast<float>(index) / static_cast<float>(company_count - 1);
    };
    const float player_z = 15.0f;
    const float enemy_z = -15.0f;

    const float attacker_morale_bonus = 3.0f * static_cast<float>(std::clamp(setup.attacker_command, 0, 5)) +
                                        static_cast<float>(std::clamp(setup.attacker_morale_bonus, -10, 10)) +
                                        static_cast<float>(std::clamp(setup.attacker_site_morale_bonus, -10, 10));
    const float defender_morale_bonus = 3.0f * static_cast<float>(std::clamp(setup.defender_command, 0, 5)) +
                                        static_cast<float>(std::clamp(setup.defender_morale_bonus, -10, 10)) +
                                        static_cast<float>(std::clamp(setup.defender_site_morale_bonus, -10, 10));
    for (int i = 0; i < company_count; ++i) {
        if (attacker_unit_men[static_cast<std::size_t>(i)] <= 0.0f) {
            continue;
        }
        BattleUnit unit;
        unit.id = static_cast<int>(battle.units.size());
        unit.side = BattleSide::Player;
        unit.company = i;
        unit.type = battle_type_for(battle.company_defs[static_cast<std::size_t>(i)].battle_type);
        unit.name = unit_name(battle.company_defs, i);
        unit.x = position_x(i);
        unit.z = player_z;
        unit.facing = 3.14159265f;  // facing -z, towards the enemy
        unit.men = attacker_unit_men[static_cast<std::size_t>(i)];
        unit.initial_men = unit.men;
        unit.morale = std::clamp(stats_for(battle.company_defs, i).morale + attacker_morale_bonus, 0.0f, 100.0f);
        unit.auto_engage = true;
        battle.units.push_back(unit);
    }
    for (int i = 0; i < company_count; ++i) {
        if (defender_unit_men[static_cast<std::size_t>(i)] <= 0.0f) {
            continue;
        }
        BattleUnit unit;
        unit.id = static_cast<int>(battle.units.size());
        unit.side = BattleSide::Enemy;
        unit.company = i;
        unit.type = battle_type_for(battle.company_defs[static_cast<std::size_t>(i)].battle_type);
        unit.name = unit_name(battle.company_defs, i);
        unit.x = position_x(i);
        unit.z = enemy_z;
        unit.facing = 0.0f;  // facing +z, towards the player
        unit.men = defender_unit_men[static_cast<std::size_t>(i)];
        unit.initial_men = unit.men;
        unit.morale = std::clamp(stats_for(battle.company_defs, i).morale + defender_morale_bonus, 0.0f, 100.0f);
        unit.auto_engage = true;
        battle.units.push_back(unit);
    }
    return battle;
}

void update_battle(Battle& battle, float dt) {
    if (battle.outcome != BattleOutcome::Ongoing) {
        return;
    }
    dt = std::clamp(dt, 0.0f, 0.1f);
    battle.elapsed += dt;

    // Work out targets first. Enemy units always press the nearest player
    // unit; player units defend themselves automatically and otherwise wait
    // for orders, except crossbows which shoot at whatever is in range.
    for (BattleUnit& unit : battle.units) {
        if (unit.destroyed) {
            continue;
        }
        if (unit.routing) {
            continue;
        }
        if (unit.target_unit >= 0) {
            if (!unit_exists(battle, unit.target_unit)) {
                unit.target_unit = -1;
            } else {
                const BattleUnit& target = battle.units[static_cast<std::size_t>(unit.target_unit)];
                if (target.destroyed || target.routing || target.men <= 0.5f) {
                    unit.target_unit = -1;
                }
            }
        }
        if (unit.target_unit >= 0 || unit.has_move_order) {
            continue;
        }
        const bool enemy_ai = unit.side == BattleSide::Enemy;
        const float engage_range = unit.type == BattleUnitType::Crossbows ? 18.0f : (enemy_ai ? 80.0f : 9.0f);
        if (enemy_ai || unit.auto_engage) {
            const auto [target, distance] = choose_target(battle, unit, engage_range);
            if (target >= 0) {
                if (unit.type == BattleUnitType::Cavalry && distance > 8.0f) {
                    unit.charging = true;
                }
                unit.target_unit = target;
            }
        }
    }

    // Separate and apply melee, missile and morale work.
    for (BattleUnit& unit : battle.units) {
        if (unit.destroyed) {
            continue;
        }
        const UnitStats stats = stats_for(battle.company_defs, unit.company);

        if (unit.routing) {
            unit.rout_timer += dt;
            int nearest = -1;
            float nearest_distance = std::numeric_limits<float>::max();
            for (const BattleUnit& other : battle.units) {
                if (other.side == unit.side || other.destroyed || other.men <= 0.5f) {
                    continue;
                }
                const float d = distance_between(unit, other);
                if (d < nearest_distance) {
                    nearest_distance = d;
                    nearest = other.id;
                }
            }
            if (nearest >= 0) {
                const BattleUnit& threat = battle.units[static_cast<std::size_t>(nearest)];
                const float dx = unit.x - threat.x;
                const float dz = unit.z - threat.z;
                const float length = std::hypot(dx, dz);
                if (length > 0.01f) {
                    unit.x = std::clamp(unit.x + dx / length * stats.speed * 1.25f * dt, -kHalfExtent, kHalfExtent);
                    unit.z = std::clamp(unit.z + dz / length * stats.speed * 1.25f * dt, -kHalfExtent, kHalfExtent);
                    face_towards(unit, unit.x + dx, unit.z + dz);
                }
            } else {
                // No threats left: keep running.
                unit.x += std::sin(unit.facing) * stats.speed * 1.25f * dt;
                unit.z += std::cos(unit.facing) * stats.speed * 1.25f * dt;
            }
            if (unit.rout_timer > 10.0f || std::fabs(unit.x) >= kHalfExtent || std::fabs(unit.z) >= kHalfExtent) {
                unit.destroyed = true;
                unit.men = 0.0f;
            }
            continue;
        }

        // Melee with the current target.
        if (unit.target_unit >= 0) {
            BattleUnit& target = battle.units[static_cast<std::size_t>(unit.target_unit)];
            const float distance = distance_between(unit, target);
            const float contact = unit.type == BattleUnitType::Cavalry ? 2.4f : 2.1f;
            if (distance <= contact) {
                const float flank = flank_factor(unit, target);
                float damage = stats.melee_dps * matchup_factor(battle, unit.company, target.company) * flank * dt;
                if (unit.type == BattleUnitType::Cavalry && unit.charging) {
                    damage *= stats.charge;
                }
                apply_damage(target, damage, flank > 1.05f);
                // A unit that is attacked in melee turns on its attacker.
                if (target.target_unit < 0 && !target.routing && !target.destroyed) {
                    target.target_unit = unit.id;
                }
                if (unit.charging) {
                    unit.charging = false;
                }
            } else {
                // Close the distance. Pikemen hold a longer line; cavalry may
                // be winding up for a charge from further out.
                const float stop = contact - 0.15f;
                if (move_towards(unit, target.x, target.z, stats.speed, dt, stop, battle.field)) {
                    // Reached.
                }
            }
            // Melee morale pressure even when not taking damage this instant.
            target.morale -= 0.35f * dt;
            continue;
        }

        // Ranged fire. Crossbows shoot at the nearest enemy in range whether
        // or not they have been given an attack order.
        if (unit.type == BattleUnitType::Crossbows) {
            const auto [target_id, target_distance] = choose_target(battle, unit, stats.range);
            if (target_id >= 0) {
                unit.reload -= dt;
                if (unit.reload <= 0.0f) {
                    BattleUnit& target = battle.units[static_cast<std::size_t>(target_id)];
                    const float jitter = 0.82f + 0.36f * hash01(static_cast<int>(battle.elapsed * 10.0f), unit.id, battle.seed);
                    apply_damage(target, stats.ranged_dps * jitter, false);
                    unit.reload = stats.reload;
                }
                if (unit.side == BattleSide::Enemy && target_distance > stats.range - 1.0f) {
                    const BattleUnit& ranged_target = battle.units[static_cast<std::size_t>(target_id)];
                    move_towards(unit, ranged_target.x, ranged_target.z, stats.speed, dt, stats.range - 1.5f, battle.field);
                }
            } else {
                unit.reload = std::max(0.0f, unit.reload - dt);
            }
            if (unit.has_move_order) {
                if (move_towards(unit, unit.order_x, unit.order_z, stats.speed, dt, 0.5f, battle.field)) {
                    unit.has_move_order = false;
                }
            }
            continue;
        }

        // Movement orders for the player.
        if (unit.has_move_order) {
            if (unit.type == BattleUnitType::Cavalry && std::hypot(unit.order_x - unit.x, unit.order_z - unit.z) > 8.0f) {
                unit.charging = true;
            }
            if (move_towards(unit, unit.order_x, unit.order_z, stats.speed, dt, 0.5f, battle.field)) {
                unit.has_move_order = false;
            }
        }
    }

    // Friends routing nearby shake morale.
    for (BattleUnit& unit : battle.units) {
        if (unit.destroyed || unit.routing) {
            continue;
        }
        for (const BattleUnit& other : battle.units) {
            if (other.id == unit.id || other.side != unit.side || !other.routing) {
                continue;
            }
            if (distance_between(unit, other) < 12.0f) {
                unit.morale -= 0.8f * dt;
                if (unit.morale <= 0.0f) {
                    unit.morale = 0.0f;
                    unit.routing = true;
                    unit.target_unit = -1;
                    unit.has_move_order = false;
                    unit.rout_timer = 0.0f;
                }
                break;
            }
        }
    }

    // Remove units that leave the field; settle the outcome.
    bool player_active = false;
    bool enemy_active = false;
    for (BattleUnit& unit : battle.units) {
        if (unit.destroyed) {
            continue;
        }
        if (unit.routing) {
            if (std::fabs(unit.x) >= kHalfExtent || std::fabs(unit.z) >= kHalfExtent) {
                unit.destroyed = true;
                unit.men = 0.0f;
            }
            continue;
        }
        if (unit.men <= 0.5f) {
            unit.destroyed = true;
            continue;
        }
        if (unit.side == BattleSide::Player) {
            player_active = true;
        } else {
            enemy_active = true;
        }
    }

    if (!player_active || !enemy_active) {
        if (player_active && !enemy_active) {
            battle.outcome = BattleOutcome::Victory;
        } else {
            battle.outcome = BattleOutcome::Defeat;
        }
        return;
    }
    if (battle.elapsed >= battle.time_limit) {
        battle.outcome = active_men(battle, BattleSide::Player) > active_men(battle, BattleSide::Enemy)
                             ? BattleOutcome::Victory
                             : BattleOutcome::Defeat;
    }
}

bool battle_order_move(Battle& battle, int unit_id, float x, float z) {
    if (battle.outcome != BattleOutcome::Ongoing || !unit_exists(battle, unit_id)) {
        return false;
    }
    BattleUnit& unit = battle.units[static_cast<std::size_t>(unit_id)];
    if (unit.side != BattleSide::Player || unit.routing || unit.destroyed) {
        return false;
    }
    unit.order_x = std::clamp(x, -kHalfExtent + 1.0f, kHalfExtent - 1.0f);
    unit.order_z = std::clamp(z, -kHalfExtent + 1.0f, kHalfExtent - 1.0f);
    unit.has_move_order = true;
    unit.target_unit = -1;
    unit.charging = false;
    return true;
}

bool battle_order_attack(Battle& battle, int unit_id, int target_id) {
    if (battle.outcome != BattleOutcome::Ongoing || !unit_exists(battle, unit_id) || !unit_exists(battle, target_id)) {
        return false;
    }
    BattleUnit& unit = battle.units[static_cast<std::size_t>(unit_id)];
    const BattleUnit& target = battle.units[static_cast<std::size_t>(target_id)];
    if (unit.side != BattleSide::Player || unit.routing || unit.destroyed || target.side == unit.side ||
        target.destroyed || target.routing) {
        return false;
    }
    unit.target_unit = target_id;
    unit.has_move_order = false;
    unit.charging = unit.type == BattleUnitType::Cavalry && distance_between(unit, target) > 8.0f;
    return true;
}

bool battle_order_attack_nearest(Battle& battle, int unit_id) {
    if (battle.outcome != BattleOutcome::Ongoing || !unit_exists(battle, unit_id)) {
        return false;
    }
    const BattleUnit& unit = battle.units[static_cast<std::size_t>(unit_id)];
    if (unit.side != BattleSide::Player || unit.routing || unit.destroyed) {
        return false;
    }
    const auto [target, distance] = choose_target(battle, unit, 1000.0f);
    return target >= 0 && battle_order_attack(battle, unit_id, target);
}

void battle_clear_orders(Battle& battle, int unit_id) {
    if (!unit_exists(battle, unit_id)) {
        return;
    }
    BattleUnit& unit = battle.units[static_cast<std::size_t>(unit_id)];
    if (unit.side == BattleSide::Player && !unit.routing && !unit.destroyed) {
        unit.target_unit = -1;
        unit.has_move_order = false;
        unit.charging = false;
    }
}

float battle_side_men(const Battle& battle, BattleSide side) {
    float total = 0.0f;
    for (const BattleUnit& unit : battle.units) {
        if (unit.side == side && !unit.destroyed && unit.men > 0.0f) {
            total += unit.men;
        }
    }
    return total;
}

float battle_side_initial_men(const Battle& battle, BattleSide side) {
    return side == BattleSide::Player ? battle.initial_player_men : battle.initial_enemy_men;
}

float battle_side_survival(const Battle& battle, BattleSide side) {
    const float initial = battle_side_initial_men(battle, side);
    if (initial <= 0.0f) {
        return 0.0f;
    }
    return std::clamp(active_men(battle, side) / initial, 0.0f, 1.0f);
}

bool battle_side_is_broken(const Battle& battle, BattleSide side) {
    for (const BattleUnit& unit : battle.units) {
        if (unit.side == side && is_active(unit)) {
            return false;
        }
    }
    return true;
}

const char* battle_unit_type_name(const Battle& battle, BattleUnitType type) {
    static const char* names[4] = {"pikes", "swords", "crossbows", "cavalry"};
    const int legacy_index = static_cast<int>(type);
    for (int i = 0; i < static_cast<int>(battle.company_defs.size()); ++i) {
        if (battle.company_defs[static_cast<std::size_t>(i)].battle_type == names[legacy_index >= 0 && legacy_index < 4 ? legacy_index : 1]) {
            return unit_type_label(battle.company_defs, i);
        }
    }
    return unit_type_label(battle.company_defs, legacy_index);
}

const char* battle_outcome_name(BattleOutcome outcome) {
    switch (outcome) {
        case BattleOutcome::Ongoing: return "Ongoing";
        case BattleOutcome::Victory: return "Victory";
        case BattleOutcome::Defeat: return "Defeat";
    }
    return "Ongoing";
}

}  // namespace italianwars
