# SIC/XE Two-Pass Assembler with Program Blocks

A comprehensive, production-ready implementation of a two-pass assembler for the SIC/XE (Simplified Instructional Computer - Extended Edition) architecture with full support for program blocks and comprehensive error detection.

## Features

### Core Functionality
- **Two-Pass Assembly**: Complete implementation of both Pass 1 and Pass 2
- **Program Blocks**: Full support for multiple program blocks using the `USE` directive
- **Instruction Formats**: Supports all SIC/XE instruction formats (1, 2, 3, and 4)
- **Format 4 Instructions**: Extended format instructions with 20-bit direct addressing

### Addressing Modes
- **Immediate addressing** (`#`)
- **Indirect addressing** (`@`)
- **Indexed addressing** (`,X`)
- **Simple addressing**
- **PC-relative addressing** (automatic)
- **Base-relative addressing** (with BASE directive)

### Error Detection
The assembler performs comprehensive error checking and reports:
- Invalid opcodes
- Undefined symbols
- Duplicate symbol definitions
- Invalid label format (max 8 alphanumeric, must start with letter)
- Missing required directives (START, END)
- Invalid operand formats
- Displacement out of range errors
- Invalid register specifications
- Invalid literal formats
- Address overflow errors
- And many more...

### Output Files
- **intermediate.txt** - Intermediate representation with addresses
- **symtab.txt** - Symbol table with addresses and attributes
- **littab.txt** - Literal table
- **blocktab.txt** - Program block information
- **output.obj** - Object program in standard SIC/XE format
- **listing.txt** - Comprehensive assembly listing
- **errors_pass1.txt** - Pass 1 error report (if errors occur)
- **errors_pass2.txt** - Pass 2 error report (if errors occur)

## Project Structure

```
.
├── main.cpp          # Main program driver with error display
├── pass1.h           # Pass 1 header file
├── pass1.cpp         # Pass 1 implementation
├── pass2.h           # Pass 2 header file
├── pass2.cpp         # Pass 2 implementation
├── optab.h           # Operation table header
├── optab.cpp         # Operation table implementation
├── utils.h           # Utility functions header
├── utils.cpp         # Utility functions implementation
├── types.h           # Common data structures and types
├── Makefile          # Build configuration
├── sample.asm        # Sample input file
└── README.md         # This file
```

## Building the Assembler

### Prerequisites

- C++ compiler with C++11 support (g++, clang++)
- Make utility

### Compilation

To compile the assembler:

```bash
make
```

This generates an executable named `assembler`.

To clean build files:

```bash
make clean        # Remove object files and executable
make cleanall     # Remove all generated files including output
```

## Running the Assembler

### Basic Usage

```bash
./assembler <input_file>
```

### Example

```bash
./assembler sample.asm
```

### Successful Assembly Output

```
╔════════════════════════════════════════════════════════════╗
║     SIC/XE Two-Pass Assembler with Program Blocks         ║
╚════════════════════════════════════════════════════════════╝

Input file: sample.asm

▶ Running Pass 1...
✓ Pass 1 completed successfully!
  Generated: intermediate.txt, symtab.txt, littab.txt, blocktab.txt

▶ Running Pass 2...
✓ Pass 2 completed successfully!
  Generated: output.obj, listing.txt

╔════════════════════════════════════════════════════════════╗
║  ✓ Assembly Completed Successfully!                       ║
╚════════════════════════════════════════════════════════════╝
```

### Error Output Example

If errors are detected:

```
✗ Pass 1 FAILED with 3 error(s)

╔════════════════════════════════════════════════════════════╗
║  ASSEMBLY ERRORS - PASS 1                                  ║
╠════════════════════════════════════════════════════════════╣
║  Total Errors: 3                                           ║
╚════════════════════════════════════════════════════════════╝

[Line 15] UNDEFINED_SYMBOL
  └─> Undefined symbol 'BUFFER'
      Source:         LDA     BUFFER

[Line 22] INVALID_OPCODE
  └─> Unknown opcode 'LOAD'
      Source:         LOAD    #100

[Line 30] DUPLICATE_SYMBOL
  └─> Symbol 'LOOP' already defined
      Source: LOOP    COMP    #0
```

## Input File Format

### Source Code Format

```
[LABEL] OPCODE [OPERAND] [COMMENT]
```

- **LABEL**: Optional, must start with a letter, max 8 alphanumeric characters
- **OPCODE**: Required, instruction mnemonic or assembler directive
- **OPERAND**: Optional, depends on the instruction
- **COMMENT**: Optional, starts with '.'

### Supported Directives

| Directive | Description | Example |
|-----------|-------------|---------|
| `START` | Define program name and starting address | `PROG START 1000` |
| `END` | Mark end of program | `END PROG` |
| `USE` | Switch to a different program block | `USE CDATA` |
| `WORD` | Generate one-word (3 bytes) integer | `COUNT WORD 10` |
| `BYTE` | Generate character or hex constant | `MSG BYTE C'HELLO'` |
| `RESW` | Reserve words | `BUFFER RESW 100` |
| `RESB` | Reserve bytes | `TEMP RESB 50` |
| `BASE` | Set base register | `BASE LENGTH` |
| `NOBASE` | Disable base-relative addressing | `NOBASE` |
| `LTORG` | Generate literal pool | `LTORG` |
| `EQU` | Define symbol value | `SIZE EQU 100` |

