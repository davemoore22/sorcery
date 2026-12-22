# Apple Clang and MSVC use the C++23 enum adapter in place of C++26 reflection.
set(portable_enums_default OFF)
if(APPLE OR MSVC)
    set(portable_enums_default ON)
endif()
option(SORCERY_PORTABLE_ENUMS "Use magic_enum instead of C++26 reflection" ${portable_enums_default})

if(SORCERY_PORTABLE_ENUMS)
    set(CMAKE_CXX_STANDARD 23)
else()
    set(CMAKE_CXX_STANDARD 26)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()
