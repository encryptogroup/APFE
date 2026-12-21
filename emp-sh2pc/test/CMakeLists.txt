#Testing macro
macro (add_test_executable_with_lib _name libs)
	# target names must be unique across all projects of the top-level build, the binary is still called test_<name>
	add_executable(${NAME}_test_${_name} "${_name}.cpp")
	set_target_properties(${NAME}_test_${_name} PROPERTIES OUTPUT_NAME test_${_name})
	target_link_libraries(${NAME}_test_${_name} ${EMP-OT_LIBRARIES} ${libs})
	# installed as <prefix>/libexec/<project>/test_<name>
	install(TARGETS ${NAME}_test_${_name} RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/${NAME})
endmacro()

macro (add_test_case _name)
	add_test_executable_with_lib(${_name} "emp-sh2pc")
  	add_test(NAME ${_name} COMMAND "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/test_${_name}" WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/")
endmacro()

macro (add_test_case_with_run _name)
	add_test_executable_with_lib(${_name} "emp-sh2pc")
	add_test(NAME ${_name} COMMAND "./run" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/test_${_name}" WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/")

endmacro()

# Test cases
add_test_case_with_run(bit)
add_test_case_with_run(int)
IF(${ENABLE_FLOAT})
add_test_case_with_run(float)
ENDIF(${ENABLE_FLOAT})
add_test_case_with_run(circuit_file)
add_test_case_with_run(uc)
add_test_case_with_run(dualexec)
add_test_case_with_run(a2pc)
add_test_case_with_run(aPFE)
add_test_case_with_run(example)
add_test_case_with_run(repeat)
add_test_case_with_run(benchmark)
add_test_case_with_run(gen_apfe)
