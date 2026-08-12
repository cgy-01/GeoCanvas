cmake_minimum_required(VERSION 3.22)

project(GeoCanvas LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenSceneGraph REQUIRED COMPONENTS osg osgDB osgGA osgUtil osgViewer)
find_package(osgEarth CONFIG REQUIRED)

add_executable(GeoCanvas src/main.cpp)

target_link_libraries(
    GeoCanvas
    PRIVATE
        osgEarth::osgEarth
        osgEarth::osgEarthCesium
        ${OPENSCENEGRAPH_LIBRARIES}
)

target_include_directories(
    GeoCanvas
    PRIVATE
        ${OPENSCENEGRAPH_INCLUDE_DIRS}
)

add_custom_command(
    TARGET GeoCanvas POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/config/google-photorealistic.earth"
            "$<TARGET_FILE_DIR:GeoCanvas>/google-photorealistic.earth"
)
