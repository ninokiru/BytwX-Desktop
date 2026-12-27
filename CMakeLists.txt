cmake_minimum_required(VERSION 3.28)
project(BytwXDesktop VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Qml Quick)

qt_standard_project_setup()

qt_add_executable(bytwx-shell
    src/shell/main.cpp
)

qt_add_qml_module(bytwx-shell
    URI BytwX.Shell
    VERSION 1.0
    QML_FILES
        src/shell/Shell.qml
)

target_link_libraries(bytwx-shell PRIVATE Qt6::Quick)
