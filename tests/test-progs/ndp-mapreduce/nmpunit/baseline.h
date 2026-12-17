#ifndef BASELINE_H
#define BASELINE_H

#include <cstdint>

enum class MapOp : uint64_t {
    IDENTITY  = 0,
    ADD_CONST = 1,
    SCALE     = 2,
    COMPARE   = 3
};

enum class ReduceOp : uint64_t {
    NONE  = 0,
    SUM   = 1,
    COUNT = 2,
    MIN   = 3,
    MAX   = 4
};

void mapOpIdentity(uint64_t *data, uint64_t size);
void mapOpAddConst(uint64_t *data, uint64_t size, uint64_t constant);
void mapOpScale(uint64_t *data, uint64_t size, uint64_t constant);
void mapOpCompare(uint64_t *data, uint64_t size, uint64_t threshold);

uint64_t redOpSum(const uint64_t *data, uint64_t size);
uint64_t redOpCount(const uint64_t *data, uint64_t size);
uint64_t redOpMin(const uint64_t *data, uint64_t size);
uint64_t redOpMax(const uint64_t *data, uint64_t size);

uint64_t runMapReduceBaseline(
    const uint64_t *input,
    uint64_t size,
    MapOp map_op,
    ReduceOp reduce_op,
    uint64_t parameter
);

#endif