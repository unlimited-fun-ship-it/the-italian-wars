# Sample Content Pack (validation example)

This is a **manifest/data scaffold example** for the planned mod content loader. It ships no game data and is not loaded by the engine yet (see [docs/plans/MODDING_PLAN.md](../../../docs/plans/MODDING_PLAN.md)).

Validate it with:

```sh
python3 tools/iwmod.py validate-mod tools/iw_examples/sample-mod
```

Run it as a data-only mod (Phase 3A; assets/scripts are not loaded yet):

```sh
python3 tools/iwmod.py run -- --mod tools/iw_examples/sample-mod
```
