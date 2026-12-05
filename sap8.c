/* ============================================================================
 * sap8.c  --  SAP-8 : Simple 8-bit CPU simulator            CMPE-220 CPU Design
 * ----------------------------------------------------------------------------
 * A software simulator of a CPU of our own design, written in C.
 *
 * Constraints (per assignment):
 *   - Pure C. No library functions are used except printf() for output.
 *   - Instructions and data are loaded MANUALLY into RAM (see load_program).
 *   - A Fetch-Decode-Execute (FDE) cycle runs the instructions one by one.
 *   - After every instruction, the full CPU state (SPR, GPR, ALU) and the
 *     relevant block of RAM are printed in binary, hex and ASCII.
 *
 * MACHINE MODEL
 *   Data path .. 8 bits (all arithmetic wraps modulo 256).
 *   RAM ........ 256 bytes, addresses 0x00..0xFF, split into FOUR SEGMENTS
 *                (a standard program layout):
 *                  TEXT  (code)   0x00..0x3F
 *                  DATA  (globals)0x40..0x7F
 *                  HEAP           0x80..0xBF   (reserved; unused here)
 *                  STACK          0xC0..0xFF   (grows DOWN from 0xFF)
 *   Registers
 *     GPR (general purpose) : R0 R1 R2 R3   (8-bit each)
 *     SPR (special purpose) : PC (program counter), IR (instruction register),
 *                             SP (stack pointer), Z (zero flag, 1 bit)
 *     ALU                   : shows the last operation performed and its result
 *
 *   The stack + CALL/RET make recursion possible: CALL pushes the return
 *   address, RET pops it, and PUSH/POP save and restore a register across a
 *   recursive call. The recursive factorial demo relies on this.
 *
 * INSTRUCTION FORMAT  (variable length: 1, 2 or 3 bytes)
 *   byte 0 : opcode
 *   byte 1 : operand  -- only for instructions that need one
 *            (an 8-bit immediate, a RAM address, or a packed register pair)
 *   A "register pair" operand packs two register numbers in one byte:
 *            high nibble = destination reg, low nibble = source reg.
 * ========================================================================== */

/* The ONLY library facility we use is printf for output, as allowed. */
int printf(const char *fmt, ...);

/* --------------------------------------------------------------------------
 * Opcodes (the ISA). Binary codes are shown in the encoding table (print_isa).
 * ------------------------------------------------------------------------ */
#define OP_NOP   0x00   /* no operation                                      */
#define OP_LDI   0x01   /* Rd <- immediate            operand: reg|imm pair? */
#define OP_LDR   0x02   /* Rd <- RAM[addr]                                   */
#define OP_STR   0x03   /* RAM[addr] <- Rd                                   */
#define OP_MOV   0x04   /* Rd <- Rs                   operand: reg pair      */
#define OP_ADD   0x05   /* Rd <- Rd + Rs              operand: reg pair      */
#define OP_SUB   0x06   /* Rd <- Rd - Rs              operand: reg pair      */
#define OP_MUL   0x07   /* Rd <- Rd * Rs              operand: reg pair      */
#define OP_INC   0x08   /* Rd <- Rd + 1               operand: reg (low nib) */
#define OP_DEC   0x09   /* Rd <- Rd - 1               operand: reg (low nib) */
#define OP_JMP   0x0A   /* PC <- addr                                        */
#define OP_JZ    0x0B   /* if Z==1: PC <- addr                               */
#define OP_JNZ   0x0C   /* if Z==0: PC <- addr                               */
#define OP_PUSH  0x0D   /* SP <- SP-1; RAM[SP] <- Rd     operand: reg        */
#define OP_POP   0x0E   /* Rd <- RAM[SP]; SP <- SP+1     operand: reg        */
#define OP_CALL  0x0F   /* push return addr; PC <- addr  operand: addr       */
#define OP_RET   0x10   /* pop return addr into PC                           */
#define OP_HLT   0xFF   /* halt                                              */

