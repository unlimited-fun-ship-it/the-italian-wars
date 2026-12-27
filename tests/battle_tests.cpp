#include "battle.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {
int failures = 0;
void check(bool condition, const char* expression, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAIL line %d: %s\n", line, expression);
        ++failures;
    }
}
#define CHECK(condition) check((condition), #condition, __LINE__)
}  // namespace

int main() {
    using namespace italianwars;

    const Battle first = make_battle(BattleSetup{9, 5, 12345u});
    const Battle second = make_battle(BattleSetup{9, 5, 12345u});
    CHECK(first.units.size() == 8);
    CHECK(first.field.elevation.size() == 65u * 65u);
    CHECK(first.outcome == BattleOutcome::Ongoing);
    CHECK(first.initial_player_men == 90.0f);
    CHECK(first.initial_enemy_men == 50.0f);

    // A commander adds starting morale to their side's companies only.
    const Battle commanded = make_battle(BattleSetup{9, 5, 12345u, 4, 2});
    for (const BattleUnit& unit : first.units) {
        if (unit.side == BattleSide::Player) {
            CHECK(commanded.units[static_cast<std::size_t>(unit.id)].morale > unit.morale);
        } else {
            CHECK(commanded.units[static_cast<std::size_t>(unit.id)].morale > unit.morale);
        }
    }
    const Battle uncommanded = make_battle(BattleSetup{9, 5, 12345u, 0, 0});
    for (std::size_t i = 0; i < first.units.size(); ++i) {
        CHECK(uncommanded.units[i].morale == first.units[i].morale);
    }
    // Trait/ancillary morale is separate from command and applies to one side.
    const Battle inspired = make_battle(BattleSetup{9, 5, 12345u, 0, 0, 4, 0});
    for (const BattleUnit& unit : first.units) {
        if (unit.side == BattleSide::Player) {
            CHECK(inspired.units[static_cast<std::size_t>(unit.id)].morale == unit.morale + 4.0f);
        } else {
            CHECK(inspired.units[static_cast<std::size_t>(unit.id)].morale == unit.morale);
        }
    }
    CHECK(first.units.size() == second.units.size());
    for (std::size_t i = 0; i < first.units.size(); ++i) {
        CHECK(first.units[i].men == second.units[i].men);
        CHECK(first.units[i].x == second.units[i].x);
        CHECK(first.units[i].z == second.units[i].z);
    }
    int player_units = 0;
    int enemy_units = 0;
    for (const BattleUnit& unit : first.units) {
        CHECK(unit.men > 0.0f);
        CHECK(std::isfinite(first.field.height_at(unit.x, unit.z)));
        if (unit.side == BattleSide::Player) {
            ++player_units;
            CHECK(unit.z > 0.0f);
        } else {
            ++enemy_units;
            CHECK(unit.z < 0.0f);
        }
    }
    CHECK(player_units == 4);
    CHECK(enemy_units == 4);
    CHECK(std::isfinite(first.field.height_at(0.0f, 0.0f)));
    CHECK(std::isfinite(first.field.height_at(1000.0f, -1000.0f)));

    // Movement orders move a player unit and are rejected for enemy units.
    {
        Battle battle = make_battle(BattleSetup{9, 5, 12345u});
        const BattleUnit& unit = battle.units[0];
        CHECK(battle_order_move(battle, 0, 0.0f, 10.0f));
        CHECK(!battle_order_move(battle, 4, 0.0f, 10.0f));
        const float start_x = unit.x;
        const float start_z = unit.z;
        for (int i = 0; i < 60; ++i) {
            update_battle(battle, 1.0f / 60.0f);
        }
        CHECK(battle.units[0].x != start_x || battle.units[0].z != start_z);
        CHECK(battle.units[0].z < start_z);
        CHECK(battle_order_attack(battle, 0, 4));
        CHECK(!battle_order_attack(battle, 4, 0));
        CHECK(!battle_order_attack(battle, 0, 0));
        battle_clear_orders(battle, 0);
        CHECK(battle.units[0].target_unit == -1);
    }

    // A strong attacking force, with the player committing its units, wins a
    // decisive field battle. The same seed gives the same outcome.
    {
        Battle battle = make_battle(BattleSetup{13, 5, 12345u});
        for (BattleUnit& unit : battle.units) {
            if (unit.side == BattleSide::Player) {
                CHECK(battle_order_attack_nearest(battle, unit.id));
            }
        }
        int steps = 0;
        while (battle.outcome == BattleOutcome::Ongoing && steps < 60 * 240) {
            update_battle(battle, 1.0f / 60.0f);
            ++steps;
        }
        CHECK(battle.outcome == BattleOutcome::Victory);
        CHECK(battle.elapsed < battle.time_limit);
        CHECK(battle_side_survival(battle, BattleSide::Player) > 0.0f);
        CHECK(battle_side_is_broken(battle, BattleSide::Enemy));
        CHECK(battle.outcome != BattleOutcome::Ongoing);
        Battle repeat = make_battle(BattleSetup{13, 5, 12345u});
        for (BattleUnit& unit : repeat.units) {
            if (unit.side == BattleSide::Player) {
                battle_order_attack_nearest(repeat, unit.id);
            }
        }
        steps = 0;
        while (repeat.outcome == BattleOutcome::Ongoing && steps < 60 * 240) {
            update_battle(repeat, 1.0f / 60.0f);
            ++steps;
        }
        CHECK(repeat.outcome == battle.outcome);
        CHECK(repeat.elapsed == battle.elapsed);
        CHECK(battle_side_survival(repeat, BattleSide::Player) == battle_side_survival(battle, BattleSide::Player));
    }

    // An outmatched attacker can lose; a defeat is a real outcome here.
    {
        Battle battle = make_battle(BattleSetup{9, 12, 12345u});
        for (BattleUnit& unit : battle.units) {
            if (unit.side == BattleSide::Player) {
                battle_order_attack_nearest(battle, unit.id);
            }
        }
        int steps = 0;
        while (battle.outcome == BattleOutcome::Ongoing && steps < 60 * 240) {
            update_battle(battle, 1.0f / 60.0f);
            ++steps;
        }
        CHECK(battle.outcome == BattleOutcome::Defeat);
        CHECK(battle_side_is_broken(battle, BattleSide::Player));
        CHECK(battle_side_survival(battle, BattleSide::Player) < 0.25f);
    }

    // A campaign battle site passes its own terrain and river flag through
    // the setup; the generic seed field is replaced by the site elevation.
    {
        BattleSetup setup{9, 5, 12345u};
        setup.site_elevation.assign(static_cast<std::size_t>(kBattlefieldCells + 1) * (kBattlefieldCells + 1), 2.0f);
        setup.site_elevation[17] = 3.25f;
        setup.site_river = true;
        Battle site = make_battle(setup);
        CHECK(site.field.river);
        CHECK(site.field.elevation.size() == setup.site_elevation.size());
        CHECK(site.field.elevation[17] == 3.25f);
        CHECK(site.field.cells == kBattlefieldCells);
        const Battle generic = make_battle(BattleSetup{9, 5, 12345u});
        CHECK(!generic.field.river);
        CHECK(generic.field.elevation[17] != site.field.elevation[17]);
    }

    // Site/river morale sits outside the [-10,10] trait clamp: +10 traits and
    // +4 river must produce +14 for a defender (not +10), before the 0-100
    // per-unit clamp.
    {
        BattleSetup setup{9, 5, 12345u};
        setup.defender_morale_bonus = 10;
        setup.defender_site_morale_bonus = 4;
        const Battle boosted = make_battle(setup);
        bool checked = false;
        for (const BattleUnit& unit : boosted.units) {
            if (unit.side != BattleSide::Enemy) {
                continue;
            }
            const CompanyDef& def =
                boosted.company_defs[static_cast<std::size_t>(static_cast<int>(unit.type))];
            const float expected = std::clamp(def.morale + 14.0f, 0.0f, 100.0f);
            CHECK(std::fabs(unit.morale - expected) < 0.01f);
            checked = true;
        }
        CHECK(checked);
    }

    if (failures == 0) {
        std::printf("battle_tests: all checks passed\n");
        return EXIT_SUCCESS;
    }
    std::fprintf(stderr, "battle_tests: %d failure(s)\n", failures);
    return EXIT_FAILURE;
}
