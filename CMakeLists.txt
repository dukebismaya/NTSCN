cmake_minimum_required(VERSION 3.10)

# project and its version
project(HSNPS VERSION 1.0 DESCRIPTION "High-Speed Network Port Scanner By Bismaya Jyoti Dalei")

# Require C++17 which offers std::optional and multi-threading primitives
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Werror=return-type)
endif()

# => main executable
add_executable(scanner 
    main.cpp 
    PortScanner.cpp
)

# Cross-platform threading support (-pthread for GCC/Clang)
find_package(Threads REQUIRED)
target_link_libraries(scanner PRIVATE Threads::Threads)

# Link Windows Socket Library if building on Windows
if(WIN32)
    target_link_libraries(scanner PRIVATE ws2_32)
endif()