/* LDI and LDR/STR need a register AND a byte, so they use a 3-byte form:
 *   LDI : opcode, reg, immediate
 *   LDR : opcode, reg, addr
 *   STR : opcode, reg, addr
 * MOV/ADD/SUB/MUL use 2 bytes: opcode, (Rd<<4 | Rs).
 * INC/DEC/PUSH/POP use 2 bytes: opcode, reg.
 * JMP/JZ/JNZ/CALL use 2 bytes: opcode, addr.
 * NOP/RET/HLT use 1 byte. */

#define RAM_SIZE   256
#define NUM_GPR    4

/* Four-segment memory layout (boundaries are a software convention). */
#define TEXT_BASE  0x00     /* code                                          */
#define DATA_BASE  0x40     /* global data / results                         */
#define HEAP_BASE  0x80     /* heap (reserved, unused in this project)       */
#define STACK_BASE 0xC0     /* stack region 0xC0..0xFF                       */
#define STACK_TOP  0xFF     /* SP starts here and grows DOWN                 */

/* --------------------------------------------------------------------------
 * CPU state
 * ------------------------------------------------------------------------ */
unsigned char RAM[RAM_SIZE];      /* main memory                              */
unsigned char R[NUM_GPR];         /* general-purpose registers R0..R3         */
unsigned char PC;                 /* program counter (SPR)                    */
unsigned char IR;                 /* instruction register (SPR)               */
unsigned char SP;                 /* stack pointer (SPR), grows down          */
unsigned char Z;                  /* zero flag (SPR), 0 or 1                  */
int halted;                       /* becomes 1 when HLT executes              */

/* ALU "window": what the last ALU operation did, for display. */
const char *alu_op;               /* e.g. "ADD", "MUL", "--"                  */
unsigned char alu_a, alu_b, alu_r;/* operands and result of the last ALU op   */

/* ==========================================================================
 * Printing helpers.  We implement binary / hex / ASCII formatting by hand;
 * printf is the only library call used.
 * ========================================================================== */

/* Print one byte as 8 binary digits, e.g. 0101 1111. */
void print_bin8(unsigned char v) {
    int i;
    for (i = 7; i >= 0; i--) {
        printf("%d", (v >> i) & 1);
        if (i == 4) printf(" ");          /* space between nibbles           */
    }
}

/* Return a printable ASCII char for a byte, or '.' if not printable. */
char ascii_of(unsigned char v) {
    if (v >= 32 && v < 127) return (char)v;
    return '.';
}

/* --------------------------------------------------------------------------
 * Print the full CPU state: SPR, GPR and ALU, each in binary + hex.
 * ------------------------------------------------------------------------ */
void print_cpu(void) {
    int i;
    printf("  CPU STATE\n");

    printf("    SPR : PC=");
    print_bin8(PC);  printf(" (0x%02X)   IR=", PC);
    print_bin8(IR);  printf(" (0x%02X)   SP=", IR);
    print_bin8(SP);  printf(" (0x%02X)   Z=%d\n", SP, Z);

    printf("    GPR :");
    for (i = 0; i < NUM_GPR; i++) {
        printf(" R%d=", i);
        print_bin8(R[i]);
        printf(" (0x%02X) ", R[i]);
    }
    printf("\n");

    printf("    ALU : op=%-3s  A=", alu_op);
    print_bin8(alu_a); printf(" B=");
    print_bin8(alu_b); printf(" => R=");
    print_bin8(alu_r); printf(" (0x%02X)\n", alu_r);
}

/* --------------------------------------------------------------------------
 * Print a block of RAM as rows of 8 bytes: hex, binary and ASCII.
 * ------------------------------------------------------------------------ */
