#!/usr/bin/env python3

from functools import partial
import subprocess
import os

log_dir = "log"
subprocess.run(["mkdir", "-p", log_dir], check=True)

# requires network emulation setup (see https://gitlab.com/rwth-itsec/neon-and-xenon)
cmd_template = "sudo ip netns exec neon_ns{ns_id} ../build/emp-sh2pc/bin/test_benchmark {party} 12345 {circuit} >> {logfile} 2>&1"

# circuits to test
circuits = ["14_circuit.spfe", "18_circuit.spfe", "insurance_priv.spfe", "cnn.spfe"]

for i in range(1,11):
	print(f"iteration {i}")
	for c in circuits:
		logfile = f"{log_dir}/{c}"
		logAlice = f"{logfile}.log"
		logBob = f"{logfile}_BOB.log"
		print(f"\twrite logfile: '{logAlice}'")
		cmdAlice = cmd_template.format(
			ns_id = 0,
			party = 1,
			circuit = c,
			logfile = logAlice
		)
		cmdBob = cmd_template.format(
			ns_id = 1,
			party = 2,
			circuit = c,
			logfile = logBob
		)
		subprocess.run([cmdBob + " &"], shell=True, check=True)
		subprocess.run([cmdAlice], shell=True, check=True)
