cmake_minimum_required(VERSION 3.16)
project(AutoService LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(AutoServiceCore STATIC
    src/core/DomainTypes.cpp
    src/core/VinValidator.cpp
    src/core/PriceCalculator.cpp
    src/core/OrderStateMachine.cpp
)
target_include_directories(AutoServiceCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(AutoServiceCore PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(AutoServiceServer STATIC
    src/server/RepositoriesAndAdapters.cpp
    src/server/AuthAndOpsServices.cpp
    src/server/ApplicationServices.cpp
)
target_include_directories(AutoServiceServer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(AutoServiceServer PUBLIC AutoServiceCore)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(AutoServiceServer PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(AutoServiceClient STATIC
    src/client/ViewModels.cpp
    src/client/SqliteCacheRepository.cpp
    src/client/JsonServiceBookExporter.cpp
)
target_include_directories(AutoServiceClient PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(AutoServiceClient PUBLIC AutoServiceCore AutoServiceServer)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(AutoServiceClient PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(AutoService
    src/main.cpp
)
target_link_libraries(AutoService PRIVATE AutoServiceClient AutoServiceServer AutoServiceCore)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(AutoService PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()

add_executable(AutoServiceTests
    tests/test_autoservice.cpp
)
target_link_libraries(AutoServiceTests PRIVATE AutoServiceClient AutoServiceServer AutoServiceCore)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(AutoServiceTests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME AutoServiceUnitTests COMMAND AutoServiceTests)
