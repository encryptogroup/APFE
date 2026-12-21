#ifndef EMP_FILE_IO_CHANNEL_H__
#define EMP_FILE_IO_CHANNEL_H__

#include "emp-tool/io/io_channel.h"

namespace emp {
class FileIO: public IOChannel {
	private:
	uint64_t bytes_sent = 0;
	int mysocket = -1;
	FILE * stream = nullptr;
	char * buffer = nullptr;

	public:
	FileIO(const char * file, bool read);
	virtual ~FileIO();

	void flush();
	void reset();

	virtual void send_data_internal(const void* data, size_t len) override;
	virtual void recv_data_internal(void* data, size_t len) override;
};

}
#endif
