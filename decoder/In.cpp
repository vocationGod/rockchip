#include "In.hpp"

class In::Private
{
    friend class In;
private:
    /** 父对象 */
    Decoder* parent = nullptr;
};

In::In(Decoder* parent)
    : d(std::unique_ptr<Private>(new Private()))
{
    /** 设置父对象 */
    d->parent = parent;

    /** 设置送码流回调 */
    setDelegator(std::bind(&In::transmit, this, std::placeholders::_1, std::placeholders::_2));
}

In::~In()
{
    if(isRunning()) {
        pause();
    }
}

bool In::transmit(const std::shared_ptr<mpp::Fragment>& fragment, int timeout)
{
    VDEC_STREAM_S stStream      = {};
    stStream.u32Len             = fragment->sizeInBytes();
    stStream.u64PTS             = fragment->pts();
    stStream.bBypassMbBlk       = RK_FALSE;
    stStream.bEndOfFrame        = (d->parent->media() == mpp::Media::MJPEG ? RK_TRUE : RK_FALSE);
    stStream.bEndOfStream       = RK_FALSE;

    MB_BLK blk = {};
    MB_EXT_CONFIG_S stMbExtConfig = {};

    stMbExtConfig.s32Fd         = -1;
    stMbExtConfig.u64Size       = fragment->sizeInBytes();
    stMbExtConfig.pu8VirAddr    = reinterpret_cast<RK_U8*>(fragment->bits());
    
    if(RK_MPI_SYS_CreateMB(&blk, &stMbExtConfig) != RK_SUCCESS) {
        return false;
    }

    stStream.pMbBlk             = blk;

    auto result = RK_MPI_VDEC_SendStream(d->parent->chn(), &stStream, timeout);
    RK_MPI_MB_ReleaseMB(blk);
    
    return (result == RK_SUCCESS);
}