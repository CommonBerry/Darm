# Appendix C: Bytecode Format

This appendix specifies the `.dbm` module container, the value representation at
the ABI boundary, and the instruction set. The format is **versioned** and not
yet frozen: v0.1 documents format version 1, which may change in a minor
release until the language reaches 1.0.

Design goals:

- compact modules for network and disk
- complete validation before execution
- no host-specific values in the container
- deterministic, endian-independent encoding

## Container layout

All integers are little-endian. The file is:

```text
+----------------------------+
| Header (32 bytes)          |
+----------------------------+
| Section table              |
+----------------------------+
| Sections (variable)        |
+----------------------------+
| Checksum (4 bytes)         |
+----------------------------+
```

### Header

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 4 | magic `"DARM"` |
| 4 | 2 | format version (1) |
| 6 | 2 | flags |
| 8 | 4 | section count |
| 12 | 4 | entry function index, `0xFFFFFFFF` if none |
| 16 | 8 | total module size in bytes |
| 24 | 4 | compiler build identifier |
| 28 | 4 | reserved, zero |

Flags:

| Bit | Meaning |
| --- | --- |
| 0 | module has a `main` function |
| 1 | debug information is present |
| 2 | module declares capabilities |
| 3 | module is a library, not an executable |
| 4..15 | reserved, must be zero |

### Section table

Each entry is 16 bytes:

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 1 | section kind |
| 1 | 1 | flags |
| 2 | 2 | reserved |
| 4 | 8 | absolute offset |
| 12 | 4 | size |

Section kinds:

| Kind | Name | Contents |
| --- | --- | --- |
| 1 | Strings | length-prefixed UTF-8 pool |
| 2 | Types | type descriptors |
| 3 | Functions | function prototypes |
| 4 | Code | instruction stream |
| 5 | Globals | module binding descriptors |
| 6 | Exports | host-callable functions |
| 7 | Imports | required modules and symbols |
| 8 | Capabilities | declared capabilities |
| 9 | Debug | source map and local names |
| 10 | Metadata | package name, version, edition |

Sections must appear in ascending kind order. Offsets must be aligned to 8
bytes. Duplicate sections are invalid (`E0801`).

### Checksum

The last four bytes are a CRC-32 of every byte before them. The loader rejects a
mismatch with `E0802`.

## Values

At the ABI boundary a value is 16 bytes:

```c
typedef struct {
    uint64_t tag;
    uint64_t payload;
} DarmValue;
```

The tag encodes the kind; the payload is:

- an immediate (bool, integer) stored directly
- the IEEE 754 bit pattern of a float
- a 64-bit index into a table (constant pool, type table, function table)
- a host pointer for `HOST_HANDLE` values, owned by the host

Immutable aggregates (strings, arrays, maps) reference actor-heap allocations.
The VM may use a more compact internal representation; only this boundary
representation is stable.

## Types

A type descriptor is:

| Field | Size | Meaning |
| --- | --- | --- |
| kind | 1 | primitive, struct, enum, tuple, array, slice, reference, function, trait |
| flags | 1 | `Copy`, `Send`, `Sync`, `repr(C)` |
| name | 2 | string index |
| size | 4 | byte size, `0` if unsized |
| align | 2 | alignment |
| field count | 2 | fields or variants |
| fields | 8 × N | each: name string index, type index, offset |

Type indices are local to the module. Cross-module types are imported by
fingerprint (name, shape, field types) and unified at load time.

## Functions

A function prototype:

| Field | Size | Meaning |
| --- | --- | --- |
| name | 2 | string index |
| flags | 2 | export, test, comptime, persist |
| param count | 2 | number of parameters |
| param types | 2 × N | type indices |
| return type | 2 | type index |
| register count | 2 | maximum registers in a frame |
| code offset | 4 | offset into the Code section |
| code length | 4 | byte length |
| local count | 2 | number of named locals |
| locals | 4 × N | name string index, type index |

## Instructions

Instructions are variable length:

- 1 byte opcode
- 0–3 operands, encoded as `u8`, `u16`, or `u32` little-endian, depending on
  the opcode

Jump targets are signed 32-bit offsets relative to the next instruction.

### Opcodes

