#include "scripting.hpp"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

#include <squirrel.h>

namespace italianwars {

namespace {

bool path_inside(const std::filesystem::path& child, const std::filesystem::path& parent) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path canonical_child = fs::weakly_canonical(child, ec);
    if (ec) {
        return false;
    }
    const fs::path canonical_parent = fs::weakly_canonical(parent, ec);
    if (ec) {
        return false;
    }
    const fs::path relative = canonical_child.lexically_relative(canonical_parent);
    if (relative.empty()) {
        return false;
    }
    for (const fs::path& part : relative) {
        if (part == "..") {
            return false;
        }
    }
    return true;
}

} // namespace

struct ScriptEngine::Impl {
    HSQUIRRELVM vm = nullptr;
    World* active_world = nullptr;
    bool initialized = false;
    bool in_hook = false;
    bool budget_hit = false;
    SQInteger budget_steps = 0;
    SQInteger budget_limit = ScriptEngine::kBudgetSteps;
    std::string compile_error;
    std::string last_error;
    std::vector<std::string> loaded_files;

    ~Impl() {
        if (vm != nullptr) {
            sq_close(vm);
            vm = nullptr;
        }
    }

    static Impl* self(HSQUIRRELVM v) {
        return static_cast<Impl*>(sq_getforeignptr(v));
    }

    static void print_callback(HSQUIRRELVM v, const SQChar* format, ...) {
        Impl* engine = self(v);
        if (engine == nullptr) {
            return;
        }
        char buffer[2048];
        std::va_list args;
        va_start(args, format);
        std::vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        engine->last_error.clear();
        std::fprintf(stderr, "[script] %s\n", buffer);
    }

    static void compiler_error_callback(HSQUIRRELVM v, const SQChar* description, const SQChar* source,
                                        SQInteger line, SQInteger column) {
        Impl* engine = self(v);
        if (engine == nullptr) {
            return;
        }
        engine->compile_error = std::string(source != nullptr ? source : "script") + ":" + std::to_string(line) +
                                ":" + std::to_string(column) + ": " + (description != nullptr ? description : "compile error");
    }

    static void debug_hook(HSQUIRRELVM v, SQInteger /*type*/, const SQChar* /*source*/, SQInteger /*line*/,
                           const SQChar* /*function*/) {
        Impl* engine = self(v);
        if (engine == nullptr || !engine->in_hook) {
            return;
        }
        engine->budget_steps++;
        if (engine->budget_steps > engine->budget_limit && !engine->budget_hit) {
            engine->budget_hit = true;
            sq_throwerror(v, _SC("script step budget exceeded"));
            sq_abortvm(v);
        }
    }

    std::string pop_error() {
        std::string result;
        sq_getlasterror(vm);
        if (sq_gettype(vm, -1) == OT_STRING) {
            const SQChar* text = nullptr;
            if (SQ_SUCCEEDED(sq_getstring(vm, -1, &text)) && text != nullptr) {
                result = text;
            }
        } else {
            if (SQ_SUCCEEDED(sq_tostring(vm, -1))) {
                const SQChar* text = nullptr;
                if (SQ_SUCCEEDED(sq_getstring(vm, -1, &text)) && text != nullptr) {
                    result = text;
                }
            }
        }
        sq_pop(vm, 1);
        return result.empty() ? "unknown Squirrel error" : result;
    }

    void register_function(const char* name, SQFUNCTION function) {
        sq_pushroottable(vm);
        sq_pushstring(vm, name, -1);
        sq_newclosure(vm, function, 0);
        sq_newslot(vm, -3, SQFalse);
        sq_pop(vm, 1);
    }

    static bool arg_int(HSQUIRRELVM v, SQInteger index, SQInteger& out) {
        if (sq_gettype(v, index) != OT_INTEGER) {
            return false;
        }
        return SQ_SUCCEEDED(sq_getinteger(v, index, &out));
    }

    static bool arg_string(HSQUIRRELVM v, SQInteger index, const SQChar*& out) {
        if (sq_gettype(v, index) != OT_STRING) {
            return false;
        }
        return SQ_SUCCEEDED(sq_getstring(v, index, &out));
    }

    World* need_world(HSQUIRRELVM v) {
        Impl* engine = self(v);
        if (engine == nullptr || engine->active_world == nullptr) {
            sq_throwerror(v, _SC("no active game world in this context"));
            return nullptr;
        }
        return engine->active_world;
    }

