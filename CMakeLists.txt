cmake_minimum_required(VERSION 3.16)
project(face_crop_pipeline VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_WARNINGS "Enable strict compiler warnings" ON)

find_package(OpenCV REQUIRED COMPONENTS core imgcodecs imgproc objdetect)

add_executable(face_cropper
    src/main.cpp
    src/face_extractor.cpp
)

target_include_directories(face_cropper PRIVATE include)
target_link_libraries(face_cropper PRIVATE ${OpenCV_LIBS})

if(ENABLE_WARNINGS)
    if(MSVC)
        target_compile_options(face_cropper PRIVATE /W4 /permissive-)
    else()
        target_compile_options(face_cropper PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
endif()
