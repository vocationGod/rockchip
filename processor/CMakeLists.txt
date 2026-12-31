add_library(rockchip-processor-plugin)
target_sources(rockchip-processor-plugin
    PRIVATE
        In.cpp
        Out.cpp
        Processor.cpp

        Flip.cpp
        Framerate.cpp
        Resolution.cpp
)

target_include_directories(rockchip-processor-plugin
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(rockchip-processor-plugin
    PRIVATE
        mpp::mpp
        rockchip::rockit
)