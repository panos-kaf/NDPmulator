from m5.params import *
from m5.proxy import *
from m5.objects.NDP import NDP

class NMPUnit(NDP):
	type = 'NMPUnit'
	cxx_header = "nmp_unit/nmp_unit.hh"
	cxx_class = 'gem5::NMPUnit'