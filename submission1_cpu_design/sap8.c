/* sap8.c -- SAP-8: an 8-bit CPU simulator in C.  CMPE-220 CPU Design.
 *
 * Pure C, printf used only for output. Programs are loaded into RAM as raw
 * bytes and run one instruction at a time (fetch-decode-execute). After each
 * step the CPU state and RAM can be printed in binary, hex and ASCII.
 *
 * 256-byte RAM in four segments:
 *   TEXT  0x00-0x3F   code
 *   DATA  0x40-0x7F   globals / results
 *   HEAP  0x80-0xBF   reserved (unused)
 *   STACK 0xC0-0xFF   grows down from 0xFF
 *
 * Registers: GPR R0-R3; SPR PC, IR, SP, Z (zero flag).
 * Instructions are 1-3 bytes: opcode, then a register / immediate / address,
 * or a packed register byte (Rd<<4 | Rs) for two-register ops.
 */

int printf(const char *fmt, ...);

/* opcodes */
#define OP_NOP  0x00
#define OP_LDI  0x01   /* Rd <- immediate        */
#define OP_LDR  0x02   /* Rd <- RAM[addr]        */
#define OP_STR  0x03   /* RAM[addr] <- Rd        */
#define OP_MOV  0x04   /* Rd <- Rs               */
#define OP_ADD  0x05   /* Rd <- Rd + Rs          */
#define OP_SUB  0x06   /* Rd <- Rd - Rs          */
#define OP_MUL  0x07   /* Rd <- Rd * Rs          */
#define OP_INC  0x08   /* Rd <- Rd + 1           */
#define OP_DEC  0x09   /* Rd <- Rd - 1           */
#define OP_JMP  0x0A   /* PC <- addr             */
#define OP_JZ   0x0B   /* if Z==1: PC <- addr    */
#define OP_JNZ  0x0C   /* if Z==0: PC <- addr    */
#define OP_PUSH 0x0D   /* SP--; RAM[SP] <- Rd    */
#define OP_POP  0x0E   /* Rd <- RAM[SP]; SP++    */
#define OP_CALL 0x0F   /* push PC; PC <- addr    */
#define OP_RET  0x10   /* pop PC                 */
#define OP_HLT  0xFF

#define RAM_SIZE   256
#define NUM_GPR    4
#define TEXT_BASE  0x00
#define DATA_BASE  0x40
#define HEAP_BASE  0x80
#define STACK_BASE 0xC0
#define STACK_TOP  0xFF

/* CPU state */
unsigned char RAM[RAM_SIZE];
unsigned char R[NUM_GPR];                 /* GPR R0..R3            */
unsigned char PC, IR, SP, Z;              /* SPR                   */
int halted;

/* last ALU operation, for display */
const char *alu_op;
unsigned char alu_a, alu_b, alu_r;

/* print one byte as 8 binary digits, e.g. 0101 1111 */
void print_bin8(unsigned char v) {
    int i;
    for (i = 7; i >= 0; i--) {
        printf("%d", (v >> i) & 1);
        if (i == 4) printf(" ");
    }
}

char ascii_of(unsigned char v) {
    return (v >= 32 && v < 127) ? (char)v : '.';
}

/* CPU state: SPR, GPR and ALU in binary + hex */
void print_cpu(void) {
    int i;
    printf("  CPU STATE\n");
    printf("    SPR : PC="); print_bin8(PC); printf(" (0x%02X)   IR=", PC);
    print_bin8(IR); printf(" (0x%02X)   SP=", IR);
    print_bin8(SP); printf(" (0x%02X)   Z=%d\n", SP, Z);
    printf("    GPR :");
    for (i = 0; i < NUM_GPR; i++) {
        printf(" R%d=", i); print_bin8(R[i]); printf(" (0x%02X) ", R[i]);
    }
    printf("\n    ALU : op=%-3s  A=", alu_op);
    print_bin8(alu_a); printf(" B="); print_bin8(alu_b);
    printf(" => R="); print_bin8(alu_r); printf(" (0x%02X)\n", alu_r);
}

/* RAM block as rows of 8 bytes: hex, binary, ASCII */
void print_ram(int start, int end) {
    int row, col;
    start &= 0xF8;
    printf("  RAM [0x%02X..0x%02X]\n", start, end);
    printf("    addr | hex                      | binary (8 bytes)                                                              | ascii\n");
    for (row = start; row <= end; row += 8) {
        printf("    0x%02X |", row);
        for (col = 0; col < 8; col++) printf(" %02X", RAM[row + col]);
        printf(" | ");
        for (col = 0; col < 8; col++) { print_bin8(RAM[row + col]); printf(" "); }
        printf("| ");
        for (col = 0; col < 8; col++) printf("%c", ascii_of(RAM[row + col]));
        printf("\n");
    }
}