### Addressing Mode Examples

```assembly
. Immediate addressing
        LDA     #10         . Load constant 10
        LDA     #BUFFER     . Load address of BUFFER

. Indirect addressing
        LDA     @POINTER    . Load from address in POINTER

. Indexed addressing
        LDA     TABLE,X     . Load from TABLE[X]

. Simple addressing
        LDA     BUFFER      . Load from BUFFER

. Format 4 (extended)
        +LDA    BUFFER      . 4-byte instruction
        +JSUB   FARAWAY     . Can reach distant addresses
```

### Literal Examples

```assembly
        LDA     =C'EOF'     . Character literal
        LDA     =X'F1'      . Hex literal
        COMP    =C'END'     . Compare with literal
```

## Sample Program

```assembly
COPY    START   1000
        USE     CDATA
FIRST   LDA     #3
        LDB     #LENGTH
        BASE    LENGTH
        
        USE     CBLKS
BUFFER  RESB    4096
        
        USE     CDATA
LOOP    +JSUB   RDREC
        LDA     BUFFER
        COMP    =C'EOF'
        JEQ     ENDFIL
        J       LOOP
        
ENDFIL  LDA     =C'END'
        STA     BUFFER
        RSUB
        
RDREC   CLEAR   X
        +LDT    #4096
        RMO     A,X
        RSUB
        
LENGTH  WORD    4096
        USE     CDATA
        END     FIRST
```

## Error Types

The assembler detects and reports the following error types:

### Pass 1 Errors
- `INVALID_LABEL` - Label doesn't meet naming rules
- `INVALID_OPCODE` - Unknown operation code
- `INVALID_FORMAT` - Format 4 used with non-extendable instruction
- `INVALID_OPERAND` - Operand format error
- `INVALID_LITERAL` - Malformed literal
- `DUPLICATE_SYMBOL` - Symbol defined multiple times
- `DUPLICATE_START` - Multiple START directives
- `DUPLICATE_END` - Multiple END directives
- `MISSING_LABEL` - Required label missing
- `MISSING_OPERAND` - Required operand missing
- `MISSING_START` - Program lacks START directive
- `MISSING_END` - Program lacks END directive
- `UNDEFINED_SYMBOL` - Symbol used in EQU/END not defined

### Pass 2 Errors
- `UNDEFINED_SYMBOL` - Symbol used but never defined
- `UNDEFINED_LITERAL` - Literal used but not in literal table
- `INVALID_REGISTER` - Invalid register name or number
- `INVALID_IMMEDIATE` - Invalid immediate value format
- `DISPLACEMENT_ERROR` - Target address out of range
- `ADDRESS_OVERFLOW` - Address exceeds 20-bit limit (Format 4)
- `INVALID_OPCODE` - Opcode validation error

## Object File Format

The assembler generates standard SIC/XE object files:

```
H<name><start><length>       Header record
T<start><length><objcode>    Text record(s)
E<first_exec_addr>           End record
```

Example:
```
HCOPY  00100000107A
T0010001E0320001400331002F10000000003
T00101E0C4B1010B4001000000000
E001000
```

## Advanced Features

### Program Blocks

Use the `USE` directive to work with multiple program blocks:

```assembly
        USE     CDATA       . Switch to data block
DATA1   WORD    100

        USE     CBLKS       . Switch to buffer block
BUFF    RESB    1000

        USE     CDATA       . Back to data block
DATA2   WORD    200
```

### Format 4 Instructions

Extend any Format 3 instruction to Format 4 using `+`:

```assembly
        LDA     NEAR        . Format 3 (PC or base relative)
        +LDA    FAR         . Format 4 (direct, 20-bit address)
        +JSUB   ROUTINE     . Can call distant subroutines
```

### Literals

Literals are automatically pooled at `LTORG` or `END`:

```assembly
        LDA     =C'TEST'    . Define and use literal
        COMP    =X'0F'      . Hex literal
        LTORG               . Generate literal pool here
```

## Troubleshooting

### Common Errors

1. **"Cannot open input file"**
   - Check file exists and path is correct
   - Verify read permissions

2. **"Undefined symbol"**
   - Ensure symbol is defined before use (or use Format 4)
   - Check spelling and case sensitivity

3. **"Displacement out of range"**
   - Use `BASE` directive for base-relative addressing
   - Or use Format 4 instruction (`+` prefix)

4. **"Invalid label"**
   - Label must start with a letter
   - Maximum 8 characters
   - Only alphanumeric characters

## Development

### Adding New Instructions

To add new instructions, modify `optab.cpp`:

```cpp
opcodes["NEWINST"] = 0xXX;
formats["NEWINST"] = 3;  // or 1, 2
```

### Extending Error Detection

Add new error types in `types.h` and implement checks in `pass1.cpp` or `pass2.cpp` using the `addError()` method.

## License

This project is provided for educational purposes.

## Author

Created for System Software course implementation.

## Version

Version 1.0 - Complete implementation with comprehensive error handling