# Hot Reload

Hot reload is a design requirement, not an add-on. A game host must be able to
replace gameplay modules while the game is running, without restarting and
without losing the state that matters. Darm provides a defined reload protocol:
the host requests a reload, the runtime validates compatibility, swaps the
module at a safe point, and either preserves state or rolls back cleanly.

Hot reload is only available for modules loaded from bytecode or source through
the embedding API. The language itself has no self-reload operator; the host
drives every reload.

## Goals

- Replace code between frames or between actor messages.
- Preserve selected module-level and actor state across the swap.
- Never execute a mixture of old and new code inside one call.
- Reject incompatible changes instead of corrupting state.
- Roll back automatically when a reload fails.

## Reload protocol

```text
host                    runtime                     actors
 │  darm_reload(path)      │                            │
 ├───────────────────────► │  compile + verify new .dbm  │
 │                         │  compare fingerprints       │
 │                         │ ──────────────────────────► │  reach safe point
 │                         │ ◄────────────────────────── │  acknowledge
 │                         │  swap function table        │
 │                         │  migrate preserved state    │
 │                         │  resume                     │
 │ ◄───────────────────────┤                            │
 │  DARM_OK / error        │                            │
```

Steps:

1. The host calls `darm_reload` with the new bytecode or source.
2. The runtime verifies the new module and checks its imports and capabilities.
3. Type fingerprints of exported items are compared with the running version.
4. If incompatible, the reload is rejected and the old module stays live.
5. The runtime waits for each actor using the module to reach a safe point.
6. The function table is swapped atomically for that module.
7. Preserved state is rebound to the new definitions.
8. Actors resume with the new code.

A safe point is:

- between two calls in an actor
- after a message has been handled and before the next `recv`
- at a loop back-edge, if the host enables frame-boundary reloads

Never in the middle of an instruction, a native call, or a `Drop`.

## State preservation

Only state explicitly marked `#[persist]` is preserved.

### Module bindings

```darm
#[persist]
let save_slot: SaveSlot = SaveSlot::default()

#[persist]
let settings: GameSettings = GameSettings::default()
```

A preserved binding is matched by name and type fingerprint. If the type is
compatible, the old value is reused in the new module instance. If it is missing
in the new version, the value is dropped at the end of the reload. If it is new,
it is initialized normally. Module bindings are immutable in v0.1, so preserved
bindings hold either immutable data or interior-mutable handles such as
`Mutex<T>`.

### Structs and enums

```darm
#[persist]
pub struct PlayerState:
    health: i32
    position: Vec2
    inventory: Vec<ItemId>
```

A `#[persist]` type is serialized into a reload buffer and reconstructed in the
new module. Preservation rules:

- The layout fingerprint must match: same fields, same order, same types.
- Adding a field is allowed only if the field has a `#[default]` value or the
  type provides a `#[migrate]` function.
- Removing a field is allowed; the value is dropped.
- Changing a field's type is incompatible unless a migration handles it.
- Enum variants may be added. Removing a variant that is currently inhabited
  fails the reload.

### Actors

An actor that owns `#[persist]` state is paused at a safe point, its state is
copied into the reload buffer, and the new version reconstructs it. The mailbox
is preserved: pending messages are delivered to the new code.

Messages themselves must be `#[persist]` to survive a reload. A mailbox
containing a non-preservable message is drained and rejected with
`ReloadError::MessageNotPreservable`.

### Migration

When a persisted type changes shape, provide a migration hook:

```darm
#[migrate(from: 3)]
fn migrate_player(old: PersistedValue) -> PlayerState:
    let health: i32 = old.field("health")?
    PlayerState {
        health,
        position: Vec2::default(),
        inventory: Vec::new(),
    }
```

Migration functions:

- run once per preserved value, before the new module becomes visible
- must be deterministic and side-effect free
- may not spawn actors or block
- receive an untyped view of the old value and return the new type

`#[migrate]` is **Experimental** in v0.1.

## Compatibility rules

The runtime computes a **type fingerprint** for every exported and persisted
item. A fingerprint covers:

- the item kind (function, struct, enum, trait, const)
- the item name and public generics
- for functions: parameter and return type fingerprints
- for structs: field names, order, and type fingerprints
- for enums: variant names, shapes, and payload fingerprints

Compatible changes:

- adding new functions, types, or enum variants
- adding private items
- changing function bodies
- changing doc comments or attributes that do not affect layout
- adding fields with defaults or a migration

