cmake_minimum_required(VERSION 3.16)
project(RubeGoldberg LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)

add_executable(RubeGoldberg
    rendering/realtime/src/utils/aspectratiowidget/aspectratiowidget.hpp
    rendering/realtime/src/mainwindow.cpp rendering/realtime/src/mainwindow.h
    rendering/realtime/src/settings.cpp
    src/main.cpp
    src/realtime.cpp src/realtime.h
    src/camerapath.cpp src/camerapath.h src/camera.h
    src/shapes/Shape.cpp src/shapes/Cube.cpp src/shapes/Sphere.cpp
    src/shapes/Cylinder.cpp src/shapes/Cone.cpp
    src/utils/mipmaps.cpp src/utils/mipmaps.h
    src/utils/sceneparser.cpp src/utils/scenefilereader.cpp
    src/sim/force.h src/sim/force.cpp
    src/sim/RigidBody.h
    src/sim/RigidBody.cpp
    src/sim/CollisionDetection.h
    src/sim/CollisionDetection.cpp

    src/sim/simulation.h
    src/sim/simulation.cpp
)
target_include_directories(RubeGoldberg PRIVATE src third_party rendering/realtime/src)
target_compile_definitions(RubeGoldberg PRIVATE RUBE_GOLDBERG_VIEWER)
target_link_libraries(RubeGoldberg PRIVATE Qt6::OpenGLWidgets)
qt_add_resources(RubeGoldberg "viewer"
    PREFIX "/"
    FILES resources/scenes/primitive_shadows.json
          resources/scenes/primitive_salad_1.json resources/scenes/focus_cubes.json
          resources/scenes/andy_focus.json
          resources/textures/bark.png resources/textures/marsTexture.png resources/textures/andyVanDam.jpg
          resources/shaders/default.vert resources/shaders/default.frag
          resources/shaders/shadow.vert resources/shaders/shadow.frag
          resources/shaders/focus.vert resources/shaders/focus.frag
          resources/shaders/blur.vert resources/shaders/blur.frag
          resources/shaders/phong.vert resources/shaders/phong.frag
)

foreach(component geometry imaging rendering scene tools)
    file(GLOB_RECURSE component_files CONFIGURE_DEPENDS LIST_DIRECTORIES false
         "${CMAKE_CURRENT_SOURCE_DIR}/${component}/*")
    add_custom_target(${component} SOURCES ${component_files})
endforeach()
