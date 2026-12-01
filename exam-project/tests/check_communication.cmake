execute_process(
    COMMAND "${EXECUTABLE}"
    TIMEOUT 2
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
    RESULT_VARIABLE result
)
if(NOT result MATCHES "[Tt]imeout" OR NOT errors STREQUAL "")
    message(FATAL_ERROR "Expected continuously running loops; got ${result}: ${errors}")
endif()

set(expected "ERROR: AlgorithmPipe::executeSoftware is not implemented\n")
if(SCENARIO STREQUAL "routing")
    set(expected "winner\nERROR: Expected exactly one nonempty most frequent word\nERROR: Invalid Base64 message\n${expected}")
endif()
string(REPLACE "\r\n" "\n" output "${output}")
if(NOT output STREQUAL expected)
    message(FATAL_ERROR "Unexpected communication output:\n${output}\nExpected:\n${expected}")
endif()
