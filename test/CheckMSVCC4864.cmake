execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${BUILD_DIR}" --config "${CONFIG}" --target STFMSVCC4864Probe
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors)

if(result STREQUAL "0")
    message(FATAL_ERROR "MSVC no longer reproduces C4864. Remove the warning suppressions in AssertionsV1Interface.cpp and the C4864 probe.")
endif()

set(diagnostics "${output}\n${errors}")
string(REGEX MATCHALL "error C[0-9]+:" compiler_errors "${diagnostics}")
list(REMOVE_ITEM compiler_errors "error C4864:" "error C2220:")
if(compiler_errors OR NOT diagnostics MATCHES "AssertionsV1Interface\\.cpp\\([0-9]+\\): error C4864:")
    message(FATAL_ERROR "The MSVC C4864 probe failed for an unexpected reason:\n${diagnostics}")
endif()
