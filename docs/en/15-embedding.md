# Embedding and C API

Darm is embedded through a C API with a stable ABI within an API major version.
The host opens a runtime state, registers native modules, loads Darm modules,
and calls exported functions. This chapter is the embedding guide and the
reference for `darm/darm.h`.

## ABI and versioning

- The public header is `darm/darm.h`.
- `DARM_API_VERSION` is a single integer that changes when the ABI breaks.
- `DarmConfig.api_size` allows the library to detect a header/runtime mismatch
  and ignore trailing fields added by a newer header.
- Structs are passed by pointer except for the small `DarmValue` value type.
- Strings passed to the runtime are borrowed for the duration of the call and
  need not be NUL-terminated; a length is always provided.
- Strings returned to the host are owned by the state and remain valid until
  `darm_value_release` or `darm_close`.

Check compatibility at startup:

```c
if (darm_api_version() != DARM_API_VERSION) {
    fprintf(stderr, "darm: header/runtime ABI mismatch\n");
    return 1;
}
```

## Linking

The runtime is distributed as a static or shared library:

```console
$ cc game.c -ldarm -lm -o game
```

Build features:

| Feature | Effect |
| --- | --- |
| `capi` | C API (always on) |
| `threads` | actors may be scheduled on OS threads |
| `deterministic` | disables wall-clock and entropy defaults |
| `debug-trace` | keeps source spans in runtime errors |

Linking the `threads` feature requires the host platform's threading library.
Without it, actors are cooperatively scheduled on the calling thread.

## Lifecycle

```text
darm_config_default
        │
        ▼
    darm_open ──► darm_register_module (0..n)
        │
        ▼
  darm_load_file / darm_load_bytecode / darm_load_source
        │
        ▼
   darm_get_function ──► darm_call (0..n)
        │
        ▼
  darm_module_release  (0..n)
        │
        ▼
    darm_close
```

A state owns every module and value created from it. Closing the state releases
all resources; releasing modules first is optional but helps large hosts.

## Configuration

```c
typedef struct {
    uint32_t api_size;          /* set to sizeof(DarmConfig) */
    uint64_t memory_limit;      /* bytes per actor, 0 = default */
    uint64_t step_limit;        /* instructions per call, 0 = unlimited */
    uint32_t max_call_depth;    /* 0 = default (1024) */
    uint32_t max_actors;        /* 0 = default (64) */
    uint32_t max_modules;       /* 0 = default (256) */
    const DarmCapability* capabilities;
    uint32_t capability_count;
    DarmLogFn log;
    void* userdata;
} DarmConfig;
```

```c
DarmConfig darm_config_default(void);
```

Example:

```c
DarmConfig cfg = darm_config_default();
cfg.memory_limit = 64ull * 1024ull * 1024ull;
cfg.step_limit = 20000000;
cfg.max_call_depth = 512;
cfg.log = host_log;
cfg.userdata = &game;
```

Limits are per state where noted and per actor for memory. Exceeding a limit
produces a panic or a status code; it never corrupts the state.

## Loading modules

```c
DarmStatus darm_load_file(DarmState* state, const char* path, DarmModule** out);
DarmStatus darm_load_source(DarmState* state, const char* name,
                            const uint8_t* source, size_t length,
                            DarmModule** out);
DarmStatus darm_load_bytecode(DarmState* state, const char* name,
                              const uint8_t* bytes, size_t length,
                              DarmModule** out);
```

- `darm_load_file` resolves imports relative to the file's directory.
- `darm_load_source` compiles in memory and uses the loaded native modules for
  imports.
- `darm_load_bytecode` loads a precompiled `.dbm`. Imports must already be
  registered or loaded; resolution is by module name.
- On success, `*out` receives a module handle. Release it with
  `darm_module_release` or let `darm_close` free it.

Imports are resolved from two sources:

1. native modules registered with `darm_register_module`
2. Darm modules already loaded into the same state

A missing import is `DARM_IMPORT_ERROR`; the error message names the module and
the importing file.

Module accessors:

```c
const char* darm_module_name(const DarmModule* module);
uint32_t darm_module_epoch(const DarmModule* module);
DarmStatus darm_module_reset(DarmState* state, DarmModule* module);
```

`darm_module_reset` reruns module initialization and clears module globals. It
requires that no actor is currently executing the module.

## Calling script functions

