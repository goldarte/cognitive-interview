cmake_minimum_required(VERSION 3.1.3)
project(loam_velodyne)

find_package(Eigen3 REQUIRED)
find_package(PCL REQUIRED)

include_directories(
  include
	#${EIGEN3_INCLUDE_DIR}
	${PCL_INCLUDE_DIRS})

## Compile as C++14, supported in ROS Kinetic and newer
# set_property(TARGET invz_player PROPERTY CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_definitions( -march=native )

add_subdirectory(src/lib)
