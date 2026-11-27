cmake_minimum_required(VERSION 3.16)
project(AutoService LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(AutoServiceCore STATIC
    src/core/VinValidator.cpp
    src/core/PriceCalculator.cpp
    src/core/OrderStateMachine.cpp
)
target_include_directories(AutoServiceCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(AutoService
    src/main.cpp
    src/server/ApplicationServices.cpp
)
target_link_libraries(AutoService PRIVATE AutoServiceCore)
target_include_directories(AutoService PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
