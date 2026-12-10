if(CMAKE_CXX_COMPILER)
    return()
endif()

if(DEFINED ENV{VCINSTALLDIR} AND NOT "$ENV{VCINSTALLDIR}" STREQUAL "")
    set(_stf_vc_dir "$ENV{VCINSTALLDIR}")
else()
    find_program(_stf_vswhere NAMES vswhere
        HINTS "$ENV{ProgramFiles\(x86\)}/Microsoft Visual Studio/Installer"
        NO_CACHE
        REQUIRED)
    execute_process(
        COMMAND "${_stf_vswhere}" -latest -prerelease -products *
            -requires Microsoft.VisualStudio.Component.VC.Llvm.Clang
            -property installationPath
        OUTPUT_VARIABLE _stf_vs_dir
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY)
    if(NOT _stf_vs_dir)
        message(FATAL_ERROR "No Visual Studio installation with the C++ Clang Compiler for Windows component was found.")
    endif()
    set(_stf_vc_dir "${_stf_vs_dir}/VC")
endif()

file(TO_CMAKE_PATH "${_stf_vc_dir}" _stf_vc_dir)
set(_stf_clang "${_stf_vc_dir}/Tools/Llvm/x64/bin/clang-cl.exe")
if(NOT EXISTS "${_stf_clang}")
    message(FATAL_ERROR "Bundled clang-cl not found at '${_stf_clang}'. Install the C++ Clang Compiler for Windows component in this Visual Studio installation.")
endif()

set(CMAKE_CXX_COMPILER "${_stf_clang}")
