# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles\\tree-manager_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\tree-manager_autogen.dir\\ParseCache.txt"
  "tree-manager_autogen"
  )
endif()
