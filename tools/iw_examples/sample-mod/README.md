# Sample Content Pack (validation example)

This is a **manifest/data scaffold example** for the planned mod content loader. It ships no game data and is not loaded by the engine yet (see [docs/plans/MODDING_PLAN.md](../../../docs/plans/MODDING_PLAN.md)).

Validate it with:

```sh
python3 tools/iwmod.py validate-mod tools/iw_examples/sample-mod
```

Run it as a mod (data, per-file assets and Squirrel API 1 scripts):

```sh
python3 tools/iwmod.py run -- --mod tools/iw_examples/sample-mod
```

Scripts are in `scripts/events.nut`; check them with:

```sh
python3 tools/iwmod.py script-check --mod tools/iw_examples/sample-mod
```

See [docs/SCRIPTING.md](../../../docs/SCRIPTING.md).
