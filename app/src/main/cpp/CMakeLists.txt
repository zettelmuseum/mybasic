cmake_minimum_required(VERSION 3.22.1)
project(mybasic C)

add_library(mybasic SHARED
    my_basic.c
    native_bridge.c
)

target_compile_features(mybasic PRIVATE c_std_11)
target_compile_options(mybasic PRIVATE
    -O2
    -fvisibility=hidden
    -Wall
    -Wextra
    -Wno-unused-parameter
    -Wno-multichar
    -Wno-overflow
    -Wno-unused-result
)
target_link_options(mybasic PRIVATE
    "-Wl,-z,max-page-size=16384"
    "-Wl,-z,common-page-size=16384"
)
target_link_libraries(mybasic PRIVATE m log)
