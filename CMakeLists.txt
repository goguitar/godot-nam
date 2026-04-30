cmake_minimum_required(VERSION 3.22)
project(godot_nam LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/thirdparty/godot-cpp/CMakeLists.txt")
  message(FATAL_ERROR "Missing thirdparty/godot-cpp. Run: git submodule update --init --recursive")
endif()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/thirdparty/NeuralAmpModelerCore/CMakeLists.txt")
  message(FATAL_ERROR "Missing thirdparty/NeuralAmpModelerCore. Run: git submodule update --init --recursive")
endif()

add_subdirectory(thirdparty/godot-cpp)

file(GLOB NAM_CORE_SOURCES
  "${CMAKE_SOURCE_DIR}/thirdparty/NeuralAmpModelerCore/NAM/*.cpp"
  "${CMAKE_SOURCE_DIR}/thirdparty/NeuralAmpModelerCore/NAM/wavenet/*.cpp"
)

set(GODOT_NAM_SOURCES
  src/init.cpp
  src/register_types.cpp
  src/audio_effect_nam.cpp
)

add_library(godot_nam SHARED ${GODOT_NAM_SOURCES} ${NAM_CORE_SOURCES})

target_include_directories(godot_nam PRIVATE
  "${CMAKE_SOURCE_DIR}/src"
  "${CMAKE_SOURCE_DIR}/thirdparty/NeuralAmpModelerCore"
  "${CMAKE_SOURCE_DIR}/thirdparty/NeuralAmpModelerCore/NAM"
  "${CMAKE_SOURCE_DIR}/thirdparty/NeuralAmpModelerCore/Dependencies/eigen"
)

target_compile_definitions(godot_nam PRIVATE
  EIGEN_MAX_ALIGN_BYTES=0
  EIGEN_DONT_VECTORIZE
)

target_link_libraries(godot_nam PRIVATE godot-cpp)

set(ADDON_BIN_DIR "${CMAKE_SOURCE_DIR}/addons/godot_nam/bin")
file(MAKE_DIRECTORY "${ADDON_BIN_DIR}")

if(WIN32)
  set_target_properties(godot_nam PROPERTIES
    OUTPUT_NAME "godot_nam"
    RUNTIME_OUTPUT_DIRECTORY "${ADDON_BIN_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${ADDON_BIN_DIR}"
  )
elseif(APPLE)
  set_target_properties(godot_nam PROPERTIES
    OUTPUT_NAME "godot_nam"
    PREFIX "lib"
    LIBRARY_OUTPUT_DIRECTORY "${ADDON_BIN_DIR}"
  )
else()
  set_target_properties(godot_nam PROPERTIES
    OUTPUT_NAME "godot_nam"
    PREFIX "lib"
    LIBRARY_OUTPUT_DIRECTORY "${ADDON_BIN_DIR}"
  )
endif()
