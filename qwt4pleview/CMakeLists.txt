cmake_minimum_required(VERSION 3.16)

project(qwt4pleview)

set(CMAKE_CXX_STANDARD 17)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)

if(NOT QT_VERSION_MAJOR)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
endif()
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Concurrent PrintSupport Svg Xml)

# Bundled upstream Qwt 6.3.0 (qwt/src), built without OpenGL support
file(GLOB QWT_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/qwt/src/*.cpp)
list(FILTER QWT_SRCS EXCLUDE REGEX "qwt_plot_(gl|opengl_)canvas\.cpp$")
file(GLOB QWT_HDRS ${CMAKE_CURRENT_SOURCE_DIR}/qwt/src/*.h)
list(FILTER QWT_HDRS EXCLUDE REGEX "qwt_plot_(gl|opengl_)canvas\.h$")

set(MOD_SRCS
 ${CMAKE_CURRENT_SOURCE_DIR}/src/advancedplot.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/colormap.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/data1d.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/data.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/offlinerenderitem.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/xml.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/colorbutton.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/colormapslider.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/data2d.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/doublemarker.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/MapItem.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/timecounter.cpp
)

add_library(qwt4pleview ${QWT_SRCS} ${QWT_HDRS} ${MOD_SRCS})
target_include_directories(qwt4pleview PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/qwt/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(qwt4pleview PUBLIC QWT_NO_OPENGL)
target_link_libraries(qwt4pleview PUBLIC
    Qt::Widgets Qt::Concurrent Qt::PrintSupport Qt::Svg Qt::Xml)

add_executable(test_colormapslider ${CMAKE_CURRENT_SOURCE_DIR}/examples/test_colormapslider.cpp)
target_link_libraries(test_colormapslider qwt4pleview)

add_executable(test_saving_to_xml ${CMAKE_CURRENT_SOURCE_DIR}/examples/test_saving_to_xml.cpp)
target_link_libraries(test_saving_to_xml qwt4pleview)
