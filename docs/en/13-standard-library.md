# Standard Library

The Darm standard library is split into a small prelude and a set of modules.
Everything in this chapter ships with the compiler and is available without a
dependency. Anything platform-specific (window, audio, GPU, input) is provided
by the host as native modules or by extension packages.

Conventions used in signatures:

- `T`, `U`, `K`, `V` are generic parameters.
- `impl Trait` denotes an opaque closure or iterator type.
- Methods on `str` are also available on `String` through deref.
- `?` marks a function that returns `Result`; the error type is listed.

## Prelude

The prelude is imported into every module automatically:

| Item | Kind |
| --- | --- |
| `Option`, `Some`, `None` | enum and variants |
| `Result`, `Ok`, `Err` | enum and variants |
| `Vec`, `Map`, `Set`, `String` | collections and text |
| `Box`, `Rc`, `Arc` | heap and sharing |
| `panic` | never-returning function |
| `assert`, `assert_eq`, `assert_ne` | test/assertion helpers |
| `print`, `println`, `eprint`, `eprintln`, `format` | output intrinsics |
| `Clone`, `Copy`, `Debug`, `Display`, `PartialEq`, `Eq` | core traits |
| `Iterator`, `IntoIterator` | iteration |
| `Ordering` | comparison result |
| `Send`, `Sync`, `Sized` | marker traits |
| `size_of`, `align_of`, `type_name` | comptime reflection |

Everything else must be imported with `use`, for example
`use collections::BTreeMap`.

## `core`

### Traits

| Trait | Purpose |
| --- | --- |
| `Clone` | explicit duplication |
| `Copy` | implicit bitwise duplication |
| `Debug` | developer-facing formatting |
| `Display` | user-facing formatting |
| `PartialEq`, `Eq` | equality |
| `PartialOrd`, `Ord` | ordering |
| `Hash` | hashing for maps and sets |
| `Default` | a default value |
| `Drop` | destruction hook |
| `From<T>`, `Into<T>` | infallible conversion |
| `TryFrom<T>`, `TryInto<T>` | fallible conversion |
| `Iterator` | sequence protocol |
| `IntoIterator` | `for` loop protocol |
| `Fn`, `FnMut`, `FnOnce` | callable closures |
| `Error` | reportable error |
| `Send`, `Sync` | actor/thread safety |
| `Sized` | compile-time known size |

### `core::mem`

| Function | Signature |
| --- | --- |
| `size_of` | `fn size_of<T>() -> usize` (comptime) |
| `align_of` | `fn align_of<T>() -> usize` (comptime) |
| `drop` | `fn drop<T>(value: T)` |
| `replace` | `fn replace<T>(slot: &mut T, value: T) -> T` |
| `take` | `fn take<T: Default>(slot: &mut T) -> T` |
| `swap` | `fn swap<T>(a: &mut T, b: &mut T)` |

### `core::cmp`

```darm
pub enum Ordering:
    Less
    Equal
    Greater
```

`Ord::cmp(&self, other: &Self) -> Ordering`. `Ordering` provides `reverse()`,
`then`, `is_lt`, `is_eq`, `is_gt`.

### `core::convert`

- `From::from(value) -> Self`
- `Into::into(self) -> T`
- `TryFrom::try_from(value) -> Result<Self, Self::Error>`
- `TryInto::try_into(self) -> Result<T, Self::Error>`

Blanket implementations mirror Rust: `Into` is derived from `From`, and
`TryInto` from `TryFrom`.

### `core::fmt`

- `format(template: str, args...) -> String` (intrinsic)
- `debug(value: &T) -> DebugValue` where `DebugValue: Display`
- `write(writer: &mut impl Writer, args...) -> Result<(), FormatError>`

`println` and friends use `Display` for every argument. Use
`println(debug(value))` to print a struct that only implements `Debug`.

### `core::num`

Numeric traits and helpers:

| Item | Meaning |
| --- | --- |
| `Zero::zero()` | additive identity |
| `One::one()` | multiplicative identity |
| `Num` | basic arithmetic |
| `Signed` | `abs`, `signum` |
| `PrimInt` | bit operations |
| `Bounded` | `MIN`, `MAX` |
| `checked_add`, `checked_sub`, `checked_mul`, `checked_div` | `Option<T>` |
| `wrapping_add`, `wrapping_sub`, `wrapping_mul` | wrap on overflow |
| `saturating_add`, `saturating_sub`, `saturating_mul` | clamp on overflow |

### `core::hash`

`Hash` and `Hasher`. `Map` and `Set` use a randomized hasher by default to
resist collision attacks. Iteration order is unspecified; use `BTreeMap` when
order matters.

## `string`

### `String`

