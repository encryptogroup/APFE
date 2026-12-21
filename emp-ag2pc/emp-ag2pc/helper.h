#ifndef EMP_AG2PC_HELPER_H__
#define EMP_AG2PC_HELPER_H__

#include <emp-tool/emp-tool.h>

using std::future;
using std::cout;
using std::endl;

namespace emp {

template<typename T>
void joinNclean(vector<future<T>>& res) {
	for(auto &v: res) v.get();
	res.clear();
}

template<int B>
void send_partial_block(IOChannel* io, const block * data, int length) {
	for(int i = 0; i < length; ++i) {
		io->send_data(&(data[i]), B);
	}
}

template<int B>
void recv_partial_block(IOChannel* io, block * data, int length) {
	for(int i = 0; i < length; ++i) {
		io->recv_data(&(data[i]), B);
	}
}

block coin_tossing(PRG prg, IOChannel* io, int party);

}
#endif// __HELPER
