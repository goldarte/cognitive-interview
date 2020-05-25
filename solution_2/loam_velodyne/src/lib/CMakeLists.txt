add_library(loam
            math_utils.h
            BasicLaserOdometry.cpp
            BasicScanRegistration.cpp
            )
target_link_libraries(loam ${PCL_LIBRARIES})
