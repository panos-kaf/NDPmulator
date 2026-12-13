#include "nmp_unit/nmp_unit.hh"

namespace gem5
{

    void printMapOp(MapOp op)
    {
        switch (op)
        {
            case MapOp::NONE:
                DPRINTF(NMPUnit, "MapOp: NONE\n");
                break;
            case MapOp::COMPARE_N_HIT:
                DPRINTF(NMPUnit, "MapOp: COMPARE_N_HIT\n");
                break;
            case MapOp::COMPARE_N_COUNT:
                DPRINTF(NMPUnit, "MapOp: COMPARE_N_COUNT\n");
                break;
            case MapOp::COMPARE_N_MAX:
                DPRINTF(NMPUnit, "MapOp: COMPARE_N_MAX\n");
                break;
            default:
                DPRINTF(NMPUnit, "MapOp: UNKNOWN\n");
                break;
        }
    }
    void printReduceOp(ReduceOp op)
    {
        switch (op)
        {
            case ReduceOp::NONE:
                DPRINTF(NMPUnit, "ReduceOp: NONE\n");
                break;
            case ReduceOp::SUM:
                DPRINTF(NMPUnit, "ReduceOp: SUM\n");
                break;
            case ReduceOp::MAX:
                DPRINTF(NMPUnit, "ReduceOp: MAX\n");
                break;
            default:
                DPRINTF(NMPUnit, "ReduceOp: UNKNOWN\n");
                break;
        }
    }

    
	NMPUnit::NMPUnit(const NMPUnitParams &params) :
	NDP(params)
	{

	}

	uint64_t
	NMPUnit::readPI(regID rID)
	{
		switch (rID)
		{
        case regID::MAP_OP:
            printMapOp(static_cast<MapOp>(pi_map_op));
            return pi_map_op;
            
		case regID::STATUS_REG: 
			DPRINTF(NMPUnitPI, "NDP device PI: r[%lu] = %lu\n", rID, pi_stat_rgst);
			return pi_stat_rgst;

	    case regID::LAST_RESULT: 
	    	DPRINTF(NMPUnitPI, "NDP device PI: r[%lu] = %lu\n", rID, pi_last_rslt);
	    	return pi_last_rslt;

	    default:
	    	panic("NMPUnit does not have readable r[%lu] register!\n", rID);
		}
	}

	void 
	NMPUnit::writePI(regID rID, uint64_t data)
	{
		DPRINTF(NMPUnitPI, "NMPUnit device PI: %lu -> r[%lu]\n", data, rID);

		if (!pi_stat_rgst)
		{
			panic("Tried to started workload when previous one is not finished!\n");
		}

		switch (rID)
		{
		case regID::ADDR_DATA: pi_addr_data = data; break;
	    case regID::DATA_SIZE: pi_data_size = data; break;
	    case regID::DATA_SKEY: pi_data_skey = data; break;
        case regID::DATA_CONST: pi_data_const = data; break;
        case regID::MAP_OP: pi_map_op = data; break;
        case regID::REDUCE_OP: pi_reduce_op = data; break;
	    case regID::START_CMD:
    		DPRINTF(
    			NMPUnitPI,
    			"NMPUnit started processing...\n"
    			"===== pi_addr_data = %lu\n"
	    		"===== pi_data_size = %lu\n"
	    		"===== pi_data_skey = %lu\n"
                "===== pi_data_const = %lu\n"
	    		"===== pi_map_op = %lu\n"
	    		"===== pi_reduce_op = %lu\n"
	    		"===== pi_stat_rgst = %lu\n"
	    		"===== pi_last_rslt = %lu\n",
	    		pi_addr_data,
	    		pi_data_size,
	    		pi_data_skey,
                pi_data_const,
	    		pi_map_op,
                pi_reduce_op,
	    		pi_stat_rgst,
	    		pi_last_rslt
    		);
    		pi_stat_rgst = 0;
    		scaleFactor = data;
    		process_fsm();
	    	break;
	    default:
	    	panic("NMPUnit does not have writable r[%lu] register!\n", rID);
		}
	}

	void 
	NMPUnit::recvData(Addr addr, uint8_t *data, size_t size)
	{
		DPRINTF(NMPUnitMem, "NMPUnit received %u bytes from %p\n", size, addr);

		has_operands = true;

		process_fsm();
	}

	uint64_t
	NMPUnit::compare_n_hit(uint64_t *data, uint64_t size, uint64_t skey)
	{
	    for (int i = 0; i < size; ++i)
	    {
	        if (data[i] == skey)
	        {
	            pi_last_rslt = 1;

	            return i;
	        }
	    }

	    return size;
	}

	uint64_t
	NMPUnit::compare_n_count(uint64_t *data, uint64_t size, uint64_t skey)
	{
	    uint64_t n = 0;

	    for (int i = 0; i < size; ++i)
	    {
	        if (data[i] == skey)
	        {
	            n++;
	        }
	    }

	    pi_last_rslt = n;
	    
	    return size;
	}

