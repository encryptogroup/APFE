#ifndef LEAKY_DELTA_OT_H__
#define LEAKY_DELTA_OT_H__

#include <emp-ot/emp-ot.h>

namespace emp {

#ifdef __GNUC__
	#ifndef __clang__
		#pragma GCC push_options
		#pragma GCC optimize ("unroll-loops")
	#endif
#endif

class LeakyDeltaOT: public IKNP { public:
	LeakyDeltaOT(IOChannel* io);
	void send_dot(block * data, int length);
	void recv_dot(block* data, int length);
}; // class LeakyDeltaOT

#ifdef __GNUC_
	#ifndef __clang___
		#pragma GCC pop_options
	#endif
#endif

} // namespace cmp
#endif// LEAKY_DELTA_OT_H__
