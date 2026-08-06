# x86-64-Intel-Emulator
A simple [CS40-inspired](https://www.cs.tufts.edu/comp/40/) attempt to an x86-64 (Intel 64-bit) architecture emulator written in pure C. Built for clear and simple execution of x86-64 machine code.

## CS40 Background
CS40 is known at Tufts as one of the most challenging and demanding CS courses at Tufts University. Course website can be found at [https://www.cs.tufts.edu/comp/40/](https://www.cs.tufts.edu/comp/40/).

## Brief System Specs

### Architecture
- **ISA**: x86-64 (Intel 64-bit)
- **Memory**: 1 MB linear addressable space (configurable)
- **Registers**: 16 x 64-bit GPRs (RAX-R15)
- **Flags**: 6 arithmetic flags (CF, ZF, AF, SF, PF, OF)
- **Design**: Fetch-Decode-Execute pipeline

### Instruction Support
- **MOV**: Register-register, memory, immediates
- **Arithmetic**: ADD, SUB, CMP, INC, DEC
- **Logical**: AND, OR, XOR
- **Control**: JMP, JE, JNE, JL, JGE, CALL, RET
- **Stack**: PUSH, POP
- **System**: HLT, NOP

### x86-64 Features
- **REX Prefixes**: Full W, R, X, B bit support
- **Addressing Modes**: Register, indirect, displacement-based, SIB
- **Endianness**: Proper little-endian byte ordering
- **Immediates**: 8/32/64-bit with sign extension
- **Flag Updates**: Automatic and correct per specification

### Limitations
- No floating point support
- No interrupts or exceptions
- No I/O or peripherals emulated
- Simplified version of instruction set


## Core Components

1. **Memory Subsystem** (`memory.h`, `memory.c`)
   - Linear address space (configurable, default 1MB)
   - Little-endian byte ordering
   - 8-, 16-, 32-, and 64-bit read/write accessors
   - Bounds checking via assertions

2. **CPU Subsystem** (`cpu.h`, `cpu.c`)
   - 16 general-purpose 64-bit registers (RAX-R15)
   - Instruction pointer (RIP)
   - Status flags (RFLAGS)
   - Opaque CPU state management
   - Full instruction execution engine

3. **Instruction Decoder** (`decode.h`, `decode.c`)
   - REX prefix parsing (0x40-0x4F)
   - ModR/M byte decoding
   - SIB byte handling (Scale-Index-Base)
   - Displacement and immediate value extraction
   - Comprehensive opcode table

4. **Flags Subsystem** (`flags.h`, `flags.c`)
   - Arithmetic flags: CF (Carry), ZF (Zero), SF (Sign), OF (Overflow)
   - Status flags: PF (Parity), AF (Auxiliary)
   - Automatic flag updates on operations

## File Structure

``` x86-64-emulator/
├── memory.h/.c - Memory handling from 0x0 to 0xFFFFF
├── cpu.h/.c - CPU execution
├── decode.h/.c - Instruction decoder
├── flags.h/.c - Arithmetic flags (CF, ZF, SF, OF)
├── main.c - Test programs and driver
├── Makefile - Build instruction
└── README.md - Overview and usage
```

## Supported Instructions

### Movement (MOV)
- `MOV r64, r64` (register to register)
- `MOV r64, [mem]` (memory to register)
- `MOV [mem], r64` (register to memory)
- `MOV r64, imm32` (32-bit immediate, sign-extended)
- `MOV r64, imm64` (64-bit immediate)

### Arithmetic
- `ADD r/m64, r64` / `ADD r64, r/m64`
- `SUB r/m64, r64` / `SUB r64, r/m64`
- `CMP r/m64, r64` / `CMP r64, r/m64`

### Logical
- `AND r/m64, r64` / `AND r64, r/m64`
- `OR r/m64, r64` / `OR r64, r/m64`
- `XOR r/m64, r64` / `XOR r64, r/m64`

### Control Flow
- `JMP rel32` / `JMP rel8`
- `JE/JZ rel8` (jump if equal/zero)
- `JNE/JNZ rel8` (jump if not equal/not zero)
- `JL rel8` (jump if less than - signed)
- `JGE rel8` (jump if greater than or equal - signed)
- `CALL rel32` (with stack push of return address)
- `RET` (pop return address and jump)

### Stack Operations
- `PUSH r64` / `PUSH imm32`
- `POP r64`

### Special
- `NOP` (no operation)
- `HLT` (halt execution)

## Technical Features

### x86-64 Support
- **REX Prefix Handling**: Full support for W, R, X, B bits
        - REX.W: 64-bit operand size override
        - REX.R: Register field extension
        - REX.X: SIB index field extension
        - REX.B: Register/ModR/M r/m field extension
  
- **Memory Addressing Modes**
        - Register direct: [reg]
        - Register + SIB: [base + scale*index + displacement]
        - Displacement variants: 8-bit, 32-bit

### Instruction Encoding
- Proper little-endian immediate value handling
- ModR/M byte decoding: mod (2 bits), reg (3 bits), r/m (3 bits)
- SIB byte parsing: scale (2 bits), index (3 bits), base (3 bits)

### Calling Convention Aware
- RSP (stack pointer) automatically managed
- Stack-based return address handling
- Proper 8-byte alignment conventions

## Code Quality

- **CS40 Standards**: Clean, simple, extensible design
- **No External Dependencies**: Pure C implementation (C99)
- **Encapsulation**: Opaque pointer types (Memory_T, CPU_T)
- **Error Handling**: Assertions for development-time validation
- **Modularity**: Each subsystem is independently testable

## Building

```bash
make

make run

make clean
```

## Technical Nuances Implemented

1. **Sign Extension**: Immediate values properly sign-extended
2. **Overflow Detection**: Proper signed/unsigned overflow calculation
3. **Register Width**: REX.W controls operand size (32-bit vs 64-bit)
4. **Endianness**: Explicit little-endian byte ordering
5. **Flag Semantics**: Accurate flag updates per x86-64 spec
6. **RIP Updates**: Proper instruction pointer advancement

## Limitations and Trade-offs

- No floating-point support (FPU/SSE)
- No segment register handling (simplified flat model)
- No interrupts or exceptions
- No paging or virtual memory
- Simplified error handling (assertions rather than exceptions)
- No performance optimization

These are intentional simplifications focusing on clarity (for my sanity).

## References

- Intel 64 and IA-32 Architectures Software Developer's Manual
- x86-64 Application Binary Interface (System V AMD64 ABI)
- CS40: Computer Architecture (Tufts University)


# x86-64 Emulator Quick Reference

## Register Reference

### General Purpose Registers
```
RAX (0) - Accumulator
RCX (1) - Counter
RDX (2) - Data
RBX (3) - Base
RSP (4) - Stack Pointer
RBP (5) - Base Pointer
RSI (6) - Source Index
RDI (7) - Destination Index
R8 (8) - Additional (REX-only)
R9 (9) - Additional (REX-only)
R10 (10) - Additional (REX-only)
R11 (11) - Additional (REX-only)
R12 (12) - Additional (REX-only)
R13 (13) - Additional (REX-only)
R14 (14) - Additional (REX-only)
R15 (15) - Additional (REX-only)
```

## Flag Reference

### Carry Flag (CF) - Bit 0
- Set by ADD if result < op1 (unsigned overflow)
- Set by SUB if op1 < op2 (borrow)

### Zero Flag (ZF) - Bit 6
- Set if result == 0
- Used by JE/JZ (jump if zero)

### Sign Flag (SF) - Bit 7
- Set if MSB is 1 (negative in signed interpretation)
- Used by JL/JGE

### Overflow Flag (OF) - Bit 11
- Set on signed arithmetic overflow
- ADD: different sign operands, same sign result
- SUB: different sign operands, different sign result


## Memory Layout

```
0x00000 - 0x00FFF  [Program code]
0x01000 - 0x10000  [Heap/Data]
0x10000 - 0x7FFFF  [Free space]
0x80000 - 0x80FFF  [Stack area (RSP starts here)]
0x81000 - 0xFFFFF  [Reserved]
```

## Stack Convention

- RSP points to top of stack (decrements on push)
- Stack grows downward (from high to low addresses)
- PUSH: RSP -= 8, store value at RSP
- POP: load value from RSP, RSP += 8
- CALL: PUSH return address (RIP), then jump
- RET: POP to RSP, then jump to popped address


# Code Examples

## Compute arithmetic with proper flag managment
```c
// Add two numbers
MOV RAX, 5
MOV RBX, 3
ADD RAX, RBX // RAX = 8
HLT
```
## Memory operations
```c
// Store and load from memory
MOV RAX, 0x1000
MOV RBX, 42
MOV [RAX], RBX // Store
MOV RCX, [RAX] // Load (RCX = 42)
HLT
```
## Conditional jumps/logic
```c
// Compare and branch
CMP RAX, RBX
JE equal_label
// code if not equal
// would go here
// ...
equal_label:
// code if equal
// would go here
// ...
HLT
```
## Function calling with stack management
```c
// Call with return
CALL function_address
// After return here
HLT

function_address:
// Function code
RET
```
## Where additional stack operations are supported
```c
// Save values on stack
PUSH RAX
PUSH RBX

// ...
// Some kind of code here
// ...

// Restore values from stack
POP RBX
POP RAX
HLT
```