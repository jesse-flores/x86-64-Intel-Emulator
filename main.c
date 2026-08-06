#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "memory.h"
#include "cpu.h"

#define MEMORY_SIZE (1024 * 1024) /* 1 MB memory */
#define STACK_BASE (512 * 1024) /* Stack at 512 KB */

typedef struct {
        uint8_t *code;
        uint64_t offset;
        uint64_t capacity;
} Program;

Program *Program_new(uint64_t capacity) {
        Program *prog = malloc(sizeof(Program));
        prog->code = malloc(capacity);
        prog->offset = 0;
        prog->capacity = capacity;
        return prog;
}

void Program_free(Program *prog) {
        free(prog->code);
        free(prog);
}

void Program_emit(Program *prog, uint8_t byte) {
        if (prog->offset < prog->capacity) {
                prog->code[prog->offset++] = byte;
        }
}


// TESTING

/* Simple arithmetic
 * MOV RAX, 5
 * MOV RBX, 3
 * ADD RAX, RBX (RAX = 8)
 * HLT
 */
Program *create_test_arithmetic() {
        Program *prog = Program_new(1024);

        /* MOV RAX, 5 (immediate 64-bit) */
        Program_emit(prog, 0x48); /* REX.W */
        Program_emit(prog, 0xB8); /* MOV RAX, */
        for (int i = 0; i < 8; i++) {
                Program_emit(prog, (i == 0) ? 5 : 0);
        }

        /* MOV RBX, 3 */
        Program_emit(prog, 0x48); /* REX.W */
        Program_emit(prog, 0xBB); /* MOV RBX, */
        for (int i = 0; i < 8; i++) {
                Program_emit(prog, (i == 0) ? 3 : 0);
        }

        /* ADD RAX, RBX */
        Program_emit(prog, 0x48); /* REX.W */
        Program_emit(prog, 0x01); /* ADD */
        Program_emit(prog, 0xD8); /* ModR/M: RAX += RBX */

        /* HLT */
        Program_emit(prog, 0xF4);

        return prog;
}

/* Test 2: Memory operations
 * MOV RAX, 0x1000
 * MOV RBX, 42
 * MOV [RAX], RBX
 * MOV RCX, [RAX]
 * HLT
 */
Program *create_test_memory() {
        Program *prog = Program_new(1024);

        /* MOV RAX, 0x1000 */
        Program_emit(prog, 0x48);
        Program_emit(prog, 0xB8);
        Program_emit(prog, 0x00); Program_emit(prog, 0x10);
        Program_emit(prog, 0x00); Program_emit(prog, 0x00);
        Program_emit(prog, 0x00); Program_emit(prog, 0x00);
        Program_emit(prog, 0x00); Program_emit(prog, 0x00);

        /* MOV RBX, 42 */
        Program_emit(prog, 0x48);
        Program_emit(prog, 0xBB);
        Program_emit(prog, 0x2A); Program_emit(prog, 0x00);
        Program_emit(prog, 0x00); Program_emit(prog, 0x00);
        Program_emit(prog, 0x00); Program_emit(prog, 0x00);
        Program_emit(prog, 0x00); Program_emit(prog, 0x00);

        /* MOV [RAX], RBX */
        Program_emit(prog, 0x48); /* REX.W */
        Program_emit(prog, 0x89); /* MOV */
        Program_emit(prog, 0x18); /* ModR/M: [RAX] = RBX */

        /* MOV RCX, [RAX] */
        Program_emit(prog, 0x48); /* REX.W */
        Program_emit(prog, 0x8B); /* MOV */
        Program_emit(prog, 0x08); /* ModR/M: RCX = [RAX] */

        /* HLT */
        Program_emit(prog, 0xF4);

        return prog;
}

/* Test 3: Conditional jumps and comparison
 * MOV RAX, 5
 * MOV RBX, 5
 * CMP RAX, RBX
 * JE skip_block (should take)
 * MOV RCX, 99
 * skip_block:
 * MOV RDX, 42
 * HLT
 */
