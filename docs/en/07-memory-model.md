# Memory Model

Darm has no garbage collector. Every value has a single owner, destruction is
deterministic, and the compiler proves that references never outlive their
referent. On top of ownership, Darm provides **arena regions** for cheap
per-frame allocation in game loops.

This chapter is normative. The rules here are checked by the compiler and
cannot be bypassed: v0.1 has no `unsafe` blocks and no raw pointers.

## Ownership

Every value has exactly one owner at any time. The owner is a binding, a field,
or an element of a container. When the owner goes out of scope, the value is
destroyed.

```darm
fn greet():
    let name = String::from("Darm")   // `name` owns the string
    println("hello", name)
// `name` is dropped here, releasing the string
```

Ownership moves when a value is:

- assigned to another binding: `let b = a`
- passed by value to a function: `take(a)`
- returned from a function
- inserted into a container
- captured by a `move` closure or sent as a channel message

```darm
let a = String::from("hello")
let b = a          // move: `a` is uninitialized
println(b)
// println(a)      // error[E0382]: use of moved value `a`
```

After a move, the old binding cannot be read, written, borrowed, or dropped
again. Conditional moves are tracked per branch:

```darm
let a = String::from("x")
if condition:
    consume(a)     // moves only on this path
else:
    println(a)     // fine: `a` was not moved on this path
```

### `Copy` and `Clone`

Types that are cheap to duplicate may implement `Copy`. A `Copy` type is copied
implicitly instead of moved:

```darm
#[derive(Clone, Copy)]
pub struct Vec2:
    x: f32
    y: f32

let a = Vec2 { x: 1.0, y: 2.0 }
let b = a       // copy; `a` is still valid
```

Rules for `Copy`:

- All fields must be `Copy`.
- A type with a `Drop` implementation cannot be `Copy`.
- `Copy` types must also implement `Clone`.

Every `Copy` type is `Clone`, but not every `Clone` type is `Copy`. Types that
own heap memory (`String`, `Vec<T>`, `Box<T>`, `Rc<T>`) are `Clone` but not
`Copy`. Cloning is always explicit (`value.clone()`), so allocation is visible
in the source.

### Partial moves

A field of a struct can be moved out individually:

```darm
let pair = (String::from("a"), String::from("b"))
let first = pair.0        // moves field 0
println(pair.1)           // field 1 is still valid
// println(pair.0)        // error[E0382]
```

A partially moved value cannot be used as a whole and cannot be dropped as a
whole until the missing fields are restored.

## Drop

The `Drop` trait runs cleanup when a value is destroyed:

```darm
pub trait Drop:
    fn drop(&mut self)
```

Destruction order:

- Local bindings are dropped in reverse declaration order.
- Struct fields are dropped in declaration order.
- Tuple and array elements are dropped in index order.
- Captured values in a closure are dropped in an unspecified order within the
  closure, but always before the closure's allocation is released.

```darm
let a = Guard::new("a")
let b = Guard::new("b")
// b drops first, then a
```

`Drop` may not panic. A panic inside `drop` aborts the actor immediately and is
not recoverable by `pcall`.

Use `mem::drop(value)` to destroy a value early. Use `mem::replace` and
`mem::take` to move a value out of a `&mut` reference without leaving it
uninitialized.

## Borrowing

A borrow is a temporary reference to a value owned elsewhere.

| Borrow | Syntax | Rules |
| --- | --- | --- |
| Shared | `&T` | any number may exist at once |
| Exclusive | `&mut T` | exactly one, and no shared borrows |

The core rule is **aliasing XOR mutability**: at any point in the program, a
value is either shared by any number of readers or exclusively borrowed by one
writer, never both.

```darm
let mut v = Vec::new()
v.push(1)              // implicit &mut v
let first = &v[0]      // shared borrow
println(first)
v.push(2)              // ok: shared borrow ended
```