```darm
impl String:
    pub fn new() -> String
    pub fn with_capacity(capacity: usize) -> String
    pub fn from(value: &str) -> String
    pub fn len(&self) -> usize
    pub fn is_empty(&self) -> bool
    pub fn push(&mut self, ch: char)
    pub fn push_str(&mut self, text: &str)
    pub fn clear(&mut self)
    pub fn capacity(&self) -> usize
    pub fn reserve(&mut self, additional: usize)
    pub fn truncate(&mut self, new_len: usize)
    pub fn as_str(&self) -> &str
    pub fn into_bytes(self) -> Vec<u8>
```

`String` derefs to `str`, so all `str` methods are callable on a `String`.

### `str`

| Method | Result |
| --- | --- |
| `len()` | byte length |
| `chars()` | iterator over `char` |
| `bytes()` | iterator over `u8` |
| `is_empty()` | `bool` |
| `contains(pattern)` | `bool` |
| `starts_with(prefix)` / `ends_with(suffix)` | `bool` |
| `find(pattern)` | `Option<usize>` |
| `rfind(pattern)` | `Option<usize>` |
| `split(sep)` | iterator |
| `split_whitespace()` | iterator |
| `lines()` | iterator |
| `trim()` / `trim_start()` / `trim_end()` | `&str` |
| `to_lowercase()` / `to_uppercase()` | `String` |
| `replace(from, to)` | `String` |
| `repeat(n)` | `String` |
| `parse::<T>()` | `Result<T, ParseError>` |
| `to_string()` | `String` |
| `as_bytes()` | `&[u8]` |

All string indexing is by byte range and must fall on UTF-8 boundaries;
`s[0..2]` panics if the range splits a scalar value. Use `char_indices()` for
character-safe traversal.

## `collections`

### `Vec<T>`

```darm
impl<T> Vec<T>:
    pub fn new() -> Vec<T>
    pub fn with_capacity(capacity: usize) -> Vec<T>
    pub fn from(array: [T; N]) -> Vec<T>
    pub fn len(&self) -> usize
    pub fn is_empty(&self) -> bool
    pub fn push(&mut self, value: T)
    pub fn pop(&mut self) -> Option<T>
    pub fn insert(&mut self, index: usize, value: T)
    pub fn remove(&mut self, index: usize) -> T
    pub fn clear(&mut self)
    pub fn truncate(&mut self, len: usize)
    pub fn get(&self, index: usize) -> Option<&T>
    pub fn get_mut(&mut self, index: usize) -> Option<&mut T>
    pub fn first(&self) -> Option<&T>
    pub fn last(&self) -> Option<&T>
    pub fn iter(&self) -> Iter<'_, T>
    pub fn iter_mut(&mut self) -> IterMut<'_, T>
    pub fn sort(&mut self) where T: Ord
    pub fn sort_by(&mut self, cmp: impl Fn(&T, &T) -> Ordering)
    pub fn retain(&mut self, keep: impl Fn(&T) -> bool)
    pub fn resize(&mut self, len: usize, value: T) where T: Clone
    pub fn as_slice(&self) -> &[T]
    pub fn as_mut_slice(&mut self) -> &mut [T]
    pub fn into_iter(self) -> IntoIter<T>
```

Indexing (`v[i]`) panics out of bounds. Prefer `get` for untrusted indices.

### `Map<K, V>`

A hash map. `K: Eq + Hash`.

| Method | Result |
| --- | --- |
| `new()` / `with_capacity(n)` | empty map |
| `insert(k, v)` | previous `Option<V>` |
| `get(&k)` | `Option<&V>` |
| `get_mut(&k)` | `Option<&mut V>` |
| `remove(&k)` | `Option<V>` |
| `contains_key(&k)` | `bool` |
| `entry(k)` | `Entry` API |
| `len()` / `is_empty()` / `clear()` | size operations |
| `keys()` / `values()` / `iter()` / `iter_mut()` | iteration |
| `extend(iter)` | bulk insert |

`Entry` supports `or_insert`, `or_insert_with`, and `and_modify`.

Iteration order is unspecified and may change when the map grows. Use
`BTreeMap` for deterministic ordering.

### Other collections

| Type | Behavior |
| --- | --- |
| `Set<T>` | hash set, `K: Eq + Hash` |
| `BTreeMap<K, V>` | ordered map, `K: Ord`, deterministic iteration |
| `BTreeSet<T>` | ordered set |
| `Deque<T>` | double-ended queue with `push_front`/`push_back` |
| `BinaryHeap<T>` | max-heap, `T: Ord` |
| `RegionVec<T>`, `RegionString` | region-allocated, not `Send` |

## `math`

Scalar math is available on `f32` and `f64`:

