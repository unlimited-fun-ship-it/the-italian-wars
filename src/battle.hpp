#pragma once

#include "content.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace italianwars {

enum class BattleUnitType {
    Pikes = 0,
    Swords = 1,
    Crossbows = 2,
    Cavalry = 3,
};

enum class BattleSide {
    Player = 0,
    Enemy = 1,
};

enum class BattleOutcome {
    Ongoing = 0,
    Victory = 1,
    Defeat = 2,
};

constexpr int kBattlefieldCells = 64;
constexpr float kBattlefieldHalfExtent = 32.0f;

struct Battlefield {
    int cells = kBattlefieldCells;
    float half_extent = kBattlefieldHalfExtent;
    std::vector<float> elevation;  // (cells + 1) * (cells + 1)
    // Optional river running east-west across the site (battle-local z=0).
    bool river = false;
    float river_z = 0.0f;
    float river_half_width = 2.2f;

    float height_at(float x, float z) const;
};

struct BattleUnit {
    int id = -1;
    BattleSide side = BattleSide::Player;
    BattleUnitType type = BattleUnitType::Pikes;  // engine battle type (behaviour/presentation)
    int company = 0;                              // index into Battle::company_defs
    std::string name;

    float x = 0.0f;
    float z = 0.0f;
    float facing = 0.0f;  // radians; 0 faces +z
    float men = 0.0f;
    float initial_men = 0.0f;
    float morale = 100.0f;

    int target_unit = -1;
    float order_x = 0.0f;
    float order_z = 0.0f;
    bool has_move_order = false;
    bool auto_engage = true;

    float reload = 0.0f;
    float rout_timer = 0.0f;
    bool charging = false;
    bool routing = false;
    bool destroyed = false;
};

struct BattleSetup {
    int attacker_strength = 8;
    int defender_strength = 8;
    std::uint32_t seed = 1;
    // Command ratings (0-5) of the opposing generals. Each point adds 3
    // starting morale to that side's companies.
    int attacker_command = 0;
    int defender_command = 0;
    // Extra starting morale from character traits/ancillaries.
    int attacker_morale_bonus = 0;
    int defender_morale_bonus = 0;
    // Optional company rosters, one count per company_defs entry. If both
    // are empty the old fixed shares are used. In the campaign each company
    // is ten men and the counts sum to the side's strength.
    std::vector<int> attacker_companies;
    std::vector<int> defender_companies;
    // v1.32.0: company names/stats/matchups. Defaults to the built-in base
    // companies; the campaign copies them from the scenario-loaded World.
    std::vector<CompanyDef> company_defs = default_company_defs();
    // Campaign battle site: when site_elevation is a full (64+1)^2 grid the
    // battle uses that terrain instead of the generic seeded field. This is
    // how a battle on any land tile derives its ground from the campaign map.
    std::vector<float> site_elevation;
    bool site_river = false;
    // River/battle-site morale is applied after the trait/ancillary clamp so
    // it always contributes its full value.
    int defender_site_morale_bonus = 0;
    int attacker_site_morale_bonus = 0;
};

struct Battle {
    Battlefield field;
    std::vector<BattleUnit> units;
    std::vector<CompanyDef> company_defs;
    std::uint32_t seed = 1;
    float elapsed = 0.0f;
    float time_limit = 180.0f;
    BattleOutcome outcome = BattleOutcome::Ongoing;
    float initial_player_men = 0.0f;
    float initial_enemy_men = 0.0f;
};

Battle make_battle(const BattleSetup& setup);

// Real-time step. Deterministic for a given state and dt; no rand() or time.
void update_battle(Battle& battle, float dt);

// Player orders. Return false if the order is not valid for this unit/target.
bool battle_order_move(Battle& battle, int unit_id, float x, float z);
bool battle_order_attack(Battle& battle, int unit_id, int target_id);
bool battle_order_attack_nearest(Battle& battle, int unit_id);
void battle_clear_orders(Battle& battle, int unit_id);

float battle_side_men(const Battle& battle, BattleSide side);
float battle_side_initial_men(const Battle& battle, BattleSide side);
// Surviving, still-effective men as a fraction of the side's starting men.
// Routing and destroyed units count as zero for the battle result.
float battle_side_survival(const Battle& battle, BattleSide side);

bool battle_side_is_broken(const Battle& battle, BattleSide side);

const char* battle_unit_type_name(const Battle& battle, BattleUnitType type);
const char* battle_outcome_name(BattleOutcome outcome);

}  // namespace italianwars
