cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

message(VERBOSE "Executing patch step for mbedtls")

block(SCOPE_FOR VARIABLES)

execute_process(
  WORKING_DIRECTORY "C:/VAQUERO_CLINT/build/_deps/mbedtls-src"
  COMMAND_ERROR_IS_FATAL LAST
  COMMAND  [====[C:/msys64/ucrt64/bin/cmake.exe]====] [====[-DMBEDTLS_DIR=C:/VAQUERO_CLINT/build/_deps/mbedtls-src]====] [====[-P]====] [====[C:/VAQUERO_CLINT/build/_deps/sfml-src/tools/mbedtls/PatchMbedTLS.cmake]====]
)

endblock()
