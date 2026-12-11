cmake_minimum_required(VERSION 3.16)
project(Phase3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_TSAN "Enable ThreadSanitizer" ON)

find_package(Threads REQUIRED)

add_executable(server "src/Framed TCP Server/server.cpp")
add_executable(client "src/Framed TCP Server/client.cpp")

foreach(target IN ITEMS server client)
    target_link_libraries(${target} PRIVATE Threads::Threads)
    target_compile_options(${target} PRIVATE -Wall -Wextra -g -O1)

    if(ENABLE_TSAN)
        target_compile_options(${target} PRIVATE -fsanitize=thread)
        target_link_options(${target} PRIVATE -fsanitize=thread)
    endif()
endforeach()