```c
DarmStatus darm_get_function(DarmModule* module, const char* name,
                             DarmFunction** out);

DarmStatus darm_call(DarmState* state, const DarmFunction* function,
                     const DarmValue* args, uint32_t argc,
                     DarmValue* ret);
```

Example:

```darm
// src/game.darm
// `simulate` is defined in this module and owns the world state.
#[export]
pub fn game_update(delta: f32) -> i32:
    simulate(delta)
```

```c
DarmFunction* update = NULL;
if (darm_get_function(module, "game_update", &update) != DARM_OK) {
    /* handle missing export */
}

DarmValue delta = darm_value_f64(1.0 / 60.0);
DarmValue result;
DarmStatus status = darm_call(state, update, &delta, 1, &result);
if (status == DARM_OK) {
    printf("entities: %lld\n", (long long)darm_value_as_i64(result));
    darm_value_release(state, &result);
}
```

Rules:

- Arguments are read during the call and may be stack-allocated by the caller.
- Heap-backed values returned in `ret` are owned by the state. Release them
  with `darm_value_release` when done.
- Passing `NULL` for `ret` discards the result; heap-backed results are then
  released immediately.
- `darm_call` returns `DARM_PANIC` when the script panics. The panic is
  available through `darm_last_error`.
- Calls are reentrant from a native function, up to `max_call_depth`. They are
  not reentrant from another thread on the same state.

## Values

```c
typedef struct {
    uint64_t tag;
    uint64_t payload;
} DarmValue;
```

Tags:

| Tag | Payload |
| --- | --- |
| `DARM_NULL` | none |
| `DARM_BOOL` | 0 or 1 |
| `DARM_I64` | signed integer |
| `DARM_U64` | unsigned integer |
| `DARM_F64` | double bit pattern |
| `DARM_STR` | state-owned UTF-8 buffer |
| `DARM_BYTES` | state-owned byte buffer |
| `DARM_ARRAY` | state-owned array |
| `DARM_MAP` | state-owned map |
| `DARM_STRUCT` | state-owned record |
| `DARM_ENUM` | state-owned variant |
| `DARM_FUNCTION` | function or closure |
| `DARM_ACTOR` | actor handle |
| `DARM_SENDER` / `DARM_RECEIVER` | channel endpoints |
| `DARM_REGION` | region handle |
| `DARM_HOST_HANDLE` | opaque host pointer |
| `DARM_ERROR` | state-owned error |

Constructors and accessors:

```c
DarmValue darm_value_null(void);
DarmValue darm_value_bool(int value);
DarmValue darm_value_i64(int64_t value);
DarmValue darm_value_u64(uint64_t value);
DarmValue darm_value_f64(double value);

DarmStatus darm_value_string(DarmState* state, const char* utf8, size_t len,
                             DarmValue* out);
DarmStatus darm_value_bytes(DarmState* state, const void* data, size_t len,
                            DarmValue* out);
DarmStatus darm_value_host_handle(DarmState* state, void* ptr, uint32_t type,
                                  DarmValue* out);

uint64_t darm_value_tag(DarmValue value);
int darm_value_is_null(DarmValue value);
int darm_value_is_string(DarmValue value);
int64_t darm_value_as_i64(DarmValue value);
uint64_t darm_value_as_u64(DarmValue value);
double darm_value_as_f64(DarmValue value);
DarmStatus darm_value_as_str(DarmValue value, const char** utf8, size_t* len);
void* darm_value_as_host_handle(DarmValue value);

void darm_value_release(DarmState* state, DarmValue* value);
```

Accessors do not check tags in release builds. Call `darm_value_tag` first, or
enable the `checked-capi` build feature during development.

String and byte values returned from scripts are valid until the next call on
the same state that can invalidate the actor heap, or until released. Copy the
bytes if you need them longer.

## Native modules

A native module groups host functions under a Darm module name:

```c
typedef DarmStatus (*DarmNativeFn)(DarmState* state,
                                   const DarmValue* args,
                                   uint32_t argc,
                                   DarmValue* ret);

typedef struct {
    const char* name;
    DarmNativeFn fn;
    uint32_t min_arity;
    uint32_t max_arity;
    const char* doc;
} DarmNativeFnDef;

typedef struct {
    const char* name;
    const DarmNativeFnDef* functions;
    size_t function_count;
    const char* const* capabilities;
    size_t capability_count;
} DarmNativeModule;

DarmStatus darm_register_module(DarmState* state,
                                const DarmNativeModule* module);
```

