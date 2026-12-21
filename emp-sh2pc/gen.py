#!/usr/bin/env python3

import subprocess
import os

# circuits to test
circuits = ["14_circuit.spfe", "18_circuit.spfe", "insurance_priv.spfe", "cnn.spfe"]

for c in circuits:
	print(f"generate {c}\n")
	subprocess.run([f"../build/emp-sh2pc/bin/test_gen_apfe {c}"], shell=True, check=True)