    static SQInteger api_version(HSQUIRRELVM v) {
        sq_pushinteger(v, ScriptEngine::kApiVersion);
        return 1;
    }

    static SQInteger get_turn(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        sq_pushinteger(v, world->turn);
        return 1;
    }

    static SQInteger get_year(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        sq_pushinteger(v, world->year);
        return 1;
    }

    static SQInteger get_season(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        sq_pushinteger(v, world->season);
        return 1;
    }

    static SQInteger get_season_name(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        sq_pushstring(v, season_name(world->season), -1);
        return 1;
    }

    static SQInteger get_player_faction(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        sq_pushinteger(v, world->player_faction);
        return 1;
    }

    static SQInteger get_result(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        sq_pushinteger(v, static_cast<SQInteger>(world->result));
        return 1;
    }

    static SQInteger get_faction_count(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        sq_pushinteger(v, static_cast<SQInteger>(world->factions.size()));
        return 1;
    }

    static SQInteger get_province_count(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        sq_pushinteger(v, static_cast<SQInteger>(world->provinces.size()));
        return 1;
    }

    static SQInteger get_faction_name(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger faction = -1;
        if (!arg_int(v, 2, faction) || faction < 0 || faction >= static_cast<SQInteger>(world->factions.size())) {
            return sq_throwerror(v, _SC("get_faction_name: faction must be a valid integer id"));
        }
        sq_pushstring(v, world->factions[static_cast<std::size_t>(faction)].name.c_str(), -1);
        return 1;
    }

    static SQInteger get_faction_treasury(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger faction = -1;
        if (!arg_int(v, 2, faction) || faction < 0 || faction >= static_cast<SQInteger>(world->factions.size())) {
            return sq_throwerror(v, _SC("get_faction_treasury: faction must be a valid integer id"));
        }
        sq_pushinteger(v, world->factions[static_cast<std::size_t>(faction)].treasury);
        return 1;
    }

    static SQInteger get_faction_income(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger faction = -1;
        if (!arg_int(v, 2, faction) || faction < 0 || faction >= static_cast<SQInteger>(world->factions.size())) {
            return sq_throwerror(v, _SC("get_faction_income: faction must be a valid integer id"));
        }
        sq_pushinteger(v, world->factions[static_cast<std::size_t>(faction)].income);
        return 1;
    }

    static SQInteger get_faction_province_count(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger faction = -1;
        if (!arg_int(v, 2, faction) || faction < 0 || faction >= static_cast<SQInteger>(world->factions.size())) {
            return sq_throwerror(v, _SC("get_faction_province_count: faction must be a valid integer id"));
        }
        sq_pushinteger(v, world->factions[static_cast<std::size_t>(faction)].province_count);
        return 1;
    }

    static SQInteger get_faction_army_count(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger faction = -1;
        if (!arg_int(v, 2, faction) || faction < 0 || faction >= static_cast<SQInteger>(world->factions.size())) {
            return sq_throwerror(v, _SC("get_faction_army_count: faction must be a valid integer id"));
        }
        SQInteger count = 0;
        for (const Army& army : world->armies) {
            if (army.faction == faction && army.strength > 0) {
                ++count;
            }
        }
        sq_pushinteger(v, count);
        return 1;
    }

    static SQInteger get_province_name(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger province = -1;
        if (!arg_int(v, 2, province) || province < 0 || province >= static_cast<SQInteger>(world->provinces.size())) {
            return sq_throwerror(v, _SC("get_province_name: province must be a valid integer id"));
        }
        sq_pushstring(v, world->provinces[static_cast<std::size_t>(province)].name.c_str(), -1);
        return 1;
    }

    static SQInteger get_province_settlement(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger province = -1;
        if (!arg_int(v, 2, province) || province < 0 || province >= static_cast<SQInteger>(world->provinces.size())) {
            return sq_throwerror(v, _SC("get_province_settlement: province must be a valid integer id"));
        }
        sq_pushstring(v, world->provinces[static_cast<std::size_t>(province)].settlement.c_str(), -1);
        return 1;
    }

    static SQInteger get_province_owner(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger province = -1;
        if (!arg_int(v, 2, province) || province < 0 || province >= static_cast<SQInteger>(world->provinces.size())) {
            return sq_throwerror(v, _SC("get_province_owner: province must be a valid integer id"));
        }
        sq_pushinteger(v, world->provinces[static_cast<std::size_t>(province)].owner);
        return 1;
    }

