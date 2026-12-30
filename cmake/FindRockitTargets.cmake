add_library(rockchip_rockit INTERFACE)
add_library(rockchip::rockit ALIAS rockchip_rockit)

set(ROCKIT_DIR "${PROJECT_SOURCE_DIR}/3rdparty/rockit")

target_include_directories(rockchip_rockit
    INTERFACE
        "${ROCKIT_DIR}/include"
)

target_link_directories(rockchip_rockit
    INTERFACE
        "${ROCKIT_DIR}/lib"
)

target_link_libraries(rockchip_rockit
    INTERFACE
        rockit
        jpeg
        turbojpeg
        RkSwCac
        rkAlgoDis
        rk_gdc_core
        graphic_lsf
)