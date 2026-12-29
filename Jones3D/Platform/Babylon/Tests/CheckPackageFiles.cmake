# Added: installs the game component, the tree every package is made from, and checks that the
# shipped game files (#49) lie where the installed program looks for them.
if ( NOT DEFINED BUILD_DIR OR NOT DEFINED CONFIG OR NOT DEFINED SOURCE_DATA_DIR OR NOT DEFINED STAGING_DIR )
    message(FATAL_ERROR "CheckPackageFiles.cmake needs BUILD_DIR, CONFIG, SOURCE_DATA_DIR and STAGING_DIR")
endif()

file(REMOVE_RECURSE "${STAGING_DIR}")
execute_process(
    COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --config "${CONFIG}"
        --prefix "${STAGING_DIR}" --component game
    OUTPUT_QUIET
    ERROR_VARIABLE installError
    RESULT_VARIABLE installResult
)
if ( NOT installResult EQUAL 0 )
    message(FATAL_ERROR "cmake --install failed (${installResult}): ${installError}")
endif()

foreach ( file IN ITEMS
    resource/misc/spr/wake_ripple.spr
    resource/mat/gen_4sfx_wake_ripple.mat )
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E compare_files
            "${SOURCE_DATA_DIR}/${file}" "${STAGING_DIR}/Data/${file}"
        RESULT_VARIABLE compareResult
    )
    if ( NOT compareResult EQUAL 0 )
        message(FATAL_ERROR "Data/${file} is missing from the installed game or differs from the source")
    endif()
endforeach()

# The installed program and its debug information are large; nothing reads them after the check.
file(REMOVE_RECURSE "${STAGING_DIR}")
