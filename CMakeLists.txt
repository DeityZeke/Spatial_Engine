cmake_minimum_required(VERSION 3.20)
project(SpatialEngine LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MINGW)
    add_link_options(-static)
endif()
if(NOT MSVC)
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()
add_library(spatial src/regions.cpp src/spatial.cpp src/surfaces.cpp src/partition.cpp src/domains.cpp src/changes.cpp src/save_file.cpp)
target_include_directories(spatial PUBLIC src)
add_library(spatial_environment src/air_field.cpp src/environment.cpp src/aerosol.cpp src/pressure.cpp src/thermal.cpp src/water.cpp src/heat_network.cpp src/transfer.cpp src/radiation.cpp src/checkpoint.cpp)
target_link_libraries(spatial_environment PUBLIC spatial)
add_library(spatial_lighting src/lighting.cpp)
target_link_libraries(spatial_lighting PUBLIC spatial)
add_executable(torch_bench EXCLUDE_FROM_ALL benchmarks/torches.cpp)
target_link_libraries(torch_bench PRIVATE spatial_lighting)
option(SPATIAL_CLEARING "Build the woodland reference scenario" ON)
if(SPATIAL_CLEARING)
    add_library(clearing games/clearing/clearing.cpp games/clearing/scene.cpp games/clearing/ridge.cpp games/clearing/heat_lab.cpp games/clearing/workshop.cpp games/clearing/hearth.cpp games/clearing/cabin_save.cpp games/clearing/timber.cpp games/clearing/village.cpp)
    target_sources(clearing PRIVATE games/clearing/water_kit.cpp games/clearing/inspection.cpp games/clearing/meshing.cpp games/clearing/yard.cpp games/clearing/carpentry.cpp games/clearing/panel_heat.cpp games/clearing/draft_site.cpp)
    target_include_directories(clearing PUBLIC games/clearing)
    target_link_libraries(clearing PUBLIC spatial_environment spatial_lighting)
    add_executable(village_bench benchmarks/village.cpp)
    target_link_libraries(village_bench PRIVATE clearing)
    if(WIN32)
        target_link_libraries(village_bench PRIVATE psapi)
    endif()
endif()

