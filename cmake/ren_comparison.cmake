# Optional, offscreen Vulkan study. Keep its image readback entry point
# and shaders separate from the playable renderer.
set(ren_shaders)
foreach(stage vert frag)
    set(input "${CMAKE_CURRENT_SOURCE_DIR}/benchmarks/ren.${stage}")
    set(output "${CMAKE_CURRENT_BINARY_DIR}/ren.${stage}.spv")
    add_custom_command(OUTPUT "${output}"
        COMMAND "${GLSL_VALIDATOR}" -V "${input}" -o "${output}"
        DEPENDS "${input}" VERBATIM)
    list(APPEND ren_shaders "${output}")
endforeach()
add_executable(ren_comparison_bench EXCLUDE_FROM_ALL benchmarks/ren_comparison.cpp ${ren_shaders})
target_link_libraries(ren_comparison_bench PRIVATE spatial_environment)
if(TARGET clearing)
    target_link_libraries(ren_comparison_bench PRIVATE clearing)
    target_compile_definitions(ren_comparison_bench PRIVATE REN_SURVEY)
endif()
if(MINGW AND VK_INCLUDE)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/client/renderer/vulkan/vulkan.def" imports)
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ren.def" CONTENT "${imports}\nvkCmdCopyImageToBuffer\nvkCmdDraw\n")
    set(ren_lib "${CMAKE_CURRENT_BINARY_DIR}/ren_vulkan.a")
    add_custom_command(OUTPUT "${ren_lib}"
        COMMAND "${DLLTOOL}" -m i386:x86-64 -d "${CMAKE_CURRENT_BINARY_DIR}/ren.def" -l "${ren_lib}"
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ren.def" VERBATIM)
    add_custom_target(ren_loader DEPENDS "${ren_lib}")
    add_dependencies(ren_comparison_bench ren_loader)
    target_link_libraries(ren_comparison_bench PRIVATE "${ren_lib}")
    target_include_directories(ren_comparison_bench PRIVATE "${VK_INCLUDE}")
    target_compile_options(ren_comparison_bench PRIVATE -Wno-missing-field-initializers)
else()
    target_link_libraries(ren_comparison_bench PRIVATE Vulkan::Vulkan)
endif()
