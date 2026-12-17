#include "baseline.h"

#include <stdexcept>
#include <vector>

void
mapOpIdentity(uint64_t *data, uint64_t size)
{
    // Identity leaves every element unchanged.
    (void)data;
    (void)size;
}

void
mapOpAddConst(uint64_t *data, uint64_t size, uint64_t constant)
{
    for (uint64_t i = 0; i < size; ++i)
        data[i] += constant;
}

void
mapOpScale(uint64_t *data, uint64_t size, uint64_t constant)
{
    for (uint64_t i = 0; i < size; ++i)
        data[i] *= constant;
}

void
mapOpCompare(uint64_t *data, uint64_t size, uint64_t threshold)
{
    // Matches the NMP implementation: values >= threshold become 1.
    for (uint64_t i = 0; i < size; ++i)
        data[i] = (data[i] < threshold) ? 0 : 1;
}

uint64_t
redOpSum(const uint64_t *data, uint64_t size)
{
    uint64_t sum = 0;

    for (uint64_t i = 0; i < size; ++i)
        sum += data[i];

    return sum;
}

uint64_t
redOpCount(const uint64_t *data, uint64_t size)
{
    uint64_t count = 0;

    for (uint64_t i = 0; i < size; ++i) {
        if (data[i] != 0)
            ++count;
    }

    return count;
}

uint64_t
redOpMin(const uint64_t *data, uint64_t size)
{
    if (size == 0)
        throw std::invalid_argument("MIN requires at least one element");

    uint64_t min_value = data[0];

    for (uint64_t i = 1; i < size; ++i) {
        if (data[i] < min_value)
            min_value = data[i];
    }

    return min_value;
}

uint64_t
redOpMax(const uint64_t *data, uint64_t size)
{
    if (size == 0)
        throw std::invalid_argument("MAX requires at least one element");

    uint64_t max_value = data[0];

    for (uint64_t i = 1; i < size; ++i) {
        if (data[i] > max_value)
            max_value = data[i];
    }

    return max_value;
}

uint64_t
runMapReduceBaseline(
    const uint64_t *input,
    uint64_t size,
    MapOp map_op,
    ReduceOp reduce_op,
    uint64_t parameter)
{
    if (size == 0)
        throw std::invalid_argument("MapReduce requires at least one element");

    // Map operations modify their input, so work on a copy.
    std::vector<uint64_t> mapped(input, input + size);

    switch (map_op) {
      case MapOp::IDENTITY:
        mapOpIdentity(mapped.data(), size);
        break;
      case MapOp::ADD_CONST:
        mapOpAddConst(mapped.data(), size, parameter);
        break;
      case MapOp::SCALE:
        mapOpScale(mapped.data(), size, parameter);
        break;
      case MapOp::COMPARE:
        mapOpCompare(mapped.data(), size, parameter);
        break;
      default:
        throw std::invalid_argument("Unknown map operation");
    }

    switch (reduce_op) {
      case ReduceOp::NONE:
        return 0;
      case ReduceOp::SUM:
        return redOpSum(mapped.data(), size);
      case ReduceOp::COUNT:
        return redOpCount(mapped.data(), size);
      case ReduceOp::MIN:
        return redOpMin(mapped.data(), size);
      case ReduceOp::MAX:
        return redOpMax(mapped.data(), size);
      default:
        throw std::invalid_argument("Unknown reduce operation");
    }
}