add_library(rockchip-rtspserver-plugin)
target_sources(rockchip-rtspserver-plugin
    PRIVATE
        In.cpp
        RTSPServer.cpp

        rtsp_demo/utils.c
        rtsp_demo/rtp_enc.c
        rtsp_demo/rtsp_msg.c
        rtsp_demo/rtsp_demo.c
        rtsp_demo/stream_queue.c
)

target_include_directories(rockchip-rtspserver-plugin
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/rtsp_demo
)

target_link_libraries(rockchip-rtspserver-plugin
    PRIVATE
        mpp::mpp
        rockchip::rockit
)