Borrows are checked with non-lexical lifetimes: a borrow ends at its last use,
not at the end of the block. This allows the pattern above.

A function can return a borrow of its input:

```darm
pub fn first_word(text: &str) -> &str:
    match text.find(' '):
        Some(i) => &text[0..i]
        None => text
```

The compiler tracks which input the returned borrow comes from.

### Borrow errors

```
error[E0502]: cannot borrow `v` as mutable because it is also borrowed as immutable
  --> src/main.darm:7:5
   |
 5 |     let first = &v[0]
   |                  - immutable borrow occurs here
 7 |     v.push(2)
   |     ^^^^^^^^^ mutable borrow occurs here
 8 |     println(first)
   |             ----- immutable borrow later used here
```

## Lifetimes

A lifetime is the region of code during which a borrow is valid. Most lifetimes
are inferred; explicit annotations are needed when the compiler cannot derive
the relationship.

```darm
pub fn longest<'a>(a: &'a str, b: &'a str) -> &'a str:
    if a.len() >= b.len():
        a
    else:
        b
```

Elision rules:

1. Each elided input lifetime becomes a distinct lifetime parameter.
2. If there is exactly one input lifetime, it is assigned to all elided output
   lifetimes.
3. If one input is `&self` or `&mut self`, its lifetime is assigned to all
   elided output lifetimes.

`'static` means the borrow lasts for the whole program. String literals are
`&'static str`. A type containing `'static` references cannot hold borrows of
short-lived locals.

A struct may hold references, but then it needs a lifetime parameter:

```darm
pub struct Token<'a>:
    text: &'a str
    line: u32
```

A value of type `Token<'a>` cannot outlive the text it points into.

## Arena regions

Borrowing is enough for long-lived values. Game loops also need thousands of
short-lived allocations per frame: collision queries, render lists, temporary
strings. Freeing them one by one is wasteful. Darm provides **regions**, also
called arenas.

### Creating a region

```darm
use region::Region

fn main():
    let mut region = Region::new()
    let position = region.alloc(Vec2 { x: 1.0, y: 2.0 })
    println(position.x)
    region.reset()        // frees everything at once
```

- `Region::alloc<T>(&self, value: T) -> &T` places `value` inside the region
  and returns a reference tied to the region's borrow.
- `Region::alloc_slice<T: Clone>(&self, values: &[T]) -> &[T]` copies a slice
  into the region.
- `Region::alloc_string(&self, text: &str) -> &str` copies text into the region.
- `Region::vec<T>(&self) -> RegionVec<'_, T>` creates a growable vector whose
  storage lives in the region.
- `Region::reset(&mut self)` frees every allocation in the region and reuses
  the backing memory. It requires an exclusive borrow, so the compiler prevents
  resetting while references are alive.
- `Region::with_capacity(bytes)` pre-allocates.
- Dropping the region frees all of its memory.

A region is a bump allocator: allocation is a pointer increment, and reset is a
pointer reset. There is no per-object free and no fragmentation within a
region.

### Lifetime of region values

A reference returned by `alloc` borrows the region:

```darm
let mut region = Region::new()
let a = region.alloc(1)
{
    let b = region.alloc(2)
    println(a + b)
}
region.reset()   // ok: `a` and `b` are no longer used
```

Trying to keep a region reference after `reset` is a borrow error, not a
runtime bug:

```darm
let mut region = Region::new()
let a = region.alloc(1)
region.reset()
println(a)       // error[E0502]: `region` is borrowed
```

### Per-frame pattern

```darm
fn simulate(region: &mut Region):
    region.reset()
    let contacts = region.vec::<Contact>()
    for pair in broad_phase():
        if let Some(contact) = narrow_phase(pair):
            contacts.push(contact)
    resolve(contacts.as_slice())

fn main():
    let mut region = Region::with_capacity(1 << 20)
    loop:
        simulate(&mut region)
        present()
```

