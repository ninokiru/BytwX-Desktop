qt_add_executable(bytwx-toplevel-tests toplevel_tests.cpp ../bxtoplevels.cpp ../bxseat.cpp)
qt_generate_wayland_protocol_client_sources(bytwx-toplevel-tests
    FILES ${CMAKE_CURRENT_SOURCE_DIR}/../wlr-foreign-toplevel-management-unstable-v1.xml
)
target_link_libraries(bytwx-toplevel-tests PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::WaylandClient
    Qt6::Test
)
target_include_directories(bytwx-toplevel-tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/..)
add_test(NAME foreign-toplevel-state COMMAND bytwx-toplevel-tests)
set_tests_properties(foreign-toplevel-state PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
