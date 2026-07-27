#pragma once

#include <stddef.h>
#include <stdint.h>

#define MEMORY_MAX (1 << 16)
typedef struct {
  uint16_t *bytes; // NOTE: LC-3 has 65,536 memory locations
} Memory;

void write_memory(Memory *memory, uint16_t addr, uint16_t val);
uint16_t read_memory(Memory *memory, uint16_t addr);