/* one segment: rows of 8 bytes that hold data, or "(empty)" */
void print_segment(const char *name, int base, int end) {
    int row, col, used, any = 0;
    for (row = base; row <= end; row += 8) {
        used = 0;
        for (col = 0; col < 8; col++) if (RAM[row + col]) used = 1;
        if (!used) continue;
        if (!any) printf("    | %-5s | 0x%02X-0x%02X |", name, base, end);
        else      printf("    |       |           |");
        printf(" 0x%02X:", row);
        for (col = 0; col < 8; col++) printf(" %02X", RAM[row + col]);
        printf("\n");
        any = 1;
    }
    if (!any) printf("    | %-5s | 0x%02X-0x%02X | (empty)\n", name, base, end);
}

/* all four segments; the stack is shown slot by slot from SP to the top */
void print_segments(void) {
    int a;
    printf("  MEMORY : FOUR SEGMENTS\n");
    printf("    +-------+-----------+---------------------------------\n");
    print_segment("TEXT", TEXT_BASE, DATA_BASE - 1);
    print_segment("DATA", DATA_BASE, HEAP_BASE - 1);
    print_segment("HEAP", HEAP_BASE, STACK_BASE - 1);
    if (SP == 0x00) {                 /* SP wraps to 0x00 when empty */
        printf("    | STACK | 0x%02X-0x%02X | (empty)  SP=0x00\n", STACK_BASE, STACK_TOP);
    } else {
        for (a = SP; a <= STACK_TOP; a++) {
            if (a == SP) printf("    | STACK | 0x%02X-0x%02X |", STACK_BASE, STACK_TOP);
            else         printf("    |       |           |");
            printf(" 0x%02X: %02X  ", a, RAM[a]);
            print_bin8(RAM[a]);
            printf("%s\n", a == SP ? "   <- SP (top)" : "");
        }
    }
    printf("    +-------+-----------+---------------------------------\n");
}

/* compute an ALU op, record it for display, set Z, return 8-bit result */
unsigned char alu(const char *op, unsigned char a, unsigned char b, int result) {
    alu_op = op; alu_a = a; alu_b = b;
    alu_r = (unsigned char)(result & 0xFF);
    Z = (alu_r == 0) ? 1 : 0;
    return alu_r;
}

/* read the byte at PC and advance PC */
unsigned char fetch(void) {
    unsigned char b = RAM[PC];
    PC = (unsigned char)(PC + 1);
    return b;
}

/* execute one instruction; return 0 when halted */
int step(void) {
    unsigned char opcode, operand, reg, src, addr, imm;
    if (halted) return 0;

    IR = fetch();
    opcode = IR;
    alu_op = "--"; alu_a = 0; alu_b = 0; alu_r = 0;

    switch (opcode) {
        case OP_NOP:
            break;
        case OP_LDI:
            reg = fetch(); imm = fetch();
            R[reg] = imm; Z = (R[reg] == 0);
            break;
        case OP_LDR:
            reg = fetch(); addr = fetch();
            R[reg] = RAM[addr]; Z = (R[reg] == 0);
            break;
        case OP_STR:
            reg = fetch(); addr = fetch();
            RAM[addr] = R[reg];
            break;
        case OP_MOV:
            operand = fetch(); reg = operand >> 4; src = operand & 0x0F;
            R[reg] = R[src]; Z = (R[reg] == 0);
            break;
        case OP_ADD:
            operand = fetch(); reg = operand >> 4; src = operand & 0x0F;
            R[reg] = alu("ADD", R[reg], R[src], R[reg] + R[src]);
            break;
        case OP_SUB:
            operand = fetch(); reg = operand >> 4; src = operand & 0x0F;
            R[reg] = alu("SUB", R[reg], R[src], R[reg] - R[src]);
            break;
        case OP_MUL:
            operand = fetch(); reg = operand >> 4; src = operand & 0x0F;
            R[reg] = alu("MUL", R[reg], R[src], R[reg] * R[src]);
            break;
        case OP_INC:
            reg = fetch() & 0x0F;
            R[reg] = alu("INC", R[reg], 1, R[reg] + 1);
            break;
        case OP_DEC:
            reg = fetch() & 0x0F;
            R[reg] = alu("DEC", R[reg], 1, R[reg] - 1);
            break;
        case OP_JMP:
            addr = fetch(); PC = addr;
            break;
        case OP_JZ:
            addr = fetch(); if (Z) PC = addr;
            break;
        case OP_JNZ:
            addr = fetch(); if (!Z) PC = addr;
            break;
        case OP_PUSH:
            reg = fetch() & 0x0F;
            SP = (unsigned char)(SP - 1); RAM[SP] = R[reg];
            break;
        case OP_POP:
            reg = fetch() & 0x0F;
            R[reg] = RAM[SP]; SP = (unsigned char)(SP + 1); Z = (R[reg] == 0);
            break;
        case OP_CALL:
            addr = fetch();                /* PC now points past the call */
            SP = (unsigned char)(SP - 1); RAM[SP] = PC;
            PC = addr;
            break;
        case OP_RET:
            PC = RAM[SP]; SP = (unsigned char)(SP + 1);
            break;
        case OP_HLT:
            halted = 1;
            break;
        default:
            printf("  !! unknown opcode 0x%02X; halting\n", opcode);
            halted = 1;
            break;
    }
    return !halted;
}