    static SQInteger get_province_garrison(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger province = -1;
        if (!arg_int(v, 2, province) || province < 0 || province >= static_cast<SQInteger>(world->provinces.size())) {
            return sq_throwerror(v, _SC("get_province_garrison: province must be a valid integer id"));
        }
        sq_pushinteger(v, world->provinces[static_cast<std::size_t>(province)].garrison);
        return 1;
    }

    static SQInteger send_message(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        const SQChar* text = nullptr;
        if (!arg_string(v, 2, text) || text == nullptr) {
            return sq_throwerror(v, _SC("send_message: expected a string"));
        }
        world->last_events.push_back(text);
        return 0;
    }

    static SQInteger add_treasury(HSQUIRRELVM v) {
        World* world = self(v)->need_world(v);
        if (world == nullptr) return SQ_ERROR;
        SQInteger faction = -1;
        SQInteger amount = 0;
        if (!arg_int(v, 2, faction) || !arg_int(v, 3, amount)) {
            return sq_throwerror(v, _SC("add_treasury: expected faction id and integer amount"));
        }
        if (faction < 0 || faction >= static_cast<SQInteger>(world->factions.size())) {
            return sq_throwerror(v, _SC("add_treasury: faction must be a valid integer id"));
        }
        Faction& target = world->factions[static_cast<std::size_t>(faction)];
        target.treasury = std::clamp<SQInteger>(target.treasury + amount, 0, 1000000000);
        return 0;
    }
};

ScriptEngine::ScriptEngine() : impl_(std::make_unique<Impl>()) {}

ScriptEngine::~ScriptEngine() = default;

bool ScriptEngine::initialize(std::string& error) {
    error.clear();
    if (impl_->initialized) {
        return true;
    }
    impl_->vm = sq_open(1024);
    if (impl_->vm == nullptr) {
        error = "could not create Squirrel VM";
        return false;
    }
    sq_setforeignptr(impl_->vm, impl_.get());
    sq_setprintfunc(impl_->vm, &Impl::print_callback, &Impl::print_callback);
    sq_setcompilererrorhandler(impl_->vm, &Impl::compiler_error_callback);
    sq_setnativedebughook(impl_->vm, &Impl::debug_hook);

    impl_->register_function("get_api_version", &Impl::api_version);
    impl_->register_function("get_turn", &Impl::get_turn);
    impl_->register_function("get_year", &Impl::get_year);
    impl_->register_function("get_season", &Impl::get_season);
    impl_->register_function("get_season_name", &Impl::get_season_name);
    impl_->register_function("get_player_faction", &Impl::get_player_faction);
    impl_->register_function("get_result", &Impl::get_result);
    impl_->register_function("get_faction_count", &Impl::get_faction_count);
    impl_->register_function("get_province_count", &Impl::get_province_count);
    impl_->register_function("get_faction_name", &Impl::get_faction_name);
    impl_->register_function("get_faction_treasury", &Impl::get_faction_treasury);
    impl_->register_function("get_faction_income", &Impl::get_faction_income);
    impl_->register_function("get_faction_province_count", &Impl::get_faction_province_count);
    impl_->register_function("get_faction_army_count", &Impl::get_faction_army_count);
    impl_->register_function("get_province_name", &Impl::get_province_name);
    impl_->register_function("get_province_settlement", &Impl::get_province_settlement);
    impl_->register_function("get_province_owner", &Impl::get_province_owner);
    impl_->register_function("get_province_garrison", &Impl::get_province_garrison);
    impl_->register_function("send_message", &Impl::send_message);
    impl_->register_function("add_treasury", &Impl::add_treasury);

    impl_->initialized = true;
    return true;
}

