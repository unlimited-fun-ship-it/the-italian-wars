// Sample mod event script (Squirrel API 1).
// Only the core Squirrel language and the small API documented in
// docs/SCRIPTING.md are available. Script state is not saved; derive behavior
// from the game state exposed by the get_* functions.

function on_scenario_start() {
    send_message("Sample mod: " + get_faction_name(get_player_faction()) + " begins in " +
                 get_season_name() + " " + get_year() + ".");
}

function on_turn_end() {
    if (get_turn() == 2) {
        send_message("Sample mod: the first full turn has ended.");
    }
}
