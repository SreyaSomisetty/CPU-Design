# Program Layout and Execution

## 1. Program Used

The program calculates the factorial of 5 using recursion.

The C program is available in [`recursive_factorial.c`](recursive_factorial.c).

```c

#include <stdio.h>
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }

    return n * factorial(n - 1);
}

int main(void) {
    int n = 5;
    int result = factorial(n);

    printf("factorial(%d) = %d\n", n, result);
    return 0;
}
```

## 2. Expected Output

```text
factorial(5) = 120
```

## 3. Memory Segments

| Segment | Address Range | Contents |
|---|---|---|
| Code/Text | `0x00-0x3F` | Assembly instructions |
| Static/Data | To be finalized | Input, result, and constants |
| Heap | Not used | No dynamic memory allocation |
| Stack | To be finalized | Function arguments, return addresses, and saved values |

The SAP-8 CPU has 256 bytes of RAM. Program code is stored from `0x00` to `0x3F`. The exact data and stack addresses are determined by the final CPU implementation.

## 4. Initial Memory Layout

| Memory Area | Contents | Description |
|---|---|---|
| Code/Text | SAP-8 assembly instructions | Program instructions |
| Static/Data | Input value `5` | Initial factorial input |
| Static/Data | Result storage | Stores the final result |
| Heap | Not used | No dynamic memory allocation |
| Stack | Initially empty | Used during recursive calls |

## 5. Recursive Calls

| Function Call | Argument | Action |
|---|---:|---|
| `factorial(5)` | 5 | Calls `factorial(4)` |
| `factorial(4)` | 4 | Calls `factorial(3)` |
| `factorial(3)` | 3 | Calls `factorial(2)` |
| `factorial(2)` | 2 | Calls `factorial(1)` |
| `factorial(1)` | 1 | Base case returns `1` |

## 6. Stack During Recursion

| Stage | Stack Values | Status |
|---|---|---|
| After calling `factorial(5)` | `5` | Waiting for `factorial(4)` |
| After calling `factorial(4)` | `5, 4` | Waiting for `factorial(3)` |
| After calling `factorial(3)` | `5, 4, 3` | Waiting for `factorial(2)` |
| After calling `factorial(2)` | `5, 4, 3, 2` | Waiting for `factorial(1)` |
| After calling `factorial(1)` | `5, 4, 3, 2, 1` | Base case reached |

## 7. Return Values

| Function Call | Calculation | Returned Value |
|---|---|---:|
| `factorial(1)` | `1` | 1 |
| `factorial(2)` | `2 x 1` | 2 |
| `factorial(3)` | `3 x 2` | 6 |
| `factorial(4)` | `4 x 6` | 24 |
| `factorial(5)` | `5 x 24` | 120 |

## 8. Final Result

```text
Input: 5
Output: factorial(5) = 120
```

The final result is `120`.

The 8-bit binary representation of 120 is:

```text
0111 1000
```

## 9. CPU State During Execution

The CPU state should be recorded after each important step of execution.

| Step | Program Counter | Current Function | Important Registers | Stack State |
|---|---|---|---|---|
| 1 | To be finalized | `factorial(5)` | To be finalized | `5` |
| 2 | To be finalized | `factorial(4)` | To be finalized | `5, 4` |
| 3 | To be finalized | `factorial(3)` | To be finalized | `5, 4, 3` |
| 4 | To be finalized | `factorial(2)` | To be finalized | `5, 4, 3, 2` |
| 5 | To be finalized | `factorial(1)` | To be finalized | `5, 4, 3, 2, 1` |
| 6 | To be finalized | Returning | To be finalized | Values removed as calls return |

## 10. Implementation Note

The exact binary instructions, program-counter values, register values, return addresses, and stack addresses must match the final SAP-8 assembly implementation.

The assembly implementation must define how recursive calls, return addresses, function arguments, and return values are stored and restored.
