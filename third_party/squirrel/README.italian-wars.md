# Squirrel in The Italian Wars

Vendored from Squirrel 3.2 (MIT), https://github.com/albertodemichelis/squirrel.
Only the language core (`squirrel/*.cpp`, `squirrel/*.h`, `include/squirrel.h`, `include/sqconfig.h`) is included. The `sqstdlib` libraries (file, IO, system, time, etc.) are **not** built or registered, so mod scripts cannot touch the filesystem, network, processes or a clock.

Local patch (small, documented):
- `sq_abortvm(HSQUIRRELVM)` added; `_abortrequested` flag added to `SQVM`.
- The line-event debug hook in `SQVM::Execute` checks the flag and throws a VM error.
- `sq_setexecutionbudget(HSQUIRRELVM, steps)` adds a per-instruction execution budget in `SQVM::Execute`; when exhausted it raises "script step budget exceeded" and unwinds through the normal VM error path. This is the main watchdog for tight loops with no line events.
- `_abortrequested`/`_steps_remaining` are initialised/reset in the VM constructor/finalizer/Execute.

Everything else is upstream Squirrel. See `COPYRIGHT` for the MIT licence.
