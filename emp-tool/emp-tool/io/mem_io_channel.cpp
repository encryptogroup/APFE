#include "mem_io_channel.h"

using namespace emp;

MemIO::MemIO(size_t _cap) {
	this->cap = _cap;
	buffer = new char[cap];
	size = 0;
}

MemIO::MemIO(const MemIO& obj) : MemIO(obj.cap) {
}

MemIO::~MemIO() {
	if(buffer!=nullptr)
		delete[] buffer;
}

IOChannel* MemIO::clone() const {
	return new MemIO(*this);
}

void MemIO::load_from_file(FileIO * fio, size_t size) {
	delete[] buffer;
	buffer = new char[size];
	this->cap = size;
	this->read_pos = 0;
	this->size = size;
	fio->recv_data_internal(buffer, size);
}

void MemIO::clear() {
	size = 0;
}

void MemIO::send_data_internal(const void* data, size_t len) {
	if(size + len >= cap){
		char * new_buffer = new char[2*(cap+len)];
		memcpy(new_buffer, buffer, size);
		delete[] buffer;
		buffer = new_buffer;
		cap = 2*(cap + len);
	}
	memcpy(buffer + size, data, len);
	size += len;
}

void MemIO::recv_data_internal(void* data, size_t len) {
	if(read_pos + len <= size) {
		memcpy(data, buffer + read_pos, len);
		read_pos += len;
	} else {
		fprintf(stderr,"error: mem_recv_data\n");
	}
}

void MemIO::flush() {}
