cmake_minimum_required(VERSION 3.22)

project(makepay_cpp VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)
include(GNUInstallDirs)

FetchContent_Declare(
  nlohmann_json
  URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

find_package(OpenSSL REQUIRED)

add_library(makepay INTERFACE)
add_library(MakePay::makepay ALIAS makepay)

target_compile_features(makepay INTERFACE cxx_std_17)
target_include_directories(makepay INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(makepay INTERFACE nlohmann_json::nlohmann_json OpenSSL::Crypto)

option(MAKEPAY_BUILD_TESTS "Build MakePay C++ SDK tests" OFF)

if(MAKEPAY_BUILD_TESTS)
  enable_testing()
  add_executable(makepay_client_test tests/client_test.cpp)
  target_link_libraries(makepay_client_test PRIVATE MakePay::makepay)
  add_test(NAME makepay_client_test COMMAND makepay_client_test)
endif()

option(MAKEPAY_INSTALL "Install MakePay headers and CMake targets" OFF)

if(MAKEPAY_INSTALL)
  install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(TARGETS makepay EXPORT MakePayTargets)
  install(EXPORT MakePayTargets
    NAMESPACE MakePay::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MakePay
  )
endif()
