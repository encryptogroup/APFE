#ifndef EMP_NETWORK_IO_CHANNEL
#define EMP_NETWORK_IO_CHANNEL

#include "emp-tool/io/io_channel.h"

namespace emp {

class NetIO: public IOChannel {
	private:
	bool is_server;
	int mysocket = -1;
	int consocket = -1;
	FILE * stream = nullptr;
	char * buffer = nullptr;
	bool has_sent = false;
	string addr;
	int port;

	public:
	NetIO(const char * address, int port, bool quiet = false);
	NetIO(const NetIO& obj);
	virtual ~NetIO();
	IOChannel* clone() const;

	void sync();
	void set_nodelay();
	void set_delay();

	virtual void send_data_internal(const void* data, size_t len) override;
	virtual void recv_data_internal(void* data, size_t len) override;
	virtual void flush() override;
};

}

#endif  //NETWORK_IO_CHANNEL
