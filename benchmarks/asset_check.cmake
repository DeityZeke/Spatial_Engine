# Visible desktop, direct presentation, identical views in both clients.
set(ENV{SPATIAL_PRESENT} gpu)
foreach(style grid mesh)
    set(option)
    if(style STREQUAL "mesh")
        set(option --traditional)
    endif()
    execute_process(COMMAND "${bin}/A_Simple_Little_World.exe" ${option} --asset-check COMMAND_ERROR_IS_FATAL ANY)
endforeach()
foreach(view stove wall detail gallery curves one four twelve stove-mask gallery-mask)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files
                    "${bin}/asset-grid-${view}.ppm" "${bin}/asset-mesh-${view}.ppm"
                    COMMAND_ERROR_IS_FATAL ANY)
    message(STATUS "Both clients agree on ${view}")
endforeach()
