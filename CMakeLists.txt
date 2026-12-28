cmake_minimum_required(VERSION 3.23)

project(
    FluggegecheimenPanel
    VERSION 1.3.0
    DESCRIPTION "In-game settings panel for FluggegecheimenCore"
    LANGUAGES CXX RC
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # Keep the build machine's folders out of the DLL (std::source_location / __FILE__ in log messages)
    cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH _src_parent)
    cmake_path(NATIVE_PATH _src_parent _src_parent)
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/d1trimfile:${_src_parent}>")
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(COMMONLIB_SSE_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}/../CommonLibSSE-NG" CACHE PATH "CommonLibSSE-NG v4.39.3 with patches/CommonLibSSE-NG-4.39.3.patch")
set(FLUGGEGECHEIMEN_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../Fluggegecheimen" CACHE PATH "Core sources (optional): the tests then check that every core setting has a row with hints")
set(DEPLOY_DIR_SE "" CACHE PATH "Optional: SKSE/Plugins folder of a mod to copy the build to")
set(DEPLOY_DIR_AE "" CACHE PATH "Optional: SKSE/Plugins folder of a mod to copy the build to")

configure_file(cmake/Version.h.in "${CMAKE_CURRENT_BINARY_DIR}/include/Version.h" @ONLY)
configure_file(cmake/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/version.rc" @ONLY)

set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_XBYAK ON CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${COMMONLIB_SSE_FOLDER}" "${CMAKE_CURRENT_BINARY_DIR}/_deps/clib-build" EXCLUDE_FROM_ALL)
include("${COMMONLIB_SSE_FOLDER}/cmake/CommonLibSSE.cmake")

find_package(spdlog CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_commonlibsse_plugin(${PROJECT_NAME}
    NAME "${PROJECT_NAME}"
    AUTHOR "Alhimik"
    VERSION "${PROJECT_VERSION}"
    USE_ADDRESS_LIBRARY
    SOURCES
        src/Plugin.cpp
        src/Core.cpp
        src/InstallChoices.cpp
        src/Journal.cpp
        src/PanelConfig.cpp
        src/Remote.cpp
        src/Rows.cpp
        src/SpfBridge.cpp
        src/UI/Dx11ImGuiBackend.cpp
        src/UI/Input.cpp
        src/UI/MenuFramework.cpp
        src/UI/MenuPage.cpp
        src/UI/Panel.cpp
        src/UI/View.cpp
        "${CMAKE_CURRENT_BINARY_DIR}/version.rc"
)
target_include_directories(${PROJECT_NAME} PRIVATE include src "${CMAKE_CURRENT_BINARY_DIR}/include")
target_link_libraries(${PROJECT_NAME} PRIVATE spdlog::spdlog imgui::imgui nlohmann_json::nlohmann_json d3d11.lib dxgi.lib d3dcompiler.lib)
target_precompile_headers(${PROJECT_NAME} PRIVATE include/PCH.h)
target_compile_options(${PROJECT_NAME} PRIVATE /utf-8 /EHsc /permissive- /Zc:preprocessor /bigobj /W4 /wd4100 /wd4201 /wd4324)

set(_ini "${CMAKE_CURRENT_SOURCE_DIR}/Data/SKSE/Plugins/${PROJECT_NAME}.ini")
foreach(_dir "${DEPLOY_DIR_AE}" "${DEPLOY_DIR_SE}")
    get_filename_component(_mods "${_dir}/../../.." ABSOLUTE)
    if(_dir AND EXISTS "${_mods}")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${_dir}"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:${PROJECT_NAME}>" "${_dir}/${PROJECT_NAME}.dll"
            COMMAND "${CMAKE_COMMAND}" -DSRC=${_ini} -DDST=${_dir}/${PROJECT_NAME}.ini -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CopyIfMissing.cmake"
            COMMENT "Deploying ${PROJECT_NAME} to ${_dir}"
        )
    endif()
endforeach()

# Unit tests: texts of the rows, ini, journal, remote commands
add_executable(FluggegecheimenPanelTests tests/test_main.cpp src/InstallChoices.cpp src/Rows.cpp src/PanelConfig.cpp src/Journal.cpp src/Remote.cpp)
target_link_libraries(FluggegecheimenPanelTests PRIVATE nlohmann_json::nlohmann_json)
target_compile_definitions(FluggegecheimenPanelTests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(FluggegecheimenPanelTests PRIVATE include src)
target_compile_options(FluggegecheimenPanelTests PRIVATE /utf-8 /EHsc /permissive- /W4)
if(EXISTS "${FLUGGEGECHEIMEN_SOURCE_DIR}/src/Config/SettingsTable.cpp")
    target_sources(FluggegecheimenPanelTests PRIVATE "${FLUGGEGECHEIMEN_SOURCE_DIR}/src/Config/SettingsTable.cpp")
    target_include_directories(FluggegecheimenPanelTests PRIVATE "${FLUGGEGECHEIMEN_SOURCE_DIR}/src")
    target_compile_definitions(FluggegecheimenPanelTests PRIVATE FG_HAS_CORE_SOURCES=1)
endif()

# Draws every tab off-screen with a stand-in core and saves PNG files (no game needed)
add_executable(FluggegecheimenPanelPreview tests/preview.cpp src/Rows.cpp src/PanelConfig.cpp src/Journal.cpp src/UI/MenuPage.cpp src/UI/View.cpp src/UI/Dx11ImGuiBackend.cpp)
target_include_directories(FluggegecheimenPanelPreview PRIVATE include src "${CMAKE_CURRENT_BINARY_DIR}/include")
target_compile_options(FluggegecheimenPanelPreview PRIVATE /utf-8 /EHsc /permissive- /W4 /wd4100)
target_compile_definitions(FluggegecheimenPanelPreview PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(FluggegecheimenPanelPreview PRIVATE imgui::imgui d3d11.lib dxgi.lib d3dcompiler.lib windowscodecs.lib ole32.lib)
if(EXISTS "${FLUGGEGECHEIMEN_SOURCE_DIR}/src/Config/SettingsTable.cpp")
    target_sources(FluggegecheimenPanelPreview PRIVATE "${FLUGGEGECHEIMEN_SOURCE_DIR}/src/Config/SettingsTable.cpp")
    target_include_directories(FluggegecheimenPanelPreview PRIVATE "${FLUGGEGECHEIMEN_SOURCE_DIR}/src")
endif()