Program *create_test_jumps() {
        Program *prog = Program_new(1024);

        /* MOV RAX, 5 */
        Program_emit(prog, 0x48);
        Program_emit(prog, 0xB8);
        for (int i = 0; i < 8; i++) Program_emit(prog, (i == 0) ? 5 : 0);

        /* MOV RBX, 5 */
        Program_emit(prog, 0x48);
        Program_emit(prog, 0xBB);
        for (int i = 0; i < 8; i++) Program_emit(prog, (i == 0) ? 5 : 0);

        /* CMP RAX, RBX */
        Program_emit(prog, 0x48);
        Program_emit(prog, 0x39);
        Program_emit(prog, 0xD8);

        /* JE rel8: Jump 11 bytes forward (skip the MOV RCX, 99 instruction) */
        Program_emit(prog, 0x74);
        Program_emit(prog, 0x0A); /* Correct offset to skip next 11-byte instruction */

        /* MOV RCX, 99 (should be skipped) - 11 bytes total */
        Program_emit(prog, 0x48);
        Program_emit(prog, 0xB9);
        for (int i = 0; i < 8; i++) Program_emit(prog, (i == 0) ? 99 : 0);

        /* MOV RDX, 42 (target of jump) */
        Program_emit(prog, 0x48);
        Program_emit(prog, 0xBA);
        for (int i = 0; i < 8; i++) Program_emit(prog, (i == 0) ? 42 : 0);

        /* HLT */
        Program_emit(prog, 0xF4);

        return prog;
}

/* Test 4: Stack and function calls
 * MOV RAX, 100
 * PUSH RAX
 * MOV RBX, 200
 * PUSH RBX
 * POP RCX
 * POP RDX
 * HLT
 */
Program *create_test_stack() {
        Program *prog = Program_new(1024);

        /* MOV RAX, 100 */
        Program_emit(prog, 0x48);
        Program_emit(prog, 0xB8);
        for (int i = 0; i < 8; i++) Program_emit(prog, (i == 0) ? 100 : 0);

        /* PUSH RAX */
        Program_emit(prog, 0x50);

        /* MOV RBX, 200 */
        Program_emit(prog, 0x48);
        Program_emit(prog, 0xBB);
        for (int i = 0; i < 8; i++) Program_emit(prog, (i == 0) ? 200 : (i == 1) ? 0 : 0);

        /* PUSH RBX */
        Program_emit(prog, 0x53);

        /* POP RCX */
        Program_emit(prog, 0x59);

        /* POP RDX */
        Program_emit(prog, 0x5A);

        /* HLT */
        Program_emit(prog, 0xF4);

        return prog;
}


