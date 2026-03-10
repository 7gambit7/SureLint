# verihogg

A static linter for SystemVerilog that performs semantic checks on elaborated designs using [Surelog](https://github.com/chipsalliance/Surelog) and [UHDM](https://github.com/chipsalliance/UHDM).

## Building

**Dependencies:**

- CMake 3.16+
- GCC/Clang with C++17
- Surelog + UHDM installed (default: `/usr/local`)
- antlr4-runtime, capnp, kj, zlib

**Build:**

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

If Surelog is installed to a custom path:

```bash
cmake -DSURELOG_DIR=/path/to/surelog ..
```

## Usage

```bash
./semantic_lint -parse 
```

The tool exits with code `0` if no violations are found, `2` if violations are found.

## Rules

### `INCOMPLETE_ASSIGNMENT_PATTERN`

Detects named struct assignment patterns where one or more struct members are not explicitly assigned and no `default` key is provided.

```systemverilog
typedef struct packed {
    logic [7:0] a;
    logic [7:0] b;
    logic [7:0] c;
} my_struct_t;

my_struct_t s = '{a: 8'h01, b: 8'h02};  // warning: missing member 'c'
```

**No warning** when `default` is present:

```systemverilog
my_struct_t s = '{a: 8'h01, default: 8'h00};  // OK
```

---

### `ASSIGNMENT_PATTERN_VALUES`

Detects positional assignment patterns where the number of provided values does not match the number of members in the target type (struct, array, packed array).

```systemverilog
typedef struct packed {
    logic [7:0] a;
    logic [7:0] b;
    logic [7:0] c;
} my_struct_t;

my_struct_t s = '{8'h01, 8'h02};  // warning: expecting 3 value(s), found 2
```