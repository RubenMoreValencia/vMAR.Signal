cmake_minimum_required(VERSION 3.21)
project(vmar_signal VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(SIGNAL_BUILD_TESTS "Build vMAR.Signal contract tests" ON)
option(SIGNAL_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(SIGNAL_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "AppleClang|Clang|GNU")
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

find_package(vmar_numalg CONFIG REQUIRED)
if(NOT TARGET vmar::vmar_numalg)
  message(FATAL_ERROR "The pinned vMAR.NumAlg package must export vmar::vmar_numalg")
endif()

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(vmar_signal SHARED src/signal.c)
add_library(vmar::signal ALIAS vmar_signal)
target_include_directories(vmar_signal PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(vmar_signal PUBLIC vmar::vmar_numalg m)
target_compile_options(vmar_signal PRIVATE -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off)
set_target_properties(vmar_signal PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 0 EXPORT_NAME signal)

if(SIGNAL_BUILD_TESTS AND BUILD_TESTING)
  add_executable(signal_contract tests/test_signal.c)
  target_link_libraries(signal_contract PRIVATE vmar::signal m)
  target_compile_options(signal_contract PRIVATE -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off)
  add_test(NAME signal_contract COMMAND signal_contract)
endif()

install(TARGETS vmar_signal EXPORT vMARSignalTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT vMARSignalTargets NAMESPACE vmar:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vMARSignal)
configure_package_config_file(cmake/vMARSignalConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/vMARSignalConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vMARSignal)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/vMARSignalConfigVersion.cmake
  VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/vMARSignalConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/vMARSignalConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vMARSignal)