bool ScriptEngine::load_script_file(const std::string& path, std::string& error) {
    error.clear();
    if (!impl_->initialized) {
        error = "script engine is not initialized";
        return false;
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "could not open script: " + path;
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const std::string source = buffer.str();
    const SQInteger top = sq_gettop(impl_->vm);
    impl_->compile_error.clear();
    impl_->last_error.clear();
    sq_setexecutionbudget(impl_->vm, impl_->budget_limit);
    if (SQ_FAILED(sq_compilebuffer(impl_->vm, source.c_str(), static_cast<SQInteger>(source.size()), path.c_str(),
                                   SQFalse))) {
        error = impl_->compile_error.empty() ? ("compile failed: " + path) : impl_->compile_error;
        sq_setexecutionbudget(impl_->vm, 0);
        sq_settop(impl_->vm, top);
        return false;
    }
    sq_pushroottable(impl_->vm);
    impl_->budget_steps = 0;
    impl_->budget_hit = false;
    impl_->in_hook = true;
    const SQRESULT result = sq_call(impl_->vm, 1, SQFalse, SQFalse);
    impl_->in_hook = false;
    sq_setexecutionbudget(impl_->vm, 0);
    if (SQ_FAILED(result)) {
        error = path + ": " + (impl_->budget_hit ? std::string("script step budget exceeded") : impl_->pop_error());
        sq_settop(impl_->vm, top);
        return false;
    }
    sq_settop(impl_->vm, top);
    impl_->loaded_files.push_back(path);
    return true;
}

bool ScriptEngine::load_mod_scripts(const std::vector<ModManifest>& mods, std::string& error) {
    error.clear();
    if (!impl_->initialized) {
        error = "script engine is not initialized";
        return false;
    }
    namespace fs = std::filesystem;
    for (const ModManifest& mod : mods) {
        for (const std::string& relative : mod.script_paths) {
            const fs::path path = fs::path(mod.mod_dir) / relative;
            if (!path_inside(path, mod.mod_dir)) {
                error = "mod '" + mod.id + "': script path escapes the mod folder: " + relative;
                return false;
            }
            if (!fs::exists(path)) {
                error = "mod '" + mod.id + "': script path not found: " + relative;
                return false;
            }
            std::vector<fs::path> files;
            if (fs::is_directory(path)) {
                for (const fs::directory_entry& entry : fs::directory_iterator(path)) {
                    if (entry.is_regular_file() && entry.path().extension() == ".nut") {
                        files.push_back(entry.path());
                    }
                }
                std::sort(files.begin(), files.end());
            } else if (fs::is_regular_file(path)) {
                files.push_back(path);
            }
            for (const fs::path& file : files) {
                std::string load_error;
                if (!load_script_file(file.string(), load_error)) {
                    error = "mod '" + mod.id + "': " + load_error;
                    return false;
                }
            }
        }
    }
    return true;
}

bool ScriptEngine::run_hook(const std::string& hook, World& world, std::string& error) {
    error.clear();
    if (!impl_->initialized) {
        error = "script engine is not initialized";
        return false;
    }
    impl_->last_error.clear();
    impl_->active_world = &world;
    const SQInteger top = sq_gettop(impl_->vm);
    sq_pushroottable(impl_->vm);
    sq_pushstring(impl_->vm, hook.c_str(), -1);
    if (SQ_FAILED(sq_get(impl_->vm, -2))) {
        sq_settop(impl_->vm, top);
        impl_->active_world = nullptr;
        return true;
    }
    const SQObjectType type = sq_gettype(impl_->vm, -1);
    if (type != OT_CLOSURE && type != OT_NATIVECLOSURE) {
        impl_->active_world = nullptr;
        sq_settop(impl_->vm, top);
        error = "hook '" + hook + "' is not a function";
        return false;
    }
    sq_pushroottable(impl_->vm);
    impl_->budget_steps = 0;
    impl_->budget_hit = false;
    impl_->in_hook = true;
    sq_setexecutionbudget(impl_->vm, impl_->budget_limit);
    const SQRESULT result = sq_call(impl_->vm, 1, SQFalse, SQFalse);
    impl_->in_hook = false;
    sq_setexecutionbudget(impl_->vm, 0);
    if (SQ_FAILED(result)) {
        error = "hook '" + hook + "': " +
                (impl_->budget_hit ? std::string("script step budget exceeded") : impl_->pop_error());
        impl_->last_error = error;
        impl_->active_world = nullptr;
        sq_settop(impl_->vm, top);
        return false;
    }
    sq_settop(impl_->vm, top);
    impl_->active_world = nullptr;
    return true;
}

bool ScriptEngine::run_scenario_start(World& world, std::string& error) {
    return run_hook("on_scenario_start", world, error);
}

bool ScriptEngine::run_turn_end(World& world, std::string& error) {
    return run_hook("on_turn_end", world, error);
}

const std::vector<std::string>& ScriptEngine::loaded_files() const {
    return impl_->loaded_files;
}

std::string ScriptEngine::last_error() const {
    return impl_->last_error;
}

} // namespace italianwars
