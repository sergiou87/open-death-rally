cmake_minimum_required(VERSION 3.16)
project(open-death-rally C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig QUIET)

if(NINTENDO_SWITCH OR VITA OR PSP)
    # Console portlibs (devkitPro Switch / VitaSDK / PSPDEV) are static; pkg-config
    # resolves all transitive dependencies (libnx/Sce*/psp*, audio codecs, etc.).
    if(VITA)
        include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
    endif()
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
    add_library(SDL2::SDL2 ALIAS PkgConfig::SDL2)
    pkg_check_modules(SDL2_MIXER REQUIRED IMPORTED_TARGET SDL2_mixer)
    add_library(SDL2_mixer::SDL2_mixer ALIAS PkgConfig::SDL2_MIXER)
else()
    # Prefer CMake config packages (vcpkg, Linux/Windows),
    # falling back to pkg-config (Homebrew on macOS, Linux).
    find_package(SDL2 QUIET CONFIG)
    if(NOT SDL2_FOUND AND PkgConfig_FOUND)
        pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
        add_library(SDL2::SDL2 ALIAS PkgConfig::SDL2)
    elseif(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
        add_library(SDL2::SDL2 ALIAS SDL2::SDL2-static)
    endif()

    find_package(SDL2_mixer QUIET CONFIG)
    if(NOT SDL2_mixer_FOUND AND PkgConfig_FOUND)
        pkg_check_modules(SDL2_MIXER REQUIRED IMPORTED_TARGET SDL2_mixer)
        add_library(SDL2_mixer::SDL2_mixer ALIAS PkgConfig::SDL2_MIXER)
    elseif(TARGET SDL2_mixer::SDL2_mixer-static AND NOT TARGET SDL2_mixer::SDL2_mixer)
        add_library(SDL2_mixer::SDL2_mixer ALIAS SDL2_mixer::SDL2_mixer-static)
    endif()
endif()

# Standalone translation units in src/.
# Excluded because they are #included directly by src/menuui.c:
#   src/savename.c, src/loadsave.c, src/stats.c, src/racing.c, src/lobby.c
# Excluded because replaced by src/platform/:
#   src/drvmem.c, src/sndsel.c
set(DRALLY_SOURCES
    src/amigatab.c
    src/banktext.c
    src/bonustxt.c
    src/boxedge.c
    src/bpk_c.c
    src/bpkdata.c
    src/bpkreset.c
    src/carframe.c
    src/carname.c
    src/carspec.c
    src/catchup.c
    src/codedata.c
    src/config.c
    src/ctrldata.c
    src/digidata.c
    src/drvclean_c.c
    src/filechk.c
    src/fontdata.c
    src/gamevars.c
    src/globals.c
    src/glyphs.c
    src/input.c
    src/joinwait.c
    src/keymaps.c
    src/keyres.c
    src/keyvars.c
    src/main.c
    src/market.c
    src/menubox.c
    src/menudata.c
    src/menugfx.c
    src/menulabs.c
    src/menuui.c
    src/misdata.c
    src/mixcb.c
    src/mixctl.c
    src/mixdata.c
    src/mixer.c
    src/mixreset_c.c
    src/mixsetup.c
    src/mpmenu.c
    src/splitscreen.c
    src/mprank.c
    src/mptrack.c
    src/musfreq.c
    src/musicmod.c
    src/musload.c
    src/musnotes.c
    src/netgames.c
    src/nethost.c
    src/nettimer.c
    src/newgame.c
    src/objdraw.c
    src/options.c
    src/osk.c
    src/ovltext.c
    src/paldata.c
    src/partdata.c
    src/pcxhead.c
    src/picexp.c
    src/picktext.c
    src/playdata.c
    src/profsort.c
    src/quotetxt.c
    src/racecars.c
    src/racecore.c
    src/racectl.c
    src/racedef.c
    src/racefees.c
    src/racehud.c
    src/raceloop.c
    src/racemem.c
    src/raceseq.c
    src/resramp.c
    src/results.c
    src/rstmenu.c
    src/s3mload.c
    src/s3mplay.c
    src/s3mstate.c
    src/shopcar.c
    src/shopgfx.c
    src/shopinst.c
    src/shopmenu.c
    src/shopnav.c
    src/shopprof.c
    src/shoptxt.c
    src/signup.c
    src/skidmark.c
    src/smpinit.c
    src/smppad.c
    src/smpstore.c
    src/smpxor_c.c
    src/sndcfg.c
    src/snddebug.c
    src/sndplay.c
    src/softmix_c.c
    src/softpos.c
    src/statscr.c
    src/tickstep.c
    src/triangle_c.c
    src/tridata.c
    src/uidata.c
    src/upgoffer.c
    src/xmload.c
    src/xmplay.c
)

set(PLATFORM_SOURCES
    src/bss_vars.c
    src/platform/aliases.c
    src/platform/audio_sdl.c
    src/platform/data_setup.c
    src/platform/fs.c
    src/platform/input_sdl.c
    src/platform/memory.c
    src/platform/net_udp.c
    src/platform/net_upnp.c
    src/platform/platform_sdl.c
    src/platform/timer_sdl.c
    src/platform/video_sdl.c
)

add_executable(open-death-rally
    ${DRALLY_SOURCES}
    ${PLATFORM_SOURCES}
)

target_include_directories(open-death-rally PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform
)

# Generate platform-specific icons from single source of truth (assets/icon.png).
set(DRALLY_ICON_SRC "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.png")
set(DRALLY_ICON_GEN "${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_icons.py")
set(DRALLY_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
find_package(Python3 COMPONENTS Interpreter QUIET)

function(drally_generate_icon TARGET_NAME OUT_DIR RESULT_VAR)
    set(${RESULT_VAR} FALSE PARENT_SCOPE)
    if(NOT EXISTS "${DRALLY_ICON_SRC}" OR NOT Python3_FOUND)
        return()
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${DRALLY_ICON_SRC}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${DRALLY_ICON_GEN}")
    execute_process(
        COMMAND "${Python3_EXECUTABLE}" "${DRALLY_ICON_GEN}"
                --src "${DRALLY_ICON_SRC}"
                --out "${OUT_DIR}"
                --target "${TARGET_NAME}"
        RESULT_VARIABLE _icon_rc
        ERROR_VARIABLE _icon_err
    )
    if(_icon_rc EQUAL 0)
        set(${RESULT_VAR} TRUE PARENT_SCOPE)
    else()
        message(WARNING "Icon generation (${TARGET_NAME}) failed: ${_icon_err}")
    endif()
endfunction()

if(NOT NINTENDO_SWITCH AND NOT VITA AND NOT PSP)
    if(NOT APPLE)
        drally_generate_icon(sdl_header "${DRALLY_GEN_DIR}" DRALLY_SDL_ICON_OK)
        if(DRALLY_SDL_ICON_OK)
            target_include_directories(open-death-rally PRIVATE "${DRALLY_GEN_DIR}")
            target_compile_definitions(open-death-rally PRIVATE DRALLY_HAS_APP_ICON=1)
        endif()
    endif()
    if(WIN32)
        drally_generate_icon(windows "${DRALLY_GEN_DIR}" DRALLY_WIN_ICON_OK)
        if(DRALLY_WIN_ICON_OK)
            target_sources(open-death-rally PRIVATE "${DRALLY_GEN_DIR}/open-death-rally.rc")
        endif()
    elseif(APPLE)
        drally_generate_icon(macos "${DRALLY_GEN_DIR}" DRALLY_MAC_ICON_OK)
        set_target_properties(open-death-rally PROPERTIES
            MACOSX_BUNDLE TRUE
            OUTPUT_NAME "Open Death Rally"
            MACOSX_BUNDLE_BUNDLE_NAME "Open Death Rally"
            MACOSX_BUNDLE_GUI_IDENTIFIER "org.opendeathrally.game"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "1.1"
            MACOSX_BUNDLE_BUNDLE_VERSION "1.1"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
        )
        if(DRALLY_MAC_ICON_OK)
            set(DRALLY_MAC_ICNS "${DRALLY_GEN_DIR}/open-death-rally.icns")
            set_source_files_properties("${DRALLY_MAC_ICNS}" PROPERTIES
                MACOSX_PACKAGE_LOCATION "Resources"
            )
            target_sources(open-death-rally PRIVATE "${DRALLY_MAC_ICNS}")
            set_target_properties(open-death-rally PROPERTIES
                MACOSX_BUNDLE_ICON_FILE "open-death-rally.icns"
            )
        endif()
    elseif(UNIX)
        drally_generate_icon(linux "${DRALLY_GEN_DIR}" DRALLY_LINUX_ICON_OK)
    endif()
endif()

target_link_libraries(open-death-rally PRIVATE
    SDL2_mixer::SDL2_mixer
    SDL2::SDL2
)

find_library(MATH_LIBRARY m)
if(MATH_LIBRARY)
    target_link_libraries(open-death-rally PRIVATE ${MATH_LIBRARY})
endif()

if(WIN32)
    target_link_libraries(open-death-rally PRIVATE ws2_32 ole32 shell32 advapi32)
    target_compile_definitions(open-death-rally PRIVATE
        _CRT_SECURE_NO_WARNINGS
        _CRT_NONSTDC_NO_DEPRECATE
        SDL_MAIN_HANDLED
    )
endif()

if(MSVC)
    target_compile_options(open-death-rally PRIVATE /J /wd4068 /FI"${CMAKE_CURRENT_SOURCE_DIR}/src/platform/compat.h")
else()
    target_compile_options(open-death-rally PRIVATE
        -funsigned-char
        -include "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/compat.h"
        -Wno-pointer-sign
        -Wno-unused-value
        -Wno-parentheses
    )
endif()

if(NINTENDO_SWITCH)
    nx_generate_nacp(open-death-rally.nacp
        NAME "Open Death Rally"
        AUTHOR "sergiou87"
        VERSION "1.1"
    )
    drally_generate_icon(switch "${DRALLY_GEN_DIR}/switch" DRALLY_SWITCH_ICON_OK)
    if(DRALLY_SWITCH_ICON_OK)
        nx_create_nro(open-death-rally
            NACP open-death-rally.nacp
            ICON "${DRALLY_GEN_DIR}/switch/switch-icon.jpg"
        )
    else()
        nx_create_nro(open-death-rally
            NACP open-death-rally.nacp
        )
    endif()
endif()

if(VITA)
    option(DRALLY_VITA_DIAGNOSTICS "Capture PS Vita stdout/stderr to ux0:/data/drally/vita-boot.log and UDP 18194" OFF)
    enable_language(CXX)
    set_target_properties(open-death-rally PROPERTIES LINKER_LANGUAGE CXX)
    if(DRALLY_VITA_DIAGNOSTICS)
        target_sources(open-death-rally PRIVATE src/platform/vita_log.c)
        target_compile_definitions(open-death-rally PRIVATE DRALLY_VITA_DIAGNOSTICS=1)
        set_source_files_properties(src/platform/vita_log.c PROPERTIES COMPILE_DEFINITIONS _GNU_SOURCE)
    endif()
    # Reserve 64 KiB headroom after segment 0 so vita-elf-create always has
    # room for SCE metadata even when .text/.rodata ends near a 64 KiB boundary.
    target_link_options(open-death-rally PRIVATE
        -Wl,--defsym=__sce_headroom=0x10000
    )
    target_link_libraries(open-death-rally PRIVATE
        SceKernelDmacMgr_stub
        SceNet_stub
        SceNetCtl_stub
        SceSysmodule_stub
    )
    # VitaSDK's sdl2.pc links vitashark without SceShaccCgExt/taihen_stub;
    # append them to PkgConfig::SDL2 so they appear after libvitashark.a on the link line.
    if(TARGET PkgConfig::SDL2)
        set_property(TARGET PkgConfig::SDL2 APPEND PROPERTY
            INTERFACE_LINK_LIBRARIES SceShaccCgExt SceShaccCg_stub taihen_stub)
    endif()
    set(VITA_APP_NAME "Open Death Rally")
    set(VITA_TITLEID  "ODRL00001")
    set(VITA_VERSION  "01.10")
    vita_create_self(eboot.bin open-death-rally)
    foreach(_vita_asset bg.png startup.png pic0.png)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/vita/${_vita_asset}")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/vita/${_vita_asset}")
        endif()
    endforeach()
    drally_generate_icon(vita "${DRALLY_GEN_DIR}/vita" DRALLY_VITA_ICON_OK)
    if(DRALLY_VITA_ICON_OK)
        set(_DRALLY_VITA_PIC0_ARGS)
        if(EXISTS "${DRALLY_GEN_DIR}/vita/pic0.png")
            set(_DRALLY_VITA_PIC0_ARGS FILE "${DRALLY_GEN_DIR}/vita/pic0.png" sce_sys/pic0.png)
        endif()
        vita_create_vpk(open-death-rally.vpk ${VITA_TITLEID} eboot.bin
            VERSION ${VITA_VERSION}
            NAME ${VITA_APP_NAME}
            FILE "${DRALLY_GEN_DIR}/vita/icon0.png" sce_sys/icon0.png
            ${_DRALLY_VITA_PIC0_ARGS}
            FILE "${DRALLY_GEN_DIR}/vita/bg.png" sce_sys/livearea/contents/bg.png
            FILE "${DRALLY_GEN_DIR}/vita/startup.png" sce_sys/livearea/contents/startup.png
            FILE "${DRALLY_GEN_DIR}/vita/template.xml" sce_sys/livearea/contents/template.xml
        )
    else()
        vita_create_vpk(open-death-rally.vpk ${VITA_TITLEID} eboot.bin
            VERSION ${VITA_VERSION}
            NAME ${VITA_APP_NAME}
        )
    endif()
endif()

if(PSP)
    # psp-gcc specs already link psputility, psprtc, pspnet_inet, and
    # pspnet_resolver in canonical order at the end; only pspnet and
    # pspnet_apctl need to be appended after SDL2.
    set_property(TARGET PkgConfig::SDL2 APPEND PROPERTY INTERFACE_LINK_LIBRARIES
        pspnet pspnet_apctl)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/psp/icon0.png")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/psp/icon0.png")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/vita/bg.png")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/vita/bg.png")
    endif()
    drally_generate_icon(psp "${DRALLY_GEN_DIR}/psp" DRALLY_PSP_ICON_OK)
    if(DRALLY_PSP_ICON_OK)
        create_pbp_file(
            TARGET open-death-rally
            TITLE "Open Death Rally"
            VERSION "01.00"
            ICON_PATH "${DRALLY_GEN_DIR}/psp/icon0.png"
            BACKGROUND_PATH "${DRALLY_GEN_DIR}/psp/pic1.png"
            MEMSIZE 1
            BUILD_PRX
        )
    else()
        create_pbp_file(
            TARGET open-death-rally
            TITLE "Open Death Rally"
            VERSION "01.00"
            MEMSIZE 1
            BUILD_PRX
        )
    endif()
endif()
