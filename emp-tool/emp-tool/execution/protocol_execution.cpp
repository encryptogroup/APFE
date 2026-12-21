#include "protocol_execution.h"

using namespace emp;

ProtocolExecution* ProtocolExecution::pe = nullptr;

ProtocolExecution* ProtocolExecution::getProtExec() {
	return pe;
}

void ProtocolExecution::setProtExec(ProtocolExecution* prot_exec) {
	pe = prot_exec;
}

ProtocolExecution* ProtocolExecution::unsetProtExec() {
	ProtocolExecution* tmp = pe;
	pe = nullptr;
	return tmp;
}
