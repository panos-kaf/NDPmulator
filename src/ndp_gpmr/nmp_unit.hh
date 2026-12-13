#ifndef __NDPDevA_HH__
#define __NDPDevA_HH__

#include "ndp/ndp.hh"

#include "params/NMPUnit.hh"
#include "debug/NMPUnit.hh"
#include "debug/NMPUnitPI.hh"
#include "debug/NMPUnitMem.hh"

namespace gem5
{

    enum class regID : uint64_t
    {
        ADDR_DATA = 0,
        DATA_SIZE = 1,
        DATA_SKEY = 2,
        DATA_CONST = 3,
        MAP_OP = 4,
        REDUCE_OP = 5,
        START_CMD = 6,
        STATUS_REG = 7,
        LAST_RESULT = 8
    };

    struct ndp_job {
        uint64_t input_addr;
        uint64_t input_count;
        uint64_t output_addr;
        uint64_t output_capacity;
        uint64_t key_or_parameter;
        void* map_func;
        void* red_func;
    };

	class NMPUnit : public NDP
	{
	private:

        int num_map_units;
        int num_reduce_units;
        
		uint64_t pi_addr_data = 0;
	    uint64_t pi_data_size = 0;
	    uint64_t pi_data_skey = 0;
        uint64_t pi_data_const = 0;

        uint64_t pi_stat_rgst = 1;
	    uint64_t pi_last_rslt = 0;
        
        uint64_t pi_map_op = 0;
        uint64_t pi_reduce_op = 0;

	    bool has_operands = false;
	    uint64_t *operands;


        void map();
        void reduce();
        void shuffle();

	    void execute();

	public:

		NMPUnit(const NMPUnitParams &params);

		uint64_t readPI(uint64_t ridx) override;

		void writePI(uint64_t ridx, uint64_t data) override;

		void recvData(Addr addr, uint8_t *data, size_t size) override;

	};

}

#endif //__NMPUnit_HH__
