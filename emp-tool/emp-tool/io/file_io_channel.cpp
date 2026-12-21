#include "file_io_channel.h"

using namespace emp;

FileIO::FileIO(const char * file, bool read) {
	if (read)
		stream = fopen(file, "rb+");
	else
		stream = fopen(file, "wb+");
	buffer = new char[FILE_BUFFER_SIZE];
	memset(buffer, 0, FILE_BUFFER_SIZE);
	setvbuf(stream, buffer, _IOFBF, FILE_BUFFER_SIZE);
}

FileIO::~FileIO(){
	fflush(stream);
	fclose(stream);
	delete[] buffer;
}

void FileIO::flush() {
	fflush(stream);
}

void FileIO::reset() {
	rewind(stream);
}

void FileIO::send_data_internal(const void* data, size_t len) {
	bytes_sent += len;
	size_t sent = 0;
	while(sent < len) {
		sent += fwrite(sent+(char*)data, 1, len-sent, stream);
	}
}

void FileIO::recv_data_internal(void* data, size_t len) {
	size_t sent = 0;
	while(sent < len) {
		sent += fread(sent+(char*)data, 1, len-sent, stream);
	}
}
