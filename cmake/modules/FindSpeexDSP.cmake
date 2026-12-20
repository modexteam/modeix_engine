# Prefer an installed CMake package, then the distribution's pkg-config module.
find_package(SpeexDSP CONFIG QUIET)

if(NOT TARGET SpeexDSP::speexdsp)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(SPEEXDSP QUIET IMPORTED_TARGET speexdsp)
    endif()

    if(NOT TARGET PkgConfig::SPEEXDSP)
        message(FATAL_ERROR "SpeexDSP development files not found. On Debian/Ubuntu install pkg-config and libspeexdsp-dev, then rerun CMake.")
    endif()

    add_library(SpeexDSP::speexdsp ALIAS PkgConfig::SPEEXDSP)
endif()