Incompatible changes:

- removing or renaming an exported item
- changing a function signature
- reordering struct fields in a `#[repr(C)]` type
- changing a field type without migration
- removing an enum variant that persisted state uses
- changing a type's generic arity

An incompatible reload returns `DARM_RELOAD_INCOMPATIBLE` with a report listing
the first mismatch and its span.

## Epochs and stale handles

Every successful reload increments the module **epoch**. Values that refer to
code or to the module instance carry the epoch:

- function values and closures
- actor handles created by the old module
- module handles held by the host

Using a value from an older epoch is rejected with `StaleHandle`. The host must
refresh handles after a reload. Actor handles are an exception: a handle to a
long-lived actor remains valid if the actor type is preserved; the runtime
rebinds it.

Function pointers captured in host-side callbacks become stale, and the host is
responsible for refreshing them with `darm_get_function`.

## Failure and rollback

A reload may fail at any stage:

| Failure | Result | State |
| --- | --- | --- |
| Compile error | `DARM_COMPILE_ERROR` | old module keeps running |
| Missing import | `DARM_IMPORT_ERROR` | old module keeps running |
| Capability not granted | `DARM_CAPABILITY_DENIED` | old module keeps running |
| Fingerprint mismatch | `DARM_RELOAD_INCOMPATIBLE` | old module keeps running |
| Migration panic | `DARM_RELOAD_PANIC` | old module, old state restored |
| Checkpoint failure | `DARM_RELOAD_FAILED` | old module, old state restored |

The runtime never leaves a partially swapped module. Either the new module is
fully live or the old one is untouched. The host receives a report with the
reason and, when available, the diagnostic that caused the failure.

## The host API

```c
DarmStatus darm_reload(
    DarmState* state,
    DarmModule* module,
    const uint8_t* bytecode,
    size_t length,
    const DarmReloadOptions* options,
    DarmReloadReport* report);
```

Options:

| Option | Meaning |
| --- | --- |
| `DARM_RELOAD_PRESERVE_STATE` | use `#[persist]` state; default |
| `DARM_RELOAD_RESET_STATE` | reinitialize everything; equivalent to unload/load |
| `DARM_RELOAD_WAIT_ACTORS` | wait for safe points instead of failing |
| `DARM_RELOAD_TIMEOUT_MS` | maximum wait for actors |
| `DARM_RELOAD_ALLOW_EXPERIMENTAL` | permit `#[migrate]` hooks |

The report contains:

```c
typedef struct {
    uint32_t old_epoch;
    uint32_t new_epoch;
    uint32_t preserved_bindings;
    uint32_t migrated_values;
    uint32_t rejected_messages;
    const char* message;
    DarmSpan first_mismatch;
} DarmReloadReport;
```

`darm_reload` is not reentrant and must not be called from a native function
that is currently executing inside the module being reloaded.

## Tooling

- `darm run --watch` recompiles on file changes and calls the reload API. It is
  **Experimental** in v0.1.
- `darm build --emit bytecode` produces the artifact the host reloads.
- `darm reload --dry-run` checks compatibility without swapping. Planned.

The CLI watcher is a convenience for desktop development; shipped games
implement the reload trigger themselves (a hotkey, a remote command, or a
developer console).

## Engine integration pattern

```c
for (;;) {
    darm_call(state, update_fn, args, 1, NULL);
    if (reload_requested) {
        DarmReloadReport report;
        DarmStatus status = darm_reload(
            state, game_module, new_bytecode, new_length,
            &reload_opts, &report);
        if (status == DARM_OK) {
            darm_get_function(game_module, "game_update", &update_fn);
        } else {
            log_warning("reload rejected: %s", report.message);
        }
        reload_requested = 0;
    }
    present_frame();
}
```

Guidelines:

- Reload at a frame boundary, never inside an exported call.
- Re-fetch exported function handles after a successful reload.
- Treat a rejected reload as a normal development event; keep playing.
- Version persisted data explicitly with `SAVE_VERSION`-style constants.
- Keep `#[persist]` state small and stable; derive everything else.

## Limitations

- A module cannot be reloaded while an actor is blocked in a native function.
- Reloading a module that is currently executing a `pcall` boundary waits for
  the boundary to unwind.
- Cross-module function pointers become stale after reload.
- Bytecode format changes require a full restart; reload only swaps modules
  built for the same format version.
- Debug information from the old version is kept for stack traces of frames
  that started before the swap.
