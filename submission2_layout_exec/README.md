# SAP-8 — Program Layout & Execution (Submission 2)

**Team:** Sreya Somisetty · Lavya Sri Bonagiri · Manasa Sadhu

A recursive `factorial` function written in C (`recursive_factorial.c`),
hand-translated to SAP-8 assembly and binary machine code, and executed on our
8-bit CPU simulator. The executable is loaded into RAM as binary. The four
program segments (text, data, heap, stack) are printed at every recursive call,
every return and at the end.

## Files

| File | Description |
|------|-------------|
| `recursive_factorial.c` | The program in C: `main` and a call to the recursive `factorial(5)` |
| `recursion.c` | `main()` for the simulator: the same program as SAP-8 machine code; loads it into RAM and prints the four segments at each CALL / RET and at the end |
| `sap8.c` | The CPU: registers (incl. stack pointer), RAM, ALU, fetch-decode-execute cycle, PUSH / POP / CALL / RET, four-segment printer |

## Requirements

Any C compiler: `cc`, `gcc` or `clang` (on macOS, `cc` comes with the Xcode
Command Line Tools: `xcode-select --install`). The simulator uses no library
functions other than `printf`.

## Build and run

```sh
unzip layout_exec_code.zip -d layout_exec   # skip if you already have the folder
cd layout_exec                              # the folder containing sap8.c and recursion.c

cc -std=c99 -Wall -Wextra -o sap8_rec sap8.c recursion.c
./sap8_rec                                  # full output (241 lines)
./sap8_rec | grep "^>>>"                    # result only
```

Both `sap8.c` and `recursion.c` must be on the same command line: `recursion.c`
holds `main()` and the program, `sap8.c` holds the CPU.

Expected result:

```
>>> factorial(5) = RAM[0x40] = 120 (0x78)
```

Optional host check of the C program (uses `<stdio.h>`):

```sh
cc -std=c99 -Wall -o fact recursive_factorial.c && ./fact      # factorial(5) = 120
```

To run another input, change the third byte of `PROG[]` in `recursion.c`
(`0x01, 0x00, 0x05` = `LDI R0, 5`) to any n from 0 to 5 and rebuild
(6! = 720 does not fit in 8 bits).

## What the output shows

1. The executable loaded into RAM as binary (hex, binary, ASCII) and the four segments.
2. At each `CALL factorial(n)` and each `RET`: the CPU state and the four segments.
   Stack slots are listed from `0xFF` down to `SP`.
3. At the end: the CPU state, the four segments and the result in DATA at `0x40`.

## Memory layout (four segments)

| Segment | Range | Contents |
|---------|-------|----------|
| TEXT | `0x00`–`0x3F` | program (machine code, 32 bytes) |
| DATA | `0x40`–`0x7F` | `result` (written at the end) |
| HEAP | `0x80`–`0xBF` | not used (no dynamic allocation) |
| STACK | `0xC0`–`0xFF` | grows down from `0xFF`; 2 bytes per call: return address and saved `n` |

Argument and return value are passed in `R0`. `CALL` pushes the return
address and `RET` pops it; the recursive case saves the caller's `n` with
`PUSH` and restores it with `POP` after the inner call returns. The `printf`
in `recursive_factorial.c` is input/output and is not translated.
