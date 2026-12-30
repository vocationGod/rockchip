#include "In.hpp"
#include "Token.hpp"

class In::Private
{
    friend class In;
private:
    /** 父对象 */
    Encoder* parent = nullptr;
};

In::In(Encoder *parent)
    : d(std::unique_ptr<Private>(new Private()))
{   
    /** 设置父对象 */
    d->parent = parent;

    /** 设置送图回调 */
    setDelegator(std::bind(&In::transmit, this, std::placeholders::_1, std::placeholders::_2));
}

In::~In()
{
    if(isRunning()) {
        pause();
    }
}

bool In::transmit(const std::shared_ptr<mpp::Frame>& frame, int timeout)
{
    PIXEL_FORMAT_E enPixelFormat = RK_FMT_BUTT;
    switch(d->parent->format()) {
    #define CREATE_CASE(m0, m1, ...)  case mpp::Format::m0: enPixelFormat = m1; break;
        MPP_FORMAT_MAP_TOKENS(CREATE_CASE)
    #undef  CREATE_CASE
    }

    if(enPixelFormat == RK_FMT_BUTT) {
        return false;
    }

    /** 提取元信息 */
    int planes = 0, bits = 0, hs = 0, vs = 0, wa = 0, ha = 0;
    MPP_FORMAT_META_DATA(d->parent->format(), planes, bits, hs, vs, wa, ha);

    VIDEO_FRAME_INFO_S stFrame      = {};
    stFrame.stVFrame.u32Width       = frame->width();
    stFrame.stVFrame.u32Height      = frame->height();
    stFrame.stVFrame.u32VirWidth    = (frame->linesize() * 8 + bits - 1) / bits;
    stFrame.stVFrame.u32VirHeight   = frame->height();
    stFrame.stVFrame.enPixelFormat  = enPixelFormat;
    stFrame.stVFrame.u64PTS         = frame->pts();

    MB_BLK blk = {};
    MB_EXT_CONFIG_S stMbExtConfig   = {};

    auto handle                     = frame->handle();
    stMbExtConfig.u64Size           = frame->sizeInBytes();
    if(handle > 0) {
        stMbExtConfig.s32Fd         = handle;
    } else {
        stMbExtConfig.s32Fd         = -1;
        stMbExtConfig.pu8VirAddr    = reinterpret_cast<RK_U8*>(frame->bits());
    }

    if(RK_MPI_SYS_CreateMB(&blk, &stMbExtConfig) != RK_SUCCESS) {
        return false;
    }

    stFrame.stVFrame.pMbBlk         = blk;

    auto result = RK_MPI_VENC_SendFrame(d->parent->chn(), &stFrame, timeout);
    RK_MPI_MB_ReleaseMB(blk);

    return (result == RK_SUCCESS);
}