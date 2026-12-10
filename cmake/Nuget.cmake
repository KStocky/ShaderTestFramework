include_guard(GLOBAL)

function(nuget_initialize IN_TARGET)
    set(NUGET_ROOT_DIR_${IN_TARGET} ${CMAKE_CURRENT_SOURCE_DIR}/nuget CACHE INTERNAL "Directory where nuget packages are installed")
endfunction()

function(nuget_pkg_get IN_TARGET IN_PKG_NAME IN_VERSION OUT_SUCCEEDED OUT_PKG_PATH)

    set(PKG_DIR "${NUGET_ROOT_DIR_${IN_TARGET}}/${IN_PKG_NAME}")
    set(PKG_VER_DIR "${PKG_DIR}/${IN_VERSION}")
    set(${OUT_SUCCEEDED} FALSE)
    set(${OUT_PKG_PATH} "")

    set(OLD_VERSIONS "")
    file(GLOB INSTALLED_VERSIONS RELATIVE "${PKG_DIR}" "${PKG_DIR}/*")
    foreach(VERSION IN LISTS INSTALLED_VERSIONS)
        if(VERSION STREQUAL IN_VERSION OR NOT VERSION MATCHES "^[0-9]+(\\.[0-9]+)*([-+][0-9A-Za-z.+-]+)?$")
            continue()
        endif()
        if(IS_DIRECTORY "${PKG_DIR}/${VERSION}")
            list(APPEND OLD_VERSIONS "${VERSION}")
            if(VERSION VERSION_GREATER IN_VERSION)
                message(STATUS "Downgrading ${IN_PKG_NAME} from ${VERSION} to ${IN_VERSION}")
            endif()
        endif()
    endforeach()

    if(NOT IS_DIRECTORY "${PKG_VER_DIR}")
        message(STATUS "Downloading ${IN_PKG_NAME} ${IN_VERSION} NuGet package...")
        set(SCRATCH_PKG "${CMAKE_CURRENT_BINARY_DIR}/${IN_PKG_NAME}.${IN_VERSION}.nupkg")
        file(DOWNLOAD
            "https://www.nuget.org/api/v2/package/${IN_PKG_NAME}/${IN_VERSION}"
            "${SCRATCH_PKG}"
            STATUS DOWNLOAD_STATUS
        )

        list(GET DOWNLOAD_STATUS 0 STATUS_CODE)
        if(NOT STATUS_CODE EQUAL 0)
            list(GET DOWNLOAD_STATUS 1 ERROR_MESSAGE)
            file(REMOVE "${SCRATCH_PKG}")
            message(WARNING "Could not download ${IN_PKG_NAME} ${IN_VERSION}: ${ERROR_MESSAGE}")
            return(PROPAGATE ${OUT_SUCCEEDED} ${OUT_PKG_PATH})
        endif()

        message(STATUS "Extracting ${IN_PKG_NAME} ${IN_VERSION} NuGet package...")
        file(MAKE_DIRECTORY "${PKG_VER_DIR}")
        execute_process(
            COMMAND "${CMAKE_COMMAND}" -E tar xf "${SCRATCH_PKG}"
            WORKING_DIRECTORY "${PKG_VER_DIR}"
            RESULT_VARIABLE EXTRACT_STATUS
        )
        file(REMOVE "${SCRATCH_PKG}")
        if(NOT EXTRACT_STATUS STREQUAL "0")
            file(REMOVE_RECURSE "${PKG_VER_DIR}")
            message(WARNING "Could not extract ${IN_PKG_NAME} ${IN_VERSION}: ${EXTRACT_STATUS}")
            return(PROPAGATE ${OUT_SUCCEEDED} ${OUT_PKG_PATH})
        endif()
    endif()

    foreach(VERSION IN LISTS OLD_VERSIONS)
        message(STATUS "Deleting old version ${VERSION}")
        file(REMOVE_RECURSE "${PKG_DIR}/${VERSION}")
    endforeach()

    set(${OUT_SUCCEEDED} TRUE)
    set(${OUT_PKG_PATH} "${PKG_VER_DIR}")
    return(PROPAGATE ${OUT_SUCCEEDED} ${OUT_PKG_PATH})

endfunction()