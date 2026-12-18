find_package(OpenGL REQUIRED)

add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC
  ${imgui_SOURCE_DIR}
  ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

# GLAD: carrega as funções do OpenGL 3.3 em tempo de execução
add_library(glad STATIC ${CMAKE_SOURCE_DIR}/third_party/glad/src/gl.c)
target_include_directories(glad PUBLIC ${CMAKE_SOURCE_DIR}/third_party/glad/include)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

add_executable(bancada_app
  main.cpp
  scope/trace_renderer.cpp
  scope/phosphor_renderer.cpp
  gpu/gpu_timer.cpp
  sim/rc_simulation.cpp
  ui/layout.cpp
  ui/theme.cpp
  ui/schematic_canvas.cpp)
target_link_libraries(bancada_app PRIVATE imgui glad bancada_core)

copy_ngspice_dll(bancada_app)