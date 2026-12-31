#include "Encoder.hpp"
#include "Token.hpp"
#include "Out.hpp"
#include "In.hpp"

class Encoder::Private
{
    friend class Encoder;
private:
    /** 设备号(0) */
    RK_S32 chn = -1;
    /** 文件描述符 */
    RK_S32 descriptor = -1;
     /** 输出端口 */
    std::shared_ptr<In> in;
    /** 输出端口 */
    std::shared_ptr<Out> out;
};

static std::mutex mutex;
static std::vector<bool> pools(VENC_MAX_CHN_NUM, false);

Encoder::Encoder()
    : d(std::unique_ptr<Private>(new Private()))
{
}

Encoder::~Encoder()
{
    if(isRunning()) {
        stop();
    }
}

bool Encoder::start()
{   
    if(RK_MPI_SYS_Init() != RK_SUCCESS) {
        return false;
    }

    RK_CODEC_ID_E enType = RK_VIDEO_ID_Max;
    switch(media()) {
    #define CREATE_CASE(m0, m1, ...)    case mpp::Media::m0: enType = m1; break;
        MPP_MEDIA_MAP_TOKENS(CREATE_CASE)
    #undef  CREATE_CASE
    }

    if(enType == RK_VIDEO_ID_Max) {
        RK_MPI_SYS_Exit();
        return false;
    }

    PIXEL_FORMAT_E enPixelFormat = RK_FMT_BUTT;
    switch(format()) {
    #define CREATE_CASE(m0, m1, ...)  case mpp::Format::m0: enPixelFormat = m1; break;
        MPP_FORMAT_MAP_TOKENS(CREATE_CASE)
    #undef  CREATE_CASE
    }

    if(enPixelFormat == RK_FMT_BUTT) {
        RK_MPI_SYS_Exit();
        return false;
    }

    bool success = true;
    static std::once_flag once;
    std::call_once(once, [enType, &success]() {
        VENC_PARAM_MOD_S stModParam = {};
        if(RK_MPI_VENC_GetModParam(&stModParam) != RK_SUCCESS) {
            switch (enType) {
            case RK_VIDEO_ID_AVC:
                stModParam.enVencModType = MODTYPE_H264E;
                stModParam.stH264eModParam.u32OneStreamBuffer = 1;
                break;
            case RK_VIDEO_ID_HEVC:
                stModParam.enVencModType = MODTYPE_H265E;
                stModParam.stH265eModParam.u32OneStreamBuffer = 1;
                break;
            case RK_VIDEO_ID_MJPEG:
                stModParam.enVencModType = MODTYPE_JPEGE;
                stModParam.stJpegeModParam.u32OneStreamBuffer = 1;
                break;
            }

            if(RK_MPI_VENC_SetModParam(&stModParam) != RK_SUCCESS) {    // 多次调用会失败
                success = false;
            } else {
                success = true;
            }
        }
    });
    
    if(!success) {
        RK_MPI_SYS_Exit();
        return false;
    }

    MB_PIC_CAL_S stPicCal = {};
    PIC_BUF_ATTR_S stPicAttr = {};
    
    stPicAttr.u32Width      = width();
    stPicAttr.u32Height     = height();
    stPicAttr.enPixelFormat = enPixelFormat;
    
    if(RK_MPI_CAL_COMM_GetPicBufferSize(&stPicAttr, &stPicCal) != RK_SUCCESS) {
        RK_MPI_SYS_Exit();
        return false;
    }

    VENC_CHN_ATTR_S stChnAttr               = {};
    stChnAttr.stVencAttr.enType             = enType;
    stChnAttr.stVencAttr.enPixelFormat      = stPicAttr.enPixelFormat;
    stChnAttr.stVencAttr.u32PicWidth        = stPicAttr.u32Width;
    stChnAttr.stVencAttr.u32PicHeight       = stPicAttr.u32Height;
    stChnAttr.stVencAttr.u32VirWidth        = stPicCal.u32VirWidth;
    stChnAttr.stVencAttr.u32VirHeight       = stPicCal.u32VirHeight;
    stChnAttr.stVencAttr.u32BufSize         = stPicCal.u32MBSize;
    stChnAttr.stVencAttr.u32StreamBufCnt    = capacity();
    stChnAttr.stVencAttr.bByFrame           = RK_FALSE;
    stChnAttr.stVencAttr.u32Profile         = (enType == RK_VIDEO_ID_AVC) ? (RK_U32)H264E_PROFILE_HIGH : (RK_U32)H265E_PROFILE_MAIN;
    stChnAttr.stGopAttr.enGopMode           = VENC_GOPMODE_INIT;

    switch(enType) {
    case RK_VIDEO_ID_AVC:
        stChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H264CBR;
        stChnAttr.stRcAttr.stH264Cbr.u32BitRate           = 3000;
        stChnAttr.stRcAttr.stH264Cbr.u32Gop               = 60;
        break;
    case RK_VIDEO_ID_HEVC:
        stChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H265CBR;
        stChnAttr.stRcAttr.stH265Cbr.u32BitRate           = 3000;
        stChnAttr.stRcAttr.stH265Cbr.u32Gop               = 60;
        break;
    case RK_VIDEO_ID_MJPEG:
        stChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_MJPEGCBR;
        break;
    }

    std::lock_guard<std::mutex> locker(mutex);
    auto iter = std::find(pools.begin(), pools.end(), false);
    if(iter == pools.end()) {
        RK_MPI_SYS_Exit();
        return false;
    }

    d->chn = std::distance(pools.begin(), iter);
    pools[d->chn]  = true;
    
    if(RK_MPI_VENC_CreateChn(d->chn, &stChnAttr) != RK_SUCCESS) {
        RK_MPI_SYS_Exit();
        return false;
    }
    
    VENC_RECV_PIC_PARAM_S stRecvParam = {};
    stRecvParam.s32RecvPicNum = -1;
    if(RK_MPI_VENC_StartRecvFrame(d->chn, &stRecvParam) != RK_SUCCESS) {
        RK_MPI_VENC_DestroyChn(d->chn);
        RK_MPI_SYS_Exit();
        return false;
    }
    
    d->descriptor = RK_MPI_VENC_GetFd(d->chn);

    setRunning(true);
    return true;
}

bool Encoder::stop()
{
    if(isRunning()) {
        std::lock_guard<std::mutex> locker(mutex);    
        pools[d->chn] = false;

        d->in  = nullptr;
        d->out = nullptr;

        RK_MPI_VENC_StopRecvFrame(d->chn);
        RK_MPI_VENC_CloseFd(d->chn);
        RK_MPI_VENC_DestroyChn(d->chn);

        RK_MPI_SYS_Exit();

        d->chn = -1;
        d->descriptor = -1;
    }

    setRunning(false);
    return true;
}

std::shared_ptr<mpp::Encoder::In> Encoder::in(int index)
{
    if(index != 0) {
        return nullptr;
    }

    if(!isRunning()) {
        return nullptr;
    }

    if(!d->in) {
        d->in = std::shared_ptr<In>(new ::In(this));
    }

    return d->in;
}

std::shared_ptr<mpp::Encoder::Out> Encoder::out(int index)
{
    if(index != 0) {
        return nullptr;
    }

    if(!isRunning()) {
        return nullptr;
    }

    if(!d->out) {
        d->out = std::shared_ptr<Out>(new ::Out(this));
    }

    return d->out;
}

RK_S32 Encoder::chn() const
{
    return d->chn;
}

RK_S32 Encoder::descriptor() const
{
    return d->descriptor;
}

MPP_REGISTER_ENCODER(Encoder)