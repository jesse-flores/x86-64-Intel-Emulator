#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stdbool.h>

/* Opaque pointer to the Memory state */
typedef struct Memory_T *Memory_T;

/* Initialize memory with a specific size (in bytes) */
Memory_T Memory_new(uint64_t size);

/* Free the memory subsystem */
void Memory_free(Memory_T *mem);

/* Memory accessors - little-endian */
uint8_t  Memory_read8(Memory_T mem, uint64_t addr);
uint16_t Memory_read16(Memory_T mem, uint64_t addr);
uint32_t Memory_read32(Memory_T mem, uint64_t addr);
uint64_t Memory_read64(Memory_T mem, uint64_t addr);

void Memory_write8(Memory_T mem, uint64_t addr, uint8_t val);
void Memory_write16(Memory_T mem, uint64_t addr, uint16_t val);
void Memory_write32(Memory_T mem, uint64_t addr, uint32_t val);
void Memory_write64(Memory_T mem, uint64_t addr, uint64_t val);

#endif