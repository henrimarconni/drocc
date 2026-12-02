if(NOT TARGET saulgood)
    find_program(SAULGOOD_EXE NAMES saulgood)
endif()

function(saulgood_add_tests)
    set(options "")
    set(one_value_keywords TARGET NAME OUTPUT LANGUAGE)
    set(multi_value_keywords FILES LIBRARIES)
    cmake_parse_arguments(SG "${options}" "${one_value_keywords}" "${multi_value_keywords}" ${ARGN})

    if(NOT SG_FILES)
        message(FATAL_ERROR "saulgood_add_tests: FILES keyword is required.")
    endif()

    if(NOT SG_LANGUAGE)
        message(FATAL_ERROR "saulgood_add_tests: LANGUAGE keyword is required (C or CXX).")
    endif()

    string(TOUPPER "${SG_LANGUAGE}" SG_LANGUAGE)
    if(SG_LANGUAGE STREQUAL "C++" OR SG_LANGUAGE STREQUAL "CPP")
        set(SG_LANGUAGE "CXX")
    endif()

    if(NOT SG_LANGUAGE STREQUAL "C" AND NOT SG_LANGUAGE STREQUAL "CXX")
        message(FATAL_ERROR "saulgood_add_tests: LANGUAGE must be 'C' or 'CXX' (got '${SG_LANGUAGE}').")
    endif()

    get_property(enabled_langs GLOBAL PROPERTY ENABLED_LANGUAGES)
    if(NOT SG_LANGUAGE IN_LIST enabled_langs)
        message(FATAL_ERROR "saulgood_add_tests: Language '${SG_LANGUAGE}' is not enabled in this project (call enable_language(${SG_LANGUAGE})).")
    endif()

    if(NOT SG_NAME)
        if(SG_TARGET)
            set(SG_NAME "${SG_TARGET}_tests")
        else()
            set(SG_NAME "saulgood_tests")
        endif()
    endif()

    if(NOT SG_OUTPUT)
        if(SG_LANGUAGE STREQUAL "CXX")
            set(SG_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${SG_NAME}.cpp")
        else()
            set(SG_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${SG_NAME}.c")
        endif()
    endif()

    set(abs_files "")
    foreach(f IN LISTS SG_FILES)
        get_filename_component(abs_f "${f}" ABSOLUTE)
        list(APPEND abs_files "${abs_f}")
    endforeach()

    if(TARGET saulgood)
        set(EXEC_COMMAND $<TARGET_FILE:saulgood>)
        set(EXEC_DEPENDS saulgood ${abs_files})
    elseif(SAULGOOD_EXE)
        set(EXEC_COMMAND "${SAULGOOD_EXE}")
        set(EXEC_DEPENDS ${abs_files})
    else()
        message(FATAL_ERROR
            "saulgood_add_tests: neither the 'saulgood' target nor a system 'saulgood' executable was found.")
    endif()

    get_filename_component(out_filename "${SG_OUTPUT}" NAME)

    add_custom_command(
        OUTPUT "${SG_OUTPUT}"
        COMMAND ${EXEC_COMMAND} ${abs_files} -o "${SG_OUTPUT}"
        DEPENDS ${EXEC_DEPENDS}
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Generating ${SG_LANGUAGE} test runner: ${out_filename}"
        VERBATIM
    )

    set_source_files_properties("${SG_OUTPUT}" PROPERTIES
        GENERATED TRUE
        LANGUAGE ${SG_LANGUAGE}
    )

    add_library(${SG_NAME} SHARED "${SG_OUTPUT}")

    set_target_properties(${SG_NAME} PROPERTIES
        LINKER_LANGUAGE ${SG_LANGUAGE}
        MAP_IMPORTED_CONFIG_RELEASE DEBUG
        MAP_IMPORTED_CONFIG_MINSIZEREL DEBUG
        MAP_IMPORTED_CONFIG_RELWITHDEBINFO DEBUG
    )

    target_compile_definitions(${SG_NAME}
        PRIVATE
            DEBUG
            _DEBUG
    )

    if(SG_LANGUAGE STREQUAL "C")
        set(SG_COMPILER_ID "${CMAKE_C_COMPILER_ID}")
    else()
        set(SG_COMPILER_ID "${CMAKE_CXX_COMPILER_ID}")
    endif()

    if(SG_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(${SG_NAME} PRIVATE /Od /Zi /U_NDEBUG /UNDEBUG)
    else()
        target_compile_options(${SG_NAME} PRIVATE -O0 -g -UNDEBUG)
    endif()

    if(SG_LIBRARIES)
        target_link_libraries(${SG_NAME} PRIVATE ${SG_LIBRARIES})
    endif()

    if(SG_TARGET AND TARGET ${SG_TARGET})
        add_dependencies(${SG_NAME} ${SG_TARGET})
        get_target_property(target_type ${SG_TARGET} TYPE)

        if(target_type MATCHES ".*_LIBRARY")
            target_link_libraries(${SG_NAME} PRIVATE ${SG_TARGET})
        elseif(target_type STREQUAL "EXECUTABLE")
            target_compile_definitions(
                ${SG_NAME}
                PRIVATE
                SG_TARGET_EXECUTABLE="$<TARGET_FILE:${SG_TARGET}>"
            )
        endif()
    endif()
endfunction()