/*
Experimental results from running the tests:
./emulator --test
==================================================
|      x86-64 Intel Emulator (CS40 Standard)      |
|          Simple System-Level Simulator          |
==================================================

Architecture: 64-bit x86-64 (Intel)
Memory: 1 MB
Registers: 16 x 64-bit (RAX-R15)


TEST 1: Arithmetic Operations (5 + 3)
==================================================
Running emulation...
Emulation halted.

========== CPU STATE ==========
RIP: 0x0000000000000018 RFLAGS: 0x0000000000000200

General Purpose Registers:
RAX: 0x0000000000000008 RBX: 0x0000000000000003
RCX: 0x0000000000000000 RDX: 0x0000000000000000
RSI: 0x0000000000000000 RDI: 0x0000000000000000
RSP: 0x0000000000080000 RBP: 0x0000000000000000
R8: 0x0000000000000000 R9: 0x0000000000000000
R10: 0x0000000000000000 R11: 0x0000000000000000
R12: 0x0000000000000000 R13: 0x0000000000000000
R14: 0x0000000000000000 R15: 0x0000000000000000

Status Flags:
CF: 0 PF: 0 AF: 0 ZF: 0 SF: 0 OF: 0
===========================

Results: 
TEST 2: Memory Read/Write
==================================================
Running emulation...
Emulation halted.

========== CPU STATE ==========
RIP: 0x000000000000001B RFLAGS: 0x0000000000000200

General Purpose Registers:
RAX: 0x0000000000001000 RBX: 0x000000000000002A
RCX: 0x000000000000002A RDX: 0x0000000000000000
RSI: 0x0000000000000000 RDI: 0x0000000000000000
RSP: 0x0000000000080000 RBP: 0x0000000000000000
R8: 0x0000000000000000 R9: 0x0000000000000000
R10: 0x0000000000000000 R11: 0x0000000000000000
R12: 0x0000000000000000 R13: 0x0000000000000000
R14: 0x0000000000000000 R15: 0x0000000000000000

Status Flags:
CF: 0 PF: 0 AF: 0 ZF: 0 SF: 0 OF: 0
===========================

Results: 
TEST 3: Conditional Jumps (CMP + JE)
==================================================
Running emulation...
Emulation halted.

========== CPU STATE ==========
RIP: 0x000000000000002E RFLAGS: 0x0000000000000240

General Purpose Registers:
RAX: 0x0000000000000005 RBX: 0x0000000000000005
RCX: 0x0000000000000000 RDX: 0x000000000000002A
RSI: 0x0000000000000000 RDI: 0x0000000000000000
RSP: 0x0000000000080000 RBP: 0x0000000000000000
R8: 0x0000000000000000 R9: 0x0000000000000000
R10: 0x0000000000000000 R11: 0x0000000000000000
R12: 0x0000000000000000 R13: 0x0000000000000000
R14: 0x0000000000000000 R15: 0x0000000000000000

Status Flags:
CF: 0 PF: 0 AF: 0 ZF: 1 SF: 0 OF: 0
===========================

Results: 
TEST 4: Stack Push/Pop
==================================================
Running emulation...
Emulation halted.

========== CPU STATE ==========
RIP: 0x0000000000000019 RFLAGS: 0x0000000000000200

General Purpose Registers:
RAX: 0x0000000000000064 RBX: 0x00000000000000C8
RCX: 0x00000000000000C8 RDX: 0x0000000000000064
RSI: 0x0000000000000000 RDI: 0x0000000000000000
RSP: 0x0000000000080000 RBP: 0x0000000000000000
R8: 0x0000000000000000 R9: 0x0000000000000000
R10: 0x0000000000000000 R11: 0x0000000000000000
R12: 0x0000000000000000 R13: 0x0000000000000000
R14: 0x0000000000000000 R15: 0x0000000000000000

Status Flags:
CF: 0 PF: 0 AF: 0 ZF: 0 SF: 0 OF: 0
===========================

==================================================
|                 Tests Complete                  |
==================================================

*/

void run_test(const char *name, Program *prog) {
        printf("\n%s\n", name);
        printf("==================================================\n");
    
        Memory_T mem = Memory_new(MEMORY_SIZE);
        CPU_T cpu = CPU_new(mem);
    
        /* Load program into memory */
        for (uint64_t i = 0; i < prog->offset; i++) {
                Memory_write8(mem, i, prog->code[i]);
        }
    
        /* Initialize stack pointer */
        CPU_set_gpr(cpu, REG_RSP, STACK_BASE);

        /* Run emulation */
        printf("Running emulation...\n");
        CPU_run(cpu);
        printf("Emulation halted.\n\n");

        /* Dump final state */
        CPU_dump_state(cpu);
    
        /* Cleanup */
        CPU_free(&cpu);
        Memory_free(&mem);
}

void run_all_tests()
{
        printf("==================================================\n");
        printf("|      x86-64 Intel Emulator (CS40 Standard)      |\n");
        printf("|          Simple System-Level Simulator          |\n");
        printf("==================================================\n");
        printf("\nArchitecture: 64-bit x86-64 (Intel)\n");
        printf("Memory: %d MB\n", MEMORY_SIZE / (1024 * 1024));
        printf("Registers: 16 x 64-bit (RAX-R15)\n");

        /* Arithmetic Test */
        {Program *prog = create_test_arithmetic();
        run_test("\nTEST 1: Arithmetic Operations (5 + 3)", prog);
        Program_free(prog);}

        /* Memory Test */
        {Program *prog = create_test_memory();
        run_test("TEST 2: Memory Read/Write", prog);
        Program_free(prog);}

        /* Conditional Jumps Test */
        {Program *prog = create_test_jumps();
        run_test("TEST 3: Conditional Jumps (CMP + JE)", prog);
        Program_free(prog);}

        /* Stack Operations Test */
        {Program *prog = create_test_stack();
        run_test("TEST 4: Stack Push/Pop", prog);
        Program_free(prog);}

        printf("==================================================\n");
        printf("|                 Tests Complete                  |\n");
        printf("==================================================\n");
}

