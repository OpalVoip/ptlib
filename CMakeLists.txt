# Optional dependencies can come from vcpkg. On Windows the toolchain is
# selected automatically when a checkout can be found. Elsewhere, point
# CMake at one:
#   cmake -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake
# Default manifest features are openssl, expat, sdl2, and ffmpeg. On Windows,
# sasl, pcap, lua, gstreamer, and aws-sdk are added. Other features are in
# vcpkg.json.
#
# The default target is Release. Other targets:
#   cmake --build build --target debug   # Debug tree in build/debug
#   cmake --build build --target both     # Release and Debug
cmake_minimum_required(VERSION 3.16)

# vcpkg's FindFFMPEG calls append_dependencies(NAMES ""). That trips CMP0174
# unless the default is set before project() (function-local policy is ignored
# once the find module runs through the vcpkg wrapper).
if(POLICY CMP0174)
  cmake_policy(SET CMP0174 NEW)
endif()
set(CMAKE_POLICY_DEFAULT_CMP0174 NEW)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/PTLibVcpkg.cmake")

# A machine-wide "vcpkg integrate install" notices vcpkg.json and, with
# manifest mode off, prints a warning on every MSBuild invocation. CMake
# selects the libraries, so the generated projects do not use that integration.
list(APPEND CMAKE_VS_GLOBALS "VcpkgEnabled=false")

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/version.h" _ptlib_version_h)
string(REGEX MATCH "#define MAJOR_VERSION ([0-9]+)" _ "${_ptlib_version_h}")
set(PTLIB_VERSION_MAJOR "${CMAKE_MATCH_1}")
string(REGEX MATCH "#define MINOR_VERSION ([0-9]+)" _ "${_ptlib_version_h}")
set(PTLIB_VERSION_MINOR "${CMAKE_MATCH_1}")
string(REGEX MATCH "#define PATCH_VERSION ([0-9]+)" _ "${_ptlib_version_h}")
set(PTLIB_VERSION_PATCH "${CMAKE_MATCH_1}")
string(REGEX MATCH "#define OEM_VERSION ([0-9]+)" _ "${_ptlib_version_h}")
set(PTLIB_VERSION_OEM "${CMAKE_MATCH_1}")
string(REGEX MATCH "#define BUILD_TYPE ([A-Za-z]+)" _ "${_ptlib_version_h}")
set(_ptlib_build_type "${CMAKE_MATCH_1}")

set(PTLIB_VERSION "${PTLIB_VERSION_MAJOR}.${PTLIB_VERSION_MINOR}.${PTLIB_VERSION_PATCH}")
if(_ptlib_build_type STREQUAL "AlphaCode")
  string(APPEND PTLIB_VERSION "-alpha")
elseif(_ptlib_build_type STREQUAL "BetaCode")
  string(APPEND PTLIB_VERSION "-beta")
endif()

# configure --enable-minsize. Set before project() so a vcpkg manifest does
# not install the default features that this switch turns off. jpeg stays,
# matching configure.ac, which does not disable it.
if(PTLIB_MINSIZE)
  set(VCPKG_MANIFEST_NO_DEFAULT_FEATURES ON)
  if(NOT VCPKG_MANIFEST_FEATURES)
    set(VCPKG_MANIFEST_FEATURES jpeg)
  endif()
endif()
ptlib_vcpkg_windows_features()
if(PTLIB_OPALMIN)
  set(_ptlib_vcpkg_features "${VCPKG_MANIFEST_FEATURES}")
  if(NOT _ptlib_vcpkg_features AND DEFINED ENV{VCPKG_MANIFEST_FEATURES})
    set(_ptlib_vcpkg_features "$ENV{VCPKG_MANIFEST_FEATURES}")
  endif()
  string(REPLACE "," ";" _ptlib_vcpkg_features "${_ptlib_vcpkg_features}")
  list(REMOVE_ITEM _ptlib_vcpkg_features ldap sasl)
  set(VCPKG_MANIFEST_FEATURES "${_ptlib_vcpkg_features}")
  unset(_ptlib_vcpkg_features)
endif()

project(PTLib
  VERSION "${PTLIB_VERSION_MAJOR}.${PTLIB_VERSION_MINOR}.${PTLIB_VERSION_PATCH}"
  DESCRIPTION "Portable Tools Library"
  LANGUAGES C CXX)