include(CTest)
add_executable(wall_bench EXCLUDE_FROM_ALL benchmarks/wall.cpp)
if(BUILD_TESTING)
    add_executable(region_tests tests/regions.cpp)
    target_link_libraries(region_tests PRIVATE spatial_lighting)
    add_test(NAME regions COMMAND region_tests)
    add_executable(lighting_tests tests/lighting.cpp)
    target_link_libraries(lighting_tests PRIVATE spatial_lighting)
    add_test(NAME lighting COMMAND lighting_tests)
    add_executable(population_tests tests/population.cpp)
    target_link_libraries(population_tests PRIVATE spatial_environment)
    add_test(NAME population COMMAND population_tests)
    add_executable(foundation_tests tests/foundation.cpp)
    target_link_libraries(foundation_tests PRIVATE spatial)
    add_test(NAME foundation COMMAND foundation_tests)
    add_executable(domain_tests tests/domains.cpp)
    target_link_libraries(domain_tests PRIVATE spatial)
    add_test(NAME domains COMMAND domain_tests)
    add_executable(change_tests tests/changes.cpp)
    target_link_libraries(change_tests PRIVATE spatial)
    add_test(NAME changes COMMAND change_tests)
    add_executable(environment_tests tests/environment.cpp)
    target_link_libraries(environment_tests PRIVATE spatial_environment)
    add_test(NAME environment COMMAND environment_tests)
    add_executable(air_field_tests tests/air_field.cpp)
    target_link_libraries(air_field_tests PRIVATE spatial_environment)
    add_test(NAME air_field COMMAND air_field_tests)
    add_executable(thermal_tests tests/thermal.cpp)
    target_link_libraries(thermal_tests PRIVATE spatial_environment)
    add_test(NAME thermal COMMAND thermal_tests)
    add_executable(transfer_tests tests/transfer.cpp)
    target_link_libraries(transfer_tests PRIVATE spatial_environment)
    add_test(NAME transfer COMMAND transfer_tests)
    add_executable(fragment_tests tests/fragments.cpp)
    target_link_libraries(fragment_tests PRIVATE spatial_environment)
    add_test(NAME fragments COMMAND fragment_tests)
    add_executable(checkpoint_tests tests/checkpoint.cpp)
    target_link_libraries(checkpoint_tests PRIVATE spatial_environment)
    add_test(NAME checkpoint COMMAND "${CMAKE_COMMAND}" "-DTEST=$<TARGET_FILE:checkpoint_tests>" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/checkpoint.cmake")
    if(SPATIAL_CLEARING)
        add_executable(draft_site_tests tests/draft_site.cpp)
        target_link_libraries(draft_site_tests PRIVATE clearing)
        add_test(NAME draft_site COMMAND draft_site_tests)
        add_executable(wall_trial_tests tests/wall_trial.cpp)
        target_link_libraries(wall_trial_tests PRIVATE clearing)
        add_test(NAME wall_trial COMMAND wall_trial_tests)
        add_executable(carpentry_tests tests/carpentry.cpp)
        target_link_libraries(carpentry_tests PRIVATE clearing)
        add_test(NAME carpentry COMMAND carpentry_tests)
        add_executable(yard_tests tests/yard.cpp)
        target_link_libraries(yard_tests PRIVATE clearing)
        add_test(NAME yard COMMAND yard_tests "${CMAKE_CURRENT_SOURCE_DIR}")
        add_executable(meshing_tests tests/meshing.cpp)
        target_link_libraries(meshing_tests PRIVATE clearing)
        add_test(NAME meshing COMMAND meshing_tests "${CMAKE_CURRENT_SOURCE_DIR}")
        add_executable(clearing_tests tests/clearing.cpp)
        target_link_libraries(clearing_tests PRIVATE clearing)
        add_test(NAME clearing COMMAND clearing_tests)
        add_executable(village_tests tests/village.cpp)
        target_link_libraries(village_tests PRIVATE clearing)
        add_test(NAME village COMMAND village_tests)
    endif()
endif()

option(SPATIAL_PREVIEW "Build the Windows clearing previews" ${WIN32})
if(SPATIAL_CLEARING AND SPATIAL_PREVIEW)
    if(NOT WIN32)
        message(FATAL_ERROR "Use -DSPATIAL_PREVIEW=OFF outside Windows")
    endif()
    find_program(GLSL_VALIDATOR NAMES glslang glslangValidator REQUIRED)
    set(shader "${CMAKE_CURRENT_BINARY_DIR}/woodland.spv")
    set(inspection "${CMAKE_CURRENT_BINARY_DIR}/inspection.spv")
    set(raster)
    foreach(stage vert frag comp)
        set(input "games/clearing/surface.${stage}")
        if(stage STREQUAL comp)
            set(input games/clearing/inspection.comp)
        endif()
        set(output "${CMAKE_CURRENT_BINARY_DIR}/surface.${stage}.spv")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${GLSL_VALIDATOR}" -V -DRASTER=1 "${CMAKE_CURRENT_SOURCE_DIR}/${input}" -o "${output}"
            DEPENDS "${input}" games/clearing/pixel.glsl VERBATIM)
        list(APPEND raster "${output}")
        set(output "${CMAKE_CURRENT_BINARY_DIR}/yard.${stage}.spv")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${GLSL_VALIDATOR}" -V -DRASTER=1 -DYARD=1 "${CMAKE_CURRENT_SOURCE_DIR}/${input}" -o "${output}"
            DEPENDS "${input}" games/clearing/pixel.glsl VERBATIM)
        list(APPEND raster "${output}")
    endforeach()
    foreach(stage vert frag cull comp)
        set(input "games/clearing/modules.vert")
        if(stage STREQUAL comp)
            set(input games/clearing/woodland.comp)
        elseif(stage STREQUAL cull)
            set(input games/clearing/modules.cull.comp)
        elseif(stage STREQUAL frag)
            set(input games/clearing/surface.frag)
        endif()
        set(output "${CMAKE_CURRENT_BINARY_DIR}/modules.${stage}.spv")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${GLSL_VALIDATOR}" -V -DMODULES=1 "${CMAKE_CURRENT_SOURCE_DIR}/${input}" -o "${output}"
            DEPENDS "${input}" games/clearing/pixel.glsl games/clearing/modules.glsl games/clearing/lights.glsl VERBATIM)
        list(APPEND raster "${output}")
    endforeach()
    add_custom_command(OUTPUT "${inspection}"
        COMMAND "${GLSL_VALIDATOR}" -V "${CMAKE_CURRENT_SOURCE_DIR}/games/clearing/inspection.comp" -o "${inspection}"
        DEPENDS games/clearing/inspection.comp games/clearing/pixel.glsl VERBATIM)
    add_custom_command(OUTPUT "${shader}"
        COMMAND "${GLSL_VALIDATOR}" -V "${CMAKE_CURRENT_SOURCE_DIR}/games/clearing/woodland.comp" -o "${shader}"
        DEPENDS games/clearing/woodland.comp games/clearing/pixel.glsl VERBATIM)
    add_library(preview src/preview.cpp)
    target_link_libraries(preview PUBLIC spatial)
    add_library(clearing_host games/clearing/windows.cpp "${shader}" "${inspection}" ${raster})
    target_link_libraries(clearing_host PRIVATE preview clearing gdi32 user32 psapi winmm)
    if(MINGW AND VK_INCLUDE)
        find_program(DLLTOOL NAMES llvm-dlltool REQUIRED)
        set(lib "${CMAKE_CURRENT_BINARY_DIR}/vulkan.a")
        add_custom_command(OUTPUT "${lib}"
            COMMAND "${DLLTOOL}" -m i386:x86-64 -d "${CMAKE_CURRENT_SOURCE_DIR}/src/vulkan.def" -l "${lib}"
            DEPENDS src/vulkan.def VERBATIM)
        add_custom_target(loader DEPENDS "${lib}")
        add_dependencies(preview loader)
        target_link_libraries(preview PRIVATE "${lib}")
        target_include_directories(preview PRIVATE "${VK_INCLUDE}")
        target_compile_options(preview PRIVATE -Wno-missing-field-initializers)
    else()
        find_package(Vulkan REQUIRED)
        target_link_libraries(preview PRIVATE Vulkan::Vulkan)
    endif()
    foreach(game microvoxel traditional_3d)
        add_executable(${game} games/${game}/main.cpp)
        target_link_libraries(${game} PRIVATE clearing_host clearing)
        if(CMAKE_CONFIGURATION_TYPES)
            add_custom_target(${game}_shader
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${shader}" "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/woodland.spv"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${inspection}" "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/inspection.spv"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${raster} "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/"
                DEPENDS clearing_host)
            add_dependencies(${game} ${game}_shader)
        endif()
    endforeach()
    add_custom_target(renderer_check
        COMMAND "${CMAKE_COMMAND}" "-Dbin=$<TARGET_FILE_DIR:microvoxel>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/benchmarks/renderer_check.cmake"
        DEPENDS microvoxel traditional_3d USES_TERMINAL VERBATIM)
    add_custom_target(asset_check
        COMMAND "${CMAKE_COMMAND}" "-Dbin=$<TARGET_FILE_DIR:microvoxel>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/benchmarks/asset_check.cmake"
        DEPENDS microvoxel traditional_3d USES_TERMINAL VERBATIM)
    add_custom_target(wall_check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:microvoxel>" --wall-check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:traditional_3d>" --wall-check
        DEPENDS microvoxel traditional_3d USES_TERMINAL VERBATIM)
    add_custom_target(light_check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:microvoxel>" --light-check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:traditional_3d>" --light-check
        DEPENDS microvoxel traditional_3d USES_TERMINAL VERBATIM)
    add_custom_target(module_check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:microvoxel>" --module-check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:traditional_3d>" --module-check
        DEPENDS microvoxel traditional_3d USES_TERMINAL VERBATIM)
    add_custom_target(yard_check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:microvoxel>" --yard-check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:traditional_3d>" --yard-check
        DEPENDS microvoxel traditional_3d USES_TERMINAL VERBATIM)
    add_custom_target(surface_check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:microvoxel>" --surface-check
        COMMAND "${CMAKE_COMMAND}" -E env SPATIAL_PRESENT=gpu "$<TARGET_FILE:traditional_3d>" --surface-check
        DEPENDS microvoxel traditional_3d USES_TERMINAL VERBATIM)
endif()