	uint64_t
	NMPUnit::compare_n_max(uint64_t *data, uint64_t size)
	{
	    uint64_t max = data[0];
	    for (int i = 1; i < size; ++i)
	    {
	        if (data[i] > max)
	        {
	            max = data[i];
	        }
	    }

	    pi_last_rslt = max;

	    return size;
	}

    uint64_t
    NMPUnit::mapOp_identity(uint64_t *data, uint64_t size)
    {
        pi_last_rslt = 0;
        return size;
    }

    uint64_t
    NMPUnit::mapOp_add_const(uint64_t *data, uint64_t size, uint64_t constant)
    {
        for (int i = 0; i < size; ++i)
        {
            data[i] += constant;
        }
        pi_last_rslt = 0;
        return size;
    }

    uint64_t
    NMPUnit::mapOp_scale(uint64_t *data, uint64_t size, uint64_t constant)
    {
        for (int i = 0; i < size; ++i)
        {
            data[i] *= constant;
        }
        pi_last_rslt = 0;
        return size;
    }

    uint64_t
    NMPUnit::mapOp_compare(uint64_t *data, uint64_t size, uint64_t skey)
    {
        for (int i = 0; i < size; ++i)
        {
            data[i] = (data[i] < skey) ? 0 : 1;
        }
        pi_last_rslt = 0;
        return size;
    }

    uint64_t
    NMPUnit::reduceOp_sum(uint64_t *data, uint64_t size)
    {
        uint64_t sum = 0;
        for (int i = 0; i < size; ++i)
        {
            sum += data[i];
        }
        pi_last_rslt = sum;
        return size;
    }

    uint64_t
    NMPUnit::reduceOp_count(uint64_t *data, uint64_t size)
    {
        uint64_t count = 0;
        for (int i = 0; i < size; ++i)
        {
            if (data[i] != 0)
            {
                count++;
            }
        }
        pi_last_rslt = count;
        return size;
    }

    uint64_t
    NMPUnit::reduceOp_min(uint64_t *data, uint64_t size)
    {
        uint64_t min = data[0];
        for (int i = 1; i < size; ++i)
        {
            if (data[i] < min)
            {
                min = data[i];
            }
        }
        pi_last_rslt = min;
        return size;
    }

    uint64_t
    NMPUnit::reduceOp_max(uint64_t *data, uint64_t size)
    {
        uint64_t max = data[0];
        for (int i = 1; i < size; ++i)
        {
            if (data[i] > max)
            {
                max = data[i];
            }
        }
        pi_last_rslt = max;
        return size;
    }

    uint64_t
    NMPUnit::map()
    {
        uint64_t cycles = 0;
        switch (pi_map_op)
			{
			case MapOp::IDENTITY:
                cycles = mapOpIdentity(operands, pi_data_size);
				break;
			case MapOp::ADD_CONST:
                cycles = mapOpAddConst(operands, pi_data_size, pi_data_const);
                break;
			case MapOp::SCALE:
                cycles = mapOpScale(operands, pi_data_size, pi_data_const);
                break;
            case MapOp::COMPARE:
                cycles = mapOpCompare(operands, pi_data_size, pi_data_skey);
                break;
			default:
				panic("Invalid command was issued to NMPUnit!\n");
			}
        return cycles;
    }

    uint64_t
    NMPUnit::reduce()
    {
        uint64_t cycles = 0;
        switch (pi_reduce_op)
            {
            case ReduceOp::NONE:
                break;
            case ReduceOp::COUNT:
                cycles += redOpCount(operands, pi_data_size);
                break;
            case ReduceOp::SUM:
                cycles += redOpSum(operands, pi_data_size);
                break;
            case ReduceOp::MIN:
                cycles += redOpMin(operands, pi_data_size);
                break;
            case ReduceOp::MAX:
                cycles += redOpMax(operands, pi_data_size);
                break;
            default:
                panic("Invalid command was issued to NMPUnit!\n");
            }
        return cycles;
    }

	void
	NMPUnit::process_fsm()
	{
		// Retrive operands from memory
		if (!has_operands)
		{
			DPRINTF(
				NMPUnit,
				"Retrieving operands from memory: %lu bytes from %p\n",
				pi_data_size * sizeof(uint64_t),
				pi_addr_data
			);
			operands = new uint64_t[pi_data_size];
			accessMemory(
				Addr(pi_addr_data),
				pi_data_size * sizeof(uint64_t),
				false,
				(uint8_t *) operands
			);
		}
		else
		{
			uint64_t map_cycles, reduce_cycles, total_cycles;

            map_cycles = map();

            reduce_cycles = reduce();

            total_cycles = map_cycles + reduce_cycles;

			schedule(
				new EventFunctionWrapper(
					[this]
					{
						pi_stat_rgst = 1;
						delete operands;
						has_operands = false;
					},
					name() + ".writeBackResultsEvent",
					true
				),
				clockEdge(Cycles(total_cycles * scaleFactor))
			);
		}
	}

} // namespace gem5
