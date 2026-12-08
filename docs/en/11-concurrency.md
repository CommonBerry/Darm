# Concurrency and Actors

Darm provides concurrency through **actors**. An actor is an independent VM
instance with its own heap, stack, and mailbox. Actors communicate only by
sending messages. There is no shared mutable state, no `async`/`await`, and no
data races by construction.

This model is a deliberate choice for games: simulation, rendering, I/O, and
streaming can run in parallel without locks in gameplay code.

## Spawning an actor

```darm
// `rx` comes from `channel::<Command>(...)` in the parent scope.
let handle = spawn move:
    let mut total = 0
    while let Some(command) = rx.recv():
        match command:
            Command::Increment(n) => total += n
            Command::Stop => break
    total
```

- `spawn move:` creates a new actor and runs the block in it.
- The block is a closure: it captures values from the enclosing scope.
- `move` is required; everything the block uses is moved into the actor.
- Captured values must be `Send`.
- The block's final value is the actor's result.
- `spawn` returns an `ActorHandle<T>` where `T` is the block's result type.

The new actor starts immediately and runs concurrently with its parent. Its
execution may be scheduled on another OS thread or on the host's scheduler,
depending on the runtime build.

## Actor handles

```darm
pub struct ActorHandle<T>:
    // opaque

impl<T> ActorHandle<T>:
    pub fn join(self) -> Result<T, Panic>
    pub fn is_finished(&self) -> bool
    pub fn stop(&self)
    pub fn id(&self) -> ActorId
```

| Method | Behavior |
| --- | --- |
| `join` | waits for the actor to finish; returns its value or panic |
| `is_finished` | non-blocking check |
| `stop` | requests cooperative cancellation |
| `id` | stable identifier for diagnostics |

`join` consumes the handle. Calling it twice is a compile error. An actor that
panics closes its mailbox; `join` returns `Err(panic)`.

`stop` sets a cancellation flag. The actor observes it at the next preemption
point (function call, loop back-edge, or blocking receive) and unwinds with
`PanicKind::Cancelled`. Blocking receives return `None` after cancellation.

## Messages and channels

Actors communicate through typed channels:

```darm
let (sender, receiver) = channel::<Command>(64)
```

- `capacity` is the number of buffered messages. `0` means unbounded.
- `Sender<T>` is `Clone` and may be shared with other actors.
- `Receiver<T>` is single-owner; split consumers by giving each actor its own
  channel.
- A message is moved into the channel. `T` must be `Send`.

```darm
pub struct Sender<T: Send>:
    pub fn send(&self, value: T) -> Result<(), SendError<T>>
    pub fn is_closed(&self) -> bool

pub struct Receiver<T: Send>:
    pub fn recv(&self) -> Option<T>
    pub fn try_recv(&self) -> TryRecv<T>
    pub fn len(&self) -> usize
    pub fn is_empty(&self) -> bool
    pub fn is_closed(&self) -> bool

pub enum TryRecv<T>:
    Value(T)
    Empty
    Closed
```

`send` fails when every receiver has been dropped; the error returns the
message so it is not lost. `recv` blocks until a message arrives or every sender
is dropped, in which case it returns `None`.

Channels are the actor mailbox abstraction. The runtime implements them with
bounded queues and does not share values between actors: sending is a move.

## Full example

```darm
use sync::{channel, ActorHandle}

pub enum Command:
    Increment(i64)
    Get(Sender<i64>)
    Stop

fn spawn_counter() -> (Sender<Command>, ActorHandle<i64>):
    let (sender, receiver) = channel::<Command>(64)
    let handle = spawn move:
        let mut total = 0i64
        while let Some(command) = receiver.recv():
            match command:
                Command::Increment(n) => total += n
                Command::Get(reply) =>
                    let _ = reply.send(total)
                Command::Stop => break
        total
    (sender, handle)

fn main() -> Result<(), Box<dyn Error>>:
    let (commands, counter) = spawn_counter()
    commands.send(Command::Increment(2))?
    commands.send(Command::Increment(3))?

    let (reply_sender, reply_receiver) = channel::<i64>(1)
    commands.send(Command::Get(reply_sender))?
    println("total =", reply_receiver.recv().unwrap())

    commands.send(Command::Stop)?
    let final_total = counter.join()?
    println("final =", final_total)
    Ok(())
```

This request/response pattern is common enough that the standard library
provides `sync::Reply<T>`, a one-shot typed reply channel, to avoid allocating
a channel per request.

## What may be sent

A type is `Send` when it can be moved safely between actors:

| Type | `Send` |
| --- | --- |
| Scalars, `bool`, `char` | yes |
| `String`, `str` (owned or `'static`) | yes |
| `Vec<T>`, `Box<T>`, `Option<T>`, `Result<T, E>` | if `T`/`E` are `Send` |
| `struct` / `enum` | if all fields are `Send` |
| `Rc<T>` | no |
| `RefCell<T>` | no |
| `Region`, `RegionVec<T>` | no |
| `Arc<T>` | if `T: Send + Sync` |
| `Sender<T>`, `Receiver<T>`, `ActorHandle<T>` | yes |
| `&T` | only `'static` references to `Sync` data |

