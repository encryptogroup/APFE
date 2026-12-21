#include "bristol_format.h"
#include <cstddef>
#include <emp-tool/circuits/fluent_format.h>

using namespace emp;

BristolFormat::BristolFormat(size_t num_gate, size_t num_wire, size_t n1, size_t n2, size_t n3, size_t* gate_arr) {
	this->n_gates = num_gate;
	this->n_wires = num_wire;
	this->n_inputs1 = n1;
	this->n_inputs2 = n2;
	this->n_outputs = n3;
	if (gate_arr != nullptr) {
		gates.resize(num_gate*4);
		memcpy(gates.data(), gate_arr, num_gate*4*sizeof(size_t));
	}
}

BristolFormat::BristolFormat(FILE * file) {
	this->from_file(file);
}

BristolFormat::BristolFormat(const char * file) {
	this->from_file(file);
}

void BristolFormat::to_file(const char * filename, const char * prefix) {
	fout.open(filename);
	fout << "int " << string(prefix) + "_num_gate = " << n_gates <<";\n";
	fout << "int " << string(prefix) + "_num_wire = " << n_wires <<";\n";
	fout << "int " << string(prefix) + "_n1 = " << n_inputs1 << ";\n";
	fout << "int " << string(prefix) + "_n2 = " << n_inputs2 << ";\n";
	fout << "int " << string(prefix) + "_n3 = " << n_outputs << ";\n";
	fout << "int " << string(prefix) + "_gate_arr ["<< n_gates*4 <<"] = {\n";
	for(size_t i = 0; i < n_gates; ++i) {
		for(int j = 0; j < 4; ++j)
			fout<<gates[4*i+j] << ", ";
		fout << "\n";
	}
	fout << "};\n";
	fout.close();
}

void BristolFormat::from_file(FILE * f) {
	size_t tmp;
	(void)fscanf(f, "%zd%zd\n", &n_gates, &n_wires);
	(void)fscanf(f, "%zd%zd%zd\n", &n_inputs1, &n_inputs2, &n_outputs);
	(void)fscanf(f, "\n");
	char str[10];
	gates.resize(n_gates*4);
	for(size_t i = 0; i < n_gates; ++i) {
		(void)fscanf(f, "%zd", &tmp);
		if (tmp == 2) {
			(void)fscanf(f, "%zd%zd%zd%zd%s", &tmp, &gates[4*i], &gates[4*i+1], &gates[4*i+2], str);
			if (str[0] == 'A') gates[4*i+3] = AND_GATE;
			else if (str[0] == 'X') gates[4*i+3] = XOR_GATE;
		}
		else if (tmp == 1) {
			(void)fscanf(f, "%zd%zd%zd%s", &tmp, &gates[4*i], &gates[4*i+2], str);
			gates[4*i+3] = NOT_GATE;
		}
	}
}

void BristolFormat::from_file(const char * file) {
	FILE * f = fopen(file, "r");
	if (f == nullptr) {
		std::cerr << "could not open file '" << file << "'" << std::endl;
	} else {
		this->from_file(f);
		fclose(f);
	}
}

void BristolFormat::compute(Bit * out, const Bit * in1, const Bit * in2) {
	compute((block*)out, (block *)in1, (block*)in2);
}

void BristolFormat::compute(block * out, const block * in1, const block * in2) const {
	std::vector<block> wires(n_wires);
	memcpy(wires.data(), in1, n_inputs1*sizeof(block));
	memcpy(wires.data()+n_inputs1, in2, n_inputs2*sizeof(block));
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
