cmake_minimum_required(VERSION 3.16)
project(HohmannTransferSim VERSION 1.0 LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Require C++20 for std::numbers::pi
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable Qt's automated background compilers
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find the Qt6 libraries (Widgets is required for QGraphicsScene)
set(CMAKE_PREFIX_PATH "C:/QT/6.12.0/mingw_64")
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# Define executable and the source files it needs to compile
qt_add_executable(HohmannTransferSim
    src/main.cpp
    src/core/OrbitalMath.cpp
    src/core/PhysicsEngine.cpp
    src/entities/Spacecraft.cpp
    src/gui/MainWindow.cpp
)

# Link the Qt6 libraries directly to your program
target_link_libraries(HohmannTransferSim PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets) 