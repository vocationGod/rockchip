#include "Decoder.hpp"
#include "Token.hpp"
#include "Out.hpp"
#include "In.hpp"

class Decoder::Private
{
    friend class Decoder;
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
static std::vector<bool> pools(VDEC_MAX_CHN_NUM, false);

Decoder::Decoder()
    : d(std::unique_ptr<Private>(new Private()))
{
}

Decoder::~Decoder()
{
    if(isRunning()) {
        stop();
    }
}

bool Decoder::start()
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

    VDEC_CHN_ATTR_S stChnAttr   = {};
    stChnAttr.enType            = enType;  
    stChnAttr.enMode            = (enType == RK_VIDEO_ID_MJPEG ? VIDEO_MODE_FRAME : VIDEO_MODE_STREAM);

    stChnAttr.u32PicWidth       = width();
    stChnAttr.u32PicHeight      = height();
    stChnAttr.u32FrameBufSize   = stChnAttr.u32PicWidth * stChnAttr.u32PicHeight * 4;
    stChnAttr.u32FrameBufCnt    = capacity();
    stChnAttr.u32StreamBufCnt   = stChnAttr.u32FrameBufCnt + 50;

    std::lock_guard<std::mutex> locker(mutex);
    auto iter = std::find(pools.begin(), pools.end(), false);
    if(iter == pools.end()) {
        RK_MPI_SYS_Exit();
        return false;
    }

    d->chn = std::distance(pools.begin(), iter);
    pools[d->chn]  = true;
    
    if(RK_MPI_VDEC_CreateChn(d->chn, &stChnAttr) != RK_SUCCESS) {
        RK_MPI_SYS_Exit();
        return false;
    }
    
    VDEC_CHN_PARAM_S stChnParam = {};
    if(enType == RK_VIDEO_ID_MJPEG) {
        stChnParam.stVdecPictureParam.enPixelFormat = RK_FMT_YUV420SP;
    } else {
        stChnParam.stVdecVideoParam.enCompressMode = COMPRESS_MODE_NONE;
    }

    if(RK_MPI_VDEC_SetChnParam(d->chn, &stChnParam) != RK_SUCCESS) {
        RK_MPI_VDEC_DestroyChn(d->chn);
        RK_MPI_SYS_Exit();
        return false;
    }
    
    if(RK_MPI_VDEC_StartRecvStream(d->chn) != RK_SUCCESS) {
        RK_MPI_VDEC_DestroyChn(d->chn);
        RK_MPI_SYS_Exit();
        return false;
    }
        
    d->descriptor = RK_MPI_VDEC_GetFd(d->chn);

    setRunning(true);
    return true;
}

bool Decoder::stop()
{
    if(isRunning()) {
        std::lock_guard<std::mutex> locker(mutex);
        pools[d->chn] = false;

        d->in  = nullptr;
        d->out = nullptr;

        RK_MPI_VDEC_StopRecvStream(d->chn);
        RK_MPI_VDEC_CloseFd(d->chn);
        RK_MPI_VDEC_DestroyChn(d->chn);

        RK_MPI_SYS_Exit();

        d->chn = -1;
        d->descriptor = -1;
    }

    setRunning(false);
    return true;
}

std::shared_ptr<mpp::Decoder::In> Decoder::in(int index)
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

std::shared_ptr<mpp::Decoder::Out> Decoder::out(int index)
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

RK_S32 Decoder::chn() const
{
    return d->chn;
}

RK_S32 Decoder::descriptor() const
{
    return d->descriptor;
}

MPP_REGISTER_DECODER(Decoder)