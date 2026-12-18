add_executable(core_tests
  smoke_test.cpp
  netlist_test.cpp
  circuit_test.cpp
  engine_test.cpp
  scope_math_test.cpp
  scope_grid_test.cpp
  trace_geometry_test.cpp
  phosphor_test.cpp
  subframe_test.cpp
  statistics_test.cpp
  glow_kernel_test.cpp
  resample_test.cpp
  trigger_test.cpp
  rc_netlist_test.cpp
  trace_geometry_xy_test.cpp
  schematic_test.cpp
  symbol_test.cpp
  schematic_edit_test.cpp)

target_link_libraries(core_tests PRIVATE bancada_core Catch2::Catch2WithMain)
copy_ngspice_dll(core_tests)

include(Catch)
catch_discover_tests(core_tests)