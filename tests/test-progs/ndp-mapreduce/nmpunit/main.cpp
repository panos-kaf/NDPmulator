#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "baseline.h"

constexpr off_t NDP_DATA = 0x40001000;
constexpr char DRIVER_PATH[] = "/dev/nmpunit";

constexpr uint64_t START_CODE = 50;
constexpr size_t DATA_COUNT = 8;
constexpr size_t WRITE_BYTES = 6 * sizeof(uint64_t);
constexpr size_t READ_BYTES = 2 * sizeof(uint64_t);

using Clock = std::chrono::steady_clock;

struct TestCase {
    const char *name;
    MapOp map_op;
    ReduceOp reduce_op;
    uint64_t parameter;
    uint64_t expected;
};

struct HardwareResult {
    bool ok;
    uint64_t result;
    long long write_ns;
    long long total_ns;
};

static long long
elapsedNs(Clock::time_point start, Clock::time_point end)
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        end - start
    ).count();
}

static HardwareResult runOnNmp(int fd, uint64_t *ndp_data, const TestCase &test){

    // PI write registers 0–5:
    // address, size, parameter, map op, reduce op, start.
    
    uint64_t pi_write[6] = {
        static_cast<uint64_t>(NDP_DATA),
        DATA_COUNT,
        test.parameter,
        static_cast<uint64_t>(test.map_op),
        static_cast<uint64_t>(test.reduce_op),
        START_CODE
    };

    uint64_t pi_read[2] = {}; // status, result

    auto total_start = Clock::now();
    auto write_start = Clock::now();

    ssize_t written = write(fd, pi_write, sizeof(pi_write));
    auto write_end = Clock::now();

    if (written != static_cast<ssize_t>(WRITE_BYTES)) {
        perror("write NMP command");
        return {false, 0, elapsedNs(write_start, write_end), 0};
    }

    // Poll until the device reports that the operation is complete.
    do {
        ssize_t bytes_read = read(fd, pi_read, sizeof(pi_read));

        if (bytes_read != static_cast<ssize_t>(READ_BYTES)) {
            perror("read NMP result");
            return {false, 0, elapsedNs(write_start, write_end), 0};
        }
    } while (pi_read[0] == 0);

    auto total_end = Clock::now();

    (void)ndp_data; // The NDP reads this data using the address in PI register 0.

    return {
        true,
        pi_read[1],
        elapsedNs(write_start, write_end),
        elapsedNs(total_start, total_end)
    };
}

int
main()
{
    const uint64_t input[DATA_COUNT] = {3, 7, 1, 9, 5, 12, 2, 8};

    const TestCase tests[] = {
        {"identity + sum",  MapOp::IDENTITY,  ReduceOp::SUM,   0, 47},
        {"add 5 + sum",     MapOp::ADD_CONST, ReduceOp::SUM,   5, 87},
        {"scale 2 + max",   MapOp::SCALE,     ReduceOp::MAX,   2, 24},
        {"compare >= 7 + count",
                            MapOp::COMPARE,   ReduceOp::COUNT, 7, 4}
    };

    // Map the NDP data region and initialize it from the CPU.
    const size_t data_bytes = DATA_COUNT * sizeof(uint64_t);

    int mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (mem_fd < 0) {
        perror("open /dev/mem");
        return 1;
    }

    void *mapping = mmap(
        nullptr,
        data_bytes,
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        mem_fd,
        NDP_DATA
    );

    if (mapping == MAP_FAILED) {
        perror("mmap NDP data");
        close(mem_fd);
        return 1;
    }

    auto *ndp_data = static_cast<uint64_t *>(mapping);

    for (size_t i = 0; i < DATA_COUNT; ++i)
        ndp_data[i] = input[i];

    int ndp_fd = open(DRIVER_PATH, O_RDWR | O_SYNC);
    if (ndp_fd < 0) {
        perror("open NMP driver");
        munmap(mapping, data_bytes);
        close(mem_fd);
        return 1;
    }

    std::printf("========== MAPREDUCE TESTS ==========\n");

    for (const TestCase &test : tests) {
        auto sw_start = Clock::now();
        uint64_t sw_result = runMapReduceBaseline(
            input, DATA_COUNT, test.map_op, test.reduce_op, test.parameter
        );
        auto sw_end = Clock::now();

        HardwareResult hw = runOnNmp(ndp_fd, ndp_data, test);
        if (!hw.ok) {
            close(ndp_fd);
            munmap(mapping, data_bytes);
            close(mem_fd);
            return 1;
        }

        bool pass =
            (sw_result == test.expected) &&
            (hw.result == test.expected);

        std::printf(
            "[%s] %-24s expected=%llu CPU=%llu NMP=%llu "
            "cpu_ns=%lld nmp_ns=%lld write_ns=%lld\n",
            pass ? "PASS" : "FAIL",
            test.name,
            static_cast<unsigned long long>(test.expected),
            static_cast<unsigned long long>(sw_result),
            static_cast<unsigned long long>(hw.result),
            elapsedNs(sw_start, sw_end),
            hw.total_ns,
            hw.write_ns
        );
    }

    close(ndp_fd);
    munmap(mapping, data_bytes);
    close(mem_fd);
    return 0;
}