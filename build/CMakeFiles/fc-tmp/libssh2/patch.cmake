cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

message(VERBOSE "Executing patch step for libssh2")

block(SCOPE_FOR VARIABLES)

execute_process(
  WORKING_DIRECTORY "C:/VAQUERO_CLINT/build/_deps/libssh2-src"
  COMMAND_ERROR_IS_FATAL LAST
  COMMAND  [====[C:/msys64/ucrt64/bin/cmake.exe]====] [====[-DLIBSSH2_DIR=C:/VAQUERO_CLINT/build/_deps/libssh2-src]====] [====[-DMODULES_DIR=C:/VAQUERO_CLINT/build/_deps/sfml-src/src/SFML/Network/../../../cmake/Modules]====] [====[-P]====] [====[C:/VAQUERO_CLINT/build/_deps/sfml-src/tools/libssh2/PatchLibssh2.cmake]====]
)

endblock()