| Function | Meaning |
| --- | --- |
| `abs`, `signum` | absolute value, sign |
| `sqrt`, `cbrt` | roots |
| `powi(n)`, `powf(x)` | powers |
| `sin`, `cos`, `tan` | trigonometry |
| `asin`, `acos`, `atan`, `atan2(y, x)` | inverse trigonometry |
| `exp`, `ln`, `log2`, `log10` | exponentials and logs |
| `floor`, `ceil`, `round`, `trunc`, `fract` | rounding |
| `min`, `max`, `clamp(low, high)` | bounds |
| `lerp(to, t)` | linear interpolation |
| `is_nan`, `is_finite`, `is_infinite` | classification |
| `to_radians`, `to_degrees` | angle conversion |

Constants: `PI`, `TAU`, `E`, `EPSILON`, `INFINITY`, `NEG_INFINITY`, `NAN`.

`math` also provides `clamp`, `lerp`, `smoothstep`, `sign`, `gcd`, `lcm`, and
integer `abs`/`pow`, plus `random` re-exports.

## `iter`

```darm
pub trait Iterator:
    type Item
    fn next(&mut self) -> Option<Self::Item>
```

Adapters (all lazy):

| Adapter | Result |
| --- | --- |
| `map(f)` | one value per item |
| `filter(pred)` | keep matching items |
| `filter_map(f)` | keep and transform `Some` values |
| `enumerate()` | `(index, item)` |
| `zip(other)` | pairs from two iterators |
| `take(n)` / `skip(n)` | prefix/suffix |
| `take_while(pred)` / `skip_while(pred)` | conditional prefix/suffix |
| `chain(other)` | concatenation |
| `rev()` | reverse, when double-ended |
| `peekable()` | one-item lookahead |
| `flat_map(f)` | flatten nested iterables |
| `step_by(n)` | every nth item |
| `inspect(f)` | side effect per item |

Consumers:

| Consumer | Result |
| --- | --- |
| `collect::<C>()` | builds `Vec`, `String`, `Map`, or `Set` |
| `fold(init, f)` | accumulator |
| `reduce(f)` | `Option<T>` |
| `count()` | number of items |
| `sum()` / `product()` | numeric aggregate |
| `any(pred)` / `all(pred)` | `bool` |
| `find(pred)` | `Option<T>` |
| `position(pred)` | `Option<usize>` |
| `min()` / `max()` / `min_by` / `max_by` | extreme values |
| `for_each(f)` | side effects |

Ranges implement `Iterator`: `a..b` (exclusive) and `a..=b` (inclusive).

## `time`

```darm
pub struct Duration:
    pub fn from_secs(secs: u64) -> Duration
    pub fn from_millis(ms: u64) -> Duration
    pub fn from_micros(us: u64) -> Duration
    pub fn as_secs(&self) -> u64
    pub fn as_secs_f64(&self) -> f64
    pub fn as_millis(&self) -> u128
    pub fn checked_add(self, other: Duration) -> Option<Duration>
    pub fn saturating_sub(self, other: Duration) -> Duration

pub struct Instant:
    pub fn now() -> Instant
    pub fn elapsed(&self) -> Duration
```

`Instant::now` and sleeping require the `time` capability. In deterministic
mode the host provides a virtual clock.

## `io`

Traits:

```darm
pub trait Reader:
    fn read(&mut self, buffer: &mut [u8]) -> Result<usize, IoError>
    fn read_to_string(&mut self, out: &mut String) -> Result<usize, IoError>

pub trait Writer:
    fn write(&mut self, buffer: &[u8]) -> Result<usize, IoError>
    fn flush(&mut self) -> Result<(), IoError>
```

Concrete types:

| Type | Purpose |
| --- | --- |
| `File` | open, create, read, write |
| `BufReader<R>` | buffered reads |
| `BufWriter<W>` | buffered writes |
| `Stdin`, `Stdout`, `Stderr` | standard streams |

`io::fs` functions:

| Function | Result |
| --- | --- |
| `read_to_string(path)` | `Result<String, IoError>` |
| `read(path)` | `Result<Vec<u8>, IoError>` |
| `write(path, bytes)` | `Result<(), IoError>` |
| `append(path, bytes)` | `Result<(), IoError>` |
| `exists(path)` | `bool` |
| `remove_file(path)` | `Result<(), IoError>` |
| `create_dir_all(path)` | `Result<(), IoError>` |
| `read_dir(path)` | `Result<Vec<DirEntry>, IoError>` |

File access requires the `fs.read` and `fs.write` capabilities. Paths are
resolved inside the roots granted by the host; traversal outside a granted root
fails with `CapabilityDenied`.

## `sync`

