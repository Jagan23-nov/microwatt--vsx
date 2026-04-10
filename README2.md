# VSX Instructions for Microwatt

This repository is a fork of the [Microwatt](https://github.com/antonblanchard/microwatt) open-source POWER ISA soft processor, extended with custom VSX-style instructions implemented using Power ISA primary opcode 22 (the reserved custom opcode sandbox) and opcode 60.

---

## What Was Added

Four new VSX-style instructions that operate on 64-bit integer registers, treating each register as 8 packed bytes:

| Instruction | Opcode | Secondary | Operation |
|---|---|---|---|
| `vsx_vaddubm` | 60 | 0 | Add bytes modulo (byte-wise wrap) |
| `vsx_vsububm` | 60 | 1 | Subtract bytes modulo (byte-wise wrap) |
| `vsx_vand` | 60 | 2 | Bitwise AND of two registers |
| `vsx_vor` | 60 | 3 | Bitwise OR of two registers |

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

The unit dispatches on `insn(1 downto 0)` (the lowest 2 bits of the secondary opcode) to select the operation.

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
git clone https://github.com/YOUR_USERNAME/microwatt
cd microwatt
make
```

A successful build produces `core_tb` with no errors.

### Build and run the VSX test

```bash
cd tests/vsx
make
cp main_ram.bin ../../main_ram.bin
cd ../..
./core_tb 2>&1 | grep -i "vsx\|result\|test\|pass\|fail\|0x"
```

### Expected output

```
Decode insn_vsx_vaddubm F0A32000 at 0000000000001140
execute 0000000000001140 op=op_vsx wr=05 we='1' tag=0'1'
Decode insn_vsx_vand F0A32002 at 0000000000001178
execute 0000000000001178 op=op_vsx wr=05 we='1' tag=3'1'
```

- `Decode insn_vsx_*` — instruction recognised correctly in predecode/decode stage
- `op=op_vsx` — instruction reached execute stage with correct operation type
- `we='1'` — result written back to register file successfully

---

## Using the Instructions in C

Since GCC does not natively support these custom opcodes, use inline assembly macros:

```c
/* VSX vector add bytes modulo */
asm(".macro vsx_vaddubm rt:req,ra:req,rb:req\n"
    ".long (60<<26)|((\\rt&0x1f)<<21)|((\\ra&0x1f)<<16)"
    "|((\\rb&0x1f)<<11)|0\n"
    ".endm\n");

/* VSX vector AND */
asm(".macro vsx_vand rt:req,ra:req,rb:req\n"
    ".long (60<<26)|((\\rt&0x1f)<<21)|((\\ra&0x1f)<<16)"
    "|((\\rb&0x1f)<<11)|2\n"
    ".endm\n");

long result;
long a = 0x0102030405060708;
long b = 0x0807060504030201;

asm("vsx_vaddubm %0,%1,%2\n\t"
    : "=r"(result) : "r"(a), "r"(b));
```

---

## Instruction Encoding

All four instructions use primary opcode 60 (`0b111100`) and differ only in bits `[1:0]` of the secondary opcode:

```
Bits:  0     5   6    10  11   15  16   20  21        31
      [ PO=60 ][ RT  ][  RA  ][  RB  ][  XO + sel  ]
```

| `insn[1:0]` | Instruction |
|---|---|
| `00` | `vsx_vaddubm` |
| `01` | `vsx_vsububm` |
| `10` | `vsx_vand` |
| `11` | `vsx_vor` |

---

## Based On

- [Microwatt](https://github.com/antonblanchard/microwatt) by Anton Blanchard and contributors
- [Power ISA v3.1](https://openpowerfoundation.org/specifications/isa/) — opcode 60 VSX encoding, opcode 22 custom sandbox
- Custom instruction methodology from H. Peter Hofstee's Microwatt custom opcode example

---

## License

This project inherits the license of Microwatt. See [LICENSE](LICENSE) for details.
