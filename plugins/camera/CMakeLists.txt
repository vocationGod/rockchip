add_library(rockchip-camera-plugin)
add_library(rockchip::camera ALIAS rockchip-camera-plugin)

target_sources(rockchip-camera-plugin
    PRIVATE
        Out.cpp
        Camera.cpp

        Flip.cpp
        Freeze.cpp
)

target_include_directories(rockchip-camera-plugin
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(rockchip-camera-plugin
    PRIVATE
        mpp::mpp
        rockchip::rockit
)