| Item | Purpose |
| --- | --- |
| `channel::<T>(capacity)` | `(Sender<T>, Receiver<T>)` |
| `Sender<T>`, `Receiver<T>` | typed channels |
| `SendError<T>` | send failed; contains the message |
| `TryRecv<T>` | `Value`, `Empty`, or `Closed` |
| `ActorHandle<T>` | `join`, `is_finished`, `stop`, `id` |
| `Reply<T>` | one-shot request/response channel |
| `Mutex<T>`, `RwLock<T>` | shared locks |
| `Arc<T>`, `Weak<T>` | atomic reference counting |
| `AtomicBool`, `AtomicI32`, `AtomicI64`, `AtomicU32`, `AtomicU64`, `AtomicUsize` | atomics |
| `par_map`, `par_for` | data-parallel helpers |

See [Concurrency and Actors](11-concurrency.md).

## `region`

```darm
pub struct Region:
    pub fn new() -> Region
    pub fn with_capacity(bytes: usize) -> Region
    pub fn alloc<T>(&self, value: T) -> &T
    pub fn alloc_slice<T: Clone>(&self, values: &[T]) -> &[T]
    pub fn alloc_string(&self, text: &str) -> &str
    pub fn vec<T>(&self) -> RegionVec<'_, T>
    pub fn used(&self) -> usize
    pub fn reset(&mut self)

pub struct RegionVec<'r, T>:
    pub fn new(region: &'r Region) -> RegionVec<'r, T>
    pub fn push(&mut self, value: T)
    pub fn clear(&mut self)
    pub fn len(&self) -> usize
    pub fn as_slice(&self) -> &[T]
```

Region-backed values are freed by `reset` or when the region is dropped. They
are not `Send`.

## `random`

```darm
pub struct Rng:
    pub fn seeded(seed: u64) -> Rng
    pub fn from_entropy() -> Rng        // requires the `random` capability
    pub fn next_u32(&mut self) -> u32
    pub fn next_u64(&mut self) -> u64
    pub fn next_f32(&mut self) -> f32
    pub fn next_f64(&mut self) -> f64
    pub fn range_i64(&mut self, low: i64, high: i64) -> i64
    pub fn range_f64(&mut self, low: f64, high: f64) -> f64
    pub fn shuffle<T>(&mut self, items: &mut [T])
    pub fn pick<'a, T>(&mut self, items: &'a [T]) -> Option<&'a T>
```

`Rng::seeded` is deterministic across platforms and is recommended for
simulation and replay. `from_entropy` requires a capability grant.

## `log`

```darm
pub enum Level:
    Error
    Warn
    Info
    Debug
    Trace

pub fn error(message: str)
pub fn warn(message: str)
pub fn info(message: str)
pub fn debug(message: str)
pub fn trace(message: str)
```

Logging is delivered to the host's `DarmLogFn` callback. The host sets the
minimum level. Log calls never fail and never panic.

## `test`

Available only in the test profile:

| Function | Meaning |
| --- | --- |
| `assert(cond, message)` | panic if false |
| `assert_eq(a, b)` | panic with both values if unequal |
| `assert_ne(a, b)` | panic if equal |
| `should_panic` | attribute, not a function |

See [Metaprogramming](09-metaprogramming.md#testing-support).

## `ffi`

Types used when the host passes opaque handles:

| Type | Purpose |
| --- | --- |
| `HostHandle` | opaque host pointer, not dereferenceable in script |
| `HostValue` | untyped value received from a native function |
| `NativeModule` | description of a registered native module |

Scripts cannot create raw pointers or call arbitrary native symbols. All host
access goes through registered functions.

## Extension packages

The following packages are maintained with Darm but are not part of the core
standard library:

| Package | Contents |
| --- | --- |
| `darm-math` | `Vec2`, `Vec3`, `Vec4`, `Mat3`, `Mat4`, `Quat`, `Transform`, `Rect`, `Aabb`, `Ray`, geometry helpers |
| `darm-json` | JSON parsing and serialization |
| `darm-gfx` | handle-based draw lists; host-backed |
| `darm-input` | keyboard, mouse, gamepad events; host-backed |
| `darm-audio` | sound handles and playback; host-backed |
| `darm-scene` | entity/component helpers built on `darm-math` |
| `darm-testkit` | assertions, fixtures, and deterministic clocks |

Host-backed packages expose handles and capability-gated functions. They follow
the same module layout and versioning rules as any other package.

## Stability

| Area | Stability |
| --- | --- |
| Prelude, `core`, `collections`, `string`, `math`, `iter` | Stable |
| `region`, `sync`, `io`, `time`, `random`, `log` | Stable |
| `par_map` / `par_for`, `Reply` | Experimental |
| `test`, `ffi` | Stable for their documented profiles |
| Extension packages | Follow the package's own semver |
