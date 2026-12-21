#Testing macro
macro (add_test_executable_with_lib _name libs)
	# target names must be unique across all projects of the top-level build, the binary is still called test_<name>
	add_executable(${NAME}_test_${_name} "${_name}.cpp")
	set_target_properties(${NAME}_test_${_name} PROPERTIES OUTPUT_NAME test_${_name})
	target_link_libraries(${NAME}_test_${_name} ${OPENSSL_LIBRARIES} ${libs})
	# installed as <prefix>/libexec/<project>/test_<name>
	install(TARGETS ${NAME}_test_${_name} RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/${NAME})
endmacro()

macro (add_test_case _name)
	add_test_executable_with_lib(${_name} "emp-tool")
  	add_test(NAME ${_name} COMMAND "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/test_${_name}" WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/")
endmacro()

macro (add_test_case_with_run _name)
	add_test_executable_with_lib(${_name} "emp-tool")
	add_test(NAME ${_name} COMMAND "${PROJECT_SOURCE_DIR}/run" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/test_${_name}" WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/")

endmacro()


# Test cases
add_test_case(prg)
add_test_case(hash)
add_test_case(prp)
add_test_case_with_run(netio)
add_test_case_with_run(netio2)
add_test_case(bit)
add_test_case(ecc)
add_test_case(int)
add_test_case(float)
add_test_case_with_run(garble)
add_test_case(gen_circuit)
add_test_case(mitccrh)
add_test_case(f2k)
add_test_case(halfgate)
add_test_case(to_bool)
add_test_case(aes_opt)
add_test_case(lowmc)
add_test_case(gen_lowmc)
add_test_case(fluent_to_bristol)

IF(${CRYPTO_IN_CIRCUIT})
add_test_case(sha3_256)
add_test_case(aes_128_ctr)
add_test_case(scam)
add_test_case(pfe)
ENDIF(${CRYPTO_IN_CIRCUIT})
