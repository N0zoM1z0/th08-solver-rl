cmake_minimum_required(VERSION 3.16)
project(th08_solver_rl LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# ---- Headless TH08: the Linux port of the source reconstruction, imported with
# th08-solver's headless session (third_party/th08/README.md). Gameplay and ANM
# code are the reconstructed production translation units; window, rendering,
# audio and input are replaced by deterministic headless adapters.
find_package(PkgConfig REQUIRED)
pkg_check_modules(TH08_SDL REQUIRED IMPORTED_TARGET sdl2 SDL2_image SDL2_ttf fontconfig)
find_package(Threads REQUIRED)
set(th08_native "${CMAKE_CURRENT_SOURCE_DIR}/third_party/th08")
set(th08_generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
add_executable(th08_headless_i18n tools/headless_i18n.cpp)
add_custom_command(OUTPUT "${th08_generated}/i18n.hpp"
  COMMAND ${CMAKE_COMMAND} -E make_directory "${th08_generated}"
  COMMAND th08_headless_i18n "${th08_native}/config/i18n.csv" "${th08_generated}/i18n.hpp"
  DEPENDS th08_headless_i18n "${th08_native}/config/i18n.csv" VERBATIM)
set(th08_game_units
  AnmManager AsciiManager AsciiManagerBossMarker AsciiManagerGauge
  AsciiManagerGuiMode AsciiManagerScale Background BulletManager EclDependencies
  EclExIns EclGlobals EclHelpers EclManager EclOperandsFloat EclOperandsInt EclRun
  EffectManager Ending EnemyManager EnemyManagerUpdate EnemyTimeline GameManager
  Global Gui ItemManager Midi MusicRoom Player PlayerBomb ReplayManager ResultScreen
  ScoreDat ScreenEffect SoundPlayer Spellcard Supervisor TextHelper TitleScreen main
  utils zwave pbg/Lzss pbg/PbgArchive pbg/PbgFile)
set(th08_game_files)
foreach(unit IN LISTS th08_game_units)
  list(APPEND th08_game_files "${th08_native}/src/${unit}.cpp")
endforeach()
add_library(th08_headless STATIC ${th08_game_files}
  "${th08_generated}/i18n.hpp"
  "${th08_native}/src/modern/linux/linux_compat.cpp"
  "${th08_native}/src/modern/linux/d3dx8_compat.cpp"
  "${th08_native}/src/modern/linux/render_audit.cpp"
  "${th08_native}/src/modern/headless/d3d_null.cpp"
  "${th08_native}/src/modern/headless/runtime.cpp"
  "${th08_native}/src/modern/headless/session.cpp"
  "${th08_native}/src/modern/headless/body_forecast.cpp"
  "${th08_native}/src/modern/headless/score_audit.cpp"
  "${th08_native}/src/modern/headless/replay_check.cpp")
target_compile_definitions(th08_headless PUBLIC TH08_MODERN_PORT TH08_MODERN_LINUX
  TH08_PORTABLE_NATIVE_LAYOUT TH08_HEADLESS WIN32_LEAN_AND_MEAN _FILE_OFFSET_BITS=64
  _TIME_BITS=64 TH08_HEADLESS_OPTIMIZATION=3 TH08_ENABLE_REPLAY_TRACE)
target_include_directories(th08_headless PUBLIC "${th08_native}/src"
  "${th08_native}/src/modern/linux/include" "${th08_generated}")
# Optimized native float32 as validated by th08-solver: no fast-math, no float
# contraction. The reconstructed units keep ZUN's intentional field overruns,
# which glibc fortify would abort on.
target_compile_options(th08_headless PRIVATE -O3 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0
  -fpermissive -fno-strict-aliasing -ffp-contract=off -Wno-write-strings -Wno-multichar
  -Wno-unknown-pragmas "-include${th08_native}/src/modern/linux/linux_compat.hpp")
target_link_libraries(th08_headless PUBLIC PkgConfig::TH08_SDL Threads::Threads dl)

# Project code that includes reconstructed game headers shares their compat
# prelude and keeps float contraction disabled.
function(th08_options target)
  target_compile_options(${target} PRIVATE -O3 -ffp-contract=off -Wall
    "-include${th08_native}/src/modern/linux/linux_compat.hpp")
  target_link_libraries(${target} PRIVATE th08_headless)
endfunction()

add_executable(th08_smoke env/smoke.cpp)
th08_options(th08_smoke)

add_executable(th08_worker env/worker.cpp env/obs.cpp env/policy.cpp)
th08_options(th08_worker)
# The policy forward pass does not touch game state: let it use the host's vector units.
set_source_files_properties(env/policy.cpp PROPERTIES COMPILE_OPTIONS "-march=native")

add_executable(th08_play env/play.cpp env/obs.cpp env/policy.cpp)
th08_options(th08_play)

add_executable(th08_extract env/extract.cpp env/obs.cpp)
th08_options(th08_extract)