void print_ram(int start, int end) {
    int row, col;
    start = start & 0xF8;                 /* align down to a row of 8         */
    printf("  RAM [0x%02X..0x%02X]\n", start, end);
    printf("    addr | hex                      | binary (8 bytes)                                                              | ascii\n");
    for (row = start; row <= end; row += 8) {
        /* hex part */
        printf("    0x%02X |", row);
        for (col = 0; col < 8; col++) printf(" %02X", RAM[row + col]);
        printf(" | ");
        /* binary part */
        for (col = 0; col < 8; col++) {
            print_bin8(RAM[row + col]);
            printf(" ");
        }
        printf("| ");
        /* ascii part */
        for (col = 0; col < 8; col++) printf("%c", ascii_of(RAM[row + col]));
        printf("\n");
    }
}

/* --------------------------------------------------------------------------
 * Print the FOUR program segments (text, data, heap, stack) as a compact
 * summary. For each segment we show the non-zero bytes so recursion is easy
 * to follow; the stack is shown from SP upward to the top so the live frames
 * are visible. Used by the recursive demo at each call and at the end.
 * ------------------------------------------------------------------------ */
void print_segment_row(const char *name, int base, int end) {
    int a;
    printf("    %-5s [0x%02X..0x%02X] :", name, base, end);
    for (a = base; a <= end; a++) {
        if (RAM[a] != 0) printf(" %02X@%02X", RAM[a], a);
    }
    printf("\n");
}

void print_segments(void) {
    int a;
    printf("  FOUR SEGMENTS (non-zero bytes shown as value@addr)\n");
    print_segment_row("TEXT", TEXT_BASE, DATA_BASE - 1);
    print_segment_row("DATA", DATA_BASE, HEAP_BASE - 1);
    print_segment_row("HEAP", HEAP_BASE, STACK_BASE - 1);
    /* Stack: show live region from SP up to STACK_TOP (top of stack).
     * SP == 0x00 is the reset sentinel meaning "empty" (it wraps from
     * STACK_TOP+1); otherwise SP points at the most recently pushed byte. */
    printf("    STACK [0x%02X..0x%02X] : SP=0x%02X ->", STACK_BASE, STACK_TOP, SP);
    if (SP == 0x00) {
        printf(" (empty)");
    } else {
        for (a = SP; a <= STACK_TOP; a++) printf(" %02X@%02X", RAM[a], a);
    }
    printf("\n");
}

/* ==========================================================================
 * ALU : a single helper that both computes and records the operation so the
 * ALU window can be displayed. Result wraps to 8 bits.
 * ========================================================================== */
unsigned char alu(const char *op, unsigned char a, unsigned char b, int result) {
    alu_op = op;
    alu_a  = a;
    alu_b  = b;
    alu_r  = (unsigned char)(result & 0xFF);
    Z = (alu_r == 0) ? 1 : 0;             /* zero flag from the result        */
    return alu_r;
}

/* ==========================================================================
 * FETCH : read the byte at PC and advance PC.
 * ========================================================================== */
unsigned char fetch(void) {
    unsigned char b = RAM[PC];
    PC = (unsigned char)(PC + 1);
    return b;
}

/* ==========================================================================
 * One step of the Fetch-Decode-Execute cycle. Returns 0 when halted.
 * ========================================================================== */
