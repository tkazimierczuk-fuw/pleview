cmake_minimum_required(VERSION 3.16)

project(voro)

set(CMAKE_CXX_STANDARD 17)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
if(POLICY CMP0100)
    cmake_policy(SET CMP0100 NEW) # let AUTOMOC see the .hh headers
endif()

if(NOT QT_VERSION_MAJOR)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
endif()
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Xml)

SET(SRCS_voro
${voro_SOURCE_DIR}/common.cc
${voro_SOURCE_DIR}/cell_2d.cc
${voro_SOURCE_DIR}/c_loops_2d.cc
${voro_SOURCE_DIR}/v_base_2d.cc
${voro_SOURCE_DIR}/container_2d.cc
${voro_SOURCE_DIR}/v_compute_2d.cc
${voro_SOURCE_DIR}/wall_2d.cc
${voro_SOURCE_DIR}/cell_nc_2d.cc
${voro_SOURCE_DIR}/ctr_boundary_2d.cc
${voro_SOURCE_DIR}/vorowrapper.cpp
${voro_SOURCE_DIR}/voronoi_plot_item.cpp
)

ADD_LIBRARY(voro ${SRCS_voro})
TARGET_COMPILE_DEFINITIONS(voro PUBLIC USEQWT)
TARGET_LINK_LIBRARIES(voro PUBLIC Qt::Core Qt::Widgets qwt4pleview)

ADD_EXECUTABLE(examples examples.cpp)
TARGET_LINK_LIBRARIES(examples voro)