/* clear RAM, registers and flags; SP wraps to 0x00 meaning empty stack */
void reset(void) {
    int i;
    for (i = 0; i < RAM_SIZE; i++) RAM[i] = 0;   /* clean memory per program */
    for (i = 0; i < NUM_GPR; i++) R[i] = 0;
    PC = 0; IR = 0; Z = 0; halted = 0;
    SP = (unsigned char)(STACK_TOP + 1);
    alu_op = "--"; alu_a = 0; alu_b = 0; alu_r = 0;
}

/* instruction-encoding table */
void print_isa(void) {
    printf("================ SAP-8 INSTRUCTION ENCODING ================\n");
    printf("Mnemonic | Opcode(bin) | Opcode(hex) | Bytes | Operation\n");
    printf("---------+-------------+-------------+-------+----------------------\n");
    printf("NOP      | "); print_bin8(OP_NOP);  printf(" | 0x%02X        |   1   | no operation\n", OP_NOP);
    printf("LDI Rd,i | "); print_bin8(OP_LDI);  printf(" | 0x%02X        |   3   | Rd <- immediate\n", OP_LDI);
    printf("LDR Rd,a | "); print_bin8(OP_LDR);  printf(" | 0x%02X        |   3   | Rd <- RAM[addr]\n", OP_LDR);
    printf("STR Rd,a | "); print_bin8(OP_STR);  printf(" | 0x%02X        |   3   | RAM[addr] <- Rd\n", OP_STR);
    printf("MOV Rd,Rs| "); print_bin8(OP_MOV);  printf(" | 0x%02X        |   2   | Rd <- Rs\n", OP_MOV);
    printf("ADD Rd,Rs| "); print_bin8(OP_ADD);  printf(" | 0x%02X        |   2   | Rd <- Rd + Rs\n", OP_ADD);
    printf("SUB Rd,Rs| "); print_bin8(OP_SUB);  printf(" | 0x%02X        |   2   | Rd <- Rd - Rs\n", OP_SUB);
    printf("MUL Rd,Rs| "); print_bin8(OP_MUL);  printf(" | 0x%02X        |   2   | Rd <- Rd * Rs\n", OP_MUL);
    printf("INC Rd   | "); print_bin8(OP_INC);  printf(" | 0x%02X        |   2   | Rd <- Rd + 1\n", OP_INC);
    printf("DEC Rd   | "); print_bin8(OP_DEC);  printf(" | 0x%02X        |   2   | Rd <- Rd - 1\n", OP_DEC);
    printf("JMP a    | "); print_bin8(OP_JMP);  printf(" | 0x%02X        |   2   | PC <- addr\n", OP_JMP);
    printf("JZ  a    | "); print_bin8(OP_JZ);   printf(" | 0x%02X        |   2   | if Z==1: PC <- addr\n", OP_JZ);
    printf("JNZ a    | "); print_bin8(OP_JNZ);  printf(" | 0x%02X        |   2   | if Z==0: PC <- addr\n", OP_JNZ);
    printf("PUSH Rd  | "); print_bin8(OP_PUSH); printf(" | 0x%02X        |   2   | SP--; RAM[SP] <- Rd\n", OP_PUSH);
    printf("POP Rd   | "); print_bin8(OP_POP);  printf(" | 0x%02X        |   2   | Rd <- RAM[SP]; SP++\n", OP_POP);
    printf("CALL a   | "); print_bin8(OP_CALL); printf(" | 0x%02X        |   2   | push PC; PC <- addr\n", OP_CALL);
    printf("RET      | "); print_bin8(OP_RET);  printf(" | 0x%02X        |   1   | pop PC\n", OP_RET);
    printf("HLT      | "); print_bin8(OP_HLT);  printf(" | 0x%02X        |   1   | halt\n", OP_HLT);
    printf("===========================================================\n");
    printf("Two-register ops pack the operand byte as (Rd << 4) | Rs.\n\n");
}

/* run the loaded program, printing full state after each instruction */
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
