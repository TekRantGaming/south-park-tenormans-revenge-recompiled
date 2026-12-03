# South Park: Tenorman's Revenge: the game, recompiled from the Xbox Live
# Arcade executable (0.0.0.1) by the ReXGlue SDK v0.12. The launcher is a separate
# project (../launcher) that installs the player's files and starts this program.

cmake_minimum_required(VERSION 3.25)
project(south_park_tr VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(rexglue 0.12.0 REQUIRED CONFIG)
rexglue_project(south_park_tr OUTPUT_DIR generated/default)

# Hooks and host code. OBJECT, never STATIC: an archive drops the strong hook
# symbols because the generated code already defines the weak ones.
set(SPTR_HOST_SOURCES
    src/settings.cpp
    src/paths.cpp
    src/hooks_input.cpp
    src/hooks_frame.cpp
    src/hotkeys.cpp
    src/achievements_export.cpp
    src/launcher_link.cpp
    src/shader_prepare.cpp
    src/addons.cpp
    src/achievement_chime.cpp
    src/recomp_achievements.cpp
)
add_library(south_park_tr_common OBJECT ${SPTR_HOST_SOURCES})
rexglue_setup_host_library(south_park_tr_common)
# Recomp Achievements (recomp_achievements.cpp), when its SDK is there: git submodule third_party/rl-achievements.
set(_rl_ach "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/rl-achievements/sdk")
if(EXISTS "${_rl_ach}/CMakeLists.txt")
  enable_language(C)
  add_subdirectory("${_rl_ach}" rl_achievements EXCLUDE_FROM_ALL)
  target_link_libraries(south_park_tr_common PRIVATE rl_achievements)
  target_compile_definitions(south_park_tr_common PRIVATE SPTR_RECOMP_ACHIEVEMENTS=1)
else()
  target_compile_definitions(south_park_tr_common PRIVATE SPTR_RECOMP_ACHIEVEMENTS=0)
endif()
# SDL3 is the SDK's own (SDL3.dll / libSDL3.so ship with it): the achievement chime's sound on Linux, and hiding the
# window of the shader warm-up (shader_prepare.cpp).
if(TARGET SDL3::SDL3-shared)
  target_link_libraries(south_park_tr_common PRIVATE SDL3::SDL3-shared)
elseif(TARGET SDL3::SDL3)
  target_link_libraries(south_park_tr_common PRIVATE SDL3::SDL3)
else()
  message(FATAL_ERROR "The SDK's SDL3 target is missing")
endif()
target_compile_definitions(south_park_tr_common PRIVATE SPTR_VERSION="${PROJECT_VERSION}"
  SPTR_DEV_AIDS=$<CONFIG:RelWithDebInfo>)  # test aids (SPTR_DEV_INPUT, SPTR_DUMP_IMAGE) in test builds only

if(WIN32)
  add_executable(south_park_tr WIN32 src/main.cpp src/game.rc)
else()
  add_executable(south_park_tr src/main.cpp)
  # Libraries shipped beside the program (AppImage, tarball, RecompLauncher's unpacked folder).
  set_target_properties(south_park_tr PROPERTIES BUILD_RPATH "$ORIGIN;$ORIGIN/lib" INSTALL_RPATH "$ORIGIN;$ORIGIN/lib")
endif()
# south_park_tr_game: the launcher is south_park_tr (launcher/CMakeLists.txt), the name players start.
set_target_properties(south_park_tr PROPERTIES OUTPUT_NAME south_park_tr_game)
rexglue_setup_target(south_park_tr)
# The title uses Win32 SEH (generate_exception_handlers): the recompiled code needs <excpt.h> (src/seh_prelude.h).
if(WIN32 AND TARGET south_park_tr_recompiled)  # made by rexglue_setup_target
  target_compile_options(south_park_tr_recompiled PRIVATE "SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/src/seh_prelude.h\"")
endif()
target_link_libraries(south_park_tr PRIVATE south_park_tr_common)
target_compile_definitions(south_park_tr PRIVATE SPTR_VERSION="${PROJECT_VERSION}" SPTR_DEV_AIDS=$<CONFIG:RelWithDebInfo>)
string(REPLACE "." "," _sptr_commas "${PROJECT_VERSION}")
if(WIN32)
  set_source_files_properties(src/game.rc PROPERTIES COMPILE_DEFINITIONS "SPTR_VERSION_COMMAS=${_sptr_commas},0")
  # Built like ordinary release software, as antivirus scanners expect (NOTES.md, Antivirus): a PE checksum, a
  # CodeView record naming the PDB (not shipped) and shadow stack compatible. No /guard:cf here: it would check
  # every indirect call of the recompiled code.
  target_link_options(south_park_tr PRIVATE "LINKER:/RELEASE" "LINKER:/DEBUG" "LINKER:/PDBALTPATH:%_PDB%"
                      "LINKER:/CETCOMPAT")
endif()
