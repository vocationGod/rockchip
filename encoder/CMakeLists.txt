add_library(rockchip-encoder-plugin)
target_sources(rockchip-encoder-plugin
    PRIVATE
        In.cpp
        Out.cpp
        Encoder.cpp
)

target_include_directories(rockchip-encoder-plugin
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(rockchip-encoder-plugin
    PRIVATE
        mpp::mpp
        rockchip::rockit
)