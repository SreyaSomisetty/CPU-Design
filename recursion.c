/* ============================================================================
 * recursion.c  --  SAP-8 recursive factorial demo          CMPE-220 CPU Design
 * ----------------------------------------------------------------------------
 * Loads a RECURSIVE factorial program (machine code, in binary) into RAM and
 * runs it on the SAP-8 CPU. The four program segments (text, data, heap,
 * stack) are printed at each recursive CALL and RET and at the end, so the
 * growth and unwinding of the call stack is visible.
 *
 *   C program being simulated (see recursive_factorial.c):
 *
 *       int factorial(int n) {
 *           if (n <= 1) return 1;            // base case
 *           return n * factorial(n - 1);     // recursive case
 *       }
 *       int main(void) {
 *           return factorial(4);             // 4! = 24 (fits in 8 bits)
 *       }
 *
 * CALLING CONVENTION (hand-chosen for SAP-8):
 *   - argument n is passed in R0
 *   - return value comes back in R0
 *   - a recursive call saves the caller's n on the stack (PUSH R0) and
 *     restores it afterwards (POP R1), then multiplies: R0 = n * factorial(n-1)
 *
 * The base-case test "n <= 1" is done as: if (n - 1 == 0) return 1, i.e. copy
 * n to a scratch register, DEC it, and branch on the zero flag. (n starts at
 * >= 1 in this demo, so n==0 never occurs.)
 * ========================================================================== */

int printf(const char *fmt, ...);

/* --- state & functions from sap8.c --------------------------------------- */
#define RAM_SIZE 256
extern unsigned char RAM[RAM_SIZE];
extern unsigned char R[4];
extern unsigned char PC, IR, SP, Z;
extern int halted;
void reset(void);
int  step(void);
void print_cpu(void);
void print_ram(int start, int end);
void print_segments(void);

/* opcodes (kept in sync with sap8.c) */
#define OP_LDI 0x01
#define OP_STR 0x03
#define OP_MOV 0x04
#define OP_MUL 0x07
#define OP_JNZ 0x0C
#define OP_PUSH 0x0D
#define OP_POP 0x0E
#define OP_CALL 0x0F
#define OP_RET 0x10
#define OP_HLT 0xFF

#define PAIR(rd, rs) (unsigned char)(((rd) << 4) | (rs))

/* --------------------------------------------------------------------------
 * The recursive factorial program as SAP-8 machine code.
 *
 *   main:                             ; addr
 *     00: LDI R0, 4                   ; n = 4                     01 00 04
 *     03: CALL factorial              ; R0 = factorial(4)         0F 09
 *     05: STR R0, 0x40                ; RAM[0x40] = result        03 00 40
 *     08: HLT                                                     FF
 *
 *   factorial:                        ; n in R0, result in R0
 *     09: MOV R2, R0                  ; R2 = n (scratch)          04 20
 *     0B: DEC R2                      ; R2 = n - 1  (sets Z)      09 02
 *     0D: JNZ 0x13                    ; if n-1 != 0 -> recurse    0C 13
 *     0F: LDI R0, 1                   ; base case: return 1       01 00 01
 *     12: RET                                                     10
 *   recurse:
 *     13: PUSH R0                     ; save n                    0D 00
 *     15: DEC R0                      ; R0 = n - 1                09 00
 *     17: CALL factorial              ; R0 = factorial(n-1)       0F 09
 *     19: POP R1                      ; R1 = saved n              0E 01
 *     1B: MUL R0, R1                  ; R0 = factorial(n-1) * n   07 01
 *     1D: RET                                                     10
 *
 * Note: DEC/MUL use opcode 0x09 / 0x07; the loader writes the exact bytes.
 * ------------------------------------------------------------------------ */
static const unsigned char PROG[] = {
    /*00*/ OP_LDI, 0, 4,
    /*03*/ OP_CALL, 0x09,
    /*05*/ OP_STR, 0, 0x40,
    /*08*/ OP_HLT,
    /*09*/ OP_MOV, PAIR(2,0),
    /*0B*/ 0x09, 2,            /* DEC R2 */
    /*0D*/ OP_JNZ, 0x13,
    /*0F*/ OP_LDI, 0, 1,
    /*12*/ OP_RET,
    /*13*/ OP_PUSH, 0,
    /*15*/ 0x09, 0,            /* DEC R0 */
    /*17*/ OP_CALL, 0x09,
    /*19*/ OP_POP, 1,
    /*1B*/ OP_MUL, PAIR(0,1),
    /*1D*/ OP_RET
};

void load(int addr, const unsigned char *bytes, int n) {
    int i;
    for (i = 0; i < n; i++) RAM[addr + i] = bytes[i];
}

int main(void) {
    int stepno = 0;
    unsigned char pc_before, op;

    reset();
    load(0x00, PROG, sizeof(PROG));

    printf("\n############################################################\n");
    printf("# RECURSIVE FACTORIAL : factorial(4) = 24 (0x18)\n");
    printf("# Four segments shown at each CALL / RET and at the end.\n");
    printf("############################################################\n");
    printf("INITIAL STATE (program loaded as binary machine code)\n");
    print_cpu();
    print_ram(0x00, 0x1F);       /* the TEXT segment: the loaded program     */
    print_segments();

    while (!halted && stepno < 1000) {
        stepno++;
        pc_before = PC;
        op = RAM[PC];            /* peek opcode so we can label CALL/RET      */
        step();

        /* Print the four segments only on the interesting events: each
         * recursive CALL and RET (stack changes) and keep it readable. */
        if (op == OP_CALL || op == OP_RET) {
            printf("\n-- step %d : %s (from PC=0x%02X) --\n",
                   stepno, (op == OP_CALL ? "CALL factorial" : "RET"), pc_before);
            print_cpu();
            print_segments();
        }
    }

    printf("\n-- END OF PROGRAM (step %d) --\n", stepno);
    print_cpu();
    print_segments();
    print_ram(0x40, 0x47);       /* DATA segment: the stored result          */
    printf("\n>>> factorial(4) = RAM[0x40] = %d (0x%02X)\n", RAM[0x40], RAM[0x40]);
    return 0;
}
