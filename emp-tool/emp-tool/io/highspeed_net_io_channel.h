#ifndef EMP_HIGHSPEED_NETWORK_IO_CHANNEL_H__
#define EMP_HIGHSPEED_NETWORK_IO_CHANNEL_H__

#include "emp-tool/io/io_channel.h"

namespace emp {

class HighSpeedNetIO : public IOChannel {
	private:
	class SubChannel {
		protected:
		int sock;
		FILE *stream = nullptr;
		char *buf = nullptr;
		size_t ptr;
		char *stream_buf = nullptr;

		public:
		size_t counter = 0;
		uint64_t flushes = 0;

		public:
		SubChannel(int sock);
		virtual ~SubChannel();
	}; // class SubChannel

	class SenderSubChannel : public SubChannel {
		public:
		SenderSubChannel(int sock);

		void flush();
		void send_data(const void *data, size_t len);
		void send_data_raw(const void *data, size_t len);
	}; // class SenderSubChannel

	class RecverSubChannel : public SubChannel {
		public:
		RecverSubChannel(int sock);

		void flush();
		void recv_data(void *data, size_t len);
		void recv_data_raw(void *data, size_t len);
	}; // class RecverSubChannel

	bool is_server, quiet;
	int send_sock = 0;
	int recv_sock = 0;
	int FSM = 0;

	SenderSubChannel *schannel;
	RecverSubChannel *rchannel;

	public:
	HighSpeedNetIO(const char *address, int send_port, int recv_port, bool quiet = true);
	virtual ~HighSpeedNetIO();

	int server_listen(int port);
	int client_connect(const char *address, int port);

	void sync();
	void set_delay_opt(int sock, bool enable_nodelay);
	void flush();

	virtual void send_data_internal(const void* data, size_t len) override;
	virtual void recv_data_internal(void* data, size_t len) override;
};

}  // namespace emp
#endif
