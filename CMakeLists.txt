cmake_minimum_required(VERSION 3.29)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "Vcpkg toolchain file"
)

file(READ ${CMAKE_CURRENT_SOURCE_DIR}/vcpkg.json VCPKG_JSON)
string(JSON VERSION_STRING GET ${VCPKG_JSON} version-string)
message(STATUS "Project version: ${VERSION_STRING}")

project(allcpp-agent CXX)

if ("${CMAKE_CXX_COMPILER_ID}" STREQUAL "MSVC")
    add_compile_options(/MP /utf-8)
    add_compile_definitions(
            _CRT_SECURE_NO_WARNINGS
            NOMINMAX
            NOGDI
            WIN32_LEAN_AND_MEAN
    )
endif ()

add_compile_definitions(CMAKE_PROJECT_NAME="${PROJECT_NAME}")
add_compile_definitions(VERSION_STRING="${VERSION_STRING}")

add_executable(${PROJECT_NAME} main.cc)

find_package(httplib CONFIG REQUIRED)
find_package(magic_enum CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

target_link_libraries(${PROJECT_NAME} PRIVATE
        httplib::httplib
        magic_enum::magic_enum
        nlohmann_json::nlohmann_json
)

target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)
