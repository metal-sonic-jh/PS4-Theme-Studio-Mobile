cmake_minimum_required(VERSION 3.22)
project(themeaudio LANGUAGES C CXX)

# COTG C++ Engine currently injects "-L. -lc++" into the global linker
# flags. On Android this creates an invalid DT_NEEDED entry for libc++.so
# alongside the NDK runtime libc++_shared.so. Strip only those injected
# arguments; clang++/the Android NDK supplies the selected C++ runtime.
foreach(_cotg_linker_flag_var IN ITEMS
        CMAKE_EXE_LINKER_FLAGS
        CMAKE_SHARED_LINKER_FLAGS)
    if(DEFINED ${_cotg_linker_flag_var})
        set(_cotg_linker_flags "${${_cotg_linker_flag_var}}")
        string(REPLACE "-lc++" "" _cotg_linker_flags "${_cotg_linker_flags}")
        string(REPLACE "-L." "" _cotg_linker_flags "${_cotg_linker_flags}")
        string(STRIP "${_cotg_linker_flags}" _cotg_linker_flags)
        set(${_cotg_linker_flag_var} "${_cotg_linker_flags}" CACHE STRING
            "Linker flags without COTG's invalid Android libc++ override" FORCE)
    endif()
endforeach()



# LibAtrac9 C decoder (MIT), used for offline .at9 preview.
set(ATRAC9_DECODER_SOURCES
    atrac9_decoder/band_extension.c
    atrac9_decoder/bit_allocation.c
    atrac9_decoder/bit_reader.c
    atrac9_decoder/decinit.c
    atrac9_decoder/decoder.c
    atrac9_decoder/huffCodes.c
    atrac9_decoder/imdct.c
    atrac9_decoder/libatrac9.c
    atrac9_decoder/quantization.c
    atrac9_decoder/scale_factors.c
    atrac9_decoder/tables.c
    atrac9_decoder/unpack.c
    atrac9_decoder/utility.c
)

add_library(themeaudio SHARED
    src/atrac9_decoder_jni.cpp
    ${ATRAC9_DECODER_SOURCES}
    src/themeaudio_jni.cpp
    src/kvag_decoder.cpp
    at9/at9_encoder.cpp
    at9/at9_snd0.cpp
    at9/at9_tables.cpp
)

target_include_directories(themeaudio PRIVATE
    include
    at9
    atrac9_decoder
)

target_compile_features(themeaudio PRIVATE cxx_std_17)
target_compile_options(themeaudio PRIVATE
    -O2
    -fexceptions
    -frtti
    -Wall
    -Wextra
)

find_library(android-log-lib log)
if(android-log-lib)
    target_link_libraries(themeaudio PRIVATE ${android-log-lib})
endif()

# Independent VAG encoder. Keep this target separate from themeaudio/ATRAC9.
add_library(themevag SHARED
    vag/src/themevag_jni.cpp
    vag/src/kvag_encoder.cpp
    vag/src/vagp_encoder.cpp
)
target_include_directories(themevag PRIVATE vag/include)
target_compile_features(themevag PRIVATE cxx_std_17)
target_compile_options(themevag PRIVATE -O2 -fexceptions -frtti -Wall -Wextra)
if(android-log-lib)
    target_link_libraries(themevag PRIVATE ${android-log-lib})
endif()
