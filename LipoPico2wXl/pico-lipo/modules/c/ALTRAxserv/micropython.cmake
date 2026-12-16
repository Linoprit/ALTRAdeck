set(LIBNAME altra_xserv)
add_library(usermod_${LIBNAME} INTERFACE)

target_sources(usermod_${LIBNAME} INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/ALTRAxserv.c
    ${CMAKE_CURRENT_LIST_DIR}/cpp/ALTRAxserv.cpp
)

target_include_directories(usermod_${LIBNAME} INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/../ALTRAgraphix
)

target_link_libraries(usermod INTERFACE usermod_${LIBNAME})

set_source_files_properties(
    ${CMAKE_CURRENT_LIST_DIR}/ALTRAxserv.c
    PROPERTIES COMPILE_FLAGS
    "-Wno-discarded-qualifiers"
)
