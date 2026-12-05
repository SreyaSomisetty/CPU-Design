# SAP-8 CPU Simulator — CPU Design (Submission 1)

**Team:** Sreya Somisetty · Lavya Sri Bonagiri · Manasa Sadhu

A software simulator of an 8-bit CPU of our own design, written in C. Four
sample programs are written in C, hand-translated to SAP-8 assembly and binary
machine code, loaded into RAM manually, and executed through the
fetch-decode-execute cycle. After every instruction the simulator prints the
CPU state (SPR, GPR, ALU) and RAM in binary, hex and ASCII.

## Files

| File | Description |
|------|-------------|
| `sap8.c` | The CPU: registers, RAM, ALU, fetch-decode-execute cycle, ISA table, trace output |
| `main.c` | `main()`: loads and runs the four sample programs (C source of each is in the comment above it) |
| `prog2_power.c` | C source of Program 4 (`2^4`), compiled separately only as a host check |
| `program1_factorial.asm` | Program 3 (`5!`) listing in SAP-8 assembly with its bytes — for reading, not compiled |

## Requirements

Any C compiler: `cc`, `gcc` or `clang` (on macOS, `cc` comes with the Xcode
Command Line Tools: `xcode-select --install`). The simulator uses no library
functions other than `printf`.

## Build and run

```sh
unzip cpu_design_code.zip -d cpu_design     # skip if you already have the folder
cd cpu_design                                # the folder containing sap8.c and main.c

cc -std=c99 -Wall -Wextra -o sap8 sap8.c main.c
./sap8 > trace.txt                           # full trace, saved to a file
./sap8 | grep "^>>>"                         # results only
```

Both `sap8.c` and `main.c` must be on the same command line: `main.c` holds
`main()` and the programs, `sap8.c` holds the CPU.

Expected results:

```
>>> PROGRAM 1 : ADD 7 + 5 = 12 (result at RAM[0x40]) : finished in 5 steps.
>>> result RAM[0x40] = 12
>>> PROGRAM 2 : MULTIPLY 6 * 7 = 42 (result at RAM[0x41]) : finished in 5 steps.
>>> result RAM[0x41] = 42
>>> PROGRAM 3 : FACTORIAL 5! = 120 (result at RAM[0x42]) : finished in 19 steps.
>>> result RAM[0x42] = 120
>>> PROGRAM 4 : EXPONENT 2^4 = 16 (result at RAM[0x43]) : finished in 22 steps.
>>> result RAM[0x43] = 16
```

Optional host check of Program 4's C source (uses `<stdio.h>`):

```sh
cc -std=c99 -Wall -o power prog2_power.c && ./power      # prints 16
```

## What the trace shows

1. Instruction-encoding table (mnemonic, binary opcode, hex opcode, bytes, operation).
2. For each program: the initial RAM (the loaded machine code), then after
   every instruction the CPU state and RAM.
   - `SPR` : `PC`, `IR`, `SP`, `Z` — `PC` is the address of the next byte to fetch
   - `GPR` : `R0`–`R3`
   - `ALU` : last operation, its two inputs and the result
   - RAM rows: 8 bytes as hex, binary and ASCII

## CPU summary

- 8-bit data path, 256-byte RAM (code `0x00`–`0x3F`, data `0x40`–`0x7F`).
- GPR `R0`–`R3`; SPR `PC`, `IR`, `SP`, `Z` (zero flag).
- Instructions are 1–3 bytes: opcode, then register / immediate / address,
  or a packed register byte `(Rd << 4) | Rs`.
