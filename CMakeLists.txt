# macOS build of foo_nowbar (foobar2000 v2 for macOS).
# The Windows build is still done with foo_nowbar.vcxproj; this file is macOS-only.
cmake_minimum_required(VERSION 3.20)

project(foo_nowbar VERSION 1.0.0 LANGUAGES C CXX OBJCXX)

if(NOT APPLE)
    message(FATAL_ERROR "This CMakeLists.txt builds the macOS component only. Use foo_nowbar.vcxproj on Windows.")
endif()

set(FOOBAR2000_SDK_ROOT "" CACHE PATH "Folder containing the extracted foobar2000 SDK (pfc/, foobar2000/, libPPUI/)")
set(FOOBAR2000_SDK_LIBRARIES "" CACHE STRING "Semicolon-separated SDK static libraries (SDK, component_client, shared, pfc)")

if(NOT FOOBAR2000_SDK_ROOT OR NOT EXISTS "${FOOBAR2000_SDK_ROOT}/foobar2000/SDK/foobar2000.h")
    message(FATAL_ERROR "Set FOOBAR2000_SDK_ROOT to the extracted foobar2000 SDK (scripts/build_macos.sh does this for you).")
endif()
if(NOT FOOBAR2000_SDK_LIBRARIES)
    message(FATAL_ERROR "Set FOOBAR2000_SDK_LIBRARIES (scripts/build_macos.sh does this for you).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "Minimum macOS version")

# Shared, platform-neutral code from the Windows project + the macOS port.
add_library(foo_nowbar MODULE
    core/playback_state.cpp
    mac/component_mac.cpp
    mac/nowbar_settings.cpp
    mac/nowbar_model.cpp
    mac/nowbar_view.mm
)

target_compile_definitions(foo_nowbar PRIVATE NDEBUG=1)
target_include_directories(foo_nowbar PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${FOOBAR2000_SDK_ROOT}"
    "${FOOBAR2000_SDK_ROOT}/foobar2000"
)
set_source_files_properties(mac/nowbar_view.mm PROPERTIES COMPILE_FLAGS "-fobjc-arc")

find_library(COCOA_FRAMEWORK Cocoa REQUIRED)
target_link_libraries(foo_nowbar PRIVATE ${FOOBAR2000_SDK_LIBRARIES} "${COCOA_FRAMEWORK}")

set_target_properties(foo_nowbar PROPERTIES
    PREFIX ""
    SUFFIX ""
    OUTPUT_NAME "foo_nowbar"
    BUNDLE TRUE
    BUNDLE_EXTENSION component
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "foo_nowbar"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.jame25.foo-nowbar"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
)

# foobar2000 refuses unsigned code on Apple Silicon; ad-hoc sign the bundle.
add_custom_command(TARGET foo_nowbar POST_BUILD
    COMMAND codesign --force --sign - "$<TARGET_BUNDLE_DIR:foo_nowbar>"
    VERBATIM
)