Example:

```c
static DarmStatus host_draw_rect(DarmState* state, const DarmValue* args,
                                 uint32_t argc, DarmValue* ret)
{
    if (argc != 5) return DARM_INVALID_ARGUMENT;
    float x = (float)darm_value_as_f64(args[0]);
    float y = (float)darm_value_as_f64(args[1]);
    float w = (float)darm_value_as_f64(args[2]);
    float h = (float)darm_value_as_f64(args[3]);
    uint32_t color = (uint32_t)darm_value_as_u64(args[4]);
    gfx_draw_rect(x, y, w, h, color);
    if (ret) *ret = darm_value_null();
    return DARM_OK;
}

static const DarmNativeFnDef gfx_functions[] = {
    { "draw_rect", host_draw_rect, 5, 5, "Draws a filled rectangle." },
};

static const DarmNativeModule gfx_module = {
    .name = "gfx",
    .functions = gfx_functions,
    .function_count = 1,
};

/* ... */
if (darm_register_module(state, &gfx_module) != DARM_OK) {
    /* registration failed: duplicate name or invalid definition */
}
```

Scripts import native modules with `use`:

```darm
use gfx

fn main():
    gfx::draw_rect(10.0, 20.0, 64.0, 32.0, 0xFF00FF00)
```

Native function rules:

- Return `DARM_OK` on success.
- Return an error status to raise a panic in the calling script with a
  descriptive message set by `darm_set_error`.
- A native function may call back into the VM with `darm_call`.
- Native functions must not block indefinitely; the host sets deadlines for
  long operations.
- Non-`DARM_OK` statuses that are not `DARM_PANIC` become runtime errors in the
  script and propagate as panics with the status name.

Set a message before returning a failure:

```c
darm_set_error(state, DARM_RUNTIME_ERROR, "gfx device lost");
```

## Errors

```c
typedef enum {
    DARM_OK = 0,
    DARM_INVALID_ARGUMENT,
    DARM_API_VERSION,
    DARM_COMPILE_ERROR,
    DARM_TYPE_ERROR,
    DARM_IMPORT_ERROR,
    DARM_CAPABILITY_DENIED,
    DARM_LIMIT_EXCEEDED,
    DARM_STEP_LIMIT,
    DARM_OUT_OF_MEMORY,
    DARM_PANIC,
    DARM_RUNTIME_ERROR,
    DARM_STALE_HANDLE,
    DARM_CALL_CONCURRENT,
    DARM_RELOAD_INCOMPATIBLE,
    DARM_RELOAD_PANIC,
    DARM_RELOAD_FAILED,
    DARM_INTERNAL_ERROR
} DarmStatus;

typedef struct {
    DarmStatus status;
    const char* message;
    const char* module;
    const char* function;
    uint32_t line;
    uint32_t column;
} DarmError;

DarmStatus darm_last_error(const DarmState* state, DarmError* out);
void darm_clear_error(DarmState* state);
const char* darm_status_name(DarmStatus status);
```

`darm_last_error` returns the status of the most recent failure and fills `out`.
The strings are owned by the state and valid until the next call or
`darm_clear_error`. Errors are descriptive, actionable, and include the source
location when debug information is available.

## Capabilities

Native access is capability-gated. A capability is a named permission with an
optional quota:

```c
typedef struct {
    const char* name;   /* "fs.read", "time", "random", ... */
    uint64_t quota;     /* meaning depends on the capability; 0 = default */
} DarmCapability;
```

Grant capabilities through `DarmConfig.capabilities`, or at runtime:

```c
DarmStatus darm_grant_capability(DarmState* state, const char* name,
                                 uint64_t quota);
DarmStatus darm_revoke_capability(DarmState* state, const char* name);
```

Built-in names:

| Name | Grants |
| --- | --- |
| `fs.read` | read files under granted roots |
| `fs.write` | write files under granted roots |
| `fs.root` | adds a path root (quota is a path pointer) |
| `time` | wall clock and sleeping |
| `random` | entropy |
| `env` | environment variables |
| `net` | network sockets |
| `stdio` | standard input/output |
| `log` | host log callback |
| `gpu` | host-provided graphics functions |
| `audio` | host-provided audio functions |
| `input` | host-provided input events |

A denied capability raises a panic with `PanicKind::Host` and returns
`DARM_CAPABILITY_DENIED` at the host boundary. Capabilities are checked at
module load for module-declared requirements and at call time for actual use.