int step(void) {
    unsigned char opcode, operand, reg, src, addr, imm;

    if (halted) return 0;

    /* FETCH opcode into IR */
    IR = fetch();
    opcode = IR;

    /* reset the ALU window unless this instruction uses the ALU */
    alu_op = "--"; alu_a = 0; alu_b = 0; alu_r = 0;

    /* DECODE + EXECUTE */
    switch (opcode) {
        case OP_NOP:
            break;

        case OP_LDI:                       /* Rd <- immediate                 */
            reg = fetch();
            imm = fetch();
            R[reg] = imm;
            Z = (R[reg] == 0) ? 1 : 0;
            break;

        case OP_LDR:                       /* Rd <- RAM[addr]                 */
            reg  = fetch();
            addr = fetch();
            R[reg] = RAM[addr];
            Z = (R[reg] == 0) ? 1 : 0;
            break;

        case OP_STR:                       /* RAM[addr] <- Rd                 */
            reg  = fetch();
            addr = fetch();
            RAM[addr] = R[reg];
            break;

        case OP_MOV:                       /* Rd <- Rs                        */
            operand = fetch();
            reg = (operand >> 4) & 0x0F;
            src = operand & 0x0F;
            R[reg] = R[src];
            Z = (R[reg] == 0) ? 1 : 0;
            break;

        case OP_ADD:                       /* Rd <- Rd + Rs                   */
            operand = fetch();
            reg = (operand >> 4) & 0x0F;
            src = operand & 0x0F;
            R[reg] = alu("ADD", R[reg], R[src], R[reg] + R[src]);
            break;

        case OP_SUB:                       /* Rd <- Rd - Rs                   */
            operand = fetch();
            reg = (operand >> 4) & 0x0F;
            src = operand & 0x0F;
            R[reg] = alu("SUB", R[reg], R[src], R[reg] - R[src]);
            break;

        case OP_MUL:                       /* Rd <- Rd * Rs                   */
            operand = fetch();
            reg = (operand >> 4) & 0x0F;
            src = operand & 0x0F;
            R[reg] = alu("MUL", R[reg], R[src], R[reg] * R[src]);
            break;

        case OP_INC:                       /* Rd <- Rd + 1                    */
            reg = fetch() & 0x0F;
            R[reg] = alu("INC", R[reg], 1, R[reg] + 1);
            break;

        case OP_DEC:                       /* Rd <- Rd - 1                    */
            reg = fetch() & 0x0F;
            R[reg] = alu("DEC", R[reg], 1, R[reg] - 1);
            break;

        case OP_JMP:                       /* PC <- addr                      */
            addr = fetch();
            PC = addr;
            break;

        case OP_JZ:                        /* if Z==1: PC <- addr             */
            addr = fetch();
            if (Z == 1) PC = addr;
            break;

        case OP_JNZ:                       /* if Z==0: PC <- addr             */
            addr = fetch();
            if (Z == 0) PC = addr;
            break;

        case OP_PUSH:                      /* SP <- SP-1; RAM[SP] <- Rd       */
            reg = fetch() & 0x0F;
            SP = (unsigned char)(SP - 1);
            RAM[SP] = R[reg];
            break;

        case OP_POP:                       /* Rd <- RAM[SP]; SP <- SP+1       */
            reg = fetch() & 0x0F;
            R[reg] = RAM[SP];
            SP = (unsigned char)(SP + 1);
            Z = (R[reg] == 0) ? 1 : 0;
            break;

        case OP_CALL:                      /* push return addr; PC <- addr    */
            addr = fetch();                /* PC now points at next instr.    */
            SP = (unsigned char)(SP - 1);
            RAM[SP] = PC;                  /* save return address on stack    */
            PC = addr;
            break;

        case OP_RET:                       /* pop return addr into PC         */
            PC = RAM[SP];
            SP = (unsigned char)(SP + 1);
            break;

        case OP_HLT:                       /* halt                            */
            halted = 1;
            break;

        default:
            printf("  !! unknown opcode 0x%02X at PC-1; halting\n", opcode);
            halted = 1;
            break;
    }
    return !halted;
}

/* ==========================================================================
 * Reset CPU registers / flags (RAM is loaded separately).
 * ========================================================================== */
void reset(void) {
    int i;
    for (i = 0; i < NUM_GPR; i++) R[i] = 0;
    PC = 0; IR = 0; Z = 0; halted = 0;
    SP = (unsigned char)(STACK_TOP + 1); /* wraps to 0x00 = "empty"; first
                                            PUSH does SP-- -> 0xFF            */
    alu_op = "--"; alu_a = 0; alu_b = 0; alu_r = 0;
}

/* ==========================================================================
 * Print the instruction-encoding table (mnemonic, binary opcode, meaning).
 * ========================================================================== */
