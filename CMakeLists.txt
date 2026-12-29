cmake_minimum_required(VERSION 3.25)
set(GAMES_BASE_VERSION "0.2.0")
set(GAMES_RELEASE_VERSION "$ENV{GAMES_RELEASE_VERSION}" CACHE STRING "Release version from the tested publication workflow")
if(GAMES_RELEASE_VERSION STREQUAL "")
  set(GAMES_RELEASE_VERSION "${GAMES_BASE_VERSION}")
endif()
if(NOT GAMES_RELEASE_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
  message(FATAL_ERROR "GAMES_RELEASE_VERSION must be a numeric major.minor.patch")
endif()
project(PocketLibrary VERSION ${GAMES_RELEASE_VERSION} LANGUAGES C CXX)
# Every program in one folder on Windows (GUI.Forms is one module and ships no DLL; any
# other DLL a build makes is found beside the programs).
if(WIN32)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
endif()
set(GAMES_RUNTIME_ASSET_DIR "" CACHE PATH "Complete verified portable runtime assets")
option(GAMES_BUILD_APPLICATION "Build the complete graphical library and UI tests" ON)
# The capsule title loads Barlow Condensed through GUI.Forms' app-font API (claude/app-fonts,
# 2558e326c); turn it off only to build against a GUI.Forms without that API.
option(GAMES_GUI_FORMS_APP_FONTS "Load the capsule title's face through GUI.Forms' app-font API" ON)
enable_testing()
add_executable(dogfood_tests tests/dogfood_tests.cpp src/dogfood.cpp)
target_include_directories(dogfood_tests PRIVATE src)
target_compile_features(dogfood_tests PRIVATE cxx_std_20)
add_test(NAME dogfood COMMAND dogfood_tests)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()
# GUI.Forms comes prebuilt: devkit.toml pins it (major and floors), the devkit
# harness (harness.lock, checked out at .devkit/) resolves the pin to one green
# build and unpacks its SDK at .sdk/gui-forms-sdk, and nothing of GUI.Forms is
# compiled here. The harness's DevkitBuildGuard.cmake puts that SDK first on the
# package path, compiles through ccache with the environment the SDK was built
# in, and stops a configure or build that would compile GUI.Forms from source or
# miss the SDK, saying why; -DGUI_FORMS_DEVKIT_ALLOW_FULL_BUILD=ON builds anyway.
# The portable core (GAMES_BUILD_APPLICATION=OFF) needs none of it.
if(GAMES_BUILD_APPLICATION)
  set(GUI_FORMS_DEVKIT_HARNESS_ROOT "" CACHE PATH
      "The devkit's harness directory, holding harness/cmake/DevkitBuildGuard.cmake")
  if(NOT GUI_FORMS_DEVKIT_HARNESS_ROOT)
    foreach(candidate IN ITEMS "${CMAKE_CURRENT_SOURCE_DIR}/.devkit/harness"
                               "${CMAKE_CURRENT_SOURCE_DIR}/../gui_forms_devkit/harness")
      if(EXISTS "${candidate}/harness/cmake/DevkitBuildGuard.cmake")
        set(GUI_FORMS_DEVKIT_HARNESS_ROOT "${candidate}" CACHE PATH
            "The devkit's harness directory, holding harness/cmake/DevkitBuildGuard.cmake" FORCE)
        break()
      endif()
    endforeach()
  endif()
  if(NOT EXISTS "${GUI_FORMS_DEVKIT_HARNESS_ROOT}/harness/cmake/DevkitBuildGuard.cmake")
    message(FATAL_ERROR "No devkit harness: check gui_forms_devkit out at .devkit/ at the commit harness.lock "
                        "pins, or set GUI_FORMS_DEVKIT_HARNESS_ROOT to a gui_forms_devkit's harness/ (docs/BUILDING.md)")
  endif()
  # Windows builds on STXlib's own runtime, as the SDK was built: GUI.Forms'
  # cmake/llvm-windows-msvc.cmake with GUI_FORMS_MSVC_RUNTIME=OWN and its three
  # locations (.github/actions/windows-own-runtime's cmake-options). Without OWN
  # every executable fails on duplicate std::exception symbols; stop here instead.
  if(CMAKE_CXX_COMPILER_TARGET MATCHES "windows-msvc" AND NOT GUI_FORMS_MSVC_RUNTIME STREQUAL "OWN")
    message(FATAL_ERROR "Pocket Library builds for ${CMAKE_CXX_COMPILER_TARGET} on STXlib's own runtime, as the "
                        "SDK was built: configure with -DGUI_FORMS_MSVC_RUNTIME=OWN and GUI_FORMS_OWN_RUNTIME_SOURCE, "
                        "GUI_FORMS_OWN_RUNTIME_PREFIX and GUI_FORMS_LIBCXX_PREFIX (GUI.Forms' tools/own_runtime.py "
                        "and tools/toolkit_configure.py toolchain)")
  endif()
  # The pin's version floor is what find_package's version means; the major bounds it.
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/devkit.toml" games_devkit_pin)
  if(NOT games_devkit_pin MATCHES "minimum = \"([0-9]+\\.[0-9]+\\.[0-9]+)\"")
    message(FATAL_ERROR "devkit.toml names no [gui_forms] minimum")
  endif()
  set(GAMES_GUI_FORMS_MINIMUM "${CMAKE_MATCH_1}")
  set(GUI_FORMS_DEVKIT_WORKSPACE "${CMAKE_CURRENT_SOURCE_DIR}" CACHE PATH
      "The workspace root: it holds .sdk/gui-forms-sdk, .ccache and .ci")
  include("${GUI_FORMS_DEVKIT_HARNESS_ROOT}/harness/cmake/DevkitBuildGuard.cmake")
  gui_forms_devkit_use_sdk()
  gui_forms_devkit_cache_launcher()
  # Keep the SDK's headers ahead of any other GUI.Forms on the system.
  set(CMAKE_NO_SYSTEM_FROM_IMPORTED ON)
  # The SDK carries the text masks (GUI.Forms' CI builds them into every SDK)
  # and finds STXlib beside itself (find_dependency(stxlib)), whose glyph engine
  # (stxlib::algorithms) the page compositor sets type with. The loop transport
  # is optional: an SDK built before GUI.Forms published every component lacks
  # it, and src/pcm_player.* uses it only when the SDK defines
  # GUI_FORMS_AUDIO_LOOP_TRANSPORT.
  find_package(GUIForms ${GAMES_GUI_FORMS_MINIMUM} CONFIG REQUIRED
    COMPONENTS Application Audio TextMasks OPTIONAL_COMPONENTS AudioLoopTransport)
endif()
# GUI.Forms on Linux builds against LLVM's libc++ 23 and libc++abi (cp33; owner, 2026-11-15),
# and an application that links it must use the same C++ library: the harness's
# harness/cmake/llvm.cmake passes -stdlib=libc++. A tree that would compile against
# libstdc++ is refused here rather than at the first link or library difference. A shipped
# program also has no native library dependency (owner, 2026-11-15): the toolchain links
# libc++, libc++abi and libunwind statically, and a tree whose link line would take them
# shared is refused too. tools/package_linux.py checks the result with readelf and ldd.
if(GAMES_BUILD_APPLICATION AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  include(CheckCXXSourceCompiles)
  check_cxx_source_compiles([=[
#include <version>
#if !defined(_LIBCPP_VERSION) || _LIBCPP_VERSION < 230000 || _LIBCPP_VERSION >= 240000
#error "not libc++ 23"
#endif
int main() { return 0; }
]=] GAMES_LINUX_LIBCXX_22)
  # The harness's toolchain file reports a static libc++, libc++abi and libunwind
  # (BOOKS_LLVM_RUNTIME, the runtime the SDK's build publishes) as
  # HARNESS_STATIC_CXX_RUNTIME; GUI.Forms' own toolchain file as GUI_FORMS_STATIC_CXX_RUNTIME.
  if(NOT HARNESS_STATIC_CXX_RUNTIME AND NOT GUI_FORMS_STATIC_CXX_RUNTIME)
    message(FATAL_ERROR "Pocket Library on Linux links libc++, libc++abi and libunwind statically: configure "
                        "with the devkit harness's harness/cmake/llvm.cmake and BOOKS_LLVM_RUNTIME naming the "
                        "static Linux runtime (resolve_gui_forms.py fetch, then restore_local.py runtime)")
  endif()
  if(NOT GAMES_LINUX_LIBCXX_22)
    # Not cached as a failure: the next configure checks again.
    unset(GAMES_LINUX_LIBCXX_22 CACHE)
    message(FATAL_ERROR "Pocket Library on Linux builds against libc++ 23 and libc++abi, as GUI.Forms does: "
                        "configure with the devkit harness's harness/cmake/llvm.cmake and the pinned LLVM 23.1.7")
  endif()
endif()
add_library(game_paths src/runtime_paths.cpp src/game_data.cpp)
target_include_directories(game_paths PUBLIC src)
# The masters (src/suite_settings.*), without pixels.
add_library(game_rules src/suite_settings.cpp)
target_include_directories(game_rules PUBLIC src)
target_link_libraries(game_rules PUBLIC game_paths)
find_package(Threads REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
# The library's module (books/<id>/GAME.json) and the shared engines it declares
# (shared/<id>/ENGINE.json), discovered and checked by tools/game_catalog.py.
set(GAMES_EXTRA_GAME_DIRS "" CACHE STRING "Additional module folders to test before copying into books/")
file(GLOB module_manifests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/books/*/GAME.json"
  "${CMAKE_CURRENT_SOURCE_DIR}/shared/*/ENGINE.json")
set(catalog_arguments)
foreach(directory IN LISTS GAMES_EXTRA_GAME_DIRS)
  list(APPEND catalog_arguments --extra "${directory}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${directory}/GAME.json")
endforeach()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${module_manifests} "${CMAKE_CURRENT_SOURCE_DIR}/tools/game_catalog.py")
set(GAMES_CATALOG_DIR "${CMAKE_CURRENT_BINARY_DIR}/catalog")
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/game_catalog.py"
  --root "${CMAKE_CURRENT_SOURCE_DIR}" --generate "${GAMES_CATALOG_DIR}" ${catalog_arguments}
  RESULT_VARIABLE catalog_result OUTPUT_VARIABLE catalog_output ERROR_VARIABLE catalog_error)
if(NOT catalog_result EQUAL 0)
  message(FATAL_ERROR "Module catalog: ${catalog_error}")
endif()
include_directories("${GAMES_CATALOG_DIR}")
include("${GAMES_CATALOG_DIR}/game_modules.cmake")
if(GAMES_BUILD_APPLICATION)
  include(cmake/Application.cmake)
endif()

# Keep assertions active in every registered test.
get_property(all_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(test_target IN LISTS all_targets)
  if(test_target MATCHES "_tests$")
    if(MSVC)
      target_compile_options(${test_target} PRIVATE /UNDEBUG)
    else()
      target_compile_options(${test_target} PRIVATE -UNDEBUG)
    endif()
  endif()
endforeach()
# The build guard runs once every target exists, and again before every build.
if(GAMES_BUILD_APPLICATION)
  gui_forms_devkit_build_guard()
endif()
