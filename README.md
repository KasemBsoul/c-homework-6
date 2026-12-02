# C Data Processing & Fixed-Point Arithmetic

![Language](https://img.shields.io/badge/Language-C-A8B9CC?logo=c&logoColor=white)
![Standard](https://img.shields.io/badge/Standard-C99-blue)
![Interface](https://img.shields.io/badge/Interface-CLI-475569)

A modular C programming project combining text-data recovery, pointer-based data structures, bitwise matching, and 16-bit fixed-point arithmetic. The repository contains three command-line programs developed as part of an academic programming assignment.

## Project overview

| Module | Functionality | Concepts |
| --- | --- | --- |
| Data recovery | Cleans corrupted text records, removes duplicate identifiers, and sorts records by organizational rank. | File I/O, string parsing, structs, dynamic buffers, `qsort` |
| Hierarchical lookup | Builds an organizational tree with linked support lists and searches for matching encoded identifiers. | Pointers, dynamic allocation, linked lists, XOR, AND, bit masks |
| Fixed-point arithmetic | Evaluates a quadratic polynomial using signed 16-bit fixed-point values. | Integer arithmetic, binary representation, bit shifting, intermediate precision |

## Architecture

```mermaid
flowchart LR
    A[Corrupted text] --> B[Data recovery: ex1]
    B --> C[Clean records]
    C --> D[Hierarchy: org_tree]
    E[Encoded identifier] --> F[Bitwise matching: ex2]
    D --> F
    F --> G[Matching record]
    H[Raw fixed-point inputs] --> I[Polynomial evaluator: ex3]
    I --> J[Fixed-point arithmetic library]
    J --> K[Decimal output]
```

The fixed-point evaluator is independent of the data recovery and lookup pipeline.

### 1. Data recovery

- Removes selected corruption characters and normalizes whitespace.
- Extracts names, alphanumeric identifiers (called fingerprints in the assignment), and roles.
- Deduplicates records by identifier and sorts them by role and original insertion order.

### 2. Hierarchical lookup and bitwise matching

The organization is modeled using a root node, two branch nodes, and singly linked support lists. Nodes are allocated dynamically and released after the lookup.

```text
Boss
├── Left Hand
│   └── Support_Left → Support_Left → ...
└── Right Hand
    └── Support_Right → Support_Right → ...
```

The lookup reads nine encoded bytes, tries eleven consecutive mask values starting at a supplied integer, and checks XOR and AND transformations against the stored identifiers. AND matching is not a reversible decryption algorithm; this module is an educational bitwise matching exercise, not a cryptographic security implementation.

### 3. Fixed-point arithmetic

The arithmetic library uses signed 16-bit raw values with a configurable number of fractional bits, `q`.

$$
v = \frac{\mathrm{raw}}{2^q}
$$

Multiplication uses a wider integer intermediate and shifts the result back to the original scaling. The polynomial evaluator computes:

$$
y = ax^2-bx+c
$$

The module implements addition, subtraction, multiplication, and six-decimal output formatting without floating-point arithmetic. Fixed-point representation is particularly relevant to resource-constrained embedded systems and digital hardware. The current implementation assumes valid inputs and does not implement saturation or comprehensive overflow handling.

## Repository structure

```text
.
├── ex1.c             # Text recovery and sorting
├── ex2.c             # Bitwise identifier matching
├── org_tree.c        # Hierarchical data structure implementation
├── org_tree.h        # Data structure definitions and interface
├── ex3.c             # Fixed-point polynomial CLI
├── fixed_point.c     # Fixed-point arithmetic implementation
├── fixed_point.h     # Arithmetic interface
└── README.md
```

## Build

A C99-compatible compiler such as GCC is sufficient. Run these commands from the repository root:

```bash
gcc -std=c99 -Wall -Wextra ex1.c -o ex1
gcc -std=c99 -Wall -Wextra ex2.c org_tree.c -o ex2
gcc -std=c99 -Wall -Wextra ex3.c fixed_point.c -o ex3
```

## Usage examples

### Recover records and find an encoded identifier

Create a text file named `corrupted.txt` with the following illustrative record:

```text
Fi#rst Na!me: A h m a d
Sec@ond Name: Ali
Finger?print: AB12CD345
Pos!ition: Bo ss
```

```bash
./ex1 corrupted.txt clean.txt
```

Expected contents of `clean.txt`:

```text
First Name: Ahmad
Second Name: Ali
Fingerprint: AB12CD345
Position: Boss
```

For an illustrative XOR mask of 42, save the following nine lines as `cipher_bits.txt`:

```text
01101011
01101000
00011011
00011000
01101001
01101110
00011001
00011110
00011111
```

```bash
./ex2 clean.txt cipher_bits.txt 42
```

Expected result: a match for `AB12CD345`, using mask 42 and XOR.

### Evaluate a fixed-point polynomial

```bash
./ex3 24 32 16 8 4
```

With four fractional bits, the raw inputs represent x = 1.5, a = 2, b = 1, and c = 0.5. The expected polynomial result is 3.5.

```text
the polynomial output for a=2.000000, b=1.000000, c=0.500000 is 3.500000
```

The evaluator also accepts a text file containing the five raw integer inputs in the same order.

## Technical skills demonstrated

- Modular C development and header/source separation
- Pointer manipulation and dynamic memory management
- Tree and linked-list data structures
- Text processing, file I/O, record deduplication, and sorting
- Bitwise transformations, masking, and integer-based numerical computation
- Fixed-point representation and scaling

## Project context

Academic C programming project. The examples above illustrate the intended behavior; they are not a claim of a completed automated test suite.
