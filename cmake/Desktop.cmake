if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "The desktop renderer requires Windows and the MSVC Wicked Engine SDK. Use WILDSONG_DESKTOP=OFF for the simulation.")
endif()
file(TO_CMAKE_PATH "${WICKED_ROOT}" WE)
set(SDK "${WE}/build/WickedEngine")
set(WILDSONG_STAGE "Release" CACHE STRING "Subdirectory for the runnable game")
set(GAME "${CMAKE_BINARY_DIR}/${WILDSONG_STAGE}")
if(NOT EXISTS "${SDK}/WickedEngine.lib")
    message(FATAL_ERROR "Set WICKED_HOME to your prebuilt Wicked Engine installation.")
endif()
add_library(WickedSDK INTERFACE)
target_include_directories(WickedSDK SYSTEM INTERFACE "${WE}/WickedEngine")
target_compile_definitions(WickedSDK INTERFACE WIN32=1 WICKED_CMAKE_BUILD JPH_DEBUG_RENDERER
    _HAS_EXCEPTIONS=0 _XM_AVX_INTRINSICS_ _XM_F16C_INTRINSICS_ _XM_FMA3_INTRINSICS_ _XM_SSE4_INTRINSICS_)
target_compile_options(WickedSDK INTERFACE /GR- /EHsc- /W3 /wd4005)
target_link_libraries(WickedSDK INTERFACE "${SDK}/WickedEngine.lib" "${SDK}/Jolt.lib"
    "${SDK}/LUA/LUA.lib" "${SDK}/Utility/Utility.lib")
add_executable(wild_dxc tools/CompileShader.cpp)
target_link_libraries(wild_dxc PRIVATE WickedSDK)
add_custom_command(TARGET wild_dxc POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${GAME}/dxcompiler.dll" "${CMAKE_BINARY_DIR}/dxcompiler.dll")
file(MAKE_DIRECTORY "${GAME}/shaders/wild" "${GAME}/assets")
file(GLOB INCLUDES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/shaders/*.hlsli")
function(wild_shader file)
    foreach(entry IN LISTS ARGN)
        set(source "${PROJECT_SOURCE_DIR}/shaders/${file}.hlsl")
        set(out "${GAME}/shaders/wild/${entry}.cso")
        add_custom_command(OUTPUT "${out}" COMMAND wild_dxc "${source}" "${entry}" "${out}"
            DEPENDS wild_dxc "${source}" ${INCLUDES} VERBATIM)
        list(APPEND CSOS "${out}")
    endforeach()
    set(CSOS "${CSOS}" PARENT_SCOPE)
endfunction()
wild_shader(Actors actorVS actorDepthVS actorPS gelPS)
wild_shader(Clouds cloudPS farVS skyPS shaftPS)
wild_shader(Stone stoneVS stoneDepthVS stonePS canopyPS)
wild_shader(Meadow bendVS bendPS relaxPS grassVS plantVS grassPS)
wild_shader(Post screenVS contactPS illustratePS temporalPS brightPS downPS softPS gradePS)
wild_shader(Motes moveCS moteVS motePS)
wild_shader(Effects flareVS flarePS washPS)
wild_shader(Glow glowVS glowPS)
wild_shader(Wildlife wingVS wingPS)
wild_shader(UI uiVS uiPS)
add_custom_target(wild_shaders DEPENDS ${CSOS})
set(STAGED "")
foreach(asset wanderers.wsrig surfaces.png icons.png)
    set(file "${PROJECT_SOURCE_DIR}/assets/${asset}")
    set(out "${GAME}/assets/${asset}")
    add_custom_command(OUTPUT "${out}" COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${file}" "${out}"
        DEPENDS "${file}" VERBATIM)
    list(APPEND STAGED "${out}")
endforeach()
add_custom_target(wild_assets DEPENDS ${STAGED})
enable_language(RC)
configure_file(src/Wildsong.rc.in "${CMAKE_BINARY_DIR}/Wildsong.rc" @ONLY)
set_source_files_properties("${CMAKE_BINARY_DIR}/Wildsong.rc" PROPERTIES
    OBJECT_DEPENDS "${PROJECT_SOURCE_DIR}/assets/wildsong.ico")
add_executable(Wildsong WIN32 "${CMAKE_BINARY_DIR}/Wildsong.rc" src/Wildsong.manifest
    src/Main.cpp src/render/Device.cpp src/render/Painter.cpp
    src/render/Actors.cpp src/render/Camera.cpp src/render/Weather.cpp
    src/render/Geometry.cpp src/render/Terrain.cpp src/render/Horizon.cpp src/render/Landscape.cpp
    src/render/Relics.cpp src/render/Grove.cpp src/render/Meadow.cpp src/render/Botany.cpp
    src/render/Finishing.cpp src/render/Motes.cpp src/render/Effects.cpp src/render/Wildlife.cpp
    src/render/Signals.cpp src/render/Flights.cpp src/render/Impacts.cpp
    src/audio/Output.cpp src/game/Control.cpp src/game/Rehearsal.cpp src/game/Tour.cpp
    src/game/Recording.cpp src/ui/Type.cpp src/ui/Canvas.cpp src/ui/Interface.cpp
    src/ui/Front.cpp src/ui/Combat.cpp src/ui/Journey.cpp src/ui/Record.cpp src/ui/Panels.cpp src/ui/Codex.cpp src/ui/Studio.cpp)
set_target_properties(Wildsong PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${GAME}")
target_precompile_headers(Wildsong PRIVATE src/Desktop.h)
target_link_libraries(Wildsong PRIVATE wilds WickedSDK windowscodecs xaudio2 xinput dwrite)
add_dependencies(Wildsong wild_shaders wild_assets)

# Export only the files on this target's dependency list. A stale shader
# left by a previous build must not end up in the portable distribution.
set(FILES "Wildsong.exe\ndxcompiler.dll\nshaders/hlsl6/imageVS.cso\nshaders/hlsl6/imagePS.cso\n")
foreach(runtime IN LISTS CSOS STAGED)
    file(RELATIVE_PATH rel "${GAME}" "${runtime}")
    string(APPEND FILES "${rel}\n")
endforeach()
file(WRITE "${GAME}/runtime-files.txt" "${FILES}")
