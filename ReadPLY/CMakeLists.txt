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

# Emscripten: configurar embind, memória 64bits e exportar funções
if(EMSCRIPTEN)
  target_link_options(ReadPLY PRIVATE
    "-lembind"
    "-sALLOW_MEMORY_GROWTH=1"
    "-sMEMORY64=1"
    "-sWASM_BIGINT=1"
    "-sINITIAL_MEMORY=256MB"
    "-sMAXIMUM_MEMORY=4GB"
    "-sEXPORTED_RUNTIME_METHODS=['callMain','FS']"
    "-sFORCE_FILESYSTEM=1"
  )
endif()
