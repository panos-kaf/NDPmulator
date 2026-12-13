#include "nmp_unit/nmp_unit.hh"

namespace gem5
{
    
	NMPUnit::NMPUnit(const NMPUnitParams &params) :
	NDP(params)
	{
        num_map_units = params.num_map_units;
        num_reduce_units = params.num_reduce_units;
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

	void
	NMPUnit::execute()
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
			uint64_t cycles;

            map();
            shuffle();
            reduce();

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
				clockEdge(Cycles(cycles * scaleFactor))
			);
		}
	}

} // namespace gem5
