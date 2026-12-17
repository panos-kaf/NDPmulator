#ifndef __NDPDevA_HH__
#define __NDPDevA_HH__

#include "ndp/ndp.hh"

#include "params/NMPUnit.hh"
#include "debug/NMPUnit.hh"
#include "debug/NMPUnitPI.hh"
#include "debug/NMPUnitMem.hh"

namespace gem5
{

    enum class MapOp : uint64_t
    {
        IDENTITY = 0,
        ADD_CONST = 1,
        SCALE = 2,
        COMPARE = 3
    };

    enum class ReduceOp : uint64_t
    {
        NONE = 0,
        SUM = 1,
        COUNT = 2,
        MIN = 3,
        MAX = 4
    };

    enum class regID : uint64_t
    {
        ADDR_DATA = 0,
        DATA_SIZE = 1,
        DATA_PARAM = 2,
        MAP_OP = 3,
        REDUCE_OP = 4,
        START_CMD = 5,
        STATUS_REG = 6,
        LAST_RESULT = 7
    };

	class NMPUnit : public NDP
	{
	private:

		uint64_t scaleFactor;

		uint64_t pi_addr_data = 0;
	    uint64_t pi_data_size = 0;
	    uint64_t pi_data_param = 0;
        
        uint64_t pi_map_op = 0;
        uint64_t pi_reduce_op = 0;

        uint64_t pi_stat_rgst = 1;
	    uint64_t pi_last_rslt = 0;

	    bool has_operands = false;
	    uint64_t *operands;

        uint64_t mapOpIdentity(uint64_t *data, uint64_t size);
        uint64_t mapOpAddConst(uint64_t *data, uint64_t size, uint64_t constant);
        uint64_t mapOpScale(uint64_t *data, uint64_t size, uint64_t scaleFactor);
        uint64_t mapOpCompare(uint64_t *data, uint64_t size, uint64_t skey);

        uint64_t redOpSum(uint64_t *data, uint64_t size);
        uint64_t redOpCount(uint64_t *data, uint64_t size);
        uint64_t redOpMin(uint64_t *data, uint64_t size);
        uint64_t redOpMax(uint64_t *data, uint64_t size);

	    uint64_t compare_n_hit(uint64_t *data, uint64_t size, uint64_t skey);
		uint64_t compare_n_count(uint64_t *data, uint64_t size, uint64_t skey);
		uint64_t compare_n_max(uint64_t *data, uint64_t size);

        uint64_t map();
        uint64_t reduce();

	    void process_fsm();

	public:

		NMPUnit(const NMPUnitParams &params);

		uint64_t readPI(uint64_t ridx) override;

		void writePI(uint64_t ridx, uint64_t data) override;

		void recvData(Addr addr, uint8_t *data, size_t size) override;

	};

}

#endif //__NMPUnit_HH__