void print_help()
{
        printf("Available commands:\n");
        printf("\tload <hex> - Load hex bytes into memory\n");
        printf("\tstep - Execute one instruction in program loaded\n");
        printf("\trun - Execute program loaded\n");
        printf("\tdump - Print registers and flags\n");
        printf("\tmem <addr> - Displays 8 bytes from memory at <addr>\n");
        printf("\treset - Reset CPU\n");
        printf("\texit - Exit\n");
}

void load_hex_string(Memory_T mem, CPU_T cpu, char *hex_str)
{
        uint64_t addr = 0;
        char *token = strtok(hex_str, " \t\n\r");
        while (token) {
                uint8_t byte = (uint8_t)strtol(token, NULL, 16);
                Memory_write8(mem, addr++, byte);
                token = strtok(NULL, " \t\n\r");
        }

        CPU_set_rip(cpu, 0); // Reset instruction pointer
        CPU_set_gpr(cpu, REG_RSP, STACK_BASE);
        printf("Loaded %lu bytes into memory at 0x0000.\n", addr);
}

int main(int argc, char *argv[]) {

        if (argc == 2 && strcmp(argv[1], "--test") == 0) {
                run_all_tests();
                
                return 0;
        }

        printf("Type 'help' for a list of available commands\n");

        Memory_T mem = Memory_new(MEMORY_SIZE);
        CPU_T cpu = CPU_new(mem);
        CPU_set_gpr(cpu, REG_RSP, STACK_BASE);

        char userIn[1024];

        while(true) {
                printf("\nx86> ");
                if(fgets(userIn, sizeof(userIn), stdin) == NULL) break;

                char *command = strtok(userIn, " \t\n\r");
                if (!command) continue;

                if (strcmp(command, "help") == 0) print_help();
                else if (strcmp(command, "load") == 0) {
                        char *hex_data = strtok(NULL, "\n\r");

                        if (hex_data) {
                                load_hex_string(mem, cpu, hex_data);
                                if(!CPU_is_running(cpu)) {
                                        CPU_free(&cpu);
                                        cpu = CPU_new(mem);
                                        CPU_set_gpr(cpu, REG_RSP, STACK_BASE);
                                } else {
                                        printf("Usage: load 48 b7 02 00 00 00 00 00 00 00 f4\n");
                                }
                        }
                } else if (strcmp(command, "step") == 0) {
                        if (CPU_is_running(cpu)) {
                                CPU_step(cpu);
                                CPU_dump_state(cpu);
                        } else {
                                printf("CPU halted. Reset or lead new code\n");
                        }
                } else if (strcmp(command, "run") == 0) {
                        if (CPU_is_running(cpu)) {
                                printf("Executin...\n");
                                CPU_run(cpu);
                                printf("Finished execution.\n");
                                CPU_dump_state(cpu);
                        } else {
                                printf("CPU halted. Reset or lead new code\n");
                        }
                } else if (strcmp(command, "dump") == 0) {
                        CPU_dump_state(cpu);
                } else if (strcmp(command, "mem") == 0) {
                        char *addr_str = strtok(NULL, "\n\r");

                        if (addr_str) {
                                uint64_t addr = strtoull(addr_str, NULL, 16);
                                printf("Memory at 0x%lX: ", addr);
                                for (int i = 0; i < 8; i++) {
                                        printf("%X ", Memory_read8(mem, addr+i));
                                }
                                printf("\n");
                        } else {
                                printf("Usage: mem <hex_address>\n");
                        }
                } else if (strcmp(command, "run") == 0) {
                        CPU_free(&cpu);
                        Memory_free(&mem);
                        mem = Memory_new(MEMORY_SIZE);
                        cpu = CPU_new(mem);
                        CPU_set_gpr(cpu, REG_RSP, STACK_BASE);
                        printf("Hardware reseted.\n");
                } else if (strcmp(command, "exit") == 0) {
                        break;
                } else {
                        printf("Unknown command. Type 'help' for a list of commands.\n");
                }
                
        }

        CPU_free(&cpu);
        Memory_free(&mem);
        printf("Exiting emulation\n");

        return 0;
}