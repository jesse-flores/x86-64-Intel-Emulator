#include "flags.h"
#include "cpu.h"

static void set_flag(CPU_T cpu, uint64_t flag, bool value) {
        uint64_t rflags = CPU_get_rflags(cpu);
        if (value) rflags |= flag;
        else rflags &= ~flag;
        CPU_set_rflags(cpu, rflags);
}

void Flags_update_add(CPU_T cpu, uint64_t op1, uint64_t op2, uint64_t result, int size_bytes) {
        int shift = (size_bytes * 8) - 1;
        uint64_t sign_mask = 1ULL << shift;

        // Zero Flag
        set_flag(cpu, FLAG_ZF, result == 0);

        // Sign Flag
        set_flag(cpu, FLAG_SF, (result & sign_mask) != 0);

        // Overflow Flag: if signs of operands are same, but sign of result is different
        bool op1_sign = (op1 & sign_mask) != 0;
        bool op2_sign = (op2 & sign_mask) != 0;
        bool res_sign = (result & sign_mask) != 0;
        set_flag(cpu, FLAG_OF, (op1_sign == op2_sign) && (op1_sign != res_sign));

        // Carry Flag: if result is strictly less than one of the operands
        set_flag(cpu, FLAG_CF, result < op1);
}

void Flags_update_sub(CPU_T cpu, uint64_t op1, uint64_t op2, uint64_t result, int size_bytes) {
        int shift = (size_bytes * 8) - 1;
        uint64_t sign_mask = 1ULL << shift;

        set_flag(cpu, FLAG_ZF, result == 0);
        set_flag(cpu, FLAG_SF, (result & sign_mask) != 0);

        // Overflow: op1 and op2 have different signs, and result sign differs from op1 sign
        bool op1_sign = (op1 & sign_mask) != 0;
        bool op2_sign = (op2 & sign_mask) != 0;
        bool res_sign = (result & sign_mask) != 0;
        set_flag(cpu, FLAG_OF, (op1_sign != op2_sign) && (op1_sign != res_sign));

        // Carry Flag: if op1 < op2
        set_flag(cpu, FLAG_CF, op1 < op2);
}

void Flags_update_and(CPU_T cpu, uint64_t result, int size_bytes) {
        int shift = (size_bytes * 8) - 1;
        uint64_t sign_mask = 1ULL << shift;

        set_flag(cpu, FLAG_ZF, result == 0);
        set_flag(cpu, FLAG_SF, (result & sign_mask) != 0);
        set_flag(cpu, FLAG_CF, false); /* AND clears carry */
        set_flag(cpu, FLAG_OF, false); /* AND clears overflow */
}

bool Flags_get_ZF(CPU_T cpu) { return (CPU_get_rflags(cpu) & FLAG_ZF) != 0; }
bool Flags_get_CF(CPU_T cpu) { return (CPU_get_rflags(cpu) & FLAG_CF) != 0; }
bool Flags_get_SF(CPU_T cpu) { return (CPU_get_rflags(cpu) & FLAG_SF) != 0; }
bool Flags_get_OF(CPU_T cpu) { return (CPU_get_rflags(cpu) & FLAG_OF) != 0; }