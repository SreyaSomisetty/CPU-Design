# SAP-8 — Simple 8-bit CPU Simulator (CMPE-220 CPU Design Project)

**Team:** Sreya · Lavya · Manasa

A software simulator of a CPU of our own design, written in **C**. No library
functions are used except `printf` for output. Instructions and data are loaded
manually into RAM, then run through a Fetch-Decode-Execute cycle. After every
instruction the full CPU state (SPR, GPR, ALU) and the RAM block are printed in
binary, hex and ASCII.

## Files

| File       | Description                                                        |
|------------|--------------------------------------------------------------------|
| `sap8.c`   | CPU: registers, RAM, ALU, FDE cycle, ISA table, trace/print logic  |
| `main.c`   | Loads the two sample programs into RAM and runs them               |
| `README.md`| This file                                                          |

## Build

Requires a C compiler (`cc`/`gcc`/`clang`). From this directory:

```sh
cc -std=c99 -Wall -Wextra -o sap8 sap8.c main.c
```

## Run

```sh
./sap8
```

Output order:
1. Instruction-encoding table (mnemonic, binary opcode, hex opcode, operation).
2. **Program 1 – Add two numbers** (`7 + 5 = 12`), with CPU + RAM shown after every instruction.
3. **Program 2 – Multiply two numbers** (`6 * 7 = 42`), shown the same way.

## CPU model

| Part | Contents |
|------|----------|
| Data path | 8-bit (arithmetic wraps mod 256) |
| RAM | 256 bytes, `0x00`–`0xFF` (code `0x00`–`0x3F`, data `0x40`–`0xFF`) |
| GPR (general purpose) | `R0 R1 R2 R3` |
| SPR (special purpose) | `PC` (program counter), `IR` (instruction register), `Z` (zero flag) |
| ALU | shows last operation + operands + result |
| Instruction format | 1–3 bytes: opcode, then register / immediate / address bytes |

## Sample programs (written in C, hand-translated to SAP-8)

Each program's C source and its hand translation to SAP-8 machine code are shown
in the comment blocks in `main.c`. The translated bytes are what gets loaded into
RAM; their binary form is visible in the RAM dump when the program runs.

**Add:** `sum = a + b` → `LDI R0,7` `LDI R1,5` `ADD R0,R1` `STR R0,0x40` `HLT`
**Multiply:** `prod = a * b` → `LDI R0,6` `LDI R1,7` `MUL R0,R1` `STR R0,0x41` `HLT`

## Reading the output

- **CPU STATE** groups registers as `SPR`, `GPR`, `ALU`; each value is shown in
  binary (`0000 1100`) and hex (`0x0C`).
- **RAM** rows are 8 bytes wide, shown as hex, then binary, then ASCII.
- `PC` is the next byte to fetch; `IR` holds the opcode just fetched.