Sending a non-`Send` value is a compile error (`E0901`). The rule is
transitive: a struct containing one `Rc` field is not `Send`, even if that field
is private.

## Shared immutable data

Immutable data can be shared with `Arc<T>` when `T: Send + Sync`:

```darm
let level = Arc::new(load_level("level1")?)

let worker = spawn move:
    let level = level.clone()
    compute_navigation(&level)
```

`Arc` cloning is explicit. Mutable sharing requires `Arc<Mutex<T>>` or atomics,
both of which are covered in [Memory Model](07-memory-model.md#interior-mutability).
Prefer message passing; locks inside gameplay code are a common source of
stalls.

## Rarely needed: shared mutable state

```darm
use sync::{Arc, Mutex}

let stats = Arc::new(Mutex::new(Stats::default()))
let reader = stats.clone()
let actor = spawn move:
    loop:
        // update stats
        let mut guard = reader.lock()
        guard.frames += 1
```

Rules:

- `Mutex::lock()` blocks until the lock is available.
- A panic while holding the lock releases it; locks are not poisoned.
- Do not hold a lock across `recv`, `send`, or any call that may block.
- Do not send a `MutexGuard` to another actor; guards are not `Send`.

Atomics are cheaper for counters and flags:

```darm
let counter = Arc::new(AtomicU64::new(0))
counter.fetch_add(1, Ordering::Relaxed)
```

Memory ordering names follow the usual acquire/release/relaxed model.

## Parallel computation

For data parallelism inside one actor's workflow, the standard library offers
scoped helpers that use a worker pool:

```darm
let results = par_map(&entities, |entity| compute_visibility(entity))
```

- `par_map` preserves input order in its output.
- The closure must be `Fn(&T) -> U + Send + Sync`.
- `T: Send + Sync`, `U: Send`.
- The helper blocks until every item is processed.
- It does not create user-visible actors; scheduling is internal.

`par_for` is the same operation without collecting results. Both are
appropriate for CPU-bound batches, not for orchestrating long-lived services.

## No async in v0.1

`async`, `await`, and futures are **Reserved**. The reasons:

- Game loops are frame-driven, not future-driven.
- Actors already express concurrency without a runtime executor.
- Blocking receives are predictable and easy to debug.
- An async runtime would add hidden scheduling and complicate hot reload.

A future edition may add async on top of actors, but v0.1 code should use
channels and `spawn`.

## Interaction with hot reload

Actors are reload boundaries:

- A module reload is applied only between messages, never mid-execution.
- Each actor keeps running the old module version until it reaches a safe point.
- Handle types from the old version are invalidated; use them after reload and
  the call fails with `StaleHandle`.
- State marked `#[persist]` is carried across the reload.

See [Hot Reload](12-hot-reload.md) for the full protocol.

## Patterns

### Worker pool

v0.1 channels have a single consumer. For a fixed worker pool, give each worker
its own channel and distribute jobs round-robin:

```darm
let mut senders: Vec<Sender<Job>> = Vec::new()
let mut workers: Vec<ActorHandle<()>> = Vec::new()

for _ in 0..4:
    let (tx, rx) = channel::<Job>(256)
    senders.push(tx)
    workers.push(spawn move:
        while let Some(job) = rx.recv():
            process(job)
    )

for (index, job) in jobs.into_iter().enumerate():
    senders[index % senders.len()].send(job)?
```

For one-off batches that need no persistent workers, use `par_for` instead.

### Simulation and rendering

Run simulation and rendering as separate actors exchanging immutable frame
snapshots:

```darm
let (snapshots_tx, snapshots_rx) = channel::<FrameSnapshot>(2)
let simulation = spawn move:
    loop:
        let frame = step_world()
        if snapshots_tx.send(frame).is_err():
            break

let renderer = spawn move:
    while let Some(frame) = snapshots_rx.recv():
        draw(frame)
```

A bounded channel provides backpressure: if rendering falls behind, simulation
blocks instead of allocating without limit.

### Request/response

Use `sync::Reply<T>` for a single answer, or a dedicated response channel for
streaming. Always include a cancellation path, or a stuck actor keeps the
requester waiting forever.

## Rules summary

- Actors own their memory; nothing is shared mutably.
- Messages are values; sending moves them.
- `Send` is checked at compile time; `Sync` gates shared references.
- `join` waits; `is_finished` polls; `stop` requests cooperative cancellation.
- No `async`/`await` in v0.1.
- Use `Arc` + `Mutex`/atomics only when message passing is not practical.
- Prefer bounded channels to bound memory use.
