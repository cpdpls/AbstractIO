cmake_minimum_required(VERSION 3.16)
project(libabstractio VERSION 0.1.0)


add_library(abstractio OBJECT)

target_sources( abstractio
                PRIVATE
                ${CMAKE_CURRENT_LIST_DIR}/src/core/aio_core.c
                ${CMAKE_CURRENT_LIST_DIR}/src/core/aio_errno.c
                ${CMAKE_CURRENT_LIST_DIR}/src/core/aio_fs.c
                ${CMAKE_CURRENT_LIST_DIR}/src/drivers/aio_file.c
                ${CMAKE_CURRENT_LIST_DIR}/src/drivers/aio_tcp.c
)
target_include_directories( abstractio
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/include/abstractio
)
 
target_include_directories( abstractio
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/common/include
)