# Single-config generators (Makefiles, Ninja) have no build type until one is
# chosen. Release stays the default target; debug and both are added below.
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING
    "Build type for the default target. The debug and both targets build Debug separately."
    FORCE)
  set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
    Release Debug RelWithDebInfo MinSizeRel)
endif()
if(CMAKE_GENERATOR STREQUAL "Ninja Multi-Config" AND NOT CMAKE_DEFAULT_BUILD_TYPE)
  set(CMAKE_DEFAULT_BUILD_TYPE Release CACHE STRING
    "Configuration built by default for the Ninja Multi-Config generator." FORCE)
endif()

if(APPLE)
  enable_language(OBJCXX)
endif()

if(NOT DEFINED PTLIB_CXX_STANDARD AND DEFINED CMAKE_CXX_STANDARD)
  set(_ptlib_cxx_default "${CMAKE_CXX_STANDARD}")
else()
  set(_ptlib_cxx_default 20)
endif()
set(PTLIB_CXX_STANDARD "${_ptlib_cxx_default}" CACHE STRING
  "C++ standard for PTLib and for code that includes its headers")
set_property(CACHE PTLIB_CXX_STANDARD PROPERTY STRINGS 17 20 23)
if(NOT PTLIB_CXX_STANDARD MATCHES "^(17|20|23)$")
  message(FATAL_ERROR "PTLIB_CXX_STANDARD must be 17, 20, or 23")
endif()
if(PTLIB_CXX_STANDARD EQUAL 23 AND CMAKE_VERSION VERSION_LESS 3.20)
  message(FATAL_ERROR "PTLIB_CXX_STANDARD=23 requires CMake 3.20 or newer")
