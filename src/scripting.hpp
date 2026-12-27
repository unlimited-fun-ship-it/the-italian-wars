#pragma once

#include "content.hpp"
#include "world.hpp"

#include <memory>
#include <string>
#include <vector>

namespace italianwars {

// Phase 3C: an embedded Squirrel 3.2 VM for mod scripts. The VM has only the
// core language/base library and the small API registered here; no file,
// process, network or clock libraries are loaded.
//
// First slice: two hooks (on_scenario_start, on_turn_end), read-only queries
// and two safe actions (send_message, add_treasury). Script state is not
// saved; hooks should derive behavior from world state. API version 1.
class ScriptEngine {
public:
    static constexpr int kApiVersion = 1;
    static constexpr int kBudgetSteps = 200000;

    ScriptEngine();
    ~ScriptEngine();
    ScriptEngine(const ScriptEngine&) = delete;
    ScriptEngine& operator=(const ScriptEngine&) = delete;

    bool initialize(std::string& error);
    bool load_script_file(const std::string& path, std::string& error);
    bool load_mod_scripts(const std::vector<ModManifest>& mods, std::string& error);

    // Call a global hook function if the scripts define it. Missing hooks are a
    // no-op. A runtime error is returned in error; the hook is then aborted.
    bool run_hook(const std::string& hook, World& world, std::string& error);
    bool run_scenario_start(World& world, std::string& error);
    bool run_turn_end(World& world, std::string& error);

    const std::vector<std::string>& loaded_files() const;
    std::string last_error() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace italianwars