void print_isa(void) {
    printf("================ SAP-8 INSTRUCTION ENCODING ================\n");
    printf("Mnemonic | Opcode(bin) | Opcode(hex) | Bytes | Operation\n");
    printf("---------+-------------+-------------+-------+-----------------------\n");
    printf("NOP      | ");  print_bin8(OP_NOP); printf(" | 0x%02X        |   1   | no operation\n", OP_NOP);
    printf("LDI Rd,i | ");  print_bin8(OP_LDI); printf(" | 0x%02X        |   3   | Rd <- immediate\n", OP_LDI);
    printf("LDR Rd,a | ");  print_bin8(OP_LDR); printf(" | 0x%02X        |   3   | Rd <- RAM[addr]\n", OP_LDR);
    printf("STR Rd,a | ");  print_bin8(OP_STR); printf(" | 0x%02X        |   3   | RAM[addr] <- Rd\n", OP_STR);
    printf("MOV Rd,Rs| ");  print_bin8(OP_MOV); printf(" | 0x%02X        |   2   | Rd <- Rs\n", OP_MOV);
    printf("ADD Rd,Rs| ");  print_bin8(OP_ADD); printf(" | 0x%02X        |   2   | Rd <- Rd + Rs\n", OP_ADD);
    printf("SUB Rd,Rs| ");  print_bin8(OP_SUB); printf(" | 0x%02X        |   2   | Rd <- Rd - Rs\n", OP_SUB);
    printf("MUL Rd,Rs| ");  print_bin8(OP_MUL); printf(" | 0x%02X        |   2   | Rd <- Rd * Rs\n", OP_MUL);
    printf("INC Rd   | ");  print_bin8(OP_INC); printf(" | 0x%02X        |   2   | Rd <- Rd + 1\n", OP_INC);
    printf("DEC Rd   | ");  print_bin8(OP_DEC); printf(" | 0x%02X        |   2   | Rd <- Rd - 1\n", OP_DEC);
    printf("JMP a    | ");  print_bin8(OP_JMP); printf(" | 0x%02X        |   2   | PC <- addr\n", OP_JMP);
    printf("JZ  a    | ");  print_bin8(OP_JZ);  printf(" | 0x%02X        |   2   | if Z==1: PC <- addr\n", OP_JZ);
    printf("JNZ a    | ");  print_bin8(OP_JNZ); printf(" | 0x%02X        |   2   | if Z==0: PC <- addr\n", OP_JNZ);
    printf("PUSH Rd  | ");  print_bin8(OP_PUSH);printf(" | 0x%02X        |   2   | SP--; RAM[SP] <- Rd\n", OP_PUSH);
    printf("POP Rd   | ");  print_bin8(OP_POP); printf(" | 0x%02X        |   2   | Rd <- RAM[SP]; SP++\n", OP_POP);
    printf("CALL a   | ");  print_bin8(OP_CALL);printf(" | 0x%02X        |   2   | push PC; PC <- addr\n", OP_CALL);
    printf("RET      | ");  print_bin8(OP_RET); printf(" | 0x%02X        |   1   | pop PC\n", OP_RET);
    printf("HLT      | ");  print_bin8(OP_HLT); printf(" | 0x%02X        |   1   | halt\n", OP_HLT);
    printf("===========================================================\n");
    printf("Register-pair operand byte = (Rd << 4) | Rs.  Rd/Rs are 0..3.\n\n");
}

/* ==========================================================================
 * Run the loaded program with a full trace: print state after each step.
 * win_start / win_end = the RAM window to display each step.
 * ========================================================================== */
void run_trace(const char *title, int win_start, int win_end) {
    int stepno = 0;
    unsigned char pc_before;

    printf("\n############################################################\n");
    printf("# %s\n", title);
    printf("############################################################\n");
    printf("INITIAL STATE\n");
    print_cpu();
    print_ram(win_start, win_end);

    while (!halted && stepno < 1000) {
        stepno++;
        pc_before = PC;
        step();
        printf("\n-- step %d  (fetched from PC=0x%02X) --\n", stepno, pc_before);
        print_cpu();
        print_ram(win_start, win_end);
    }
    printf("\n>>> %s : finished in %d steps.\n", title, stepno);
}
