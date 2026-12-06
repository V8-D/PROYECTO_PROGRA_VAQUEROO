cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

message(VERBOSE "Executing patch step for sheenbidi")

block(SCOPE_FOR VARIABLES)

execute_process(
  WORKING_DIRECTORY "C:/VAQUERO_CLINT/build/_deps/sheenbidi-src"
  COMMAND_ERROR_IS_FATAL LAST
  COMMAND  [====[C:/msys64/ucrt64/bin/cmake.exe]====] [====[-DSHEENBIDI_DIR=C:/VAQUERO_CLINT/build/_deps/sheenbidi-src]====] [====[-P]====] [====[C:/VAQUERO_CLINT/build/_deps/sfml-src/tools/sheenbidi/PatchSheenBidi.cmake]====]
)

endblock()
