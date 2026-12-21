#include <cstddef>
#include <emp-tool/execution/circuit_execution.h>
#include <iostream>

#include "emp-tool/emp-tool.h"
using namespace std;
using namespace emp;

class AbandonIO: public IOChannel { public:
	virtual ~AbandonIO() {}

	virtual void send_data_internal(const void* data, size_t len) override {
	}

	virtual void recv_data_internal(void  * data, size_t len) override {
	}

	virtual void flush() override {
	}
};

int port, party;
void test(IOChannel* netio) {
	block* a = new block[128];
	block* b = new block[128];
	block* c = new block[128];

	PRG prg;
	prg.random_block(a, 128);
	prg.random_block(b, 128);

	string file = string(macro_xstr(EMP_CIRCUIT_PATH)) + "bristol_format/AES-non-expanded.txt";
	BristolFormat cf(file.c_str());

	if (party == BOB) {
		CircuitExecution::setCircExec(new HalfGateEva(netio));
		for (int i = 0; i < 100; ++i)
			cf.compute(c, a, b);
		delete CircuitExecution::unsetCircExec();
	} else {
		AbandonIO* aio = new AbandonIO();
		CircuitExecution::setCircExec(new HalfGateGen(aio));

		auto start = clock_start();
		for (int i = 0; i < 100; ++i) {
			cf.compute(c, a, b);
		}
		double interval = time_from(start);
		cout << "Pure AES garbling speed : " << 100 * 6800 / interval << " million gate per second\n";
		delete aio;
		delete CircuitExecution::unsetCircExec();

		MemIO* mio = new MemIO();
		CircuitExecution::setCircExec(new HalfGateGen(mio));

		start = clock_start();
		for (int i = 0; i < 20; ++i) {
			mio->clear();
			for (int j = 0; j < 5; ++j)
				cf.compute(c, a, b);
		}
		interval = time_from(start);
		cout << "AES garbling + Writing to Memory : " << 100 * 6800 / interval << " million gate per second\n";
		delete mio;
		delete CircuitExecution::unsetCircExec();

		CircuitExecution::setCircExec(new HalfGateGen(netio));

		start = clock_start();
		for (int i = 0; i < 100; ++i) {
			cf.compute(c, a, b);
		}
		interval = time_from(start);
		cout << "AES garbling + Loopback Network : " << 100 * 6800 / interval << " million gate per second\n";

		delete CircuitExecution::unsetCircExec();
	}

	delete[] a;
	delete[] b;
	delete[] c;
}

int main(int argc, char** argv) {
	parse_party_and_port(argv, &party, &port);
	cout << "Using NetIO\n";
	NetIO* netio = new NetIO(party == ALICE ? nullptr : "127.0.0.1", port);
	test(netio);
	delete netio;

	cout << "Using HighSpeedNetIO\n";
	HighSpeedNetIO* hsnetio = new HighSpeedNetIO(party == ALICE ? nullptr : "127.0.0.1", port, port+1);
	test(hsnetio);
	delete hsnetio;
}
