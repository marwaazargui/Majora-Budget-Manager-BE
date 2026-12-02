cmake_minimum_required(VERSION 3.16)
project(ExpenseTracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(MSVC)
  add_compile_options(/W3 /utf-8)
else()
  add_compile_options(-Wall -Wextra)
endif()

option(BUILD_SERVER "Build the Crow API server (needs internet on the first configure)" ON)

include(FetchContent)

# ---- rapidcsv (header only) -------------------------------------------------
# SOURCE_SUBDIR points to a folder that does not exist so CMake only downloads
# the files and does not run the library's own build scripts.
FetchContent_Declare(rapidcsv
  GIT_REPOSITORY https://github.com/d99kris/rapidcsv.git
  GIT_TAG        v8.84
  GIT_SHALLOW    TRUE
  SOURCE_SUBDIR  _no_cmake_)
FetchContent_MakeAvailable(rapidcsv)

# ---- core library: every .cpp in src/ ----------------------------------------
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_library(core STATIC ${CORE_SOURCES})
target_include_directories(core PUBLIC
  ${CMAKE_SOURCE_DIR}/include
  ${rapidcsv_SOURCE_DIR}/src)

# ---- tests: every tests/test_*.cpp becomes its own program -------------------
enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/test_*.cpp)
foreach(test_src ${TEST_SOURCES})
  get_filename_component(test_name ${test_src} NAME_WE)
  add_executable(${test_name} ${test_src})
  target_link_libraries(${test_name} PRIVATE core)
  target_include_directories(${test_name} PRIVATE ${CMAKE_SOURCE_DIR}/tests)
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

# ---- API server (Crow + standalone Asio, both header only) -------------------
if(BUILD_SERVER AND EXISTS ${CMAKE_SOURCE_DIR}/server/main.cpp)
  FetchContent_Declare(crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG        v1.2.0
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  _no_cmake_)
  FetchContent_Declare(asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
    GIT_TAG        asio-1-30-2
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  _no_cmake_)
  FetchContent_MakeAvailable(crow asio)

  find_package(Threads REQUIRED)
  add_executable(expense_server server/main.cpp)
  target_include_directories(expense_server PRIVATE
    ${crow_SOURCE_DIR}/include
    ${asio_SOURCE_DIR}/asio/include)
  target_compile_definitions(expense_server PRIVATE ASIO_STANDALONE)
  target_link_libraries(expense_server PRIVATE core Threads::Threads)
  if(WIN32)
    target_compile_definitions(expense_server PRIVATE _WIN32_WINNT=0x0A00 NOMINMAX)
    target_link_libraries(expense_server PRIVATE ws2_32 mswsock)
  endif()
endif()