## Hot reload

```c
typedef struct {
    uint32_t flags;          /* DARM_RELOAD_* */
    uint32_t timeout_ms;
    uint32_t reserved;
} DarmReloadOptions;

typedef struct {
    uint32_t old_epoch;
    uint32_t new_epoch;
    uint32_t preserved_bindings;
    uint32_t migrated_values;
    uint32_t rejected_messages;
    const char* message;
    uint32_t mismatch_line;
    uint32_t mismatch_column;
} DarmReloadReport;

DarmStatus darm_reload(DarmState* state, DarmModule* module,
                       const uint8_t* bytecode, size_t length,
                       const DarmReloadOptions* options,
                       DarmReloadReport* report);
```

See [Hot Reload](12-hot-reload.md) for the full protocol, compatibility rules,
and state preservation. After a successful reload, re-fetch exported functions
with `darm_get_function`; old `DarmFunction` values are stale.

## Threading

- A `DarmState` is not thread-safe. Use one state per thread, or protect a
  state with an external mutex.
- With the `threads` feature, a state may run actors on a scheduler; the host
  still calls `darm_call` from one thread at a time.
- `darm_call` is reentrant from a native function on the same thread. It is not
  reentrant from another thread.
- Values and modules belong to their state; never pass them between states.
- `DARM_CALL_CONCURRENT` is returned if two threads call into the same state.

## Full API reference

### State

| Function | Purpose |
| --- | --- |
| `uint32_t darm_api_version(void)` | compiled API version |
| `DarmConfig darm_config_default(void)` | default configuration |
| `DarmState* darm_open(const DarmConfig*)` | create a state |
| `void darm_close(DarmState*)` | destroy a state |
| `uint32_t darm_state_epoch(const DarmState*)` | global epoch counter |

### Modules

| Function | Purpose |
| --- | --- |
| `darm_load_file` | load a `.dbm` from disk |
| `darm_load_source` | compile and load source |
| `darm_load_bytecode` | load bytecode from memory |
| `darm_module_release` | release a module handle |
| `darm_module_name` | module name |
| `darm_module_epoch` | module reload epoch |
| `darm_module_reset` | rerun initialization |
| `darm_get_function` | look up an export |
| `darm_register_module` | register a native module |

### Calls

| Function | Purpose |
| --- | --- |
| `darm_call` | call a function |
| `darm_call_name` | convenience: look up and call by name |
| `darm_last_error` | read the last error |
| `darm_clear_error` | clear the last error |
| `darm_set_error` | set an error from native code |
| `darm_status_name` | human-readable status |

### Values

| Function | Purpose |
| --- | --- |
| constructors | `darm_value_*` |
| `darm_value_tag` | inspect the tag |
| `darm_value_is_*` | tag predicates |
| `darm_value_as_*` | payload accessors |
| `darm_value_release` | release a heap-backed value |
| `darm_array_new` / `darm_array_push` / `darm_array_get` / `darm_array_len` | array values |
| `darm_map_new` / `darm_map_insert` / `darm_map_get` / `darm_map_len` | map values |
| `darm_struct_new` / `darm_struct_set` / `darm_struct_get` | struct values |

### Capabilities

`darm_grant_capability`, `darm_revoke_capability`,
`darm_has_capability`.

### Reload

`darm_reload`, `darm_reload_flags_name`.

## C++ wrapper

The distribution includes a header-only C++17 wrapper, `darm/darm.hpp`, which
provides RAII wrappers for states, modules, functions, and values:

```cpp
#include <darm/darm.hpp>

darm::State state(darm::Config::defaults());
auto module = state.load_file("game.dbm");
auto update = module.function("game_update");
update.call<float>(1.0f / 60.0f);
```

The wrapper is a convenience layer over the same C ABI; it adds no runtime
overhead beyond destructors.

## Embedding checklist

- Set `api_size` and check `darm_api_version`.
- Set memory, step, and call-depth limits before loading untrusted code.
- Register every native module before loading script modules that import it.
- Grant the smallest set of capabilities the script needs.
- Copy any script string you need beyond the next call.
- Handle `DARM_PANIC` and `DARM_CAPABILITY_DENIED` explicitly.
- Re-fetch function handles after hot reload.
- Release modules and values you no longer use, especially in long sessions.
- Keep one state per thread.
