set(Python_FIND_STRATEGY LOCATION)
if(NOT DEFINED Python3_ROOT_DIR)
    set(Python3_ROOT_DIR /usr)
endif()
set(Python3_FIND_VIRTUALENV ONLY)

find_package(Python3 COMPONENTS Interpreter Development.Module REQUIRED)

add_library(pyutl SHARED
        src/def_pool.c
        src/tltype.c
        src/tlobject.c
        src/tlfield.c
        src/tlvector.c
        src/tlvector_iter.c
        src/pyutl.c
        src/utils.c)
target_include_directories(pyutl PUBLIC include)
target_link_libraries(pyutl PUBLIC utl Python3::Module)
target_compile_definitions(pyutl PUBLIC PY_SSIZE_T_CLEAN)
target_compile_options(pyutl PRIVATE -Wall -Wextra)
set_target_properties(pyutl PROPERTIES PREFIX "")
set_target_properties(pyutl PROPERTIES OUTPUT_NAME "_pyutl.${Python3_SOABI}")
if (NOT SKBUILD AND NOT DEFINED CMAKE_LIBRARY_OUTPUT_DIRECTORY)
    set_target_properties(pyutl PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../pyutl")
endif ()

install(TARGETS pyutl LIBRARY DESTINATION pyutl RUNTIME DESTINATION pyutl)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(pyutl PUBLIC -O0)
#    target_compile_options(pyutl PUBLIC -fPIC -fpermissive -fsanitize=address)
#    target_link_options(pyutl PRIVATE -fsanitize=address)

#    add_custom_command(
#            TARGET pyutl
#            POST_BUILD
#            COMMAND ${CMAKE_COMMAND} -E env PYTHONPATH=${PROJECT_SOURCE_DIR} CMAKE_POST_BUILD_TEST=1 UTL_DEBUG_ENABLE_LOGGING=true ${Python3_EXECUTABLE} -m pytest test_everything.py
#            WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
#    )
else()
    target_compile_options(pyutl PUBLIC -fPIC -Os -s)
endif()
