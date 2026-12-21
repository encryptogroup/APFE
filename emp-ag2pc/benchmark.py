#!/usr/bin/env python3

import subprocess
import os
import time

log_dir = "log"
subprocess.run(["mkdir", "-p", log_dir], check=True)

# circuits to test (to be generated via emp-sh2pc/gen.py)
instantiations = ["HashCommitment_SHA3", "HashCommitment_LowMCHash", "SCAM_AESCtr-128_SHA3", "SCAM_LowMCCtr-512-256_LowMCHash"]
circuits = ["14_circuit", "18_circuit"]

# requires network emulation setup (see https://gitlab.com/rwth-itsec/neon-and-xenon)
cmd_template = "sudo ip netns exec neon_ns{ns_id} ../build/emp-ag2pc/bin/test_benchmark {party} 12345 {circuit} >> {logfile} 2>&1"

for i in range(1,11):
	print(f"iteration {i}")
	for c in circuits:
		for inst in instantiations:
			c_name = f"circuits/APFE_{inst}__{c}.spfe.txt"
			logfile = f"{log_dir}/{inst}__{c}";
			logAlice = logfile + ".log"
			logBob = logfile + "_BOB.log"
			cmdAlice = cmd_template.format(
				ns_id = 0,
				party = 1,
				circuit = c_name,
				logfile = logAlice
			)
			cmdBob = cmd_template.format(
				ns_id = 1,
				party = 2,
				circuit = c_name,
				logfile = logBob
			)
			print("write logfile: '" + logAlice + "'\n")
			subprocess.run([cmdBob + " &"], shell=True, check=True)
			subprocess.run([cmdAlice], shell=True, check=True)


# Non-Authenticated PFE
circuits = ["14_circuit_bristol.txt", "18_circuit_bristol.txt"]

for i in range(1,11):
	print(f"iteration {i}")
	for c in circuits:
		c_name = f"circuits/{c}"
		logfile = f"{log_dir}/{c}"
		logAlice = f"{logfile}.log"
		logBob = f"{logfile}_BOB.log"
		cmdAlice = cmd_template.format(
			ns_id = 0,
			party = 1,
			circuit = c_name,
			logfile = logAlice
		)
		cmdBob = cmd_template.format(
			ns_id = 1,
			party = 2,
			circuits = c_name,
			logfile = logBob
		)
		print(f"\twrite logfile: '{logAlice}'")
		subprocess.run([cmdBob + " &"], shell=True, check=True)
		subprocess.run([cmdAlice], shell=True, check=True)
