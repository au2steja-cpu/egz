cmake_minimum_required(VERSION 3.16)
project(ZodziuAnalize VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ZodziuAnalize main.cpp)
if(MSVC)
  target_compile_options(ZodziuAnalize PRIVATE /W4 /utf-8)
endif()

# Nukopijuoja teksta salia .exe
add_custom_command(TARGET ZodziuAnalize POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          ${CMAKE_SOURCE_DIR}/tekstas.txt $<TARGET_FILE_DIR:ZodziuAnalize>)

# Diegimo programa (cpack, Windows reikia NSIS)
install(TARGETS ZodziuAnalize DESTINATION bin)
install(FILES tekstas.txt DESTINATION bin)
if(WIN32)
  set(CPACK_GENERATOR NSIS)
endif()
include(CPack)
