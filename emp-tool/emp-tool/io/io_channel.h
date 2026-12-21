#ifndef EMP_IO_CHANNEL_H__
#define EMP_IO_CHANNEL_H__

#include "emp-tool/utils/block.h"
#include "emp-tool/utils/group.h"

namespace emp {

class IOChannel {
	private:
	size_t tx_counter = 0;
	size_t rx_counter = 0;

	public:
	virtual ~IOChannel();

	/**
	 * virtual copy constructor
	 *
	 * see: https://isocpp.org/wiki/faq/virtual-functions#virtual-ctors
	 */
	virtual IOChannel* clone() const {
		assert("not implemented");
		return nullptr;
	};

	size_t getTxCount() const;
	size_t getRxCount() const;
	void resetRxTxCount();

	virtual void send_data_internal(const void* data, size_t len) = 0;
	virtual void recv_data_internal(void* data, size_t len) = 0;
	virtual void flush() = 0;

	void send_data(const void * data, size_t nbyte);
	void recv_data(void * data, size_t nbyte);
	void send_block(const block* data, size_t nblock);
	void recv_block(block* data, size_t nblock);
	void send_pt(Point *A, size_t num_pts = 1);
	void recv_pt(Group * g, Point *A, size_t num_pts = 1);
	void send_bool(bool * data, size_t length);
	void recv_bool(bool * data, size_t length);
	void send_bool_aligned(const bool * data, size_t length);
	void recv_bool_aligned(bool * data, size_t length);
}; // class IOChannel
} // namespace emp
#endif
