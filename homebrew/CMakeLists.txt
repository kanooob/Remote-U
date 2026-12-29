cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED ENV{DEVKITPRO})
  message(FATAL_ERROR "Please set DEVKITPRO in your environment (export DEVKITPRO=/opt/devkitpro)")
endif()

set(CMAKE_TOOLCHAIN_FILE "$ENV{DEVKITPRO}/wut/share/wut.toolchain.cmake" CACHE PATH "wut toolchain file")

project(philips_remote VERSION 0.1.0 LANGUAGES C CXX)

include("${DEVKITPRO}/wut/share/wut.cmake" OPTIONAL)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

find_package(PkgConfig QUIET)

set(PORTLIBS_PPC "$ENV{DEVKITPRO}/portlibs/ppc")
set(PORTLIBS_WIIU "$ENV{DEVKITPRO}/portlibs/wiiu")

add_executable(philips_remote
  source/main.cpp
  source/crypto.cpp
  source/json_mini.cpp
  source/config.cpp
  source/jointspace.cpp
  source/scanner.cpp
  source/gfx.cpp
  source/ui.cpp
)

target_include_directories(philips_remote PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${PORTLIBS_WIIU}/include
  ${PORTLIBS_PPC}/include
)

target_compile_options(philips_remote PRIVATE
  -Wall
  -Wextra
  -Wno-unused-parameter
  -O2
  -ffunction-sections
  -fdata-sections
)

target_link_directories(philips_remote PRIVATE
  ${PORTLIBS_WIIU}/lib
  ${PORTLIBS_PPC}/lib
)

target_link_libraries(philips_remote PRIVATE
  curl
  mbedtls
  mbedx509
  mbedcrypto
  brotlidec
  brotlicommon
  z
  m
)

target_link_options(philips_remote PRIVATE
  -Wl,--gc-sections
)

set(WUHB_NAME "Philips Remote")
set(WUHB_SHORTNAME "Philips Remote")
set(WUHB_AUTHOR "Philips Remote Wii U")

wut_create_rpx(philips_remote)

set(WUHB_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/philips-remote.wuhb")

if(COMMAND wut_create_wuhb)
  wut_create_wuhb(philips_remote
    OUTPUT "${WUHB_OUTPUT}"
    NAME "${WUHB_NAME}"
    SHORTNAME "${WUHB_SHORTNAME}"
    AUTHOR "${WUHB_AUTHOR}"
  )
else()
  add_custom_command(TARGET philips_remote POST_BUILD
    COMMAND "$ENV{DEVKITPRO}/tools/bin/wuhbtool"
      "$<TARGET_FILE_DIR:philips_remote>/philips_remote.rpx"
      "${WUHB_OUTPUT}"
      --name="${WUHB_NAME}"
      --short-name="${WUHB_SHORTNAME}"
      --author="${WUHB_AUTHOR}"
    COMMENT "Packaging philips-remote.wuhb with wuhbtool"
  )
endif()