| Opcode | Mnemonic | Operands | Effect |
| --- | --- | --- | --- |
| 0x00 | `NOP` | — | do nothing |
| 0x01 | `CONST` | `r8, k16` | `r = constants[k]` |
| 0x02 | `CONST_NULL` | `r8` | `r = null` |
| 0x03 | `CONST_TRUE` | `r8` | `r = true` |
| 0x04 | `CONST_FALSE` | `r8` | `r = false` |
| 0x10 | `LOAD_LOCAL` | `r8, l16` | `r = local[l]` |
| 0x11 | `STORE_LOCAL` | `l16, r8` | `local[l] = r` |
| 0x12 | `LOAD_UPVALUE` | `r8, u16` | `r = upvalue[u]` |
| 0x13 | `STORE_UPVALUE` | `u16, r8` | `upvalue[u] = r` |
| 0x14 | `LOAD_GLOBAL` | `r8, g16` | `r = global[g]` |
| 0x15 | `STORE_GLOBAL` | `g16, r8` | `global[g] = r` |
| 0x20 | `ADD` | `d8, a8, b8` | `d = a + b` |
| 0x21 | `SUB` | `d8, a8, b8` | `d = a - b` |
| 0x22 | `MUL` | `d8, a8, b8` | `d = a * b` |
| 0x23 | `DIV` | `d8, a8, b8` | `d = a / b` |
| 0x24 | `REM` | `d8, a8, b8` | `d = a % b` |
| 0x25 | `NEG` | `d8, a8` | `d = -a` |
| 0x26 | `NOT` | `d8, a8` | `d = !a` (logical or bitwise) |
| 0x30 | `BIT_AND` | `d8, a8, b8` | `d = a & b` |
| 0x31 | `BIT_OR` | `d8, a8, b8` | `d = a \| b` |
| 0x32 | `BIT_XOR` | `d8, a8, b8` | `d = a ^ b` |
| 0x33 | `SHL` | `d8, a8, b8` | `d = a << b` |
| 0x34 | `SHR` | `d8, a8, b8` | `d = a >> b` |
| 0x40 | `EQ` | `d8, a8, b8` | `d = a == b` |
| 0x41 | `NE` | `d8, a8, b8` | `d = a != b` |
| 0x42 | `LT` | `d8, a8, b8` | `d = a < b` |
| 0x43 | `LE` | `d8, a8, b8` | `d = a <= b` |
| 0x44 | `GT` | `d8, a8, b8` | `d = a > b` |
| 0x45 | `GE` | `d8, a8, b8` | `d = a >= b` |
| 0x50 | `JUMP` | `j32` | `ip += j` |
| 0x51 | `JUMP_IF_FALSE` | `r8, j32` | jump when `r` is false |
| 0x52 | `JUMP_IF_TRUE` | `r8, j32` | jump when `r` is true |
| 0x53 | `JUMP_IF_NULL` | `r8, j32` | jump when `r` is null |
| 0x60 | `CALL` | `d8, f16, argc8` | call function |
| 0x61 | `CALL_METHOD` | `d8, name16, argc8` | dynamic method call |
| 0x62 | `CALL_NATIVE` | `d8, n16, argc8` | call registered native function |
| 0x63 | `CALL_VALUE` | `d8, r8, argc8` | call a function value |
| 0x64 | `RETURN` | `r8` | return from function |
| 0x65 | `TAIL_CALL` | `r8, argc8` | replace the current frame |
| 0x70 | `MAKE_TUPLE` | `d8, base8, n8` | build tuple from registers |
| 0x71 | `MAKE_ARRAY` | `d8, base8, n8` | build array |
| 0x72 | `MAKE_STRUCT` | `d8, t16, base8, n8` | build struct |
| 0x73 | `MAKE_ENUM` | `d8, t16, v16, base8, n8` | build enum variant |
| 0x74 | `GET_FIELD` | `d8, o8, f16` | field access |
| 0x75 | `SET_FIELD` | `o8, f16, r8` | field assignment |
| 0x76 | `INDEX_GET` | `d8, o8, i8` | index access |
| 0x77 | `INDEX_SET` | `o8, i8, r8` | index assignment |
| 0x78 | `GET_TAG` | `d8, o8` | enum variant tag |
| 0x80 | `MAKE_CLOSURE` | `d8, f16, n8` | capture upvalues |
| 0x81 | `CLOSE_UPVALUE` | `u16` | close captured variable |
| 0x90 | `ITER_NEW` | `d8, r8` | create iterator |
| 0x91 | `ITER_NEXT` | `d8, i8, j32` | jump when exhausted |
| 0xA0 | `SPAWN` | `d8, f16` | create actor |
| 0xA1 | `SEND` | `d8, r8, v8` | send message |
| 0xA2 | `RECV` | `d8, r8, j32` | receive or jump on close |
| 0xB0 | `PANIC` | `r8` | raise a panic |
| 0xB1 | `PCALL_BEGIN` | `j32` | install a panic handler |
| 0xB2 | `PCALL_END` | `r8` | remove handler; `r` is result |
| 0xC0 | `CAST` | `d8, r8, t16` | checked numeric cast |
| 0xC1 | `TYPE_CHECK` | `d8, r8, t16` | type test for trait objects |
| 0xF0 | `BREAKPOINT` | — | debugger trap |
| 0xFF | `HALT` | — | stop the module |

The final opcode set is **Experimental**. The mnemonic names are stable; operand
encodings may be compacted before 1.0.

## Verification

The verifier runs before execution and checks:

1. Every section is within the file and aligned.
2. Type and string indices are in range.
3. Jump targets point to instruction boundaries inside the function.
4. Register operands are below the frame's register count.
5. Calls match the declared arity of the callee.
6. `PCALL_BEGIN`/`PCALL_END` are balanced along every path.
7. The function ends with `RETURN` or `HALT` on every reachable path, or is
   marked divergent.
8. Capability declarations reference known names.
9. Imports resolve to loaded modules with matching fingerprints.

A verifier failure rejects the module. The host receives `E0803` with the
section and offset.

## Debug information

The Debug section contains:

- source file name
- a table of `(code offset, line, column)` entries
- local variable names and scopes
- function names for stack traces

Debug information is optional. It is stripped in `--release` unless
`debug-info = true` is set in the profile. Runtime errors fall back to code
offsets when no debug info is present.

## Versioning

- The format version is the pair `(major, minor)` in the header.
- A loader accepts the same major version and a minor version less than or equal
  to its own.
- Adding an opcode increments the minor version.
- Changing operand encodings or section layouts increments the major version.
- Modules built for an incompatible version are rejected with `E0209`.
- The checksum covers the entire file except the checksum itself.

The container is not intended as a portable object format for linking by
external tools. Treat `.dbm` as an opaque artifact produced by the Darm compiler
for the Darm runtime.

## Example disassembly

```text
module hello (format 1, epoch 0)
capabilities: none
imports: none

string[0] = "Hello, Darm!"

fn main() -> () registers=2
  locals: none
  0000  CONST_R r0, str[0]
  0003  CALL_NATIVE r0, #println, 1
  0006  RETURN r0
```

Instruction `CONST_R` is a compact form of `CONST` that encodes a register and a
constant index in one 32-bit word. Compact forms are an implementation detail of
the compiler and are documented with the opcode table when they stabilize.
