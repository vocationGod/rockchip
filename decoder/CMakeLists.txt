add_library(rockchip-decoder-plugin)
target_sources(rockchip-decoder-plugin
    PRIVATE
        In.cpp
        Out.cpp
        Decoder.cpp
)

target_include_directories(rockchip-decoder-plugin
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(rockchip-decoder-plugin
    PRIVATE
        mpp::mpp
        rockchip::rockit
)