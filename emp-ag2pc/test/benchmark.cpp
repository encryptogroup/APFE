#include <cassert>
#include <chrono>
#include <ctime>
#include <emp-tool/emp-tool.h>
#include <emp-tool/utils/constants.h>
#include <string>
#include "emp-ag2pc/emp-ag2pc.h"

using namespace emp;

static const std::string IP = "127.0.0.1";
// static const std::string IP = "172.16.1.11";
//static const std::string circ_dir = std::string(macro_xstr(EMP_CIRCUIT_PATH)) + "bristol_format/";

int port, party;
NetIO* io;

struct Measure {
	// COMMUNICATION
	size_t rx_sum;
	size_t tx_sum;

	// TIME
	std::chrono::time_point<std::chrono::high_resolution_clock> timestamp;
	double t_sum;

	private:
	void start_phase(std::string phase) {
		if (party == ALICE) {
			std::cout << phase << ", " << std::flush;
			io->resetRxTxCount();
			timestamp = clock_start();
		}
	}

	void end_phase() {
		if (party == ALICE) {
			auto t = time_from_ms(timestamp);
			auto rx = io->getRxCount();
			auto tx = io->getTxCount();
			std::cout << rx << ", " << tx << ", " << rx + tx << ", " << t << std::endl;

			t_sum += t;
			rx_sum += rx;
			tx_sum += tx;
		}
	}

	public:
	Measure(std::string label) {
		if (party == ALICE) {
			std::cout << "CIRCUIT: " << label << std::endl;
			std::cout << "PHASE, RX, TX, COMM SUM, TIME [ms]" << std::endl;
		}
	}

	void start(std::string phase) {
		if (party == ALICE) {
			io->resetRxTxCount();
			rx_sum = 0;
			tx_sum = 0;
			t_sum = 0;
		}

		start_phase(phase);
	}

	void next(std::string phase) {
		end_phase();
		start_phase(phase);
	}

	void stop() {
		end_phase();
		if (party == ALICE) {
			std::cout << "SUM, " << rx_sum << ", " << tx_sum << ", " << rx_sum + tx_sum << ", " << t_sum << std::endl;
		}
	}
};

void test(std::string filename) {
	Measure m(filename);

	BristolFormat cf(filename.c_str());
	bool* in = new bool[cf.input1Size() + cf.input2Size()]();
	bool* out = new bool[cf.outputSize()]();

	m.start("init");
	C2PC twopc(io, party, &cf);
	io->flush();

	m.next("independent");
	twopc.function_independent();
	io->flush();

	m.next("dependent");
	twopc.function_dependent();
	io->flush();


	m.next("online");
	twopc.online(in, out, true);
	m.stop();

	delete[] in;
	delete[] out;
}

int main(int argc, char** argv) {
	assert(argc > 3);

	parse_party_and_port(argv, &party, &port);
	io = new NetIO(party==ALICE ? nullptr : IP.c_str(), port);

	std::string filename = std::string(argv[3]);

	if (party == ALICE) {
		std::cout << std::endl << "testing " << filename << "..." << std::endl;
	}

	test(filename);

	delete io;
	return 0;
}
