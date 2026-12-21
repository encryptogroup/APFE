#include "circuit_execution.h"

using namespace emp;

CircuitExecution* CircuitExecution::ce = nullptr;

CircuitExecution* CircuitExecution::getCircExec() {
	return ce;
}

void CircuitExecution::setCircExec(CircuitExecution* circ_exec) {
	ce = circ_exec;
}

CircuitExecution* CircuitExecution::unsetCircExec() {
	CircuitExecution* tmp = ce;
	ce = nullptr;
	return tmp;
}

block CircuitExecution::y_gate(const block& prog, const block& in1, const block& in2) {
	block tmp1 = xor_gate(in1, in2);
	block tmp2 = and_gate(tmp1, prog);
	return xor_gate(in2, tmp2);
}

block CircuitExecution::y_gate(bool prog, const block& in1, const block& in2) {
	block tmp1 = xor_gate(in1, in2);
	block tmp2 = and_gate(tmp1, prog);
	return xor_gate(in2, tmp2);
}

block CircuitExecution::y_gate(const block& prog, bool in1, bool in2, const block& in2_share) {
	block tmp = and_gate(prog, in1 ^ in2);
	return xor_gate(tmp, in2_share);
}

block CircuitExecution::y_gate(const block& prog, bool in1, bool in2) {
	block in2_share;
	ProtocolExecution::getProtExec()->feed(&in2_share, ALICE, &in2, 1);
	return y_gate(prog, in1, in2, in2_share);
}

void CircuitExecution::x_gate(const block& prog, const block& in1, const block& in2, block& out1, block& out2) {
	block tmp1 = xor_gate(in1, in2);
	block tmp2 = and_gate(tmp1, prog);
	out1 = xor_gate(in1, tmp2);
	out2 = xor_gate(in2, tmp2);
}

void CircuitExecution::x_gate(bool prog, const block& in1, const block& in2, block& out1, block& out2) {
	block tmp1 = xor_gate(in1, in2);
	block tmp2 = and_gate(tmp1, prog);
	out1 = xor_gate(in1, tmp2);
	out2 = xor_gate(in2, tmp2);
}

block CircuitExecution::u_gate(const std::array<block, 4>& prog, const block& in1, const block& in2) {
	block tmp1 = y_gate(in2, prog[3], prog[2]);
	block tmp2 = y_gate(in2, prog[1], prog[0]);
	return y_gate(in1, tmp1, tmp2);
}

block CircuitExecution::u_gate(const std::array<bool, 4>& prog, const block& in1, const block& in2) {
	block tmp1 = y_gate(in2, prog[3], prog[2]);
	block tmp2 = y_gate(in2, prog[1], prog[0]);
	return y_gate(in1, tmp1, tmp2);
}

block CircuitExecution::u_gate(const std::array<bool, 4>& prog, const std::array<block, 4>& prog_shares, const block& in1, const block& in2) {
	block tmp1 = y_gate(in2, prog[3], prog[2], prog_shares[2]);
	block tmp2 = y_gate(in2, prog[1], prog[0], prog_shares[0]);
	return y_gate(in1, tmp1, tmp2);
}
