# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "")
  file(REMOVE_RECURSE
  "app\\CMakeFiles\\GlueApplyDesktop_autogen.dir\\AutogenUsed.txt"
  "app\\CMakeFiles\\GlueApplyDesktop_autogen.dir\\ParseCache.txt"
  "app\\GlueApplyDesktop_autogen"
  )
endif()