endif()
unset(_ptlib_cxx_default)
set(CMAKE_CXX_STANDARD "${PTLIB_CXX_STANDARD}")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# MSVC defaults __cplusplus to 199711L unless this is set. ptlib/atomic.h
# uses P_CXX_STANDARD from the config header, and falls back to __cplusplus
# when that macro is absent.
# /FS serialises writes to a shared vc*.pdb under parallel Debug compiles.
if(MSVC)
  add_compile_options(/Zc:__cplusplus /FS)
  # Maximum warning level. Drop CMake's default /W3 so /Wall does not clash (D9025).
  string(REGEX REPLACE "/W[0-4]" "" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
  string(REGEX REPLACE "/W[0-4]" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
  add_compile_options(/Wall)
endif()
# cmake --build --parallel N is msbuild /m:N. That switch schedules projects,
# and this tree is one vcxproj, so the sources would still compile one at a
# time. UseMultiToolTask makes /m the limit on cl.exe instead.
if(MSVC)
  list(APPEND CMAKE_VS_GLOBALS
    "UseMultiToolTask=true"
    "EnforceProcessCountAcrossBuilds=true")
endif()

if(NOT DEFINED BUILD_SHARED_LIBS)
  set(BUILD_SHARED_LIBS ON)
endif()

# make/my_macros.m4 links MinGW and Cygwin DLLs with -shared -Wl,--kill-at.
# -shared exports every global symbol. --kill-at strips the stdcall @N suffix
# so the import library matches the undecorated names in the headers.
# CMake already passes -shared. MSVC exports nothing unless a symbol is
# marked dllexport or listed in a module definition, and then it writes no
# import library. WINDOWS_EXPORT_ALL_SYMBOLS is that same export-all link.
if(MINGW OR CYGWIN)
  string(APPEND CMAKE_SHARED_LINKER_FLAGS " -Wl,--kill-at")
  string(APPEND CMAKE_MODULE_LINKER_FLAGS " -Wl,--kill-at")
elseif(MSVC)
  set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

set(PTLIB_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(cmake/PTLibConfigHeader.cmake)

find_package(Threads REQUIRED)

include(cmake/PTLibPlatform.cmake)
include(cmake/PTLibOptions.cmake)

set(PTLIB_FESTIVAL_ENABLED FALSE)
if(PTLIB_TEXT_TO_SPEECH AND NOT PTLIB_PLATFORM_SOURCES STREQUAL "msos")
  check_include_files("festival/festival.h" PTLIB_HAVE_FESTIVAL_H)
  if(PTLIB_HAVE_FESTIVAL_H)
    set(PTLIB_FESTIVAL_ENABLED TRUE)
    ptlib_define(P_FESTIVAL 1)
  endif()
endif()

find_package(BISON QUIET)
if(BISON_FOUND AND BISON_VERSION VERSION_GREATER_EQUAL "3.0")
  bison_target(PTLibGetdate
    "${PTLIB_SOURCE_DIR}/src/ptlib/common/getdate.y"
    "${CMAKE_CURRENT_BINARY_DIR}/getdate.c")
  set(PTLIB_GETDATE_SOURCE "${BISON_PTLibGetdate_OUTPUT_SOURCE}")
else()
  set(PTLIB_GETDATE_SOURCE "${PTLIB_SOURCE_DIR}/src/ptlib/common/getdate.tab.c")
endif()
# Bison generated parser, so do not report its warnings
if(MSVC)
  set_source_files_properties("${PTLIB_GETDATE_SOURCE}" PROPERTIES COMPILE_OPTIONS /W0)
else()
  set_source_files_properties("${PTLIB_GETDATE_SOURCE}" PROPERTIES COMPILE_OPTIONS -w)
endif()

find_package(Git QUIET)
set(PTLIB_GIT_COMMIT "")
if(GIT_FOUND)
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" rev-parse --short=12 HEAD
    WORKING_DIRECTORY "${PTLIB_SOURCE_DIR}"
    OUTPUT_VARIABLE PTLIB_GIT_COMMIT
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
endif()
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/include")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/include/revision.h"
"/* Generated by CMake. */
#ifndef _PTLib_REVISION_H
#define _PTLib_REVISION_H
#define SVN_REVISION 0
#define GIT_COMMIT \"${PTLIB_GIT_COMMIT}\"
#endif
")

# The config header's MSVC include_alias paths belong to the Visual Studio
# projects. This build passes headers and libraries on the command line.
ptlib_define(P_CMAKE 1)
ptlib_define(P_CXX_STANDARD ${PTLIB_CXX_STANDARD})

ptlib_write_config_header(
  "${PTLIB_SOURCE_DIR}/include/ptlib_config.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/include/ptlib_config.h")

include(cmake/PTLibSources.cmake)
ptlib_collect_sources(PTLIB_SOURCES)

add_library(ptlib ${PTLIB_SOURCES})
add_library(PTLib::ptlib ALIAS ptlib)

# List headers in the IDE projects. They are not compiled.
file(GLOB_RECURSE _ptlib_headers CONFIGURE_DEPENDS
  "${PTLIB_SOURCE_DIR}/include/*.h"
  "${PTLIB_SOURCE_DIR}/include/*.inl")
list(FILTER _ptlib_headers EXCLUDE REGEX "/include/ptlib/(msos|unix)/")
file(GLOB_RECURSE _ptlib_platform_headers CONFIGURE_DEPENDS
  "${PTLIB_SOURCE_DIR}/include/ptlib/${PTLIB_PLATFORM_SOURCES}/*.h"
  "${PTLIB_SOURCE_DIR}/include/ptlib/${PTLIB_PLATFORM_SOURCES}/*.inl")
target_sources(ptlib PRIVATE ${_ptlib_headers} ${_ptlib_platform_headers}
  "${CMAKE_CURRENT_BINARY_DIR}/include/ptlib_config.h")
source_group(TREE "${PTLIB_SOURCE_DIR}/include" PREFIX "Header Files"
  FILES ${_ptlib_headers} ${_ptlib_platform_headers})
if(BUILD_SHARED_LIBS AND MSVC)
  target_compile_definitions(ptlib PRIVATE PTLIB_EXPORTS)
  target_compile_definitions(ptlib INTERFACE PTLIB_SHARED)
endif()
# Unix: libpt, debug libpt_d, static libpt_s / libpt_d_s.
# 64-bit MSVC matches the Visual Studio projects: ptlib64 / ptlib64d, and
# ptlib64s / ptlib64sd for the static library, so both configurations can
# share one directory. Other Windows toolchains keep pt.
set(_ptlib_output pt)
set(_ptlib_output_debug pt)
if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 8)
  if(BUILD_SHARED_LIBS)
    set(_ptlib_output ptlib64)
    set(_ptlib_output_debug ptlib64d)
  else()
    set(_ptlib_output ptlib64s)
    set(_ptlib_output_debug ptlib64sd)
  endif()
elseif(NOT WIN32)
  if(BUILD_SHARED_LIBS)
    set(_ptlib_output_debug pt_d)
  else()
    set(_ptlib_output pt_s)
    set(_ptlib_output_debug pt_d_s)
  endif()
endif()
set_target_properties(ptlib PROPERTIES
  OUTPUT_NAME "${_ptlib_output}"
  OUTPUT_NAME_DEBUG "${_ptlib_output_debug}"
  VERSION "${PROJECT_VERSION}"
  SOVERSION "${PTLIB_VERSION_MAJOR}"
  POSITION_INDEPENDENT_CODE ON
  CXX_STANDARD "${PTLIB_CXX_STANDARD}"
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF)

target_include_directories(ptlib
  PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
    "$<BUILD_INTERFACE:${PTLIB_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

target_compile_definitions(ptlib
  PUBLIC
    "PTRACING=${PTLIB_PTRACING}"
  PRIVATE
    _REENTRANT)

if(NOT PTLIB_EXCEPTIONS)
  if(MSVC)
    target_compile_options(ptlib PRIVATE /EHs-c-)
  else()
    target_compile_options(ptlib PRIVATE -fno-exceptions)
  endif()
endif()
# The selected standard applies to this library and to projects that link it.
# Headers such as ptlib/atomic.h follow P_CXX_STANDARD from ptlib_config.h.
target_compile_features(ptlib PUBLIC cxx_std_${PTLIB_CXX_STANDARD})
# MSVC leaves __cplusplus defined as 199711L unless this switch is set.
# PUBLIC puts it on this target and on every project that links it.
if(MSVC)
  target_compile_options(ptlib PUBLIC $<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>)
endif()

if(NOT PTLIB_USE_SYSTEM_REGEX)
  set_source_files_properties(
    "${PTLIB_SOURCE_DIR}/src/ptlib/common/regex/regcomp.c"
    "${PTLIB_SOURCE_DIR}/src/ptlib/common/regex/regexec.c"
    "${PTLIB_SOURCE_DIR}/src/ptlib/common/regex/regerror.c"
    "${PTLIB_SOURCE_DIR}/src/ptlib/common/regex/regfree.c"
    PROPERTIES COMPILE_DEFINITIONS POSIX_MISTAKE)
  target_include_directories(ptlib PRIVATE
    "${PTLIB_SOURCE_DIR}/src/ptlib/common/regex")
endif()
if(PTLIB_V8_ENABLED AND PTLIB_V8_INCLUDE)
  target_include_directories(ptlib PRIVATE "${PTLIB_V8_INCLUDE}")
endif()
if(PTLIB_PORTMIXER_ENABLED AND PTLIB_PORTMIXER_INCLUDE)
  target_include_directories(ptlib PUBLIC "${PTLIB_PORTMIXER_INCLUDE}")
endif()
if(PTLIB_LUA_ENABLED AND PTLIB_LUA_INCLUDE)
  # A prefix such as /opt/local/include also contains GNU libiconv's iconv.h,
  # which renames iconv_open to libiconv_open. Keep that directory on lua.cxx
  # so the rest of the library includes the iconv that it links.
  set_property(SOURCE "${PTLIB_SOURCE_DIR}/src/ptclib/lua.cxx"
    APPEND PROPERTY INCLUDE_DIRECTORIES ${PTLIB_LUA_INCLUDE})
endif()
if(PTLIB_PCAP_ENABLED AND PTLIB_PCAP_INCLUDE)
  target_include_directories(ptlib PRIVATE "${PTLIB_PCAP_INCLUDE}")
endif()

target_link_libraries(ptlib PUBLIC Threads::Threads)
if(CMAKE_DL_LIBS)
  target_link_libraries(ptlib PUBLIC ${CMAKE_DL_LIBS})
endif()
if(PTLIB_ICONV_LINK)
  target_link_libraries(ptlib PUBLIC ${PTLIB_ICONV_LINK})
endif()
if(PTLIB_LINK_LIBRARIES)
  target_link_libraries(ptlib PUBLIC ${PTLIB_LINK_LIBRARIES})
endif()
if(PTLIB_PRIVATE_LINK_LIBRARIES)
  # Shared: keep FFmpeg out of the export set. Static: consumers must link it.
  if(BUILD_SHARED_LIBS)
    target_link_libraries(ptlib PRIVATE ${PTLIB_PRIVATE_LINK_LIBRARIES})
  else()
    target_link_libraries(ptlib PUBLIC ${PTLIB_PRIVATE_LINK_LIBRARIES})
  endif()
endif()

if(PTLIB_IS_APPLE)
  target_link_libraries(ptlib PUBLIC
    "-framework AudioToolbox"
    "-framework CoreAudio"
    "-framework AudioUnit"
    "-framework CoreServices"
    "-framework SystemConfiguration"
    "-framework Foundation"
    "-framework AVFoundation"
    "-framework CoreMedia"
    "-framework CoreVideo"
    "-framework Cocoa"
    objc)
endif()

if(WIN32)
  # MinGW ignores #pragma comment(lib), so the Windows import libraries
  # those pragmas name are listed here.
  # mpr: WNetAddConnection. psapi: GetProcessMemoryInfo.
  # crypt32: certificate store. vfw32: AVIFile.
  # winmm: wave/mixer/mmio. dnsapi: DnsQuery.
  target_link_libraries(ptlib PUBLIC
    ws2_32 iphlpapi wer mpr psapi crypt32 vfw32 winmm dnsapi)
endif()

add_subdirectory(plugins)
if(PTLIB_BUILD_SAMPLES)
  add_subdirectory(samples)
endif()

set(_ptlib_include_os "${PTLIB_PLATFORM_SOURCES}")
install(TARGETS ptlib
  EXPORT PTLibTargets
  ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES
  "${PTLIB_SOURCE_DIR}/include/ptlib.h"
  "${PTLIB_SOURCE_DIR}/include/ptlib_wx.h"
  "${CMAKE_CURRENT_BINARY_DIR}/include/ptlib_config.h"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(DIRECTORY "${PTLIB_SOURCE_DIR}/include/ptlib/"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/ptlib"
  FILES_MATCHING PATTERN "*.h" PATTERN "*.inl"
  PATTERN "unix/*" EXCLUDE
  PATTERN "msos/*" EXCLUDE)
install(DIRECTORY "${PTLIB_SOURCE_DIR}/include/ptlib/${_ptlib_include_os}/"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/ptlib/${_ptlib_include_os}")
install(DIRECTORY "${PTLIB_SOURCE_DIR}/include/ptclib/"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/ptclib"
  FILES_MATCHING PATTERN "*.h" PATTERN "*.inl")

file(READ "${PTLIB_SOURCE_DIR}/ptlib.pc.in" _ptlib_pc)
string(REGEX REPLACE "\r?\nmakedir=@makedir@\r?\n" "\n" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@PTLIB_VERSION@" "${PTLIB_VERSION}" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@prefix@" "${CMAKE_INSTALL_PREFIX}" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@exec_prefix@" "${CMAKE_INSTALL_PREFIX}" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@libdir@" "${CMAKE_INSTALL_FULL_LIBDIR}" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@includedir@" "${CMAKE_INSTALL_FULL_INCLUDEDIR}" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@datarootdir@" "${CMAKE_INSTALL_FULL_DATAROOTDIR}" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@target_cpu@" "${CMAKE_SYSTEM_PROCESSOR}" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@target_os@" "${CMAKE_SYSTEM_NAME}" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@target@" "${CMAKE_SYSTEM_NAME}_${CMAKE_SYSTEM_PROCESSOR}" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@CPPFLAGS@" "" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@CFLAGS@" "" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@CXXFLAGS@" "" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@LDFLAGS@" "" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@LIBS@" "" _ptlib_pc "${_ptlib_pc}")
string(REPLACE "@CPLUSPLUS_STD@" "-std=c++${PTLIB_CXX_STANDARD}" _ptlib_pc "${_ptlib_pc}")
set(_ptlib_pc_lib "${_ptlib_output}")
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(_ptlib_pc_lib "${_ptlib_output_debug}")
endif()
string(REPLACE "-lpt\${suffix}" "-l${_ptlib_pc_lib}" _ptlib_pc "${_ptlib_pc}")

macro(ptlib_pc_set name enabled)
  set(_pc_value no)
  if(${enabled})
    set(_pc_value yes)
  endif()
  string(REPLACE "@${name}@" "${_pc_value}" _ptlib_pc "${_ptlib_pc}")
endmacro()

ptlib_pc_set(PTLIB_IPV6 PTLIB_IPV6)
ptlib_pc_set(PTLIB_DNS_RESOLVER PTLIB_RESOLVER_ENABLED)
ptlib_pc_set(PTLIB_PCAP PTLIB_PCAP_ENABLED)
ptlib_pc_set(PTLIB_OPENSSL PTLIB_SSL_ENABLED)
ptlib_pc_set(PTLIB_OPENLDAP PTLIB_OPENLDAP_ENABLED)
ptlib_pc_set(PTLIB_SASL PTLIB_SASL_ENABLED)
ptlib_pc_set(PTLIB_SASL2 PTLIB_SASL_ENABLED)
ptlib_pc_set(PTLIB_EXPAT PTLIB_EXPAT_ENABLED)
ptlib_pc_set(PTLIB_REGEX PTLIB_USE_SYSTEM_REGEX)
ptlib_pc_set(PTLIB_SDL PTLIB_SDL_ENABLED)
ptlib_pc_set(PTLIB_TTS PTLIB_TEXT_TO_SPEECH)
ptlib_pc_set(PTLIB_ASN PTLIB_ASN)
ptlib_pc_set(PTLIB_STUN PTLIB_STUN)
ptlib_pc_set(PTLIB_PIPECHAN PTLIB_PIPECHAN)
ptlib_pc_set(PTLIB_DTMF PTLIB_DTMF)
ptlib_pc_set(PTLIB_WAVFILE PTLIB_WAVFILE)
ptlib_pc_set(PTLIB_SOCKS PTLIB_SOCKS)
ptlib_pc_set(PTLIB_FTP PTLIB_FTP)
ptlib_pc_set(PTLIB_SNMP PTLIB_SNMP)
ptlib_pc_set(PTLIB_TELNET PTLIB_TELNET)
ptlib_pc_set(PTLIB_CLI PTLIB_CLI)
ptlib_pc_set(PTLIB_SERIAL PTLIB_SERIAL)
ptlib_pc_set(PTLIB_POP3SMTP PTLIB_POP3SMTP)
ptlib_pc_set(PTLIB_AUDIO PTLIB_AUDIO)
ptlib_pc_set(PTLIB_VIDEO PTLIB_VIDEO)
ptlib_pc_set(PTLIB_SHM_VIDEO PTLIB_SHM_VIDEO)
ptlib_pc_set(PTLIB_VXML PTLIB_VXML)
ptlib_pc_set(PTLIB_JABBER PTLIB_JABBER)
ptlib_pc_set(PTLIB_XMLRPC PTLIB_XMLRPC)
ptlib_pc_set(PTLIB_SOAP PTLIB_SOAP)
ptlib_pc_set(PTLIB_URL PTLIB_URL)
ptlib_pc_set(PTLIB_HTTP PTLIB_HTTP)
ptlib_pc_set(PTLIB_HTTPFORMS PTLIB_HTTPFORMS)
ptlib_pc_set(PTLIB_HTTPSVC PTLIB_HTTPSVC)
ptlib_pc_set(PTLIB_CONFIG_FILE PTLIB_CONFIG_FILE)
ptlib_pc_set(PTLIB_VIDFILE PTLIB_VIDFILE)
ptlib_pc_set(PTLIB_ODBC PTLIB_ODBC_ENABLED)
ptlib_pc_set(PTLIB_GSTREAMER PTLIB_GSTREAMER_ENABLED)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/ptlib.pc" "${_ptlib_pc}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/ptlib.pc"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig")

get_property(_ptlib_dep_calls GLOBAL PROPERTY PTLIB_CMAKE_DEPENDENCY_CALLS)
if(_ptlib_dep_calls)
  list(JOIN _ptlib_dep_calls "\n" PTLIB_CMAKE_DEPENDENCY_CALLS)
else()
  set(PTLIB_CMAKE_DEPENDENCY_CALLS "")
endif()
get_property(_ptlib_snippets GLOBAL PROPERTY PTLIB_CMAKE_EXTRA_SNIPPETS)
if(_ptlib_snippets)
  list(JOIN _ptlib_snippets "\n" PTLIB_CMAKE_EXTRA_SNIPPETS)
  string(PREPEND PTLIB_CMAKE_EXTRA_SNIPPETS "find_package(PkgConfig REQUIRED)\n")
  get_property(_pc_dirs GLOBAL PROPERTY PTLIB_PKGCONFIG_DIRS)
  if(NOT _pc_dirs)
    set(_pc_dirs "${PTLIB_PKGCONFIG_DIRS}")
  endif()
  if(_pc_dirs)
    set(PTLIB_PKGCONFIG_DIRS "${_pc_dirs}" CACHE INTERNAL
      "Directories of .pc files used when PTLib was configured")
    # Consumers run these pkg_check_modules calls again. Record the directories
    # so a keg-only .pc file is found without PKG_CONFIG_PATH in the environment.
    set(_pc_setup [=[
# .pc directories used to configure this PTLib. Homebrew kegs such as
# OpenLDAP are not on the default PKG_CONFIG_PATH.
set(_ptlib_pc_dirs]=])
    foreach(_dir IN LISTS _pc_dirs)
      string(APPEND _pc_setup "\n  \"${_dir}\"")
    endforeach()
    string(APPEND _pc_setup [=[
)
set(_ptlib_pc_env "$ENV{PKG_CONFIG_PATH}")
if(WIN32)
  set(_ptlib_pc_sep ";")
else()
  set(_ptlib_pc_sep ":")
endif()
foreach(_dir IN LISTS _ptlib_pc_dirs)
  if(EXISTS "${_dir}")
    if(_ptlib_pc_env)
      set(_ptlib_pc_env "${_dir}${_ptlib_pc_sep}${_ptlib_pc_env}")
    else()
      set(_ptlib_pc_env "${_dir}")
    endif()
  endif()
endforeach()
set(ENV{PKG_CONFIG_PATH} "${_ptlib_pc_env}")
unset(_ptlib_pc_dirs)
unset(_ptlib_pc_env)
unset(_ptlib_pc_sep)
]=])
    string(PREPEND PTLIB_CMAKE_EXTRA_SNIPPETS "${_pc_setup}")
  endif()
else()
  set(PTLIB_CMAKE_EXTRA_SNIPPETS "")
endif()
configure_package_config_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/PTLibConfig.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/PTLibConfig.cmake"
  INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/PTLib")
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/PTLibConfigVersion.cmake"
  VERSION "${PROJECT_VERSION}"
  COMPATIBILITY SameMajorVersion)
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/PTLibConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/PTLibConfigVersion.cmake"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/PTLib")
install(EXPORT PTLibTargets
  NAMESPACE PTLib::
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/PTLib")
# Build-tree package so a consumer can find_package(PTLib) without installing.
export(EXPORT PTLibTargets
  FILE "${CMAKE_CURRENT_BINARY_DIR}/PTLibTargets.cmake"
  NAMESPACE PTLib::)

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/uninstall.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
  @ONLY)
add_custom_target(uninstall
  COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
  COMMENT "Removing the files installed from this build"
  VERBATIM)
set_target_properties(uninstall PROPERTIES EXCLUDE_FROM_ALL TRUE)

include(cmake/PTLibBuildVariants.cmake)
include(cmake/PTLibVisualStudio.cmake)

# Optional binary .deb. Build it with "cmake --build <build> --target package"
# or "cpack -G DEB" from the build directory. The package installs under
# CMAKE_INSTALL_PREFIX, the prefix compiled into the plugin directory,
# ptlib.pc and the CMake package files.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # CPack packages under /usr unless told otherwise.
  set(CPACK_PACKAGING_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")
  # CPack only runs ldconfig for libraries directly in /lib or /usr/lib. The
  # ldconfig trigger refreshes the cache for any directory in ld.so.conf,
  # such as /usr/local/lib or /usr/lib/<multiarch>.
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/debian/triggers" "activate-noawait ldconfig\n")
  set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${CMAKE_CURRENT_BINARY_DIR}/debian/triggers")
  # A hyphen is the Debian revision separator. ~alpha sorts before the release.
  string(REPLACE "-alpha" "~alpha" CPACK_DEBIAN_PACKAGE_VERSION "${PTLIB_VERSION}")
  string(REPLACE "-beta" "~beta" CPACK_DEBIAN_PACKAGE_VERSION "${CPACK_DEBIAN_PACKAGE_VERSION}")
  set(CPACK_GENERATOR "DEB")
  set(CPACK_PACKAGE_NAME "ptlib")
  set(CPACK_PACKAGE_VENDOR "OPAL VoIP")
  set(CPACK_PACKAGE_CONTACT "Craig <craigs@postincrement.com>")
  set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${CPACK_PACKAGE_CONTACT}")
  set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Portable Tools Library")
  set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/mpl-1.0.htm")
  set(CPACK_DEBIAN_PACKAGE_SECTION "libs")
  set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
  # The package ships headers, ptlib.pc and PTLibConfig.cmake, so consumers
  # also need the build tools and the -dev package of each library enabled.
  # These are added to the dpkg-shlibdeps runtime dependencies.
  set(_ptlib_deb_depends "cmake" "pkg-config")
  foreach(_dep IN ITEMS
      SSL:libssl-dev
      EXPAT:libexpat1-dev
      OPENLDAP:libldap-dev
      SASL:libsasl2-dev
      PCAP:libpcap-dev
      SDL:libsdl2-dev
      ODBC:unixodbc-dev
      CURSES:libncurses-dev
      PULSE:libpulse-dev)
    string(REPLACE ":" ";" _dep "${_dep}")
    list(GET _dep 0 _feature)
    list(GET _dep 1 _package)
    if(PTLIB_${_feature}_FOUND)
      list(APPEND _ptlib_deb_depends "${_package}")
    endif()
  endforeach()
  if(PTLIB_FFMPEG_FOUND)
    # A custom FFmpeg build is packaged differently, so its packages can be
    # named here, e.g. -DPTLIB_FFMPEG_DEPENDENCIES="custom-ffmpeg (>= 8.1)".
    # An empty value adds none, leaving FFmpeg to dpkg-shlibdeps.
    set(PTLIB_FFMPEG_DEPENDENCIES "libavcodec-dev;libavformat-dev;libavutil-dev;libswscale-dev;libswresample-dev"
    CACHE STRING "Packages the .deb depends on for FFmpeg, separated by ; or ,")
    string(REPLACE "," ";" _ffmpeg_depends "${PTLIB_FFMPEG_DEPENDENCIES}")
    foreach(_package IN LISTS _ffmpeg_depends)
      string(STRIP "${_package}" _package)
      if(_package)
        list(APPEND _ptlib_deb_depends "${_package}")
      endif()
    endforeach()
  endif()
  if(PTLIB_GSTREAMER_FOUND)
    list(APPEND _ptlib_deb_depends libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev)
  endif()
  list(JOIN _ptlib_deb_depends ", " CPACK_DEBIAN_PACKAGE_DEPENDS)
  set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
  include(CPack)
endif()

set(_ptlib_summary
  P_CXX_STANDARD PMEMORY_CHECK P_AUDIO P_VIDEO P_TIMERS P_TEXT_TO_SPEECH
  P_SPEECH_RECOGNITION P_ASN P_PIPECHAN P_DTMF P_WAVFILE P_SOCKS P_FTP
  P_TELNET P_CLI P_CURSES P_ODBC P_SERIAL P_POP3SMTP P_CONFIG_FILE P_CYPHER
  P_VARTYPE P_GUID P_SPOOLDIR P_SYSTEMLOG P_CHANNEL_UTILS P_NETWORKING
  P_MEDIAFILE P_VIDFILE P_SNMP P_NAT P_STUN P_TURN P_URL P_VCARD P_HTTP
  P_HTTPFORMS P_HTTPSVC P_SSDP P_SCRIPTS P_EXPAT P_VXML P_VXML_VIDEO
  P_SASL P_OPENLDAP P_FFMPEG P_GSTREAMER P_AWS_SDK P_PCAP P_PORTAUDIO
  P_PORTMIXER P_SSL P_LUA P_V8 P_FESTIVAL P_SDL)
if(WIN32)
  list(APPEND _ptlib_summary P_DIRECTSOUND P_VFW_CAPTURE P_DIRECTSHOW P_APPSHARE P_SAPI)
else()
  list(APPEND _ptlib_summary P_SHM_VIDEO)
endif()
ptlib_print_config_summary(${_ptlib_summary})
