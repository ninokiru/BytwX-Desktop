# Overview UI/model tests (M3.5). Loads the real OverviewPanel.qml against a
# fixture list model — no product state is mocked (TESTING.md).
qt_add_executable(bytwx-overview-tests
    OverviewTests.cpp
    ../bxsortfilterproxy.h # AUTOMOC: SortFilterProxyModel registered in OverviewTests.cpp
)
qt_add_qml_module(bytwx-overview-tests
    URI BytwX.OverviewTest
    VERSION 1.0
    RESOURCES
        ../OverviewPanel.qml
)
qt_generate_wayland_protocol_client_sources(bytwx-overview-tests
    # Protocol XML lives at src/wayland/ (shared with src/wayland/tests) —
    # ../wayland/ resolved to nonexistent src/shell/wayland/ (verified).
    FILES ${CMAKE_CURRENT_SOURCE_DIR}/../../wayland/wlr-foreign-toplevel-management-unstable-v1.xml
)
target_link_libraries(bytwx-overview-tests PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Qml
    Qt6::Gui
    Qt6::WaylandClient
    Qt6::Test
    bytwx-coreplugin
    bytwx-primitivesplugin
    bytwx-controlsplugin
    bytwx-fonts
)
target_include_directories(bytwx-overview-tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
    ${CMAKE_CURRENT_BINARY_DIR}
)
target_compile_definitions(bytwx-overview-tests PRIVATE
    BYTWX_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"
    BYTWX_DS_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/external/BytwX-Design-System/qml"
)
add_test(NAME overview-panel COMMAND bytwx-overview-tests)
set_tests_properties(overview-panel PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
