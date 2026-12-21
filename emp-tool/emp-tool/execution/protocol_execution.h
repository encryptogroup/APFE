#ifndef EMP_PROTOCOL_EXECUTION_H__
#define EMP_PROTOCOL_EXECUTION_H__


#include "emp-tool/utils/block.h"
#include "emp-tool/utils/constants.h"

#include <thread>

namespace emp {
class ProtocolExecution {
private:
	int cur_party;
	static ProtocolExecution* pe;

public:
	/**
	 * Get the currently set ProtocolExecution instance
	 *
	 * If there was no ProtocolExecution set (@see setProtExec) or if it was unset (@see unsetProtExec), a nullptr will be returned
	 *
	 * @return the current ProtocolExecution (or nullptr)
	 */
	static ProtocolExecution* getProtExec();

	/**
	 * Set the ProtocolExecution to be (globally) used
	 *
	 * @param prot_exec	the object to be set
	 */
	static void setProtExec(ProtocolExecution* prot_exec);

	/**
	 * Unset the ProtocolExecution instance
	 *
	 * @return	the instance that was set before
	 */
	static ProtocolExecution* unsetProtExec();

	// #ifndef THREADING
// 	static ProtocolExecution * prot_exec;
// #else
// 	static __thread ProtocolExecution * prot_exec;
// #endif

	ProtocolExecution(int party = PUBLIC) : cur_party (party) {}
	virtual ~ProtocolExecution() {}
	virtual void feed(block * lbls, int party, const bool* b, int nel) = 0;
	virtual void reveal(bool*out, int party, const block *lbls, int nel) = 0;
	virtual void finalize() {}
};
}
#endif
