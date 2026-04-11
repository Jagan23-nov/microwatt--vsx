# VSX Instructions for Microwatt

This repository is a fork of the [Microwatt](https://github.com/antonblanchard/microwatt) open-source POWER ISA soft processor, extended with custom VSX-style instructions using Power ISA primary opcode 60 (the standard VSX opcode space).

---

## What Was Added

Four new VSX-style instructions that operate on 64-bit integer registers, treating each register as 8 packed bytes:

| Instruction | Opcode | Secondary | Correct `.long` | Operation |
|---|---|---|---|---|
| `vsx_vaddubm` | 60 | 0 | `0xF0A32000` | Add bytes modulo (byte-wise wrap) |
| `vsx_vsububm` | 60 | 1 | `0xF0A32001` | Subtract bytes modulo (byte-wise wrap) |
| `vsx_vand`    | 60 | 2 | `0xF0A32002` | Bitwise AND of two registers |
| `vsx_vor`     | 60 | 3 | `0xF0A32003` | Bitwise OR of two registers |

> **Note**: The secondary opcode XO is placed in bits [1:0] of the instruction word.
> XO=1 → `...0001`, XO=2 → `...0010`, XO=3 → `...0011`.

---

## Files Changed

| File | What Changed |
|---|---|
| `decode_types.vhdl` | Added `OP_VSX` operation type and `INSN_vsx_*` instruction identifiers |
| `predecode.vhdl` | Added opcode 60 lookup entries mapping to the new `INSN_vsx_*` identifiers |
| `decode1.vhdl` | Added decode ROM entries routing VSX instructions to the ALU with `OP_VSX` |
| `decode2.vhdl` | Added `OP_VSX => "110"` to the result mux select table |
| `execute1.vhdl` | Added `vsx_result` signal, instantiated `vsx_unit`, added mux slot `"110"`, added `when OP_VSX` case |
| `Makefile` | Added `vsx_unit.vhdl` to the VHDL source list |
| `vsx_unit.vhdl` | **New file** — combinational execution unit implementing the four VSX operations |

---

## New File: `vsx_unit.vhdl`

```vhdl
entity vsx_unit is
    port (
        ra     : in  std_ulogic_vector(63 downto 0);
        rb     : in  std_ulogic_vector(63 downto 0);
        insn   : in  std_ulogic_vector(31 downto 0);
        result : out std_ulogic_vector(63 downto 0)
    );
end entity vsx_unit;
```

The unit dispatches on `insn(1 downto 0)` (bits [1:0] of the instruction word) to select the operation.

---

## How the Pipeline Was Extended

```
Instruction word
      |
      v
 predecode.vhdl        -- opcode 60 + XO bits → INSN_vsx_*
      |
      v
 decode1.vhdl          -- INSN_vsx_* → OP_VSX, source RA, RB, dest RT
      |
      v
 decode2.vhdl          -- OP_VSX → result_sel = "110"
      |
      v
 execute1.vhdl         -- vsx_unit instantiated, result on slot "110" of mux
      |
      v
 register_file         -- result written back to RT
```

---

## How to Build

### Requirements

- GHDL (tested with GHDL/LLVM)
- `powerpc64le-linux-gnu-gcc` cross compiler
- GNU Make

### Build the simulator

```bash
git clone https://github.com/Jagan23-nov/microwatt-vsx
cd microwatt-vsx
make
```

A successful build produces `core_tb` with no errors.

### Build and run the VSX test

```bash
cd tests/vsx
rm -f vsx.o vsx.bin vsx.elf vsx.hex
make
cp vsx.bin ../../main_ram.bin
cd ../..
./core_tb > console_out.txt 2>debug_out.txt
grep -a "PASS\|FAIL\|===" debug_out.txt
```

### Verified output — ALL TESTS PASSED

```
=== VSX Unit Tests ===
Test vaddubm: PASS
Test vsububm: PASS
Test vand   : PASS
Test vor    : PASS
=== Summary ===
ALL TESTS PASSED
```

### What each result confirms

| Output | Meaning |
|---|---|
| `Test vaddubm: PASS` | `0x0102030405060708 + 0x0807060504030201 = 0x0909090909090909` |
| `Test vsububm: PASS` | `0x0A0A0A0A0A0A0A0A - 0x0101010101010101 = 0x0909090909090909` |
| `Test vand: PASS`    | `0xFF00FF00FF00FF00 AND 0xF0F0F0F0F0F0F0F0 = 0xF000F000F000F000` |
| `Test vor: PASS`     | `0xFF00FF00FF00FF00 OR 0x00FF00FF00FF00FF = 0xFFFFFFFFFFFFFFFF` |

---

## Using the Instructions in C

Since GCC does not natively support these custom opcodes, use inline assembly with hardcoded `.long` values.
The opcode is constructed as: `(60<<26) | (RT<<21) | (RA<<16) | (RB<<11) | XO`

```c
/* RT=r5, RA=r3, RB=r4 */
#define vsx_vaddubm(result, a, b)                     \
    do {                                               \
        register uint64_t _a __asm__("r3") = (a);     \
        register uint64_t _b __asm__("r4") = (b);     \
        register uint64_t _r __asm__("r5");            \
        __asm__ volatile(".long 0xF0A32000\n\t"        \
            : "=r"(_r) : "r"(_a), "r"(_b));           \
        (result) = _r;                                 \
    } while(0)

#define vsx_vsububm(result, a, b)                     \
    do {                                               \
        register uint64_t _a __asm__("r3") = (a);     \
        register uint64_t _b __asm__("r4") = (b);     \
        register uint64_t _r __asm__("r5");            \
        __asm__ volatile(".long 0xF0A32001\n\t"        \
            : "=r"(_r) : "r"(_a), "r"(_b));           \
        (result) = _r;                                 \
    } while(0)

#define vsx_vand(result, a, b)                        \
    do {                                               \
        register uint64_t _a __asm__("r3") = (a);     \
        register uint64_t _b __asm__("r4") = (b);     \
        register uint64_t _r __asm__("r5");            \
        __asm__ volatile(".long 0xF0A32002\n\t"        \
            : "=r"(_r) : "r"(_a), "r"(_b));           \
        (result) = _r;                                 \
    } while(0)

#define vsx_vor(result, a, b)                         \
    do {                                               \
        register uint64_t _a __asm__("r3") = (a);     \
        register uint64_t _b __asm__("r4") = (b);     \
        register uint64_t _r __asm__("r5");            \
        __asm__ volatile(".long 0xF0A32003\n\t"        \
            : "=r"(_r) : "r"(_a), "r"(_b));           \
        (result) = _r;                                 \
    } while(0)
```

---

## Instruction Encoding

All four instructions use primary opcode 60 (`0b111100`) and differ only in bits `[1:0]`:

```
Bits:  0     5   6    10  11   15  16   20  21        31
      [ PO=60 ][ RT  ][  RA  ][  RB  ][  XO + sel  ]
```

| `insn[1:0]` | Instruction | Opcode (RT=r5, RA=r3, RB=r4) |
|---|---|---|
| `00` | `vsx_vaddubm` | `0xF0A32000` |
| `01` | `vsx_vsububm` | `0xF0A32001` |
| `10` | `vsx_vand`    | `0xF0A32002` |
| `11` | `vsx_vor`     | `0xF0A32003` |

---

## Based On

- [Microwatt](https://github.com/antonblanchard/microwatt) by Anton Blanchard and contributors
- [Power ISA v3.1](https://openpowerfoundation.org/specifications/isa/) — opcode 60 VSX encoding
- Custom instruction methodology from H. Peter Hofstee's Microwatt custom opcode example

---

## License

This project inherits the license of Microwatt. See [LICENSE](LICENSE) for details.
