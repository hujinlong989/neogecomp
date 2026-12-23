# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
# libogg 1.3.5 and libvorbis 1.3.7 (BSD-3-Clause, THIRD_PARTY_NOTICES.md): the Ogg Vorbis encoder that writes a custom
# soundtrack made from a Neo Geo CD (port/ngcd_soundtrack.cpp). Their release archives, downloaded at configure time
# and checked against their SHA-256, compiled as they are into one static library, ogg_vorbis (their own builds not
# used: libvorbis's looks for an installed libogg). Include once.
include_guard(GLOBAL)
include(FetchContent)
FetchContent_Declare(libogg
    URL https://github.com/xiph/ogg/releases/download/v1.3.5/libogg-1.3.5.tar.gz
    URL_HASH SHA256=0eb4b4b9420a0f51db142ba3f9c64b333f826532dc0f48c6410ae51f4799b664
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_Declare(libvorbis
    URL https://github.com/xiph/vorbis/releases/download/v1.3.7/libvorbis-1.3.7.tar.gz
    URL_HASH SHA256=0e982409a9c3fc82ee06e08205b1355e5c6aa4c36bca58146ef399621b0ce5ab
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_GetProperties(libogg)
if(NOT libogg_POPULATED)
  FetchContent_Populate(libogg)
endif()
FetchContent_GetProperties(libvorbis)
if(NOT libvorbis_POPULATED)
  FetchContent_Populate(libvorbis)
endif()
# (libogg's config_types.h, which its configure step would write: the sizes from <stdint.h>)
set(OGG_CONFIG_DIR "${CMAKE_CURRENT_BINARY_DIR}/ogg_config")
file(WRITE "${OGG_CONFIG_DIR}/ogg/config_types.h"
"#ifndef __CONFIG_TYPES_H__\n#define __CONFIG_TYPES_H__\n#include <stdint.h>\ntypedef int16_t ogg_int16_t;\ntypedef uint16_t ogg_uint16_t;\ntypedef int32_t ogg_int32_t;\ntypedef uint32_t ogg_uint32_t;\ntypedef int64_t ogg_int64_t;\ntypedef uint64_t ogg_uint64_t;\n#endif\n")
set(VORBIS_LIB "${libvorbis_SOURCE_DIR}/lib")
add_library(ogg_vorbis STATIC
    "${libogg_SOURCE_DIR}/src/bitwise.c" "${libogg_SOURCE_DIR}/src/framing.c"
    ${VORBIS_LIB}/analysis.c ${VORBIS_LIB}/bitrate.c ${VORBIS_LIB}/block.c ${VORBIS_LIB}/codebook.c
    ${VORBIS_LIB}/envelope.c ${VORBIS_LIB}/floor0.c ${VORBIS_LIB}/floor1.c ${VORBIS_LIB}/info.c
    ${VORBIS_LIB}/lookup.c ${VORBIS_LIB}/lpc.c ${VORBIS_LIB}/lsp.c ${VORBIS_LIB}/mapping0.c ${VORBIS_LIB}/mdct.c
    ${VORBIS_LIB}/psy.c ${VORBIS_LIB}/registry.c ${VORBIS_LIB}/res0.c ${VORBIS_LIB}/sharedbook.c
    ${VORBIS_LIB}/smallft.c ${VORBIS_LIB}/synthesis.c ${VORBIS_LIB}/vorbisenc.c ${VORBIS_LIB}/window.c)
target_include_directories(ogg_vorbis PUBLIC "${libogg_SOURCE_DIR}/include" "${OGG_CONFIG_DIR}" "${libvorbis_SOURCE_DIR}/include"
    PRIVATE ${VORBIS_LIB})
target_compile_options(ogg_vorbis PRIVATE -w)
set_target_properties(ogg_vorbis PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(UNIX AND NOT APPLE)
  target_link_libraries(ogg_vorbis PRIVATE m)
endif()
