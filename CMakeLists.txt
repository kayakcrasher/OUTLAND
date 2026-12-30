cmake_minimum_required(VERSION 3.20)

project(
    Outland
    VERSION 0.4.6
    DESCRIPTION "Offline 3D open-world combat sandbox"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# A compiler cache, when the machine has one: rebuilding after a branch switch, a revert or a
# clean build reuses what was compiled before (OUTLAND_CCACHE=OFF to build without it).
option(OUTLAND_CCACHE "Use ccache when it is installed" ON)
if(OUTLAND_CCACHE AND NOT CMAKE_CXX_COMPILER_LAUNCHER)
    find_program(OUTLAND_CCACHE_PROGRAM ccache)
    if(OUTLAND_CCACHE_PROGRAM)
        set(CMAKE_C_COMPILER_LAUNCHER "${OUTLAND_CCACHE_PROGRAM}")
        set(CMAKE_CXX_COMPILER_LAUNCHER "${OUTLAND_CCACHE_PROGRAM}")
    endif()
endif()

option(
    OUTLAND_BUILD_TESTS
    "Build OUTLAND automated tests"
    ON
)

option(
    OUTLAND_DEV_TOOLS
    "Build OUTLAND internal development and Creator tools"
    OFF
)

# Cross builds (and Windows, which has no pkg-config raylib) must never discover the host's
# raylib through pkg-config: they build the pinned raylib 6 release themselves.
if(ANDROID OR EMSCRIPTEN OR WIN32)
    if(CMAKE_VERSION VERSION_LESS 3.25)
        message(FATAL_ERROR "Android/Web/Windows raylib 6 builds require CMake 3.25 or newer.")
    endif()
    # Tests run on the desktop only. DEV tools (the map builder) are allowed on Windows alone, for
    # the separate "OUTLAND Dev" download (tools/build_windows.sh --dev); phones and the web never get them.
    if(OUTLAND_BUILD_TESTS OR (OUTLAND_DEV_TOOLS AND NOT WIN32))
        message(FATAL_ERROR "Platform releases require OUTLAND_BUILD_TESTS=OFF (and OUTLAND_DEV_TOOLS=OFF except the Windows Dev build); run shared tests on desktop.")
    endif()
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    if(ANDROID)
        set(PLATFORM Android CACHE STRING "" FORCE)
        set(OPENGL_VERSION "ES 3.0" CACHE STRING "" FORCE)
    elseif(WIN32)
        set(PLATFORM Desktop CACHE STRING "" FORCE)
        set(OPENGL_VERSION "3.3" CACHE STRING "" FORCE)
    else()
        set(PLATFORM Web CACHE STRING "" FORCE)
        set(OPENGL_VERSION "ES 3.0" CACHE STRING "" FORCE)
    endif()
    # Immutable upstream raylib 6.0 release; FETCHCONTENT_SOURCE_DIR_RAYLIB
    # can point at an existing checkout for offline builds.
    FetchContent_Declare(raylib
        URL https://codeload.github.com/raysan5/raylib/tar.gz/dbc56a87da87d973a9c5baa4e7438a9d20121d28
        URL_HASH SHA256=81b06ce7c19cf3b634b0271c23c361ba6ad8bf45fb8b036abbfeb4260ec1e126)
    FetchContent_MakeAvailable(raylib)
    if(EMSCRIPTEN)
        # raylib exports only ccall in a transitive link option. Emscripten uses
        # the last export list, so that option would discard our PLAY entrypoint.
        get_target_property(raylib_web_link_options raylib INTERFACE_LINK_OPTIONS)
        list(FILTER raylib_web_link_options EXCLUDE REGEX "^-sEXPORTED_RUNTIME_METHODS=")
        set_property(TARGET raylib PROPERTY INTERFACE_LINK_OPTIONS "${raylib_web_link_options}")
    endif()
    if(ANDROID)
        # raylib's default Android link set only includes GLESv2, even when ES3 is selected.
        target_link_libraries(raylib PRIVATE GLESv3)
    endif()
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    if(ANDROID OR EMSCRIPTEN)
        execute_process(COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/patch_raylib_platform.py" "${raylib_SOURCE_DIR}" "${PLATFORM}" COMMAND_ERROR_IS_FATAL ANY)
    endif()
    set(RAYLIB_LIBRARIES raylib)
    set(RAYLIB_INCLUDE_DIRS "${raylib_SOURCE_DIR}/src")
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(RAYLIB REQUIRED raylib>=6.0)
endif()

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_custom_command(
        OUTPUT "${PROJECT_SOURCE_DIR}/assets/verda/starter/manifest.json"
               "${PROJECT_SOURCE_DIR}/assets/audio/environment/verda_wind.wav"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_verda_kit.py"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_verda_audio.py"
        DEPENDS tools/generate_verda_kit.py tools/verda_preview.html tools/generate_verda_audio.py
        COMMENT "Generating original Verda environment assets and audio"
        VERBATIM
    )
    add_custom_target(verda_assets DEPENDS
        "${PROJECT_SOURCE_DIR}/assets/verda/starter/manifest.json"
        "${PROJECT_SOURCE_DIR}/assets/audio/environment/verda_wind.wav"
    )
elseif(NOT EXISTS "${PROJECT_SOURCE_DIR}/assets/audio/environment/verda_wind.wav")
    message(FATAL_ERROR "Install Python 3 to generate Verda assets (Termux: pkg install python).")
endif()

# ============================================================
# CORE
# ============================================================

add_library(
    outland_core
    STATIC

    src/engine/core/Game.cpp
    src/engine/core/GameTime.cpp

    src/game/player/Player.cpp
    src/game/combat/Health.cpp

    src/world/World.cpp
)

target_include_directories(
    outland_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_options(
    outland_core
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

# ============================================================
# RENDERER
# ============================================================

add_library(
    outland_render
    STATIC

    src/game/vehicles/VehicleRegistry.cpp
    src/game/vehicles/VehicleSystem.cpp
    src/game/vehicles/VehicleSave.cpp
    src/game/vehicles/VehicleRenderer.cpp
    src/game/vehicles/VehicleAudio.cpp
    src/game/vehicles/EngineSynth.cpp
    src/game/player/PlayerStats.cpp
    src/platform/Runtime.cpp
    src/platform/Log.cpp
    src/input/Prompts.cpp
    src/platform/Haptics.cpp
    src/assets/ModelCache.cpp
    src/engine/render/Renderer.cpp
    src/engine/render/GeometryRecorder.cpp
    src/engine/render/WorldShading.cpp
    src/engine/render/StaticWorld.cpp
    src/engine/audio/EnvironmentAudio.cpp
    src/engine/audio/GunAudio.cpp
    src/game/combat/CombatWorld.cpp
    src/game/combat/WeaponSystem.cpp
    src/game/combat/CombatFeedback.cpp
    src/game/combat/Grenades.cpp
    src/game/combat/Sights.cpp
    src/game/build/PlayerBuilds.cpp
    src/game/build/BuildMode.cpp
    src/game/hud/Instruments.cpp
    src/game/combat/CombatRenderer.cpp
    src/game/inventory/ItemRegistry.cpp
    src/game/inventory/Inventory.cpp
    src/game/inventory/LootWorld.cpp
    src/game/inventory/LootSave.cpp
    src/game/inventory/LootSession.cpp
    src/game/inventory/LootUI.cpp
    src/game/economy/Economy.cpp
    src/game/economy/Penthouse.cpp
    src/game/ModeSession.cpp
    src/game/PlayUI.cpp
    src/game/MapScreen.cpp
    src/game/Settings.cpp
    src/game/TouchLayoutEditor.cpp
    src/game/PauseMenu.cpp
    src/game/feel/Haptics.cpp
    src/game/transit/BusLine.cpp
    src/game/transit/Levita.cpp
    src/world/VerdaRegion.cpp
    src/world/Zones.cpp
    src/game/HomeScreen.cpp
    src/game/GameMode.cpp
    src/world/foliage/FoliageSystem.cpp
    src/characters/CharacterRegistry.cpp
    src/characters/CharacterRenderer.cpp
    src/characters/NpcSystem.cpp
    src/characters/NpcBehavior.cpp
    src/game/life/LifeTypes.cpp
    src/game/life/LifePopulation.cpp
    src/game/life/WalkingMan.cpp
    src/game/life/Roadhouse.cpp
    src/game/life/Verdans.cpp
    src/game/ranch/Ranches.cpp
    src/game/freight/Freight.cpp
    src/game/freight/Trucking.cpp
    src/game/towing/Towing.cpp
    src/game/aquarium/Aquarium.cpp
    src/game/pizza/Picolando.cpp
    src/game/campaign/Campaign.cpp
    src/game/campaign/ArrivalUI.cpp
    src/game/campaign/LongRoad.cpp
    src/game/campaign/Chapters.cpp
    src/game/campaign/Life.cpp
    src/game/royale/SupplyDrops.cpp
    src/game/royale/Medals.cpp
    src/game/royale/Progression.cpp
    src/game/radio/Radio.cpp
    src/game/radio/RadioAudio.cpp
    src/game/life/LifeSimulation.cpp
    src/game/life/LifeTraffic.cpp
    src/game/law/Justice.cpp
    src/game/law/PrisonYard.cpp
    src/game/law/Contraband.cpp
    src/game/culture/Esperanto.cpp
    src/game/culture/Faith.cpp
    src/game/culture/Gossip.cpp
    src/game/racing/StreetRace.cpp
    src/game/campaign/Phone.cpp
    src/game/culture/Signage.cpp
    src/game/culture/SignRenderer.cpp
    src/game/sound/SoundBus.cpp
    src/game/ai/CombatBot.cpp
    src/game/ai/BattleRoyaleBots.cpp
    src/game/ai/BotDrivers.cpp
    src/game/mafia/Mafio.cpp
    src/game/mafia/Territory.cpp
    src/game/mafia/Endgame.cpp
    src/game/sports/League.cpp
    src/game/sports/BallGame.cpp
    src/game/sports/GameSim.cpp
    src/game/fishing/Fishing.cpp
    src/game/boats/Boat.cpp
    src/game/mafia/GangLogos.cpp
    src/game/career/Career.cpp
    src/game/career/Callouts.cpp
    src/game/career/RoutineCalls.cpp
    src/game/street/StreetEvents.cpp
    src/game/career/Crew.cpp
    src/game/career/Backup.cpp
    src/game/career/TrainingCamp.cpp
    src/game/career/CampRenderer.cpp
    src/game/services/EmergencyServices.cpp
    src/game/services/HighwayPatrol.cpp
    src/game/interiors/Furnishing.cpp
    src/game/wardrobe/Wardrobe.cpp
    src/game/wardrobe/StoreUI.cpp
    src/game/autos/Autos.cpp
    src/game/autos/AutoMenu.cpp
    src/game/economy/Homes.cpp
    src/game/mafia/MafioRenderer.cpp
    src/game/casino/Poker.cpp
    src/game/casino/PokerTable.cpp
    src/game/ZoneWall.cpp
    src/game/aircraft/HelicopterDrop.cpp
    src/game/aircraft/DropRenderer.cpp
    src/characters/AnimationController.cpp
    src/characters/SkeletalGait.cpp
    src/world/physics/WorldCollision.cpp
    src/world/physics/MeshCollision.cpp
    src/world/navigation/NavGrid.cpp
    src/world/roads/RoadGraph.cpp
    src/world/roads/HighwayNetwork.cpp
    src/world/roads/Joins.cpp
    src/world/roads/Signals.cpp
    src/engine/render/HighwayRender.cpp
    src/engine/render/SignalRender.cpp
    src/net/LanSocket.cpp
    src/net/LanProtocol.cpp
    src/net/LanSession.cpp
    src/game/LanScreen.cpp
    src/game/lan/LanPlay.cpp
    src/game/lan/SquadRevive.cpp
    src/world/sky/DayNight.cpp
    src/world/night/Lights.cpp
    src/engine/render/NightLight.cpp
    src/world/street_furniture/Furniture.cpp
    src/world/assets/VerdanArchitecture.cpp
    src/world/assets/VerdanProps.cpp
    src/world/terrain/TerrainHeight.cpp
    src/world/Highways.cpp
    src/world/MountainRoad.cpp
    src/world/SovagejoCounty.cpp
    src/world/Backroads.cpp
    src/world/MotorTrade.cpp
    src/world/terrain/TerrainChunk.cpp
    src/world/terrain/Dig.cpp
    src/world/terrain/TerrainWorld.cpp
    src/world/terrain/OpenSea.cpp

    src/creator/CreatorMapIO.cpp
    src/input/InputSystem.cpp
    src/input/Gamepad.cpp
    src/input/TouchCustom.cpp
    src/input/Bindings.cpp
        src/input/PointerEvents.cpp
    src/input/NativeTouch.cpp
    src/input/TouchHUD.cpp
)

# For quicker iteration while developing (never for a release): Renderer.cpp holds the whole game
# loop in one function, and the optimizer takes about 3 minutes over it at -O2 (about 1.5 at -O1,
# 20 s at -O0). docs/architecture/renderer-map.md has the measurements and the plan to split it.
option(OUTLAND_QUICK_RENDERER "Compile Renderer.cpp at -O1 for faster development builds" OFF)
if(OUTLAND_QUICK_RENDERER AND NOT MSVC)
    set_source_files_properties(src/engine/render/Renderer.cpp PROPERTIES COMPILE_OPTIONS "-O1")
endif()

if(Python3_Interpreter_FOUND)
    file(GLOB_RECURSE OUTLAND_VEHICLE_MODELS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/verda/vehicles/ggbot/*.glb")
    add_custom_command(OUTPUT "${PROJECT_SOURCE_DIR}/include/outland/creator/VehicleAssetCatalog.hpp"
        "${PROJECT_SOURCE_DIR}/assets/verda/vehicles/vehicle_manifest.tsv"
        "${PROJECT_SOURCE_DIR}/assets/verda/vehicles/runtime/hatchback_body.glb"
        "${PROJECT_SOURCE_DIR}/assets/verda/vehicles/runtime/hatchback_wheel.glb"
        "${PROJECT_SOURCE_DIR}/assets/verda/vehicles/runtime/hatchback_preview.glb"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/prepare_vehicle_assets.py"
        DEPENDS tools/prepare_vehicle_assets.py tools/generate_hatchback_model.py tools/generate_truck_model.py ${OUTLAND_VEHICLE_MODELS}
        VERBATIM)
    add_custom_target(outland_vehicle_catalog DEPENDS "${PROJECT_SOURCE_DIR}/include/outland/creator/VehicleAssetCatalog.hpp")
    add_dependencies(outland_render outland_vehicle_catalog)
    file(GLOB_RECURSE OUTLAND_URBAN_MODELS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/verda/urban/*.glb")
    add_custom_command(OUTPUT "${PROJECT_SOURCE_DIR}/include/outland/creator/UrbanAssetCatalog.hpp"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_urban_catalog.py"
        DEPENDS tools/generate_urban_catalog.py tools/gltf_import.py ${OUTLAND_URBAN_MODELS}
        VERBATIM)
    add_custom_target(outland_urban_catalog DEPENDS "${PROJECT_SOURCE_DIR}/include/outland/creator/UrbanAssetCatalog.hpp")
    add_dependencies(outland_render outland_urban_catalog)
    file(GLOB OUTLAND_SURVIVAL_MODELS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/verda/survival/runtime/*.glb")
    add_custom_command(OUTPUT "${PROJECT_SOURCE_DIR}/include/outland/creator/SurvivalAssetCatalog.hpp"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_survival_catalog.py"
        DEPENDS tools/generate_survival_catalog.py tools/gltf_import.py assets/verda/survival/runtime_manifest.json ${OUTLAND_SURVIVAL_MODELS} VERBATIM)
    add_custom_target(outland_survival_catalog DEPENDS "${PROJECT_SOURCE_DIR}/include/outland/creator/SurvivalAssetCatalog.hpp")
    add_dependencies(outland_render outland_survival_catalog)
    file(GLOB OUTLAND_INTERIOR_MODELS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/verda/interiors/props/*.glb")
    add_custom_command(OUTPUT "${PROJECT_SOURCE_DIR}/include/outland/creator/EconomyAssetCatalog.hpp"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_interior_catalog.py"
        DEPENDS tools/generate_interior_catalog.py tools/gltf_import.py
            assets/verda/survival/gameplay/items.tsv ${OUTLAND_INTERIOR_MODELS} VERBATIM)
    add_custom_target(outland_interior_catalog DEPENDS "${PROJECT_SOURCE_DIR}/include/outland/creator/EconomyAssetCatalog.hpp")
    add_dependencies(outland_render outland_interior_catalog)
    file(GLOB OUTLAND_STARTER_MODELS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/verda/starter/*.obj")
    add_custom_command(OUTPUT "${PROJECT_SOURCE_DIR}/include/outland/creator/StarterAssetCatalog.hpp"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_starter_catalog.py"
        DEPENDS tools/generate_starter_catalog.py ${OUTLAND_STARTER_MODELS} VERBATIM)
    add_custom_target(outland_starter_catalog DEPENDS "${PROJECT_SOURCE_DIR}/include/outland/creator/StarterAssetCatalog.hpp")
    add_dependencies(outland_render outland_starter_catalog)
    file(GLOB_RECURSE OUTLAND_CHARACTER_MODELS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/verda/characters/*.glb")
    add_custom_command(OUTPUT "${PROJECT_SOURCE_DIR}/include/outland/creator/CharacterAssetCatalog.hpp"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_character_catalog.py"
        DEPENDS tools/generate_character_catalog.py tools/gltf_import.py tools/character_manifest.py
            assets/verda/characters/character_manifest.tsv ${OUTLAND_CHARACTER_MODELS}
        VERBATIM)
    add_custom_target(outland_character_catalog DEPENDS "${PROJECT_SOURCE_DIR}/include/outland/creator/CharacterAssetCatalog.hpp")
    add_dependencies(outland_render outland_character_catalog)
    add_custom_command(OUTPUT "${PROJECT_SOURCE_DIR}/include/outland/characters/AnimationAssetCatalog.hpp"
        "${PROJECT_SOURCE_DIR}/docs/character-rig-compatibility.json" "${PROJECT_SOURCE_DIR}/docs/character-rig-compatibility.md"
        COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/audit_character_rigs.py"
        DEPENDS tools/audit_character_rigs.py tools/character_manifest.py tools/gltf_import.py
            assets/verda/characters/character_manifest.tsv ${OUTLAND_CHARACTER_MODELS}
        VERBATIM)
    add_custom_target(outland_character_rigs DEPENDS "${PROJECT_SOURCE_DIR}/include/outland/characters/AnimationAssetCatalog.hpp")
    add_dependencies(outland_render outland_character_rigs)
endif()

if(OUTLAND_DEV_TOOLS)
    target_sources(
        outland_render
        PRIVATE
            src/dev/DevLab.cpp
            src/creator/CreatorController.cpp
            src/creator/CreatorSession.cpp
            src/creator/CreatorTouchUI.cpp
            src/creator/MapEdits.cpp
    )

    target_compile_definitions(
        outland_render
        PUBLIC
            OUTLAND_DEV_TOOLS=1
    )

    target_compile_definitions(
        outland_core
        PUBLIC
            OUTLAND_DEV_TOOLS=1
    )

    # Generates maps/verda_world.map from the default towns and the Creator catalog.
    add_executable(outland_build_world src/dev/BuildVerdaWorld.cpp src/dev/VerdaWorldKit.cpp)
    target_link_libraries(outland_build_world PRIVATE outland_render)
    target_compile_options(outland_build_world PRIVATE -Wall -Wextra -Wpedantic)

    message(
        STATUS
        "OUTLAND DEV tools enabled"
    )
endif()

target_include_directories(
    outland_render
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
        ${RAYLIB_INCLUDE_DIRS}
)

target_link_directories(
    outland_render
    PUBLIC
        ${RAYLIB_LIBRARY_DIRS}
)

target_link_libraries(
    outland_render
    PUBLIC
        outland_core

    PRIVATE
        ${RAYLIB_LIBRARIES}
        ${CMAKE_DL_LIBS}
)

target_compile_options(
    outland_render
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        ${RAYLIB_CFLAGS_OTHER}
)

# ============================================================
# EXECUTABLE
# ============================================================

if(ANDROID)
    add_library(outland SHARED src/main.cpp)
    target_include_directories(outland_render PRIVATE "${ANDROID_NDK}/sources/android/native_app_glue")
    target_link_options(outland PRIVATE "-Wl,-u,ANativeActivity_onCreate" "-Wl,-z,max-page-size=16384")
    target_link_libraries(outland PRIVATE android log)
elseif(WIN32)
    # A windowed app (no console), one self-contained .exe: the C/C++ runtimes linked in.
    set(OUTLAND_ICON "${PROJECT_SOURCE_DIR}/platform/windows/outland.ico")
    configure_file(platform/windows/outland.rc.in "${CMAKE_BINARY_DIR}/outland.rc" @ONLY)
    add_executable(outland WIN32 src/main.cpp "${CMAKE_BINARY_DIR}/outland.rc")
    set_target_properties(outland PROPERTIES OUTPUT_NAME OUTLAND)
    target_link_libraries(outland_render PUBLIC ws2_32)
    if(MINGW)
        target_link_options(outland PRIVATE -static -static-libgcc -static-libstdc++ -mwindows)
    endif()
else()
    add_executable(outland src/main.cpp)
endif()
if(EMSCRIPTEN)
    set_target_properties(outland PROPERTIES SUFFIX ".html")
    set(OUTLAND_RUNTIME_ASSETS "${CMAKE_BINARY_DIR}/runtime" CACHE PATH "Staged production assets")
    add_custom_target(outland_platform_assets
        COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/stage_runtime_assets.py" "${OUTLAND_RUNTIME_ASSETS}"
        VERBATIM)
    foreach(generator verda_assets outland_vehicle_catalog outland_survival_catalog outland_character_catalog outland_interior_catalog outland_starter_catalog)
        if(TARGET ${generator})
            add_dependencies(outland_platform_assets ${generator})
        endif()
    endforeach()
    add_dependencies(outland outland_platform_assets)
    set_property(TARGET outland APPEND PROPERTY LINK_DEPENDS "${OUTLAND_RUNTIME_ASSETS}/runtime.manifest" "${PROJECT_SOURCE_DIR}/platform/web/shell.html" "${PROJECT_SOURCE_DIR}/platform/web/storage.js")
    target_compile_options(outland_render PRIVATE -O2)
    target_link_options(outland PRIVATE
        -O2 -sASYNCIFY=1 -sASYNCIFY_IGNORE_INDIRECT=1 -sASYNCIFY_STACK_SIZE=262144
        -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=134217728 -sMAXIMUM_MEMORY=2147483648
        -sSTACK_SIZE=2097152 -sFORCE_FILESYSTEM=1
        "-sEXPORTED_RUNTIME_METHODS=['callMain','FS','ccall']" -lidbfs.js
        "--shell-file=${PROJECT_SOURCE_DIR}/platform/web/shell.html"
        "--pre-js=${PROJECT_SOURCE_DIR}/platform/web/storage.js"
        "--preload-file=${OUTLAND_RUNTIME_ASSETS}/assets@/assets"
        "--preload-file=${OUTLAND_RUNTIME_ASSETS}/maps@/maps")
endif()
if(TARGET verda_assets)
    add_dependencies(outland verda_assets)
endif()
add_custom_target(outland_vehicle_data
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:outland>/assets/verda/vehicles"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PROJECT_SOURCE_DIR}/assets/verda/vehicles/vehicle_manifest.tsv" "$<TARGET_FILE_DIR:outland>/assets/verda/vehicles/vehicle_manifest.tsv")
add_dependencies(outland outland_vehicle_data)
if(TARGET outland_vehicle_catalog)
    add_dependencies(outland_vehicle_data outland_vehicle_catalog)
endif()


target_link_libraries(
    outland
    PRIVATE
        outland_core
        outland_render
)

# Keep tunable loot metadata current even when only TSV/map data changed.
add_custom_target(outland_loot_data
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:outland>/assets/verda/survival/gameplay"
        "$<TARGET_FILE_DIR:outland>/maps"
        "$<TARGET_FILE_DIR:outland>/assets/verda/economy"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${PROJECT_SOURCE_DIR}/assets/verda/survival/gameplay/items.tsv"
        "${PROJECT_SOURCE_DIR}/assets/verda/survival/gameplay/loot_tables.tsv"
        "$<TARGET_FILE_DIR:outland>/assets/verda/survival/gameplay"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/assets/verda/economy" "$<TARGET_FILE_DIR:outland>/assets/verda/economy"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/maps"
        "$<TARGET_FILE_DIR:outland>/maps"
    VERBATIM
)
add_dependencies(outland outland_loot_data)

# Runtime assets live beside the executable, independent of the launch directory.
if(NOT ANDROID AND NOT EMSCRIPTEN)
add_custom_command(TARGET outland POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:outland>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/maps" "$<TARGET_FILE_DIR:outland>/maps"
)

# desktop copying must not overwrite preloaded/extracted platform assets.
endif()

# Espera Strando, east promenade. The shared map keeps its vacant lot.
option(OUTLAND_ESPERA_TOWER "Twelve-storey Espera Strando tower and express lift" ON)
if(OUTLAND_ESPERA_TOWER)
    set_property(SOURCE src/engine/render/Renderer.cpp src/creator/CreatorMapIO.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_ESPERA_TOWER=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_espera_tower_tests tests/unit/espera-tower/test_tower.cpp)
        target_link_libraries(outland_espera_tower_tests PRIVATE outland_render)
        target_compile_options(outland_espera_tower_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_espera_tower_tests COMMAND outland_espera_tower_tests "${CMAKE_CURRENT_BINARY_DIR}/espera_roundtrip.map")
        set_tests_properties(outland_espera_tower_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Verda City bank, express lifts and office facades.
option(OUTLAND_BANKA "Banko de Verda and city offices" ON)
if(OUTLAND_BANKA)
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/physics/MeshCollision.cpp
                 src/world/physics/WorldCollision.cpp src/game/culture/Signage.cpp
                 src/game/combat/CombatWorld.cpp src/game/skyline/Glow.cpp
                 APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_BANKA=1)
    target_sources(outland_render PRIVATE src/game/banka/Bank.cpp src/game/banka/Glow.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_banka_tests tests/unit/banka/test_bank.cpp)
        target_link_libraries(outland_banka_tests PRIVATE outland_render)
        add_test(NAME outland_banka_tests COMMAND outland_banka_tests)
        set_tests_properties(outland_banka_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# La Levita stations share the same replacement mesh for drawing and collision.
option(OUTLAND_LEVITA_STATIONS "Verdan station entrances, stairs and platforms" ON)
if(OUTLAND_LEVITA_STATIONS)
    set_property(SOURCE src/assets/ModelCache.cpp src/world/physics/MeshCollision.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_LEVITA_STATIONS=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_levita_stations_tests tests/unit/levita-stations/test_stations.cpp)
        target_link_libraries(outland_levita_stations_tests PRIVATE outland_render)
        target_compile_options(outland_levita_stations_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_levita_stations_tests COMMAND outland_levita_stations_tests)
        set_tests_properties(outland_levita_stations_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Verda City police headquarters. Keep the map ID for career and training.
option(OUTLAND_POLICE_HQ "Use the walkable four-level Verda police headquarters" ON)
if(OUTLAND_POLICE_HQ)
    set_property(SOURCE src/assets/ModelCache.cpp src/world/physics/MeshCollision.cpp
        src/game/culture/Signage.cpp src/engine/render/Renderer.cpp src/game/skyline/Glow.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_POLICE_HQ=1)
    target_sources(outland_render PRIVATE src/game/police-hq/Glow.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_police_hq_tests tests/unit/police-hq/test_routes.cpp)
        target_link_libraries(outland_police_hq_tests PRIVATE outland_render)
        add_test(NAME outland_police_hq_tests COMMAND outland_police_hq_tests)
        set_tests_properties(outland_police_hq_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        add_executable(outland_police_hq_glow_tests tests/unit/police-hq/test_glow.cpp)
        target_link_libraries(outland_police_hq_glow_tests PRIVATE outland_render)
        target_compile_options(outland_police_hq_glow_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_police_hq_glow_tests COMMAND outland_police_hq_glow_tests)
        set_tests_properties(outland_police_hq_glow_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Verda Transporto headquarters and fleet aprons.
option(OUTLAND_TRANSPORTO "Drive-through service hall and Verda Transporto dispatch office" ON)
if(OUTLAND_TRANSPORTO)
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/physics/MeshCollision.cpp
        src/game/culture/Signage.cpp src/game/skyline/Glow.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_TRANSPORTO=1)
    target_sources(outland_render PRIVATE src/game/transporto/Glow.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_transporto_tests tests/unit/transporto/test_depot.cpp)
        target_link_libraries(outland_transporto_tests PRIVATE outland_render)
        add_test(NAME outland_transporto_tests COMMAND outland_transporto_tests)
        set_tests_properties(outland_transporto_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        add_executable(outland_transporto_glow_tests tests/unit/transporto/test_glow.cpp)
        target_link_libraries(outland_transporto_glow_tests PRIVATE outland_render)
        target_compile_options(outland_transporto_glow_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_transporto_glow_tests COMMAND outland_transporto_glow_tests)
        set_tests_properties(outland_transporto_glow_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Workshop service and tuning.
option(OUTLAND_WORKSHOP "Mechanic bays and tuning packages" ON)
if(OUTLAND_WORKSHOP)
    # The inline engine catalogue must agree across save, renderer and test targets.
    add_compile_definitions(OUTLAND_WORKSHOP=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_workshop_tests tests/unit/workshop/test_shop.cpp)
        target_link_libraries(outland_workshop_tests PRIVATE outland_render)
        add_test(NAME outland_workshop_tests COMMAND outland_workshop_tests)
        set_tests_properties(outland_workshop_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Stela Turo replacement and elevator, preserving the city kit asset key.
option(OUTLAND_STELA "Stela Turo copper crown, skyline LOD and lift" ON)
if(OUTLAND_STELA)
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/physics/MeshCollision.cpp
                 APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_STELA=1)
    target_sources(outland_render PRIVATE src/game/stela/Lift.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_stela_tests tests/unit/stela/test_lift.cpp)
        target_link_libraries(outland_stela_tests PRIVATE outland_render)
        add_test(NAME outland_stela_tests COMMAND outland_stela_tests)
        set_tests_properties(outland_stela_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Original mobile homes, preserving existing lot and marker IDs.
option(OUTLAND_HOMESTEAD "Verdan trailer homes" ON)
if(OUTLAND_HOMESTEAD)
    add_compile_definitions(OUTLAND_HOMESTEAD=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_homestead_tests tests/unit/homestead/test_homes.cpp)
        target_link_libraries(outland_homestead_tests PRIVATE outland_render)
        add_test(NAME outland_homestead_tests COMMAND outland_homestead_tests)
        set_tests_properties(outland_homestead_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# The Verdan office tower in place of the blue glass one.
option(OUTLAND_SKYLINE "Verdan office tower in Verda City and Porto Lumo" ON)
if(OUTLAND_SKYLINE)
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/physics/MeshCollision.cpp src/game/culture/Signage.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_SKYLINE=1)
    target_sources(outland_render PRIVATE src/game/skyline/Glow.cpp src/game/skyline/Kristala.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_skyline_tests tests/unit/skyline/test_skyline.cpp)
        target_link_libraries(outland_skyline_tests PRIVATE outland_render)
        target_compile_options(outland_skyline_tests PRIVATE -UNDEBUG)
        if(OUTLAND_BANKA)
            target_compile_definitions(outland_skyline_tests PRIVATE OUTLAND_BANKA=1)
        endif()
        if(OUTLAND_POLICE_HQ)
            target_compile_definitions(outland_skyline_tests PRIVATE OUTLAND_POLICE_HQ=1)
        endif()
        if(OUTLAND_TRANSPORTO)
            target_compile_definitions(outland_skyline_tests PRIVATE OUTLAND_TRANSPORTO=1)
        endif()
        add_test(NAME outland_skyline_tests COMMAND outland_skyline_tests)
        set_tests_properties(outland_skyline_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        add_executable(outland_kristala_tests tests/unit/skyline/test_kristala.cpp)
        target_link_libraries(outland_kristala_tests PRIVATE outland_render)
        target_compile_options(outland_kristala_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_kristala_tests COMMAND outland_kristala_tests)
        set_tests_properties(outland_kristala_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# The pit cut in the drawn land for the police headquarters' basement.
if(OUTLAND_BUILD_TESTS)
    add_executable(outland_dig_tests tests/unit/terrain/test_dig.cpp)
    target_link_libraries(outland_dig_tests PRIVATE outland_render)
    target_compile_options(outland_dig_tests PRIVATE -UNDEBUG)
    add_test(NAME outland_dig_tests COMMAND outland_dig_tests)
endif()

# Save slots: erasing one clears all of it, and each has its own cars (docs/saves-handoff.md).
if(OUTLAND_BUILD_TESTS)
    add_executable(outland_saves_tests tests/unit/saves/test_saves.cpp)
    target_link_libraries(outland_saves_tests PRIVATE outland_render)
    target_compile_options(outland_saves_tests PRIVATE -UNDEBUG)
    target_compile_definitions(outland_saves_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_saves_tests COMMAND outland_saves_tests)
endif()

# The Lone Farm: its models in the builder, and one farm by the ring highway (docs/lone-farm-handoff.md).
option(OUTLAND_LONE_FARM "The Lone Farm near Roka and its builder pieces" ON)
if(OUTLAND_LONE_FARM)
    set_property(SOURCE src/engine/render/Renderer.cpp src/creator/CreatorController.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_LONE_FARM=1)
    target_sources(outland_render PRIVATE src/world/lone_farm/Farm.cpp)
    if(OUTLAND_BUILD_TESTS)
        foreach(name models farm)
            add_executable(outland_lone_farm_${name}_tests tests/unit/lone-farm/test_${name}.cpp)
            target_link_libraries(outland_lone_farm_${name}_tests PRIVATE outland_render)
            target_compile_options(outland_lone_farm_${name}_tests PRIVATE -UNDEBUG)
            add_test(NAME outland_lone_farm_${name}_tests COMMAND outland_lone_farm_${name}_tests)
            set_tests_properties(outland_lone_farm_${name}_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        endforeach()
    endif()
endif()

# Market Street Creator modules and residents.
option(OUTLAND_ARCADE "Market Street buildings and residents" ON)
if(OUTLAND_ARCADE)
    set_property(SOURCE src/engine/render/Renderer.cpp src/creator/CreatorController.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_ARCADE=1)
    if(OUTLAND_BUILD_TESTS AND OUTLAND_DEV_TOOLS)
        add_executable(outland_arcade_tests tests/unit/arcade/test_arcade.cpp)
        target_link_libraries(outland_arcade_tests PRIVATE outland_render)
        target_compile_definitions(outland_arcade_tests PRIVATE OUTLAND_DEV_TOOLS=1)
        if(MSVC)
            target_compile_options(outland_arcade_tests PRIVATE /UNDEBUG)
        else()
            target_compile_options(outland_arcade_tests PRIVATE -UNDEBUG)
        endif()
        add_test(NAME outland_arcade_tests COMMAND outland_arcade_tests)
        set_tests_properties(outland_arcade_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Parish churches.
option(OUTLAND_PARISH "Church notices and interiors" ON)
if(OUTLAND_PARISH)
    set_property(SOURCE src/engine/render/Renderer.cpp src/game/culture/Signage.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_PARISH=1)
    target_sources(outland_render PRIVATE src/game/parish/Parish.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_parish_tests tests/unit/parish/test_parish.cpp)
        target_link_libraries(outland_parish_tests PRIVATE outland_render)
        target_compile_options(outland_parish_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_parish_tests COMMAND outland_parish_tests)
        set_tests_properties(outland_parish_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Shop attendants and counter service.
option(OUTLAND_COUNTERS "Staff shop counters" ON)
if(OUTLAND_COUNTERS)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_COUNTERS=1)
    target_sources(outland_render PRIVATE src/game/counters/Staff.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_counters_tests tests/unit/counters/test_staff.cpp)
        target_link_libraries(outland_counters_tests PRIVATE outland_render)
        target_compile_options(outland_counters_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_counters_tests COMMAND outland_counters_tests)
        set_tests_properties(outland_counters_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Roundabout entries and bridge banks.
option(OUTLAND_JUNCTIONS "Continuous roundabout surfaces and retaining walls" ON)
if(OUTLAND_JUNCTIONS)
    set_property(SOURCE src/engine/render/HighwayRender.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_JUNCTIONS=1)
    target_sources(outland_render PRIVATE src/engine/junctions/Bank.cpp src/engine/junctions/Surface.cpp src/engine/junctions/Mouth.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_junctions_tests tests/unit/junctions/test_junctions.cpp)
        target_link_libraries(outland_junctions_tests PRIVATE outland_render)
        target_compile_options(outland_junctions_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_junctions_tests COMMAND outland_junctions_tests)
        set_tests_properties(outland_junctions_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Harbour avenue and matching terrain profile.
option(OUTLAND_QUAY "Connect Suda Haveno avenue to the quay" ON)
if(OUTLAND_QUAY)
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/terrain/TerrainHeight.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_QUAY=1)
    target_sources(outland_render PRIVATE src/world/quay/Approach.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_quay_tests tests/unit/quay/test_quay.cpp)
        target_link_libraries(outland_quay_tests PRIVATE outland_render)
        target_compile_options(outland_quay_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_quay_tests COMMAND outland_quay_tests)
        set_tests_properties(outland_quay_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Pier access and vehicle contact fixes.
option(OUTLAND_REPAIRS "Repair piers, moored boats, airborne vehicle contacts and pub jukeboxes" ON)
if(OUTLAND_REPAIRS)
    set_property(SOURCE src/engine/render/Renderer.cpp src/game/vehicles/VehicleSystem.cpp src/world/physics/WorldCollision.cpp src/game/economy/Economy.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_REPAIRS=1)
    target_sources(outland_render PRIVATE src/world/repairs/Pier.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_repairs_tests tests/unit/repairs/test_repairs.cpp)
        target_link_libraries(outland_repairs_tests PRIVATE outland_render)
        target_compile_options(outland_repairs_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_repairs_tests COMMAND outland_repairs_tests)
        set_tests_properties(outland_repairs_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Sun, overcast and rain, changing by the island's clock (docs/weather.md).
option(OUTLAND_WEATHER "The weather changes: sun, overcast and rain" ON)
if(OUTLAND_WEATHER)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_WEATHER=1)
    target_sources(outland_render PRIVATE src/world/weather/Weather.cpp src/world/weather/Rainfall.cpp src/engine/audio/RainAudio.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_weather_tests tests/unit/weather/test_weather.cpp)
        target_link_libraries(outland_weather_tests PRIVATE outland_render)
        target_compile_options(outland_weather_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_weather_tests COMMAND outland_weather_tests)
        set_tests_properties(outland_weather_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Jumps, and no walls in empty air (docs/airtime-handoff.md).
option(OUTLAND_AIRTIME "Cars fly off crests; nothing solid stands above, below or beside what is drawn" ON)
if(OUTLAND_AIRTIME)
    set_property(SOURCE src/engine/render/Renderer.cpp src/game/vehicles/VehicleSystem.cpp src/world/physics/WorldCollision.cpp src/world/roads/HighwayNetwork.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_AIRTIME=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_airtime_tests tests/unit/airtime/test_airtime.cpp)
        target_link_libraries(outland_airtime_tests PRIVATE outland_render)
        target_compile_options(outland_airtime_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_airtime_tests COMMAND outland_airtime_tests)
        set_tests_properties(outland_airtime_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Porto Luma terminal, ship-to-shore transfers and rig dispatch.
option(OUTLAND_LUMA_PORT "Working Porto Luma cargo terminal" ON)
if(OUTLAND_LUMA_PORT)
    if(TARGET outland_skyline_tests)   # (made further up, before this option is known on a first configure)
        target_compile_definitions(outland_skyline_tests PRIVATE OUTLAND_LUMA_PORT=1)
    endif()
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/physics/MeshCollision.cpp src/game/skyline/Glow.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_LUMA_PORT=1)
    target_sources(outland_render PRIVATE src/game/luma-port/Terminal.cpp src/game/luma-port/Glow.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_luma_port_tests tests/unit/luma-port/test_terminal.cpp)
        target_link_libraries(outland_luma_port_tests PRIVATE outland_render)
        add_test(NAME outland_luma_port_tests COMMAND outland_luma_port_tests)
        set_tests_properties(outland_luma_port_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        add_executable(outland_luma_port_glow_tests tests/unit/luma-port/test_glow.cpp)
        target_link_libraries(outland_luma_port_glow_tests PRIVATE outland_render)
        target_compile_options(outland_luma_port_glow_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_luma_port_glow_tests COMMAND outland_luma_port_glow_tests)
        set_tests_properties(outland_luma_port_glow_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Freight yards' and truck depot's driveways.
option(OUTLAND_DRIVEWAYS "Level, kerb-free ways in to the truckers' lots" ON)
if(OUTLAND_DRIVEWAYS)
    set_property(SOURCE src/engine/render/Renderer.cpp src/engine/render/StaticWorld.cpp src/world/roads/HighwayNetwork.cpp src/world/terrain/TerrainChunk.cpp src/world/terrain/TerrainHeight.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_DRIVEWAYS=1)
    target_sources(outland_render PRIVATE src/world/driveways/Lamps.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_driveways_tests tests/unit/driveways/test_driveways.cpp)
        target_link_libraries(outland_driveways_tests PRIVATE outland_render)
        target_compile_options(outland_driveways_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_driveways_tests COMMAND outland_driveways_tests)
        set_tests_properties(outland_driveways_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

option(OUTLAND_GRADE "Level Verda patrol station and connect streets" ON)
if(OUTLAND_GRADE)
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/terrain/TerrainHeight.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_GRADE=1)
    target_sources(outland_render PRIVATE src/world/grade/Street.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_grade_tests tests/unit/grade/test_grade.cpp)
        target_link_libraries(outland_grade_tests PRIVATE outland_render)
        target_compile_options(outland_grade_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_grade_tests COMMAND outland_grade_tests)
        set_tests_properties(outland_grade_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# The ranches' crops.
option(OUTLAND_CROPS "Better corn and wheat in the ranches' fields" ON)
if(OUTLAND_CROPS)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_CROPS=1)
    target_sources(outland_render PRIVATE src/world/crops/Crops.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_crops_tests tests/unit/crops/test_crops.cpp)
        target_link_libraries(outland_crops_tests PRIVATE outland_render)
        target_compile_options(outland_crops_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_crops_tests COMMAND outland_crops_tests)
        set_tests_properties(outland_crops_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# The ballparks' car parks: bays for the crowd at all five parks, and the way in and out of them
# (docs/ballpark_lots.md). Off: the parks' own small lots, and the fans on the kerbs near by.
option(OUTLAND_BALLPARK_LOTS "Car parks for the crowd at the ballparks" ON)
if(OUTLAND_BALLPARK_LOTS)
    set_property(SOURCE src/engine/render/Renderer.cpp src/game/life/LifeTraffic.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_BALLPARK_LOTS=1)
    target_sources(outland_render PRIVATE src/world/ballpark_lots/Lots.cpp)
endif()

# Our own blocks of flats, with shopfronts and halls, in place of the downloaded boxes in Verda City,
# Roka, Suda Haveno and Espera (docs/flats.md, BUG-055). Off: the old boxes. (Their windows light up
# with OUTLAND_SKYLINE.)
option(OUTLAND_FLATS "Verdan blocks of flats in place of the plain boxes" ON)
if(OUTLAND_FLATS)
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/physics/MeshCollision.cpp src/game/skyline/Glow.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_FLATS=1)
    if(OUTLAND_SKYLINE)
        set_property(SOURCE src/game/roka/Night.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_FLATS=1)
        if(TARGET outland_skyline_tests)
            target_compile_definitions(outland_skyline_tests PRIVATE OUTLAND_FLATS=1)
        endif()
        target_sources(outland_render PRIVATE src/game/flats/Glow.cpp)
        if(OUTLAND_BUILD_TESTS)
            add_executable(outland_flats_tests tests/unit/flats/test_flats.cpp)
            target_include_directories(outland_flats_tests PRIVATE tests/support)
            target_link_libraries(outland_flats_tests PRIVATE outland_render)
            target_compile_options(outland_flats_tests PRIVATE -UNDEBUG)
            add_test(NAME outland_flats_tests COMMAND outland_flats_tests)
            set_tests_properties(outland_flats_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        endif()
    endif()
endif()

# Pavements and street lamps.
option(OUTLAND_PAVEMENTS "Whole town pavements, and street lamps that light the street" ON)
if(OUTLAND_PAVEMENTS)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_PAVEMENTS=1)
    target_sources(outland_render PRIVATE src/world/pavements/Paving.cpp src/world/pavements/Lamps.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_pavements_tests tests/unit/pavements/test_pavements.cpp)
        target_link_libraries(outland_pavements_tests PRIVATE outland_render)
        target_compile_options(outland_pavements_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_pavements_tests COMMAND outland_pavements_tests)
        set_tests_properties(outland_pavements_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        # The fills on the whole installed island (BUG-051/053/056): every world pass, as the game loads it.
        add_executable(outland_paving_fill_tests tests/unit/pavements/test_fills_installed.cpp)
        target_link_libraries(outland_paving_fill_tests PRIVATE outland_render)
        target_compile_options(outland_paving_fill_tests PRIVATE -UNDEBUG)
        target_compile_definitions(outland_paving_fill_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        target_include_directories(outland_paving_fill_tests PRIVATE tests)
        add_test(NAME outland_paving_fill_tests COMMAND outland_paving_fill_tests)
    endif()
endif()

# The north-west highlands: new land past Sovaĝa Monto, its dirt roads and beach.
option(OUTLAND_HIGHLANDS "A second mountain range, dirt roads and a beach on the island's north-west" ON)
if(OUTLAND_HIGHLANDS)
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/terrain/TerrainHeight.cpp src/world/terrain/TerrainWorld.cpp src/world/terrain/TerrainChunk.cpp src/game/culture/Signage.cpp src/game/life/LifePopulation.cpp src/game/aircraft/HelicopterDrop.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_HIGHLANDS=1)
    target_sources(outland_render PRIVATE src/world/highlands/Highlands.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_highlands_tests tests/unit/highlands/test_highlands.cpp)
        target_link_libraries(outland_highlands_tests PRIVATE outland_render)
        target_compile_options(outland_highlands_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_highlands_tests COMMAND outland_highlands_tests)
        set_tests_properties(outland_highlands_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Marnafto forecourts, pump choices and convenience shops
option(OUTLAND_MARNAFTO "Marnafto forecourts, pump choices and convenience shops" ON)
if(OUTLAND_MARNAFTO)
    set_property(SOURCE src/assets/ModelCache.cpp src/world/physics/MeshCollision.cpp src/world/MotorTrade.cpp src/engine/render/Renderer.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_MARNAFTO=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_marnafto_tests tests/unit/marnafto/test_marnafto.cpp)
        target_link_libraries(outland_marnafto_tests PRIVATE outland_render)
        if(OUTLAND_COUNTERS)
            target_compile_definitions(outland_marnafto_tests PRIVATE OUTLAND_MARNAFTO_COUNTER_TEST=1)
        endif()
        target_compile_options(outland_marnafto_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_marnafto_tests COMMAND outland_marnafto_tests)
        set_tests_properties(outland_marnafto_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Fora Haveno, the harbour town at the far end of the highlands, and its dirt road (docs/fora-haveno.md).
option(OUTLAND_FORA_HAVENO "The far harbour town in the north-west highlands" ON)
if(OUTLAND_FORA_HAVENO AND OUTLAND_HIGHLANDS)
    # (For every target: the highlands' list of roads is a header, and all must see the same one.)
    add_compile_definitions(OUTLAND_FORA_HAVENO=1)
    target_sources(outland_render PRIVATE src/world/fora_haveno/ForaHaveno.cpp src/world/fora_haveno/Light.cpp src/game/fora_haveno/Families.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_fora_haveno_tests tests/unit/fora_haveno/test_fora_haveno.cpp)
        target_link_libraries(outland_fora_haveno_tests PRIVATE outland_render)
        target_compile_options(outland_fora_haveno_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_fora_haveno_tests COMMAND outland_fora_haveno_tests)
        set_tests_properties(outland_fora_haveno_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# The working quay in Fora Haveno (docs/fora-docks-handoff.md).
option(OUTLAND_FORA_DOCKS "Working waterfront and marina in Fora Haveno" ON)
if(OUTLAND_FORA_DOCKS AND OUTLAND_FORA_HAVENO AND OUTLAND_HIGHLANDS)
    set_property(SOURCE src/world/fora_haveno/ForaHaveno.cpp src/engine/render/Renderer.cpp
                 APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_FORA_DOCKS=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_fora_docks_tests tests/unit/fora-docks/test_port.cpp)
        target_link_libraries(outland_fora_docks_tests PRIVATE outland_render)
        target_compile_options(outland_fora_docks_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_fora_docks_tests COMMAND outland_fora_docks_tests)
        set_tests_properties(outland_fora_docks_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Every country cabin (farmhouses, log cabins) as the Fora Haveno cottage, island-wide (the maintainer, 2026-12-26).
option(OUTLAND_COUNTRY_COTTAGE "All country cabins as the Fora Haveno cottage" ON)
if(OUTLAND_COUNTRY_COTTAGE)
    set_property(SOURCE src/assets/ModelCache.cpp src/world/physics/MeshCollision.cpp src/world/night/Lights.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_COUNTRY_COTTAGE=1)
endif()

# The skipper's loan cottage in Fora Haveno
option(OUTLAND_FORA_COTTAGE "The skipper's loan cottage in Fora Haveno" ON)
if(OUTLAND_FORA_COTTAGE AND OUTLAND_FORA_HAVENO AND OUTLAND_HIGHLANDS)
    set_property(SOURCE src/world/fora_haveno/ForaHaveno.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_FORA_COTTAGE=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_fora_cottage_tests tests/unit/fora-cottage/test_fora_cottage.cpp)
        target_link_libraries(outland_fora_cottage_tests PRIVATE outland_render)
        target_compile_options(outland_fora_cottage_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_fora_cottage_tests COMMAND outland_fora_cottage_tests)
        set_tests_properties(outland_fora_cottage_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Fora Haveno's towboat, called out by players in trouble at sea (docs/towboat.md).
option(OUTLAND_TOWBOAT "The towboat rescues players whose boats are wrecked" ON)
if(OUTLAND_TOWBOAT AND OUTLAND_FORA_HAVENO AND OUTLAND_HIGHLANDS)
    add_compile_definitions(OUTLAND_TOWBOAT=1)
    target_sources(outland_render PRIVATE src/game/towboat/Towboat.cpp src/game/towboat/Draw.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_towboat_tests tests/unit/towboat/test_towboat.cpp)
        target_link_libraries(outland_towboat_tests PRIVATE outland_render)
        target_compile_options(outland_towboat_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_towboat_tests COMMAND outland_towboat_tests)
        set_tests_properties(outland_towboat_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Rescue: new campaign slots only, using the installed town and its towboat.
option(OUTLAND_RESCUE "Open new campaigns with the Fora Haveno rescue" ON)
if(OUTLAND_RESCUE AND OUTLAND_TOWBOAT AND OUTLAND_FORA_HAVENO AND OUTLAND_HIGHLANDS)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_RESCUE=1)
    target_sources(outland_render PRIVATE src/game/rescue/Scene.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_rescue_tests tests/unit/rescue/test_rescue.cpp)
        target_link_libraries(outland_rescue_tests PRIVATE outland_render)
        target_compile_options(outland_rescue_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_rescue_tests COMMAND outland_rescue_tests)
        set_tests_properties(outland_rescue_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Roka's industrial landmarks.
option(OUTLAND_ROKA "Ironworks, goods yards and workers' square in Roka" ON)
if(OUTLAND_ROKA)
    set_property(SOURCE src/engine/render/Renderer.cpp src/game/culture/Signage.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_ROKA=1)
    target_sources(outland_render PRIVATE src/world/roka/Works.cpp src/world/roka/Park.cpp src/game/roka/Air.cpp src/game/roka/Night.cpp)
    if(OUTLAND_BUILD_TESTS)
        foreach(topic works park)
            set(name outland_roka_${topic}_tests)
            if(topic STREQUAL "works")
                set(name outland_roka_tests)
            endif()
            add_executable(${name} tests/unit/roka/test_${topic}.cpp)
            target_link_libraries(${name} PRIVATE outland_render)
            if(OUTLAND_FLATS AND OUTLAND_SKYLINE)
                target_compile_definitions(${name} PRIVATE OUTLAND_FLATS=1)
            endif()
            target_compile_options(${name} PRIVATE -UNDEBUG)
            add_test(NAME ${name} COMMAND ${name})
            set_tests_properties(${name} PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        endforeach()
    endif()
endif()

# Sidewalk infill on the shipped town layout.
option(OUTLAND_SIDEWALKS "Install missing pavement runs" ON)
if(OUTLAND_SIDEWALKS)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_SIDEWALKS=1)
    target_sources(outland_render PRIVATE src/world/sidewalks/Paving.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_sidewalks_tests tests/unit/sidewalks/test_paving.cpp)
        target_link_libraries(outland_sidewalks_tests PRIVATE outland_render)
        target_compile_options(outland_sidewalks_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_sidewalks_tests COMMAND outland_sidewalks_tests)
        set_tests_properties(outland_sidewalks_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# BUG-058: a back porch behind every Verdan island house (docs: include/outland/world/verdan_porch/Porch.hpp,
# tools/verdan_porch.py), laid at load.
option(OUTLAND_VERDAN_PORCH "Back porches on the Verdan island houses" ON)
if(OUTLAND_VERDAN_PORCH)
    target_sources(outland_render PRIVATE src/world/verdan_porch/Porch.cpp)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_VERDAN_PORCH=1)
endif()

# OUTLAND's own fences in place of the downloaded chain-link, metal, picket and low wooden fences: one draw
# each (docs/fences-handoff.md, tools/verda_fences.py).
option(OUTLAND_FENCES "Our own fences in place of the downloaded ones" ON)
if(OUTLAND_FENCES)
    set_property(SOURCE src/engine/render/Renderer.cpp src/world/physics/MeshCollision.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_FENCES=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_fences_tests tests/unit/fences/test_fences.cpp)
        target_link_libraries(outland_fences_tests PRIVATE outland_render)
        target_compile_definitions(outland_fences_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_fences_tests COMMAND outland_fences_tests)
    endif()
endif()

# Cab interiors (BUG-013): a dashboard, steering wheel, seats and door cards fitted inside every
# vehicle's cab, drawn by VehicleRenderer (docs/cab-interior-handoff.md).
option(OUTLAND_CAB_INTERIOR "Furnished cab interiors in cars, vans, lorries and the bus" ON)
if(OUTLAND_CAB_INTERIOR)
    target_sources(outland_render PRIVATE src/game/vehicles/interior/Interior.cpp)
    set_property(SOURCE src/game/vehicles/VehicleRenderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_CAB_INTERIOR=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_cab_interior_tests tests/unit/cab-interior/test_interior.cpp)
        target_link_libraries(outland_cab_interior_tests PRIVATE outland_render)
        target_compile_definitions(outland_cab_interior_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_cab_interior_tests COMMAND outland_cab_interior_tests)
    endif()
endif()

# The game's log writes with no window open (BUG-020).
if(OUTLAND_BUILD_TESTS AND NOT ANDROID AND NOT EMSCRIPTEN)
    add_executable(outland_log_tests tests/unit/platform/test_log.cpp)
    target_link_libraries(outland_log_tests PRIVATE outland_render)
    add_test(NAME outland_log_tests COMMAND outland_log_tests)
endif()

# The team board's script (tools/team_board.py): every command on a copy of a board, offline.
if(OUTLAND_BUILD_TESTS)
    find_program(OUTLAND_PYTHON3 python3)
    if(OUTLAND_PYTHON3)
        add_test(NAME outland_team_board_tests COMMAND ${OUTLAND_PYTHON3} ${PROJECT_SOURCE_DIR}/tests/tools/test_team_board.py)
    endif()
endif()

# The island's natural coast: capes, headlands, coves and islets where it was an egg (docs/coast.md).
option(OUTLAND_COAST "A natural coastline round the south of the island" ON)
if(OUTLAND_COAST)
    target_sources(outland_render PRIVATE src/world/kabo/Kabo.cpp src/world/insulo/Insulo.cpp)
    set_property(SOURCE src/world/terrain/TerrainHeight.cpp src/engine/render/Renderer.cpp src/engine/render/StaticWorld.cpp
        src/world/physics/WorldCollision.cpp src/game/vehicles/VehicleSystem.cpp src/game/culture/Signage.cpp src/engine/render/HighwayRender.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_COAST=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_coast_tests tests/unit/coast/test_coast.cpp)
        target_link_libraries(outland_coast_tests PRIVATE outland_render)
        target_compile_options(outland_coast_tests PRIVATE -UNDEBUG)
        target_compile_definitions(outland_coast_tests PRIVATE OUTLAND_COAST=1)
        add_test(NAME outland_coast_tests COMMAND outland_coast_tests)
        set_tests_properties(outland_coast_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        add_executable(outland_marstono_drive_tests tests/unit/coast/test_marstono_drive.cpp)
        target_link_libraries(outland_marstono_drive_tests PRIVATE outland_render)
        target_compile_options(outland_marstono_drive_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_marstono_drive_tests COMMAND outland_marstono_drive_tests)
        set_tests_properties(outland_marstono_drive_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Modular kit buildings (the Building Parts walls, the kit's floor and roof slabs) merged into a few
# meshes per 64 m square instead of one draw per piece (docs/kit-bake.md).
option(OUTLAND_KIT_BAKE "Draw the modular kit buildings as merged meshes" ON)
if(OUTLAND_KIT_BAKE)
    target_sources(outland_render PRIVATE src/engine/render/KitBake.cpp)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_KIT_BAKE=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_kit_bake_tests tests/unit/kit_bake/test_kit_bake.cpp)
        target_link_libraries(outland_kit_bake_tests PRIVATE outland_render)
        target_compile_options(outland_kit_bake_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_kit_bake_tests COMMAND outland_kit_bake_tests)
    endif()
endif()

# Orienta Verda: fitted homes on the original lots, lightweight exteriors at a distance.
option(OUTLAND_GARDEN_HOUSES "Use the Verdan houses in the eastern suburbs" ON)
if(OUTLAND_GARDEN_HOUSES)
    set_property(SOURCE src/engine/render/Renderer.cpp src/creator/CreatorMapIO.cpp
                 APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_GARDEN_HOUSES=1)
    if(OUTLAND_BUILD_TESTS)
        foreach(test houses orienta)
            add_executable(outland_garden_${test}_tests tests/unit/garden-houses/test_${test}.cpp)
            target_link_libraries(outland_garden_${test}_tests PRIVATE outland_render)
            target_compile_options(outland_garden_${test}_tests PRIVATE -UNDEBUG)
            add_test(NAME outland_garden_${test}_tests COMMAND outland_garden_${test}_tests)
            set_tests_properties(outland_garden_${test}_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        endforeach()
    endif()
endif()

# Homegrown county houses, yard sheds and modular buildings
option(OUTLAND_HOUSEWRIGHT "Replace imported buildings in the installed world" ON)
if(OUTLAND_HOUSEWRIGHT)
    set_property(SOURCE src/engine/render/Renderer.cpp src/game/economy/Homes.cpp src/creator/CreatorMapIO.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_HOUSEWRIGHT=1)
endif()

# Verda's own street lamps, bus shelters and stop signs.
option(OUTLAND_STREET_FURNITURE "Swap the downloaded lamps and bus stops for Verda's own" ON)
if(OUTLAND_STREET_FURNITURE)
    set_property(SOURCE src/engine/render/Renderer.cpp src/game/build/PlayerBuilds.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_STREET_FURNITURE=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_street_furniture_tests tests/unit/street_furniture/test_furniture.cpp)
        target_link_libraries(outland_street_furniture_tests PRIVATE outland_render)
        target_compile_options(outland_street_furniture_tests PRIVATE -UNDEBUG)
        if(OUTLAND_QUAY)
            target_compile_definitions(outland_street_furniture_tests PRIVATE OUTLAND_QUAY=1)
        endif()
        add_test(NAME outland_street_furniture_tests COMMAND outland_street_furniture_tests)
        set_tests_properties(outland_street_furniture_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# La Levita: Verdan rolling stock, with platform doors on the existing timetable.
option(OUTLAND_LEVITA_DECO "Use Art Deco coaches on La Levita" ON)
if(OUTLAND_LEVITA_DECO)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_LEVITA_DECO=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_levita_coach_tests tests/unit/levita/test_coach.cpp)
        target_link_libraries(outland_levita_coach_tests PRIVATE outland_render)
        target_compile_options(outland_levita_coach_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_levita_coach_tests COMMAND outland_levita_coach_tests)
        set_tests_properties(outland_levita_coach_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Gunfire dynamics and distance blending.
option(OUTLAND_GUNMIX "Enable revised gun audio" ON)
if(OUTLAND_GUNMIX)
    set_property(SOURCE src/engine/audio/GunAudio.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_GUNMIX=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_gunmix_tests tests/unit/gunmix/test_report.cpp)
        target_link_libraries(outland_gunmix_tests PRIVATE outland_render)
        target_compile_options(outland_gunmix_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_gunmix_tests COMMAND outland_gunmix_tests)
        set_tests_properties(outland_gunmix_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# Heavy tractor drivetrain audio and compression braking.
option(OUTLAND_RIGSOUND "Enable big rig diesel audio" ON)
if(OUTLAND_RIGSOUND)
    target_compile_definitions(outland_render PUBLIC OUTLAND_RIGSOUND=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_rigsound_tests tests/unit/rigsound/test_diesel.cpp)
        target_link_libraries(outland_rigsound_tests PRIVATE outland_render)
        target_compile_options(outland_rigsound_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_rigsound_tests COMMAND outland_rigsound_tests)
    endif()
endif()

# Streetscape: character actions, combat and neighbourhood details.
option(OUTLAND_STREETSCAPE "Enable Streetscape" ON)
if(OUTLAND_STREETSCAPE)
    add_compile_definitions(OUTLAND_STREETSCAPE=1)
    target_sources(outland_render PRIVATE src/game/streetscape/Street.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_streetscape_tests tests/unit/streetscape/test_street.cpp)
        target_link_libraries(outland_streetscape_tests PRIVATE outland_render)
        target_compile_options(outland_streetscape_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_streetscape_tests COMMAND outland_streetscape_tests)
    endif()
endif()

# Payroll story jobs share the career save and the normal dispatch queue.
option(OUTLAND_CASEBOOK "Enable the missing payroll campaign" ON)
if(OUTLAND_CASEBOOK)
    add_compile_definitions(OUTLAND_CASEBOOK=1)
    target_sources(outland_render PRIVATE src/game/casebook/Payroll.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_casebook_tests tests/unit/casebook/test_payroll.cpp
            src/game/career/Career.cpp src/game/casebook/Payroll.cpp src/game/campaign/Campaign.cpp src/game/campaign/Phone.cpp)
        target_include_directories(outland_casebook_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
        target_compile_options(outland_casebook_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_casebook_tests COMMAND outland_casebook_tests)
    endif()
endif()

# Verda City facade depth precision
option(OUTLAND_CITYFIX "Stabilize Verda City building depth" ON)
if(OUTLAND_CITYFIX)
    set_property(SOURCE src/engine/render/Renderer.cpp src/engine/render/WorldShading.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_CITYFIX=1)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_cityfix_tests tests/unit/cityfix/test_depth.cpp)
        target_include_directories(outland_cityfix_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
        target_compile_options(outland_cityfix_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_cityfix_tests COMMAND outland_cityfix_tests)
        # BUG-054: the picture's resolution settles instead of swinging to and fro.
        add_executable(outland_render_scale_tests tests/unit/cityfix/test_render_scale.cpp)
        target_include_directories(outland_render_scale_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
        target_compile_options(outland_render_scale_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_render_scale_tests COMMAND outland_render_scale_tests)
    endif()
endif()

# Optional Explore navigation and touch styling. No public ABI changes.
option(OUTLAND_WAYFINDER "Explore dashboard and navigation" ON)
if(OUTLAND_WAYFINDER)
    set_property(SOURCE src/engine/render/Renderer.cpp src/input/TouchHUD.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_WAYFINDER=1)
    target_sources(outland_render PRIVATE src/game/wayfinder/Hud.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_wayfinder_tests tests/unit/wayfinder/test_hud.cpp)
        target_link_libraries(outland_wayfinder_tests PRIVATE outland_render)
        target_compile_options(outland_wayfinder_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_wayfinder_tests COMMAND outland_wayfinder_tests)
    endif()
endif()

# Matched stair stepping, gait and camera
option(OUTLAND_STAIRS "Enable traversal and animation for stair flights" ON)
if(OUTLAND_STAIRS)
    add_compile_definitions(OUTLAND_STAIRS=1)
    target_sources(outland_render PRIVATE src/game/stairs/Steps.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_stairs_tests tests/unit/stairs/test_steps.cpp)
        target_link_libraries(outland_stairs_tests PRIVATE outland_render)
        target_compile_definitions(outland_stairs_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        target_compile_options(outland_stairs_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_stairs_tests COMMAND outland_stairs_tests)
    endif()
endif()

# Shopping and separate ammunition storage
option(OUTLAND_SHOPPING "Enable the new shop and ammo reserve" ON)
if(OUTLAND_SHOPPING)
    target_compile_definitions(outland_render PUBLIC OUTLAND_SHOPPING=1)
    target_sources(outland_render PRIVATE src/game/shopping/Shop.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_shopping_tests tests/unit/shopping/test_shopping.cpp)
        target_link_libraries(outland_shopping_tests PRIVATE outland_render)
        target_link_options(outland_shopping_tests PRIVATE -Wl,--wrap=GetTouchPointCount -Wl,--wrap=GetTouchPointId -Wl,--wrap=GetTouchPosition -Wl,--wrap=IsKeyPressed -Wl,--wrap=IsMouseButtonPressed)
        target_compile_options(outland_shopping_tests PRIVATE -UNDEBUG)
        target_compile_definitions(outland_shopping_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_shopping_tests COMMAND outland_shopping_tests)
        # The shop's, the garages', the clothes store's and the bag's lists with a controller (BUG-086)
        add_executable(outland_menus_by_pad_tests tests/unit/menus/test_menus_by_pad.cpp)
        target_link_libraries(outland_menus_by_pad_tests PRIVATE outland_render)
        target_link_options(outland_menus_by_pad_tests PRIVATE -Wl,--wrap=IsGamepadAvailable -Wl,--wrap=IsGamepadButtonPressed -Wl,--wrap=GetGamepadAxisMovement -Wl,--wrap=IsKeyPressed -Wl,--wrap=IsMouseButtonPressed -Wl,--wrap=GetTouchPointCount)
        target_compile_options(outland_menus_by_pad_tests PRIVATE -UNDEBUG)
        target_compile_definitions(outland_menus_by_pad_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_menus_by_pad_tests COMMAND outland_menus_by_pad_tests)
    endif()
endif()

# ============================================================
# TESTS
# ============================================================

# Suda waterfront playtest. Shared save layout must match across linked targets.
option(OUTLAND_WATERFRONT "Enable Suda waterfront improvements" ON)
if(OUTLAND_WATERFRONT)
    target_compile_definitions(outland_render PUBLIC OUTLAND_WATERFRONT=1)
    target_sources(outland_render PRIVATE src/game/waterfront/Fishery.cpp src/game/waterfront/Harbour.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_waterfront_tests tests/unit/waterfront/test_waterfront.cpp)
        target_link_libraries(outland_waterfront_tests PRIVATE outland_render)
        target_compile_options(outland_waterfront_tests PRIVATE -UNDEBUG)
        add_test(NAME outland_waterfront_tests COMMAND outland_waterfront_tests)
    endif()
endif()

# La Fiŝkompanio: working for the fishing company, on its boat, for a share (docs/fishing-company.md).
option(OUTLAND_FISHING_COMPANY "The fishing career: the company, the boat on loan, a share of the catch" ON)
if(OUTLAND_FISHING_COMPANY AND OUTLAND_WATERFRONT)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_FISHING_COMPANY=1)
    target_sources(outland_render PRIVATE src/game/fishing_company/Company.cpp)
    if(OUTLAND_BUILD_TESTS)
        foreach(topic company yards)
            add_executable(outland_fishing_${topic}_tests tests/unit/fishing_company/test_${topic}.cpp)
            target_link_libraries(outland_fishing_${topic}_tests PRIVATE outland_render)
            target_compile_options(outland_fishing_${topic}_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
            add_test(NAME outland_fishing_${topic}_tests COMMAND outland_fishing_${topic}_tests)
            set_tests_properties(outland_fishing_${topic}_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        endforeach()
    endif()
endif()

# The fishing company's yards at Suda Haveno and Porto Luma (docs/fish-yards.md).
option(OUTLAND_FISH_YARDS "The fishing company's landing halls and cranes, and its own trawler" ON)
if(OUTLAND_FISH_YARDS)
    set_property(SOURCE src/engine/render/Renderer.cpp src/game/vehicles/VehicleRenderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_FISH_YARDS=1)
    target_sources(outland_render PRIVATE src/world/fish_yards/FishYards.cpp)
    if(OUTLAND_BUILD_TESTS)
        if(TARGET outland_fishing_yards_tests)
            target_compile_definitions(outland_fishing_yards_tests PRIVATE OUTLAND_FISH_YARDS=1)
        endif()
        add_executable(outland_fish_yards_tests tests/unit/fish_yards/test_fish_yards.cpp)
        target_link_libraries(outland_fish_yards_tests PRIVATE outland_render)
        target_compile_options(outland_fish_yards_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_fish_yards_tests COMMAND outland_fish_yards_tests)
        set_tests_properties(outland_fish_yards_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
endif()

# The shared island over LAN: twelve people, joining and coming back at any time, each starting in
# a town of their own with a character kept for LAN play only (docs/lan-play.md).
option(OUTLAND_LAN_ONLINE "LAN play as a shared island: 12 people, late joining, online characters" ON)   # (the maintainer, 2026-12-25)
if(OUTLAND_LAN_ONLINE)
    target_compile_definitions(outland_render PUBLIC OUTLAND_LAN_ONLINE=1)
    target_sources(outland_render PRIVATE src/net/SureLink.cpp src/net/LanOnline.cpp
        src/game/lan/OnlineCharacter.cpp src/game/lan/SharedLoot.cpp src/game/lan/Starts.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_lan_online_tests tests/integration/net/test_lan_online.cpp)
        target_link_libraries(outland_lan_online_tests PRIVATE outland_render)
        target_compile_options(outland_lan_online_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_lan_online_tests COMMAND outland_lan_online_tests)
        # (Friends' cars, on the real map.)
        add_executable(outland_lan_cars_tests tests/integration/net/test_lan_cars.cpp)
        target_link_libraries(outland_lan_cars_tests PRIVATE outland_render)
        target_compile_options(outland_lan_cars_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_lan_cars_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_lan_cars_tests COMMAND outland_lan_cars_tests)
    endif()
endif()

# Riding along in a friend's car, truck or boat (docs/lan-play.md). Needs OUTLAND_LAN_ONLINE.
option(OUTLAND_LAN_RIDE "LAN: get in as a passenger with another player" ON)   # (the maintainer, 2026-12-26)
if(OUTLAND_LAN_RIDE AND OUTLAND_LAN_ONLINE)
    target_compile_definitions(outland_render PUBLIC OUTLAND_LAN_RIDE=1)
    target_sources(outland_render PRIVATE src/game/lan/Ride.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_lan_ride_tests tests/unit/lan_ride/test_ride.cpp)
        target_link_libraries(outland_lan_ride_tests PRIVATE outland_render)
        target_compile_options(outland_lan_ride_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_lan_ride_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_lan_ride_tests COMMAND outland_lan_ride_tests)
    endif()
endif()

# The same islanders, gangs and traffic in every game of a LAN match (docs/lan-npcs.md). Needs OUTLAND_LAN_RIDE.
option(OUTLAND_LAN_PEOPLE "LAN: everyone sees the same people, gangs and traffic" ON)   # (the maintainer, 2026-12-30)
if(OUTLAND_LAN_PEOPLE AND OUTLAND_LAN_RIDE AND OUTLAND_LAN_ONLINE)
    target_compile_definitions(outland_render PUBLIC OUTLAND_LAN_PEOPLE=1)
    target_sources(outland_render PRIVATE src/game/lan/LanPeople.cpp)
endif()

# The film a LAN game opens on: a drone over Verda City, the mountains and the islands, then the
# lettering over the sea (docs/lan-scene.md). Needs OUTLAND_LAN_ONLINE.
option(OUTLAND_LAN_SCENE "Open a LAN game on a drone flight over Verda" ON)   # (the maintainer, 2026-12-26)
if(OUTLAND_LAN_SCENE AND OUTLAND_LAN_ONLINE)
    set_property(SOURCE src/engine/render/Renderer.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_LAN_SCENE=1)
    target_sources(outland_render PRIVATE src/game/lan/Opening.cpp src/game/lan/OpeningSong.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_lan_scene_tests tests/unit/lan_scene/test_opening.cpp)
        target_link_libraries(outland_lan_scene_tests PRIVATE outland_render)
        target_compile_options(outland_lan_scene_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_lan_scene_tests COMMAND outland_lan_scene_tests)
    endif()
endif()

# The start-up screen (GNOMEdata) and the main menu with the island behind it (docs/title.md).
option(OUTLAND_TITLE "GNOMEdata start-up screen, and the main menu over a flight across Verda" ON)
if(OUTLAND_TITLE)
    set_property(SOURCE src/engine/render/Renderer.cpp src/game/HomeScreen.cpp APPEND PROPERTY COMPILE_DEFINITIONS OUTLAND_TITLE=1)
    target_sources(outland_render PRIVATE src/game/title/Splash.cpp src/game/title/Flight.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_title_tests tests/unit/title/test_title.cpp)
        target_link_libraries(outland_title_tests PRIVATE outland_render)
        target_compile_options(outland_title_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_title_tests COMMAND outland_title_tests)
    endif()
endif()

# Net fishing: shoals on the sea, a net that hauls itself, a skill that grows (docs/nets.md).
option(OUTLAND_NETS "Net fishing from a boat, and its levels" ON)
if(OUTLAND_NETS)
    target_compile_definitions(outland_render PUBLIC OUTLAND_NETS=1)
    target_sources(outland_render PRIVATE src/game/nets/Nets.cpp src/game/nets/NetsDraw.cpp)
    if(OUTLAND_BUILD_TESTS)
        add_executable(outland_nets_tests tests/unit/nets/test_nets.cpp)
        target_link_libraries(outland_nets_tests PRIVATE outland_render)
        target_compile_options(outland_nets_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_nets_tests COMMAND outland_nets_tests)
    endif()
endif()

if(OUTLAND_BUILD_TESTS)
    add_executable(outland_render_performance_tests tests/integration/world/test_render_performance.cpp)
    target_link_libraries(outland_render_performance_tests PRIVATE outland_render)
    target_compile_options(outland_render_performance_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_render_performance_tests COMMAND outland_render_performance_tests)
    add_executable(outland_render_benchmark tools/benchmark_world_render.cpp)
    target_link_libraries(outland_render_benchmark PRIVATE outland_render)

    enable_testing()
    if(Python3_Interpreter_FOUND)
        add_test(NAME outland_android_runtime_tests COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/platform/test_android_runtime.py")
        add_test(NAME outland_web_contact_tests COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/platform/test_web_contacts.py")
        add_test(NAME outland_platform_package_tests COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/platform/test_runtime_package.py")
    endif()

    add_executable(
        outland_tests

        tests/test_main.cpp

        tests/unit/engine/test_game_time.cpp
        tests/unit/player/test_player.cpp
        tests/unit/combat/test_health.cpp
        tests/unit/world/test_world.cpp
    )

    target_link_libraries(
        outland_tests
        PRIVATE
            outland_core
    )

    target_include_directories(
        outland_tests
        PRIVATE
            ${PROJECT_SOURCE_DIR}/tests
    )

    target_compile_options(
        outland_tests
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )

    add_test(
        NAME outland_core_tests
        COMMAND outland_tests
    )

    # Record draw/audio calls to verify environment behavior without a display.
    add_executable(outland_environment_tests
        tests/integration/world/test_verda_environment.cpp
        src/world/VerdaRegion.cpp
        src/world/roads/Joins.cpp
        src/world/assets/VerdanArchitecture.cpp
        src/world/foliage/FoliageSystem.cpp
        src/world/physics/WorldCollision.cpp
        src/world/roads/HighwayNetwork.cpp
        src/world/physics/MeshCollision.cpp
        src/world/terrain/TerrainHeight.cpp
        src/world/Highways.cpp
        src/world/MountainRoad.cpp
        src/world/SovagejoCounty.cpp
        src/world/Backroads.cpp
        src/engine/audio/EnvironmentAudio.cpp
    )
    target_include_directories(outland_environment_tests PRIVATE
        "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS}
    )
    target_compile_options(outland_environment_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(outland_environment_tests PRIVATE -UNDEBUG)
    add_test(NAME outland_environment_tests COMMAND outland_environment_tests)
    add_executable(outland_verda_layout_tests tests/integration/world/test_verda_layout.cpp)
    target_link_libraries(outland_verda_layout_tests PRIVATE outland_render)
    if(NOT OUTLAND_DEV_TOOLS)
        # Layout tests exercise DEV destinations, without shipping DevLab in releases.
        target_sources(outland_verda_layout_tests PRIVATE src/dev/DevLab.cpp)
    endif()
    target_compile_options(outland_verda_layout_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_link_options(outland_verda_layout_tests PRIVATE
        -Wl,--wrap=UploadMesh -Wl,--wrap=LoadModelFromMesh -Wl,--wrap=UnloadModel
        -Wl,--wrap=DrawModel -Wl,--wrap=DrawPlane -Wl,--wrap=IsKeyPressed)
    add_test(NAME outland_verda_layout_tests COMMAND outland_verda_layout_tests)
    add_executable(outland_combat_tests
        tests/integration/world/test_combat.cpp
        src/game/combat/CombatWorld.cpp
        src/world/physics/MeshCollision.cpp
        src/game/combat/WeaponSystem.cpp
        src/world/terrain/TerrainHeight.cpp
        src/world/Highways.cpp
        src/world/MountainRoad.cpp
        src/world/SovagejoCounty.cpp
        src/world/Backroads.cpp
    )
    target_include_directories(outland_combat_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_combat_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(outland_combat_tests PRIVATE -UNDEBUG)
    add_test(NAME outland_combat_tests COMMAND outland_combat_tests)

    add_executable(outland_grenade_feedback_tests tests/unit/combat/test_grenades_feedback.cpp
        src/game/combat/CombatFeedback.cpp src/game/combat/Grenades.cpp)
    target_include_directories(outland_grenade_feedback_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_grenade_feedback_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_grenade_feedback_tests COMMAND outland_grenade_feedback_tests)

    add_executable(outland_prompt_tests tests/unit/input/test_prompts.cpp src/input/Prompts.cpp)
    target_include_directories(outland_prompt_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
    target_compile_options(outland_prompt_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_prompt_tests COMMAND outland_prompt_tests)

    add_executable(outland_instrument_tests tests/unit/hud/test_instruments.cpp)
    target_link_libraries(outland_instrument_tests PRIVATE outland_render)
    target_compile_options(outland_instrument_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_instrument_tests COMMAND outland_instrument_tests)

    add_executable(outland_sight_tests tests/unit/combat/test_sights.cpp src/game/combat/Sights.cpp)
    target_include_directories(outland_sight_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
    target_compile_options(outland_sight_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_sight_tests COMMAND outland_sight_tests)

    add_executable(outland_gun_audio_tests tests/unit/audio/test_gun_mix.cpp)
    target_link_libraries(outland_gun_audio_tests PRIVATE outland_render)
    target_compile_options(outland_gun_audio_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_gun_audio_tests COMMAND outland_gun_audio_tests)
    add_executable(outland_combat_input_tests tests/integration/world/test_combat_input.cpp src/input/InputSystem.cpp src/input/Gamepad.cpp src/input/Bindings.cpp src/input/NativeTouch.cpp)
    target_include_directories(outland_combat_input_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_combat_input_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_combat_input_tests COMMAND outland_combat_input_tests)

    add_executable(outland_loot_ui_tests tests/integration/inventory/test_loot_ui.cpp)
    target_link_libraries(outland_loot_ui_tests PRIVATE outland_render)
    target_compile_options(outland_loot_ui_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_loot_ui_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_link_options(outland_loot_ui_tests PRIVATE
        -Wl,--wrap=GetTouchPointCount -Wl,--wrap=GetTouchPointId -Wl,--wrap=GetTouchPosition
        -Wl,--wrap=GetMousePosition -Wl,--wrap=IsMouseButtonPressed -Wl,--wrap=IsKeyPressed -Wl,--wrap=IsKeyDown)
    add_test(NAME outland_loot_ui_tests COMMAND outland_loot_ui_tests)

    add_executable(outland_play_ui_tests tests/integration/modes/test_play_ui.cpp)
    target_link_libraries(outland_play_ui_tests PRIVATE outland_render)
    target_compile_options(outland_play_ui_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_play_ui_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_link_options(outland_play_ui_tests PRIVATE
        -Wl,--wrap=GetTouchPointCount -Wl,--wrap=GetTouchPointId -Wl,--wrap=GetTouchPosition
        -Wl,--wrap=GetMousePosition -Wl,--wrap=IsMouseButtonPressed -Wl,--wrap=IsKeyPressed)
    add_test(NAME outland_play_ui_tests COMMAND outland_play_ui_tests)

    foreach(name IN ITEMS mode_sessions economy explore_flow)
        if(name STREQUAL "mode_sessions")
            set(test_source tests/integration/modes/test_mode_sessions.cpp)
        elseif(name STREQUAL "explore_flow")
            set(test_source tests/integration/modes/test_explore_flow.cpp)
        else()
            set(test_source tests/integration/inventory/test_economy.cpp)
        endif()
        add_executable(outland_${name}_tests ${test_source})
        target_link_libraries(outland_${name}_tests PRIVATE outland_render)
        target_compile_options(outland_${name}_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_${name}_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_${name}_tests COMMAND outland_${name}_tests)
    endforeach()

    add_executable(outland_loot_tests tests/integration/inventory/test_loot.cpp)
    target_link_libraries(outland_loot_tests PRIVATE outland_render)
    target_compile_options(outland_loot_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_loot_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_loot_tests COMMAND outland_loot_tests)

    if(Python3_Interpreter_FOUND)
        add_test(NAME outland_vehicle_asset_validation COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/prepare_vehicle_assets.py" --check)
    endif()
    add_executable(outland_vehicle_tests tests/integration/vehicles/test_vehicles.cpp)
    target_link_libraries(outland_vehicle_tests PRIVATE outland_render)
    target_compile_options(outland_vehicle_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_vehicle_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_vehicle_tests COMMAND outland_vehicle_tests)
    add_executable(outland_league_tests tests/integration/sports/test_league.cpp)
    target_link_libraries(outland_league_tests PRIVATE outland_render)
    target_compile_options(outland_league_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_league_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_league_tests COMMAND outland_league_tests)
    add_executable(outland_aquarium_map_tests tests/integration/world/test_aquarium_map.cpp)
    target_link_libraries(outland_aquarium_map_tests PRIVATE outland_render)
    target_compile_options(outland_aquarium_map_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_aquarium_map_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_aquarium_map_tests COMMAND outland_aquarium_map_tests)
    add_executable(outland_garage_ramp_tests tests/integration/world/test_garage_ramps.cpp)
    target_link_libraries(outland_garage_ramp_tests PRIVATE outland_render)
    target_compile_options(outland_garage_ramp_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_garage_ramp_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_garage_ramp_tests COMMAND outland_garage_ramp_tests)
    add_executable(outland_marina_tests tests/integration/world/test_marinas.cpp)
    target_link_libraries(outland_marina_tests PRIVATE outland_render)
    target_compile_options(outland_marina_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_marina_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_marina_tests COMMAND outland_marina_tests)
    add_executable(outland_parking_garage_tests tests/integration/vehicles/test_parking_garage.cpp)
    target_link_libraries(outland_parking_garage_tests PRIVATE outland_render)
    target_compile_options(outland_parking_garage_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_parking_garage_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_parking_garage_tests COMMAND outland_parking_garage_tests)
    add_executable(outland_vehicle_audio_tests tests/integration/vehicles/test_vehicle_audio.cpp)
    target_link_libraries(outland_vehicle_audio_tests PRIVATE outland_render)
    target_compile_options(outland_vehicle_audio_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_vehicle_audio_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_link_options(outland_vehicle_audio_tests PRIVATE
        -Wl,--wrap=IsAudioDeviceReady -Wl,--wrap=FileExists -Wl,--wrap=GetApplicationDirectory
        -Wl,--wrap=LoadSound -Wl,--wrap=LoadSoundFromWave -Wl,--wrap=UnloadSound -Wl,--wrap=SetSoundVolume
        -Wl,--wrap=IsSoundPlaying -Wl,--wrap=PlaySound -Wl,--wrap=StopSound
        -Wl,--wrap=SetAudioStreamBufferSizeDefault -Wl,--wrap=LoadAudioStream -Wl,--wrap=UnloadAudioStream
        -Wl,--wrap=SetAudioStreamCallback -Wl,--wrap=PlayAudioStream
        -Wl,--wrap=StopAudioStream -Wl,--wrap=SetAudioStreamVolume)
    add_test(NAME outland_vehicle_audio_tests COMMAND outland_vehicle_audio_tests)
    add_executable(outland_gossip_tests tests/unit/culture/test_gossip.cpp)
    target_link_libraries(outland_gossip_tests PRIVATE outland_render)
    target_compile_options(outland_gossip_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_gossip_tests COMMAND outland_gossip_tests)
    add_executable(outland_phone_tests tests/unit/campaign/test_phone.cpp)
    target_link_libraries(outland_phone_tests PRIVATE outland_render)
    target_compile_options(outland_phone_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_phone_tests COMMAND outland_phone_tests)
    add_executable(outland_arrival_tests tests/unit/campaign/test_arrival.cpp)
    target_link_libraries(outland_arrival_tests PRIVATE outland_render)
    target_compile_options(outland_arrival_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_arrival_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_arrival_tests COMMAND outland_arrival_tests)
    add_executable(outland_street_race_tests tests/integration/racing/test_street_race.cpp)
    target_link_libraries(outland_street_race_tests PRIVATE outland_render)
    target_compile_options(outland_street_race_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_street_race_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_street_race_tests COMMAND outland_street_race_tests)
    add_executable(outland_hud_text_tests tests/unit/culture/test_hud_text.cpp)
    target_link_libraries(outland_hud_text_tests PRIVATE outland_render)
    target_compile_options(outland_hud_text_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_hud_text_tests COMMAND outland_hud_text_tests)
    add_executable(outland_prison_day_tests tests/unit/law/test_prison_day.cpp)
    target_link_libraries(outland_prison_day_tests PRIVATE outland_render)
    target_compile_options(outland_prison_day_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_prison_day_tests COMMAND outland_prison_day_tests)
    add_executable(outland_faith_tests tests/unit/culture/test_faith.cpp)
    target_link_libraries(outland_faith_tests PRIVATE outland_render)
    target_compile_options(outland_faith_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_faith_tests COMMAND outland_faith_tests)
    add_executable(outland_engine_synth_tests tests/unit/vehicles/test_engine_synth.cpp)
    target_link_libraries(outland_engine_synth_tests PRIVATE outland_render)
    target_compile_options(outland_engine_synth_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_engine_synth_tests COMMAND outland_engine_synth_tests)
    add_executable(outland_player_stats_tests tests/unit/player/test_player_stats.cpp src/game/player/PlayerStats.cpp)
    target_include_directories(outland_player_stats_tests PRIVATE ${PROJECT_SOURCE_DIR}/include)
    target_compile_options(outland_player_stats_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_player_stats_tests COMMAND outland_player_stats_tests)
    add_executable(outland_raylib6_pose_tests tests/integration/assets/test_raylib6_pose.cpp)
    target_link_libraries(outland_raylib6_pose_tests PRIVATE outland_render)
    target_compile_options(outland_raylib6_pose_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_raylib6_pose_tests COMMAND outland_raylib6_pose_tests)

    add_executable(outland_model_cache_tests tests/integration/assets/test_model_cache.cpp src/assets/ModelCache.cpp)
    target_include_directories(outland_model_cache_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_model_cache_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_model_cache_tests COMMAND outland_model_cache_tests)

    add_executable(outland_character_renderer_tests tests/integration/assets/test_character_renderer.cpp
        src/characters/CharacterRegistry.cpp src/characters/CharacterRenderer.cpp src/characters/AnimationController.cpp src/characters/SkeletalGait.cpp src/assets/ModelCache.cpp src/world/physics/MeshCollision.cpp)
    target_include_directories(outland_character_renderer_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_character_renderer_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_character_renderer_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_character_renderer_tests COMMAND outland_character_renderer_tests)

    add_executable(outland_character_tests tests/integration/assets/test_characters.cpp)
    target_link_libraries(outland_character_tests PRIVATE outland_render)
    target_compile_options(outland_character_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_character_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_character_tests COMMAND outland_character_tests)

    add_executable(outland_npc_ai_tests tests/integration/assets/test_npc_ai.cpp)
    target_link_libraries(outland_npc_ai_tests PRIVATE outland_render)
    target_compile_options(outland_npc_ai_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_npc_ai_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_npc_ai_tests COMMAND outland_npc_ai_tests)

    add_executable(outland_mesh_collision_tests tests/integration/world/test_mesh_collision.cpp)
    target_link_libraries(outland_mesh_collision_tests PRIVATE outland_render)
    target_compile_options(outland_mesh_collision_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_mesh_collision_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_mesh_collision_tests COMMAND outland_mesh_collision_tests)
    add_executable(outland_stairwells_tests tests/integration/world/test_stairwells.cpp)
    target_link_libraries(outland_stairwells_tests PRIVATE outland_render)
    target_compile_options(outland_stairwells_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_stairwells_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_stairwells_tests COMMAND outland_stairwells_tests)

    add_executable(outland_life_tests tests/integration/life/test_life_simulation.cpp)
    target_link_libraries(outland_life_tests PRIVATE outland_render)
    target_compile_options(outland_life_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_life_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_life_tests COMMAND outland_life_tests)

    add_executable(outland_combat_bot_tests tests/integration/ai/test_combat_bots.cpp)
    target_link_libraries(outland_combat_bot_tests PRIVATE outland_render)
    target_compile_options(outland_combat_bot_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_combat_bot_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_combat_bot_tests COMMAND outland_combat_bot_tests)

    add_executable(outland_sound_bus_tests tests/integration/sound/test_sound_bus.cpp)
    target_link_libraries(outland_sound_bus_tests PRIVATE outland_render)
    target_compile_options(outland_sound_bus_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_sound_bus_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_sound_bus_tests COMMAND outland_sound_bus_tests)

    add_executable(outland_day_night_tests tests/integration/sky/test_day_night.cpp)
    target_link_libraries(outland_day_night_tests PRIVATE outland_render)
    target_compile_options(outland_day_night_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_day_night_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_day_night_tests COMMAND outland_day_night_tests)

    # Lamps, headlights and far-off towns at night (docs/day-night-lighting.md).
    add_executable(outland_night_tests tests/unit/night/test_night.cpp)
    target_link_libraries(outland_night_tests PRIVATE outland_render)
    target_compile_options(outland_night_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_night_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_night_tests COMMAND outland_night_tests)

    add_executable(outland_justice_tests tests/integration/law/test_justice.cpp)
    target_link_libraries(outland_justice_tests PRIVATE outland_render)
    target_compile_options(outland_justice_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_justice_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_justice_tests COMMAND outland_justice_tests)

    add_executable(outland_signage_tests tests/integration/culture/test_signage.cpp)
    target_link_libraries(outland_signage_tests PRIVATE outland_render)
    target_compile_options(outland_signage_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_signage_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}" $<$<BOOL:${OUTLAND_BANKA}>:OUTLAND_BANKA=1> $<$<BOOL:${OUTLAND_POLICE_HQ}>:OUTLAND_POLICE_HQ=1>)
    add_test(NAME outland_signage_tests COMMAND outland_signage_tests)

    add_executable(outland_traffic_tests tests/integration/life/test_traffic.cpp)
    target_link_libraries(outland_traffic_tests PRIVATE outland_render)
    target_compile_options(outland_traffic_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_traffic_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_traffic_tests COMMAND outland_traffic_tests)

    add_executable(outland_player_build_tests tests/integration/world/test_player_builds.cpp)
    target_link_libraries(outland_player_build_tests PRIVATE outland_render)
    target_compile_options(outland_player_build_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_player_build_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_player_build_tests COMMAND outland_player_build_tests)

    add_executable(outland_bot_driver_tests tests/integration/ai/test_bot_drivers.cpp)
    target_link_libraries(outland_bot_driver_tests PRIVATE outland_render)
    target_compile_options(outland_bot_driver_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_bot_driver_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_bot_driver_tests COMMAND outland_bot_driver_tests)
    add_executable(outland_road_audit_tests tests/integration/world/test_road_audit.cpp)
    target_link_libraries(outland_road_audit_tests PRIVATE outland_render)
    target_compile_options(outland_road_audit_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_road_audit_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_road_audit_tests COMMAND outland_road_audit_tests)
    # The same checks on the island as the game builds it, with everything laid on the map at load
    # (tests/support/InstalledWorld.hpp), and nothing there floating, buried or run into something else.
    add_test(NAME outland_installed_road_audit_tests COMMAND outland_road_audit_tests installed)
    add_executable(outland_world_guard_tests tests/integration/world/test_world_guard.cpp)
    target_link_libraries(outland_world_guard_tests PRIVATE outland_render)
    target_compile_options(outland_world_guard_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_world_guard_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_world_guard_tests COMMAND outland_world_guard_tests)
    # Where a ball game's crowd parks, at each of the five parks (BUG-052).
    add_executable(outland_ballpark_parking_tests tests/integration/sports/test_ballpark_parking.cpp)
    target_link_libraries(outland_ballpark_parking_tests PRIVATE outland_render)
    target_compile_options(outland_ballpark_parking_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_ballpark_parking_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_ballpark_parking_tests COMMAND outland_ballpark_parking_tests)
    add_test(NAME outland_ballpark_driving_tests COMMAND outland_ballpark_parking_tests drive)
    # Every shop's worker, stood clear and reached on foot from the street (BUG-009).
    if(OUTLAND_COUNTERS)
        add_executable(outland_shop_counters_tests tests/integration/world/test_shop_counters.cpp)
        target_link_libraries(outland_shop_counters_tests PRIVATE outland_render)
        target_compile_options(outland_shop_counters_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_shop_counters_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_shop_counters_tests COMMAND outland_shop_counters_tests)
    endif()
    set(OUTLAND_WORLD_PASSES HOMESTEAD SIDEWALKS GRADE QUAY DRIVEWAYS BANKA ROKA HIGHLANDS FORA_HAVENO COAST CROPS
        LONE_FARM FISH_YARDS BALLPARK_LOTS PAVEMENTS GARDEN_HOUSES HOUSEWRIGHT VERDAN_PORCH STREET_FURNITURE)
    if(OUTLAND_HOUSEWRIGHT)
        add_executable(outland_housewright_tests tests/unit/housewright/test_buildings.cpp)
        target_include_directories(outland_housewright_tests PRIVATE tests/support)
        target_link_libraries(outland_housewright_tests PRIVATE outland_render)
        target_compile_options(outland_housewright_tests PRIVATE -UNDEBUG)
        foreach(pass IN LISTS OUTLAND_WORLD_PASSES)
            if(OUTLAND_${pass})
                target_compile_definitions(outland_housewright_tests PRIVATE OUTLAND_${pass}=1)
            endif()
        endforeach()
        add_test(NAME outland_housewright_tests COMMAND outland_housewright_tests)
        set_tests_properties(outland_housewright_tests PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endif()
    foreach(pass IN LISTS OUTLAND_WORLD_PASSES)
        if(OUTLAND_${pass})
            target_compile_definitions(outland_road_audit_tests PRIVATE OUTLAND_${pass}=1)
            target_compile_definitions(outland_world_guard_tests PRIVATE OUTLAND_${pass}=1)
            target_compile_definitions(outland_ballpark_parking_tests PRIVATE OUTLAND_${pass}=1)
            if(TARGET outland_garden_orienta_tests)
                target_compile_definitions(outland_garden_orienta_tests PRIVATE OUTLAND_${pass}=1)
            endif()
            if(TARGET outland_shop_counters_tests)
                target_compile_definitions(outland_shop_counters_tests PRIVATE OUTLAND_${pass}=1)
            endif()
            if(TARGET outland_fish_yards_tests)
                target_compile_definitions(outland_fish_yards_tests PRIVATE OUTLAND_${pass}=1)
            endif()
            if(TARGET outland_paving_fill_tests)
                target_compile_definitions(outland_paving_fill_tests PRIVATE OUTLAND_${pass}=1)
            endif()
        endif()
    endforeach()
    # LAN stage 1, funny-allen's part: the starts' test (the source is added further down, outside the tests).
    if(OUTLAND_LAN_ONLINE)
        add_executable(outland_lan_starts_tests tests/unit/lan_starts/test_starts.cpp)
        target_link_libraries(outland_lan_starts_tests PRIVATE outland_render)
        target_compile_options(outland_lan_starts_tests PRIVATE -UNDEBUG)
        target_compile_definitions(outland_lan_starts_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        target_include_directories(outland_lan_starts_tests PRIVATE tests)
        foreach(pass IN LISTS OUTLAND_WORLD_PASSES)
            if(OUTLAND_${pass})
                target_compile_definitions(outland_lan_starts_tests PRIVATE OUTLAND_${pass}=1)
            endif()
        endforeach()
        add_test(NAME outland_lan_starts_tests COMMAND outland_lan_starts_tests)
    endif()
    # Lit windows from far off on every lived-in building, the new ones included.
    add_executable(outland_night_windows_tests tests/unit/night_windows/test_far_windows.cpp)
    target_link_libraries(outland_night_windows_tests PRIVATE outland_render)
    target_compile_options(outland_night_windows_tests PRIVATE -UNDEBUG)
    target_compile_definitions(outland_night_windows_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_include_directories(outland_night_windows_tests PRIVATE tests)
    foreach(pass IN LISTS OUTLAND_WORLD_PASSES)
        if(OUTLAND_${pass})
            target_compile_definitions(outland_night_windows_tests PRIVATE OUTLAND_${pass}=1)
        endif()
    endforeach()
    add_test(NAME outland_night_windows_tests COMMAND outland_night_windows_tests)
    # Every country cabin is the cottage, with room for it.
    if(OUTLAND_COUNTRY_COTTAGE)
        add_executable(outland_country_cottage_tests tests/unit/country_cottage/test_country_cottage.cpp)
        target_link_libraries(outland_country_cottage_tests PRIVATE outland_render)
        target_compile_options(outland_country_cottage_tests PRIVATE -UNDEBUG)
        target_compile_definitions(outland_country_cottage_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        target_include_directories(outland_country_cottage_tests PRIVATE tests)
        foreach(pass IN LISTS OUTLAND_WORLD_PASSES)
            if(OUTLAND_${pass})
                target_compile_definitions(outland_country_cottage_tests PRIVATE OUTLAND_${pass}=1)
            endif()
        endforeach()
        add_test(NAME outland_country_cottage_tests COMMAND outland_country_cottage_tests)
    endif()
    # BUG-058: out of every Verdan island house's back door onto its porch and down to the garden.
    if(OUTLAND_VERDAN_PORCH)
        add_executable(outland_verdan_porch_tests tests/unit/verdan_porch/test_porch.cpp)
        target_link_libraries(outland_verdan_porch_tests PRIVATE outland_render)
        target_compile_options(outland_verdan_porch_tests PRIVATE -UNDEBUG)
        target_compile_definitions(outland_verdan_porch_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        target_include_directories(outland_verdan_porch_tests PRIVATE tests)
        foreach(pass IN LISTS OUTLAND_WORLD_PASSES)
            if(OUTLAND_${pass})
                target_compile_definitions(outland_verdan_porch_tests PRIVATE OUTLAND_${pass}=1)
            endif()
        endforeach()
        add_test(NAME outland_verdan_porch_tests COMMAND outland_verdan_porch_tests)
    endif()
    # BUG-057: no cliff in the land where La Levita's corridor levelling meets the hills.
    add_executable(outland_terrain_seams_tests tests/unit/terrain_seams/test_corridor_seams.cpp)
    target_link_libraries(outland_terrain_seams_tests PRIVATE outland_render)
    target_compile_options(outland_terrain_seams_tests PRIVATE -UNDEBUG)
    add_test(NAME outland_terrain_seams_tests COMMAND outland_terrain_seams_tests)
    # BUG-047: cars ride on paving laid over the land (WorldCollision::paving), not the land beneath it.
    add_executable(outland_vehicle_paving_tests tests/unit/vehicle_paving/test_paving.cpp)
    target_link_libraries(outland_vehicle_paving_tests PRIVATE outland_render)
    target_compile_options(outland_vehicle_paving_tests PRIVATE -UNDEBUG)
    target_compile_definitions(outland_vehicle_paving_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_include_directories(outland_vehicle_paving_tests PRIVATE tests)
    foreach(pass IN LISTS OUTLAND_WORLD_PASSES)
        if(OUTLAND_${pass})
            target_compile_definitions(outland_vehicle_paving_tests PRIVATE OUTLAND_${pass}=1)
        endif()
    endforeach()
    add_test(NAME outland_vehicle_paving_tests COMMAND outland_vehicle_paving_tests)
    # LAN stage 2, step 1 (docs/lan-npcs.md): the islanders' days are the same in every game. Runs with or
    # without OUTLAND_LAN_ONLINE: it tests game::life only.
    add_executable(outland_lan_npcs_tests tests/unit/lan_npcs/test_shared_schedules.cpp)
    target_link_libraries(outland_lan_npcs_tests PRIVATE outland_render)
    target_compile_options(outland_lan_npcs_tests PRIVATE -UNDEBUG)
    target_compile_definitions(outland_lan_npcs_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_include_directories(outland_lan_npcs_tests PRIVATE tests)
    foreach(pass IN LISTS OUTLAND_WORLD_PASSES)
        if(OUTLAND_${pass})
            target_compile_definitions(outland_lan_npcs_tests PRIVATE OUTLAND_${pass}=1)
        endif()
    endforeach()
    add_test(NAME outland_lan_npcs_tests COMMAND outland_lan_npcs_tests)
    set_tests_properties(outland_lan_npcs_tests PROPERTIES TIMEOUT 900)
    # ...and near players every body and car is in the same place in every game (two games on one island).
    if(OUTLAND_LAN_PEOPLE AND OUTLAND_LAN_RIDE AND OUTLAND_LAN_ONLINE)
        add_executable(outland_lan_people_tests tests/unit/lan_npcs/test_shared_people.cpp)
        target_link_libraries(outland_lan_people_tests PRIVATE outland_render)
        target_compile_options(outland_lan_people_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_lan_people_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        target_include_directories(outland_lan_people_tests PRIVATE tests)
        foreach(pass IN LISTS OUTLAND_WORLD_PASSES)
            if(OUTLAND_${pass})
                target_compile_definitions(outland_lan_people_tests PRIVATE OUTLAND_${pass}=1)
            endif()
        endforeach()
        add_test(NAME outland_lan_people_tests COMMAND outland_lan_people_tests)
        set_tests_properties(outland_lan_people_tests PROPERTIES TIMEOUT 900)
    endif()
    # LAN online under load (funny-allen): twelve players, real time, through discovery.
    if(OUTLAND_LAN_ONLINE)
        add_executable(outland_lan_load_tests tests/integration/net/test_lan_load.cpp)
        target_link_libraries(outland_lan_load_tests PRIVATE outland_render)
        target_compile_options(outland_lan_load_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_lan_load_tests COMMAND outland_lan_load_tests)
        set_tests_properties(outland_lan_load_tests PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    endif()
    add_executable(outland_callout_tests tests/integration/law/test_callouts.cpp)
    target_link_libraries(outland_callout_tests PRIVATE outland_render)
    target_compile_options(outland_callout_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_callout_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_callout_tests COMMAND outland_callout_tests)

    add_executable(outland_street_events_tests tests/integration/street/test_street_events.cpp)
    target_link_libraries(outland_street_events_tests PRIVATE outland_render)
    target_compile_options(outland_street_events_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_street_events_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_street_events_tests COMMAND outland_street_events_tests)
    add_executable(outland_mafio_tests tests/integration/mafia/test_mafio.cpp)
    target_link_libraries(outland_mafio_tests PRIVATE outland_render)
    target_compile_options(outland_mafio_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_mafio_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_mafio_tests COMMAND outland_mafio_tests)
    add_executable(outland_endgame_tests tests/integration/mafia/test_endgame.cpp)
    target_link_libraries(outland_endgame_tests PRIVATE outland_render)
    target_compile_options(outland_endgame_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_endgame_tests COMMAND outland_endgame_tests)
    add_executable(outland_walking_man_tests tests/integration/life/test_walking_man.cpp)
    target_link_libraries(outland_walking_man_tests PRIVATE outland_render)
    target_compile_options(outland_walking_man_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_walking_man_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_walking_man_tests COMMAND outland_walking_man_tests)
    add_executable(outland_ranch_tests tests/integration/ranch/test_ranches.cpp)
    target_link_libraries(outland_ranch_tests PRIVATE outland_render)
    target_compile_options(outland_ranch_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_ranch_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_ranch_tests COMMAND outland_ranch_tests)
    add_executable(outland_road_surface_tests tests/integration/world/test_road_surfaces.cpp)
    target_link_libraries(outland_road_surface_tests PRIVATE outland_render)
    target_compile_options(outland_road_surface_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_road_surface_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_road_surface_tests COMMAND outland_road_surface_tests)

    # Where roads of two kinds meet, one gives way (BUG-034, 049, 050).
    add_executable(outland_road_joins_tests tests/unit/road_joins/test_road_joins.cpp)
    target_link_libraries(outland_road_joins_tests PRIVATE outland_render)
    target_compile_options(outland_road_joins_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_road_joins_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_road_joins_tests COMMAND outland_road_joins_tests)
    add_executable(outland_emergency_services_tests tests/integration/services/test_emergency_services.cpp)
    target_link_libraries(outland_emergency_services_tests PRIVATE outland_render)
    target_compile_options(outland_emergency_services_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_emergency_services_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_emergency_services_tests COMMAND outland_emergency_services_tests)
    add_executable(outland_aquarium_tests tests/unit/aquarium/test_aquarium.cpp)
    target_link_libraries(outland_aquarium_tests PRIVATE outland_render)
    target_compile_options(outland_aquarium_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_aquarium_tests COMMAND outland_aquarium_tests)

    add_executable(outland_towing_tests tests/unit/towing/test_towing.cpp)
    target_link_libraries(outland_towing_tests PRIVATE outland_render)
    target_compile_options(outland_towing_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_towing_tests COMMAND outland_towing_tests)
    add_executable(outland_fishing_tests tests/unit/fishing/test_fishing.cpp)
    target_link_libraries(outland_fishing_tests PRIVATE outland_render)
    target_compile_options(outland_fishing_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_fishing_tests COMMAND outland_fishing_tests)
    add_executable(outland_boat_tests tests/unit/boats/test_boats.cpp)
    target_link_libraries(outland_boat_tests PRIVATE outland_render)
    target_compile_options(outland_boat_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_boat_tests COMMAND outland_boat_tests)
    add_executable(outland_poker_tests tests/unit/casino/test_poker.cpp)
    target_link_libraries(outland_poker_tests PRIVATE outland_render)
    target_compile_options(outland_poker_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_poker_tests COMMAND outland_poker_tests)

    add_executable(outland_bus_line_tests tests/integration/transit/test_bus_line.cpp)
    target_link_libraries(outland_bus_line_tests PRIVATE outland_render)
    target_compile_options(outland_bus_line_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_bus_line_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_bus_line_tests COMMAND outland_bus_line_tests)
    add_executable(outland_levita_tests tests/integration/transit/test_levita.cpp)
    target_link_libraries(outland_levita_tests PRIVATE outland_render)
    target_compile_options(outland_levita_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_levita_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_levita_tests COMMAND outland_levita_tests)
    add_executable(outland_lan_tests tests/integration/net/test_lan.cpp)
    target_link_libraries(outland_lan_tests PRIVATE outland_render)
    target_compile_options(outland_lan_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_lan_tests COMMAND outland_lan_tests)
    add_executable(outland_campaign_tests tests/unit/campaign/test_campaign.cpp src/game/campaign/Campaign.cpp)
    target_include_directories(outland_campaign_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_campaign_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_campaign_tests COMMAND outland_campaign_tests)
    add_executable(outland_long_road_tests tests/unit/campaign/test_long_road.cpp src/game/campaign/LongRoad.cpp src/game/campaign/Campaign.cpp)
    target_include_directories(outland_long_road_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_long_road_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_long_road_tests COMMAND outland_long_road_tests)
    add_executable(outland_roadhouse_tests tests/unit/life/test_roadhouse.cpp src/game/life/Roadhouse.cpp)
    target_include_directories(outland_roadhouse_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_roadhouse_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_roadhouse_tests COMMAND outland_roadhouse_tests)
    add_executable(outland_chapters_tests tests/unit/campaign/test_chapters.cpp src/game/campaign/Campaign.cpp src/game/campaign/Chapters.cpp)
    target_include_directories(outland_chapters_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_chapters_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_chapters_tests COMMAND outland_chapters_tests)
    add_executable(outland_life_ledger_tests tests/unit/campaign/test_life.cpp)
    target_link_libraries(outland_life_ledger_tests PRIVATE outland_render)
    target_compile_options(outland_life_ledger_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_life_ledger_tests COMMAND outland_life_ledger_tests)
    add_executable(outland_royale_tests tests/unit/royale/test_royale.cpp src/game/royale/SupplyDrops.cpp src/game/royale/Medals.cpp src/game/royale/Progression.cpp)
    target_include_directories(outland_royale_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_royale_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_royale_tests COMMAND outland_royale_tests)
    add_executable(outland_autos_tests tests/unit/autos/test_autos.cpp src/game/autos/Autos.cpp)
    target_include_directories(outland_autos_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_autos_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_autos_tests COMMAND outland_autos_tests)
    add_executable(outland_radio_tests tests/unit/radio/test_radio.cpp src/game/radio/Radio.cpp)
    target_include_directories(outland_radio_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_radio_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_radio_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_radio_tests COMMAND outland_radio_tests)
    add_executable(outland_trucking_tests tests/unit/freight/test_trucking.cpp src/game/freight/Trucking.cpp)
    target_include_directories(outland_trucking_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_trucking_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_trucking_tests COMMAND outland_trucking_tests)
    add_executable(outland_career_tests tests/unit/career/test_career.cpp src/game/career/Career.cpp)
    if(OUTLAND_CASEBOOK)
        target_sources(outland_career_tests PRIVATE src/game/casebook/Payroll.cpp)
    endif()
    target_include_directories(outland_career_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_career_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_career_tests COMMAND outland_career_tests)
    add_executable(outland_territory_tests tests/unit/mafia/test_territory.cpp src/game/mafia/Territory.cpp)
    target_include_directories(outland_territory_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_territory_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_territory_tests COMMAND outland_territory_tests)
    add_executable(outland_training_camp_tests tests/unit/career/test_training_camp.cpp src/game/career/TrainingCamp.cpp)
    target_include_directories(outland_training_camp_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_training_camp_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_training_camp_tests COMMAND outland_training_camp_tests)
    add_executable(outland_highway_tests tests/integration/world/test_highways.cpp)
    target_link_libraries(outland_highway_tests PRIVATE outland_render)
    target_compile_options(outland_highway_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_highway_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_highway_tests COMMAND outland_highway_tests)
    add_executable(outland_interchange_tests tests/integration/world/test_interchanges.cpp)
    target_link_libraries(outland_interchange_tests PRIVATE outland_render)
    target_compile_options(outland_interchange_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_interchange_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_interchange_tests COMMAND outland_interchange_tests)
    add_executable(outland_route_drive_tests tests/integration/world/test_route_drive.cpp)
    target_link_libraries(outland_route_drive_tests PRIVATE outland_render)
    target_compile_options(outland_route_drive_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_route_drive_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_route_drive_tests COMMAND outland_route_drive_tests)
    add_executable(outland_road_conflict_tests tests/integration/world/test_road_conflicts.cpp)
    target_link_libraries(outland_road_conflict_tests PRIVATE outland_render)
    target_compile_options(outland_road_conflict_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_road_conflict_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_road_conflict_tests COMMAND outland_road_conflict_tests)
    add_executable(outland_signal_tests tests/integration/world/test_signals.cpp)
    target_link_libraries(outland_signal_tests PRIVATE outland_render)
    target_compile_options(outland_signal_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_signal_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_signal_tests COMMAND outland_signal_tests)
    add_executable(outland_clothing_and_furniture_tests tests/integration/interiors/test_clothing_and_furniture.cpp)
    target_link_libraries(outland_clothing_and_furniture_tests PRIVATE outland_render)
    target_compile_options(outland_clothing_and_furniture_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_clothing_and_furniture_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_clothing_and_furniture_tests COMMAND outland_clothing_and_furniture_tests)
    add_executable(outland_homes_for_sale_tests tests/integration/interiors/test_homes_for_sale.cpp)
    target_link_libraries(outland_homes_for_sale_tests PRIVATE outland_render)
    target_compile_options(outland_homes_for_sale_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_homes_for_sale_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_homes_for_sale_tests COMMAND outland_homes_for_sale_tests)
    add_executable(outland_highway_patrol_tests tests/integration/services/test_highway_patrol.cpp)
    target_link_libraries(outland_highway_patrol_tests PRIVATE outland_render)
    target_compile_options(outland_highway_patrol_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_highway_patrol_tests COMMAND outland_highway_patrol_tests)
    add_executable(outland_vehicle_jump_tests tests/integration/vehicles/test_vehicle_jump.cpp)
    target_link_libraries(outland_vehicle_jump_tests PRIVATE outland_render)
    target_compile_options(outland_vehicle_jump_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_vehicle_jump_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_vehicle_jump_tests COMMAND outland_vehicle_jump_tests)
    add_executable(outland_city_driving_tests tests/integration/vehicles/test_city_driving.cpp)
    target_link_libraries(outland_city_driving_tests PRIVATE outland_render)
    target_compile_options(outland_city_driving_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_city_driving_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_city_driving_tests COMMAND outland_city_driving_tests)
    add_executable(outland_zones_map_tests tests/integration/world/test_zones_map.cpp)
    target_link_libraries(outland_zones_map_tests PRIVATE outland_render)
    target_compile_options(outland_zones_map_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_zones_map_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_zones_map_tests COMMAND outland_zones_map_tests)
    add_executable(outland_mountain_road_tests tests/integration/world/test_mountain_road.cpp)
    target_link_libraries(outland_mountain_road_tests PRIVATE outland_render)
    target_compile_options(outland_mountain_road_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_mountain_road_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_mountain_road_tests COMMAND outland_mountain_road_tests)
    add_executable(outland_harbour_tests tests/integration/world/test_harbour.cpp)
    target_link_libraries(outland_harbour_tests PRIVATE outland_render)
    target_compile_options(outland_harbour_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_harbour_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_harbour_tests COMMAND outland_harbour_tests)
    add_executable(outland_sovagejo_county_tests tests/integration/world/test_sovagejo_county.cpp)
    target_link_libraries(outland_sovagejo_county_tests PRIVATE outland_render)
    target_compile_options(outland_sovagejo_county_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_sovagejo_county_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_sovagejo_county_tests COMMAND outland_sovagejo_county_tests)
    add_executable(outland_north_quarter_tests tests/integration/world/test_north_quarter.cpp)
    target_link_libraries(outland_north_quarter_tests PRIVATE outland_render)
    target_compile_options(outland_north_quarter_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_north_quarter_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_north_quarter_tests COMMAND outland_north_quarter_tests)
    add_executable(outland_sky_tower_tests tests/integration/world/test_sky_tower.cpp)
    target_link_libraries(outland_sky_tower_tests PRIVATE outland_render)
    target_compile_options(outland_sky_tower_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_sky_tower_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_sky_tower_tests COMMAND outland_sky_tower_tests)
    add_executable(outland_picolando_tests tests/integration/world/test_picolando.cpp)
    target_link_libraries(outland_picolando_tests PRIVATE outland_render)
    target_compile_options(outland_picolando_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_picolando_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_picolando_tests COMMAND outland_picolando_tests)
    add_executable(outland_garden_quarter_tests tests/integration/world/test_garden_quarter.cpp)
    target_link_libraries(outland_garden_quarter_tests PRIVATE outland_render)
    target_compile_options(outland_garden_quarter_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_garden_quarter_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_garden_quarter_tests COMMAND outland_garden_quarter_tests)
    add_executable(outland_helicopter_drop_tests tests/integration/modes/test_helicopter_drop.cpp)
    target_link_libraries(outland_helicopter_drop_tests PRIVATE outland_render)
    target_compile_options(outland_helicopter_drop_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_helicopter_drop_tests COMMAND outland_helicopter_drop_tests)
    add_executable(outland_pause_menu_tests tests/integration/world/test_pause_menu.cpp)
    target_link_libraries(outland_pause_menu_tests PRIVATE outland_render)
    target_compile_options(outland_pause_menu_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_pause_menu_tests COMMAND outland_pause_menu_tests)
    add_executable(outland_haptics_tests tests/unit/feel/test_haptics.cpp src/game/feel/Haptics.cpp src/platform/Haptics.cpp)
    target_include_directories(outland_haptics_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
    target_compile_options(outland_haptics_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_haptics_tests COMMAND outland_haptics_tests)

    add_executable(outland_animation_asset_tests tests/integration/assets/test_animation_assets.cpp)
    target_link_libraries(outland_animation_asset_tests PRIVATE outland_render)
    target_compile_options(outland_animation_asset_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    target_compile_definitions(outland_animation_asset_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME outland_animation_asset_tests COMMAND outland_animation_asset_tests)

    if(Python3_Interpreter_FOUND)
        add_test(NAME outland_interior_catalog_validation COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_interior_catalog.py" --check)
        add_test(NAME outland_loot_asset_validation COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/audit_loot_assets.py")
        add_test(NAME outland_survival_catalog_validation COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_survival_catalog.py" --check)
        add_test(NAME outland_generated_vehicle_models COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_truck_model.py" --check)
        add_test(NAME outland_generated_emergency_vehicles COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_emergency_vehicles.py" --check)
        add_test(NAME outland_generated_sedan COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_sedan_model.py" --check)
        add_test(NAME outland_generated_pizza_car COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_pizza_car.py" --check)
        add_test(NAME outland_generated_green_hand_car COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_green_hand_car.py" --check)
        add_test(NAME outland_generated_boats COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_boat_models.py" --check)
        add_test(NAME outland_generated_furniture COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_furniture.py" --check)
        add_test(NAME outland_generated_gang_outfits COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_gang_outfits.py" --check)
        add_test(NAME outland_generated_grenade_model COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_grenade_model.py" --check)
        add_test(NAME outland_generated_sight_models COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_sight_models.py" --check)
        add_test(NAME outland_generated_fishing_models COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_fishing_models.py" --check)
        add_test(NAME outland_generated_armour_models COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_armour_models.py" --check)
        add_test(NAME outland_generated_drop_models COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_drop_models.py" --check)
        add_test(NAME outland_generated_ranch_models COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_ranch_models.py" --check)
        add_test(NAME outland_generated_weapon_audio COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_weapon_audio.py" --check)
        add_test(NAME outland_generated_verdan_outfits COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_verdan_outfits.py" --check)
        add_test(NAME outland_city_kit_validation COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_city_kit.py" --check)
        file(GLOB OUTLAND_TRAILER_MODELS "${PROJECT_SOURCE_DIR}/assets/verda/residential/trailers/*.glb")
        add_test(NAME outland_trailer_texture_validation COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/convert_glb_jpeg_to_png.py" --check ${OUTLAND_TRAILER_MODELS})
        add_test(NAME outland_kit_slab_validation COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_kit_slabs.py" --check)
        add_test(NAME outland_starter_catalog_validation COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_starter_catalog.py" --check)
    endif()
    add_executable(outland_skeletal_gait_tests tests/integration/assets/test_skeletal_gait.cpp src/characters/SkeletalGait.cpp src/characters/AnimationController.cpp)
    target_include_directories(outland_skeletal_gait_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_skeletal_gait_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_skeletal_gait_tests COMMAND outland_skeletal_gait_tests)

    add_executable(outland_animation_tests tests/integration/assets/test_animation_controller.cpp src/characters/AnimationController.cpp)
    target_include_directories(outland_animation_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" ${RAYLIB_INCLUDE_DIRS})
    target_compile_options(outland_animation_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_animation_tests COMMAND outland_animation_tests)

    add_executable(outland_runtime_asset_tests tests/integration/assets/test_runtime_assets.cpp)
    target_link_libraries(outland_runtime_asset_tests PRIVATE outland_render)
    target_compile_options(outland_runtime_asset_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    add_test(NAME outland_runtime_asset_tests COMMAND outland_runtime_asset_tests)

    # Manual smoke target requires a display; keep headless CTest independent.
    add_executable(outland_asset_model_smoke tests/integration/assets/smoke_imported_models.cpp)
    target_link_libraries(outland_asset_model_smoke PRIVATE outland_render)
    target_compile_options(outland_asset_model_smoke PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)

    if(OUTLAND_DEV_TOOLS)
        add_executable(outland_world_kit_tests tests/integration/world/test_world_kit.cpp src/dev/VerdaWorldKit.cpp)
        target_link_libraries(outland_world_kit_tests PRIVATE outland_render)
        target_compile_options(outland_world_kit_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_world_kit_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_world_kit_tests COMMAND outland_world_kit_tests)
        add_executable(outland_navigation_tests tests/integration/navigation/test_navigation.cpp src/dev/VerdaWorldKit.cpp)
        target_link_libraries(outland_navigation_tests PRIVATE outland_render)
        target_compile_options(outland_navigation_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_navigation_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_navigation_tests COMMAND outland_navigation_tests)
        add_executable(outland_building_purpose_tests tests/integration/creator/test_building_purposes.cpp)
        target_link_libraries(outland_building_purpose_tests PRIVATE outland_render)
        target_compile_options(outland_building_purpose_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_building_purpose_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_building_purpose_tests COMMAND outland_building_purpose_tests)
        add_executable(outland_map_edits_tests tests/integration/creator/test_map_edits.cpp)
        target_link_libraries(outland_map_edits_tests PRIVATE outland_render)
        target_compile_options(outland_map_edits_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_map_edits_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_map_edits_tests COMMAND outland_map_edits_tests)

        add_executable(outland_dev_travel_tests tests/integration/vehicles/test_dev_travel.cpp)
        target_link_libraries(outland_dev_travel_tests PRIVATE outland_render)
        target_compile_options(outland_dev_travel_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_link_options(outland_dev_travel_tests PRIVATE
            -Wl,--wrap=IsKeyPressed -Wl,--wrap=GetTouchPointCount -Wl,--wrap=GetTouchPointId
            -Wl,--wrap=GetTouchPosition -Wl,--wrap=IsWindowFocused -Wl,--wrap=IsMouseButtonPressed -Wl,--wrap=GetMousePosition)
        add_test(NAME outland_dev_travel_tests COMMAND outland_dev_travel_tests)
        add_executable(outland_creator_vehicle_tests tests/integration/vehicles/test_creator_vehicles.cpp)
        target_link_libraries(outland_creator_vehicle_tests PRIVATE outland_render)
        target_compile_options(outland_creator_vehicle_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_creator_vehicle_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_creator_vehicle_tests COMMAND outland_creator_vehicle_tests)
        add_executable(outland_creator_session_tests tests/integration/creator/test_creator_session.cpp)
        target_link_libraries(outland_creator_session_tests PRIVATE outland_render)
        target_compile_options(outland_creator_session_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        add_test(NAME outland_creator_session_tests COMMAND outland_creator_session_tests)

        add_executable(outland_builder_roads_tests tests/integration/creator/test_builder_roads.cpp)
        target_link_libraries(outland_builder_roads_tests PRIVATE outland_render)
        target_compile_options(outland_builder_roads_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_builder_roads_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_builder_roads_tests COMMAND outland_builder_roads_tests)

        add_executable(outland_verdans_tests tests/integration/life/test_verdans.cpp)
        target_link_libraries(outland_verdans_tests PRIVATE outland_render)
        target_compile_options(outland_verdans_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_verdans_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        add_test(NAME outland_verdans_tests COMMAND outland_verdans_tests)

        add_executable(outland_creator_touch_tests tests/integration/creator/test_creator_touch_ui.cpp)
        target_link_libraries(outland_creator_touch_tests PRIVATE outland_render)
        target_compile_options(outland_creator_touch_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
        target_compile_definitions(outland_creator_touch_tests PRIVATE OUTLAND_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
        # Redirect input polling while retaining real raylib geometry/controller code.
        target_link_options(outland_creator_touch_tests PRIVATE
            -Wl,--wrap=GetTouchPointCount -Wl,--wrap=GetTouchPointId
            -Wl,--wrap=GetTouchPosition -Wl,--wrap=GetMousePosition
            -Wl,--wrap=IsMouseButtonPressed -Wl,--wrap=IsMouseButtonDown
            -Wl,--wrap=IsKeyPressed -Wl,--wrap=IsKeyDown -Wl,--wrap=GetCharPressed -Wl,--wrap=IsWindowFocused)
        add_test(NAME outland_creator_touch_tests COMMAND outland_creator_touch_tests)

        if(UNIX)
            add_executable(outland_creative_builder_tests tests/integration/creator/test_creative_builder.cpp)
            target_link_libraries(outland_creative_builder_tests PRIVATE outland_render)
            target_compile_options(outland_creative_builder_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
            target_link_options(outland_creative_builder_tests PRIVATE
                -Wl,--wrap=dlsym -Wl,--wrap=GetTouchPointCount -Wl,--wrap=GetTouchPointId
                -Wl,--wrap=GetTouchPosition -Wl,--wrap=GetMousePosition -Wl,--wrap=IsMouseButtonPressed
                -Wl,--wrap=IsMouseButtonDown -Wl,--wrap=IsKeyPressed -Wl,--wrap=IsKeyDown
                -Wl,--wrap=GetCharPressed -Wl,--wrap=GetKeyPressed -Wl,--wrap=IsWindowFocused)
            add_test(NAME outland_creative_builder_tests COMMAND outland_creative_builder_tests)
        endif()

        add_executable(
            outland_creator_map_tests
            tests/integration/creator/test_creator_map_io.cpp
        )

        target_link_libraries(
            outland_creator_map_tests
            PRIVATE
                outland_render
        )

        target_compile_options(
            outland_creator_map_tests
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -UNDEBUG
        )

        add_test(
            NAME outland_creator_map_tests
            COMMAND outland_creator_map_tests
        )
    endif()

    if(Python3_Interpreter_FOUND)
        add_test(NAME outland_urban_asset_completeness
            COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/audit_downloaded_assets.py" --pack urban --strict-textures)
        add_test(NAME outland_character_rig_audit
            COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/audit_character_rigs.py" --check)
        add_test(NAME outland_character_asset_completeness
            COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/audit_character_assets.py")
        add_test(NAME outland_character_catalog_validation
            COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_character_catalog.py" --check)
        add_test(NAME outland_urban_catalog_validation
            COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_urban_catalog.py" --check)
        add_test(NAME outland_downloaded_asset_geometry
            COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/audit_downloaded_assets.py")
        add_dependencies(outland_environment_tests verda_assets)
        add_test(NAME outland_asset_validation
            COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/validate_verda_kit.py"
        )
    endif()

endif()

message(STATUS "================================")
message(STATUS "OUTLAND ${PROJECT_VERSION}")

# The build's version and commit, on the title screen and at the top of outland.log
# (platform::version_label). CI passes OUTLAND_COMMIT; otherwise git is asked at configure time.
if(NOT OUTLAND_COMMIT)
    execute_process(COMMAND git rev-parse --short HEAD WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
                    OUTPUT_VARIABLE OUTLAND_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(NOT OUTLAND_COMMIT)
        set(OUTLAND_COMMIT "unknown")
    endif()
endif()
set_source_files_properties(src/platform/Log.cpp PROPERTIES COMPILE_DEFINITIONS
    "OUTLAND_VERSION=\"${PROJECT_VERSION}\";OUTLAND_COMMIT=\"${OUTLAND_COMMIT}\"")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Tests: ${OUTLAND_BUILD_TESTS}")
message(STATUS "raylib: ${RAYLIB_VERSION}")
message(STATUS "================================")
