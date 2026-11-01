cmake_minimum_required(VERSION 3.22.1)
project(neo_frida_compat)
set(CMAKE_CXX_STANDARD 23)
add_compile_options(
    -Wall -Wextra -Wno-builtin-macro-redefined
    -fno-exceptions -fno-rtti -fno-stack-protector -fomit-frame-pointer
    -ffunction-sections -fdata-sections -Oz -flto
    -fvisibility=hidden -fvisibility-inlines-hidden
    -fno-unwind-tables -fno-asynchronous-unwind-tables
)
add_compile_definitions(WORK_DIRECTORY="/data/system/neozygisk" __FILE__=__FILE_NAME__)
add_link_options(-flto -Wl,--exclude-libs,ALL -Wl,--gc-sections -Wl,--strip-all)
add_subdirectory(../loader/src loader)

add_executable(cleanup_test cleanup_test.cpp ../loader/src/injector/clean.cpp)
target_include_directories(cleanup_test PRIVATE ../loader/src/include ../loader/src/injector)
target_compile_options(cleanup_test PRIVATE -Wno-invalid-offsetof -Wno-unused-private-field)
target_link_libraries(cleanup_test lsplt_static log)
