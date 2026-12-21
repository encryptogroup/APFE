#include "bristol_fashion.h"
#include <cstddef>

using namespace emp;

BristolFashion::BristolFashion(FILE * file) {
	this->from_file(file);
}

BristolFashion::BristolFashion(const char * file) {
	this->from_file(file);
}

void BristolFashion::from_file(FILE * f) {
	n_inputs1 = 0;
	n_inputs2 = 0;
	n_outputs = 0;

	int tmp;
	(void)fscanf(f, "%zd%zd\n", &n_gates, &n_wires);
	int niov = 0;
	(void)fscanf(f, "%d", &niov);
	for(int i = 0; i < niov; ++i) {
		(void)fscanf(f, "%d", &tmp);
		n_inputs1 += tmp;
	}
	(void)fscanf(f, "%d", &niov);
	for(int i = 0; i < niov; ++i) {
		(void)fscanf(f, "%d", &tmp);
		n_outputs += tmp;
	}

	char str[10];
	gates.resize(n_gates*4);
	for(size_t i = 0; i < n_gates; ++i) {
		(void)fscanf(f, "%d", &tmp);
		if (tmp == 2) {
			(void)fscanf(f, "%d%d%d%d%s", &tmp, &gates[4*i], &gates[4*i+1], &gates[4*i+2], str);
			if (str[0] == 'A') gates[4*i+3] = AND_GATE;
			else if (str[0] == 'X') gates[4*i+3] = XOR_GATE;
		}
		else if (tmp == 1) {
			(void)fscanf(f, "%d%d%d%s", &tmp, &gates[4*i], &gates[4*i+2], str);
			gates[4*i+3] = NOT_GATE;
		}
	}
}

void BristolFashion::from_file(const char * file) {
	FILE * f = fopen(file, "r");
	this->from_file(f);
	fclose(f);
}

void BristolFashion::compute(Bit * out, const Bit * in) {
	compute((block*)out, (block *)in);
}

void BristolFashion::compute(block * out, const block * in, const block*) const {
	std::vector<block> wires(n_wires);
	memcpy(wires.data(), in, n_inputs1*sizeof(block));
	for(size_t i = 0; i < n_gates; ++i) {
		if(gates[4*i+3] == AND_GATE) {
			wires[gates[4*i+2]] = CircuitExecution::getCircExec()->and_gate(wires[gates[4*i]], wires[gates[4*i+1]]);
		}
		else if (gates[4*i+3] == XOR_GATE) {
			wires[gates[4*i+2]] = CircuitExecution::getCircExec()->xor_gate(wires[gates[4*i]], wires[gates[4*i+1]]);
		}
		else
			wires[gates[4*i+2]] = CircuitExecution::getCircExec()->not_gate(wires[gates[4*i]]);
	}
	memcpy(out, wires.data()+(n_wires - n_outputs), n_outputs*sizeof(block));
}
