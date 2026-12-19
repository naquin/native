cmake_minimum_required(VERSION 3.16)

project(native_consumer_smoke LANGUAGES CXX)

find_package(native CONFIG REQUIRED)

add_executable(native_consumer_smoke main.cpp)
target_link_libraries(native_consumer_smoke PRIVATE native::native)
target_compile_features(native_consumer_smoke PRIVATE cxx_std_17)

if(MSVC)
  target_compile_options(native_consumer_smoke PRIVATE /W4)
else()
  target_compile_options(native_consumer_smoke PRIVATE -Wall -Wextra)
endif()
