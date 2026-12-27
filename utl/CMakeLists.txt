add_library(utl STATIC
        src/arena.c
        src/status.c
        src/string_view.c
        src/field_def.c
        src/type_def.c
        src/message_def.c
        src/def_pool.c
        src/string_pool.c
        src/message.c
        src/vector.c
        src/ro.c
        src/message_ro.c
        src/vector_ro.c
        src/encoder.c
        src/decoder.c
        src/parser.c
        src/stb_ds.c
        src/logging.c)
target_include_directories(utl PUBLIC include)
target_compile_options(utl PUBLIC -fPIC -Wall -Wextra)

option(UTL_ENABLE_SIMDUTF "Build simdutf for utf8 validity checking" ON)
option(UTL_BUILD_TESTS "Build uTL tests" ON)

if(UTL_ENABLE_SIMDUTF)
    enable_language(CXX)

    target_sources(utl PRIVATE simdutf/simdutf.cpp simdutf/wrapper.cpp)
    set_source_files_properties(simdutf/simdutf.cpp simdutf/wrapper.cpp PROPERTIES
            COMPILE_OPTIONS "-nostdlib++;-fno-rtti;-fno-exceptions;-DSIMDUTF_NO_LIBCXX=1;-std=c++17")
    target_include_directories(utl PRIVATE simdutf)
    target_compile_definitions(utl PUBLIC UTL_HAVE_SIMDUTF)
endif ()

if(UTL_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(unity
            GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
            GIT_TAG v2.6.0
            GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(unity)

    enable_testing()

    target_compile_definitions(unity PRIVATE UNITY_INCLUDE_DOUBLE)

    foreach(test_name IN ITEMS parser encoding_decoding string_pool def_pool vector)
        add_executable(test_${test_name}_exe tests/test_${test_name}.c)
        target_link_libraries(test_${test_name}_exe PRIVATE utl unity::framework)
        target_compile_definitions(test_${test_name}_exe PRIVATE UNITY_INCLUDE_DOUBLE)
        if(NOT test_name STREQUAL "string_pool")
            target_compile_options(test_${test_name}_exe PRIVATE -fpermissive -fsanitize=address)
            target_link_options(test_${test_name}_exe PRIVATE -fsanitize=address)
        endif()
        add_test(test_${test_name} test_${test_name}_exe)
    endforeach()
endif ()