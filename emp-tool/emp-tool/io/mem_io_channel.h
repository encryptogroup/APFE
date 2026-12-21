#ifndef EMP_MEM_IO_CHANNEL
#define EMP_MEM_IO_CHANNEL

#include "emp-tool/io/file_io_channel.h"

namespace emp {
class MemIO: public IOChannel {
	private:
	char * buffer = nullptr;
	size_t size = 0;
	size_t read_pos = 0;
	size_t cap;

	public:
	MemIO(size_t _cap=1024*1024);
	MemIO(const MemIO& obj);
	virtual ~MemIO();
	IOChannel* clone() const;

	void load_from_file(FileIO * fio, size_t size);
	void clear();

	virtual void send_data_internal(const void* data, size_t len) override;
	virtual void recv_data_internal(void* data, size_t len) override;
	virtual void flush() override;
};
}
#endif//MEM_IO_CHANNEL_H__