The region is reset at the start of each frame. All contacts, strings, and
temporary structures allocated during the frame are freed in one operation at
the start of the next. `RegionVec<'_, T>` and `RegionString` allocate inside a
region and are freed with it. They are not `Send`, because region memory
belongs to one actor's heap.

### Regions and ownership

Region values are still owned values, but their owner is the region. Two
consequences:

- A region reference cannot escape the region's lifetime; the borrow checker
  enforces this.
- A region cannot be moved while it is borrowed. Moving a whole, unborrowed
  region to another actor is allowed only if the region's contents are `Send`;
  in practice regions are actor-local.

Use regions for:

- per-frame scratch data
- parsing passes that build a temporary tree
- batch processing where everything is freed together

Do not use regions for:

- values that outlive the frame
- values whose lifetime is unpredictable
- long-lived caches (they would grow monotonically)

## Heap types

| Type | Ownership | Cost | Use |
| --- | --- | --- | --- |
| `Box<T>` | unique | one allocation | indirection, recursive types |
| `Rc<T>` | shared, single actor | reference count | shared graph in one actor |
| `Arc<T>` | shared, any actor | atomic reference count | shared immutable data across actors |
| `Vec<T>` | unique | growable buffer | sequences |
| `String` | unique | growable UTF-8 | text |
| `Region` | unique | bump allocator | frame scratch |

`Rc<T>` and `Arc<T>` provide shared ownership. Use `Weak<T>` to break cycles:

```darm
pub struct Node:
    value: i32
    parent: Option<Weak<Node>>
    children: Vec<Rc<Node>>
```

`Rc`/`Arc` cycle detection is the programmer's responsibility; a cycle leaks
until the actor ends. Prefer ownership trees or region allocation where
possible.

## Interior mutability

A `&T` normally forbids mutation. Interior mutability types move the check to
runtime or to atomics:

| Type | Thread/actor safety | Check |
| --- | --- | --- |
| `Cell<T>` | not `Sync` | none, `T: Copy` only |
| `RefCell<T>` | not `Sync` | runtime borrow flag, panics on conflict |
| `Mutex<T>` | `Sync` when `T: Send` | blocking lock |
| `RwLock<T>` | `Sync` when `T: Send + Sync` | blocking reader/writer lock |
| `AtomicI32`, `AtomicU64`, `AtomicBool`, … | `Sync` | atomic operations |

Borrow conflicts in `RefCell` panic with `PanicKind::Assertion`. Mutex and
RwLock locks are not poisoned in v0.1; a panic while holding a lock releases
it.

## Stack and heap

| Where | What lives there |
| --- | --- |
| VM value stack | scalars, references, `Copy` structs, handles |
| Actor heap | `String`, `Vec`, `Box`, `Rc`, `Arc`, region blocks |
| Module constant pool | literals, string data, type metadata |

The VM value stack is fixed at state creation and grows into the actor heap only
for call frames. The host sets:

- maximum stack bytes
- maximum heap bytes
- maximum call depth
- maximum actors

Exceeding a limit raises a panic (`OutOfMemory`) or returns
`DARM_OUT_OF_MEMORY` at the host boundary. Allocation failure never corrupts the
VM; the actor unwinds or the call fails cleanly.

## Sending values between actors

Only `Send` values may be sent as messages or moved into a spawned task.
`Rc<T>`, `RefCell<T>`, region-backed values, and references to actor-local data
are not `Send`. `Arc<T>` is `Send` when `T: Send + Sync`.

See [Concurrency and Actors](11-concurrency.md) for the full rules.

## Summary

- One owner per value; moves transfer ownership.
- `Copy` types are copied implicitly; everything else is cloned explicitly.
- Destruction is deterministic and follows declaration order.
- Shared XOR mutable borrowing; lifetimes are inferred with elision rules.
- Regions provide fast bulk allocation and bulk reset for frame data.
- No GC, no `unsafe`, no raw pointers.
- `Send`/`Sync` control what crosses actor boundaries.
