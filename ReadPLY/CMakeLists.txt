cmake_minimum_required(VERSION 3.12 FATAL_ERROR)

project(ReadPLY)

find_package(VTK COMPONENTS 
  CommonColor
  CommonCore
  IOPLY
  InteractionStyle
  RenderingCore
  RenderingOpenGL2
)

if (NOT VTK_FOUND)
  message(FATAL_ERROR "ReadPLY: Unable to find the VTK build folder.")
endif()

# Prevent a "command line is too long" failure in Windows.
set(CMAKE_NINJA_FORCE_RESPONSE_FILE "ON" CACHE BOOL "Force Ninja to use response files.")
add_executable(ReadPLY MACOSX_BUNDLE ReadPLY.cxx )
  target_link_libraries(ReadPLY PRIVATE ${VTK_LIBRARIES}
)
# vtk_module_autoinit is needed
vtk_module_autoinit(
  TARGETS ReadPLY
  MODULES ${VTK_LIBRARIES}
)

# Emscripten: embutir o arquivo PLY e configurar memória
if(EMSCRIPTEN)
  target_link_options(ReadPLY PRIVATE
    "--preload-file" "${CMAKE_SOURCE_DIR}/nuvem_de_pontos.ply@nuvem_de_pontos.ply"
    "-sALLOW_MEMORY_GROWTH=1"
    "-sINITIAL_MEMORY=256MB"
    "-sMAXIMUM_MEMORY=4GB"
  )
endif()
