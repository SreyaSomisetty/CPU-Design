# SAP-8 — Simple 8-bit CPU (CMPE 220)

**Team:** Sreya Somisetty · Lavya Sri Bonagiri · Manasa Sadhu

A software simulator, in C, of an 8-bit CPU of our own design. Programs are
loaded into RAM as binary machine code and run through a fetch-decode-execute
cycle. Only `printf` is used from the C library.

| Submission | Code | Zip | Report |
|------------|------|-----|--------|
| 1 — CPU Design | `submission1_cpu_design/` | `cpu_design_code.zip` | `Submission1_CPU_Design_Report.docx` |
| 2 — Program Layout & Execution | `submission2_layout_exec/` | `layout_exec_code.zip` | `Submission2_Program_Layout_Report.docx` |

Each submission folder is self-contained (its own copy of the CPU, `sap8.c`)
and has a README with build and run instructions.

```sh
cd submission1_cpu_design && cc -std=c99 -Wall -Wextra -o sap8 sap8.c main.c && ./sap8
cd submission2_layout_exec && cc -std=c99 -Wall -Wextra -o sap8_rec sap8.c recursion.c && ./sap8_rec
```

## Other files at the top level (reference only)

| File | Owner | Description |
|------|-------|-------------|
| `sap8.c`, `main.c`, `recursion.c` | team | same code as in the submission folders |
| `prog2_power.c` · `program1_factorial.asm` | Manasa · Lavya | also in `submission1_cpu_design/` |
| `recursive_factorial.c` | Lavya | also in `submission2_layout_exec/` |
| `program_layout_execution.md` | Lavya | early program-layout notes |
| `CPU-Design.pdf` | Lavya | hand-drawn CPU design sketch |
| `TASKS.md` | team | task division |
