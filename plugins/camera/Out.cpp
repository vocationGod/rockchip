#include "Out.hpp"
#include "Freeze.hpp"

class Out::Private
{
    friend class Out;
private:
    /** 通道号 */
    RK_S32 chn = -1;
    /** 文件描述符 */
    RK_S32 descriptor = -1;
    /** 父对象 */
    Camera* parent = nullptr;
    /** 冻结指令 */
    std::shared_ptr<Freeze> freeze;
};

static std::mutex mutex;
static std::vector<bool> pools(VI_MAX_CHN_NUM, false);

Out::Out(Camera* parent)
    : d(std::unique_ptr<Private>(new Private()))
{
    /** 设置父对象 */
    d->parent = parent;

    /** 冻结指令 */
    d->freeze = std::shared_ptr<Freeze>(new Freeze(this));

    /** 设置拿图回调 */
    setDelegator(std::bind(&Out::receive, this, std::placeholders::_1));
}

Out::~Out()
{
    if(isRunning()) {
        pause();
    }
}

bool Out::resume()
{
    PIXEL_FORMAT_E enPixelFormat = RK_FMT_YUV420SP;
    
    VI_CHN_ATTR_S stChnAttr             = {};

    stChnAttr.stSize.u32Width           = d->parent->width();            
    stChnAttr.stSize.u32Height          = d->parent->height();
    stChnAttr.enPixelFormat             = enPixelFormat;
    stChnAttr.u32Depth                  = d->parent->capacity();
    stChnAttr.stFrameRate               = {-1, -1};
    stChnAttr.bFlip                     = RK_FALSE;
    stChnAttr.bMirror                   = RK_FALSE;

    stChnAttr.stIspOpt.enCaptureType    = VI_V4L2_CAPTURE_TYPE_VIDEO_CAPTURE_MPLANE;
    stChnAttr.stIspOpt.enMemoryType     = VI_V4L2_MEMORY_TYPE_MMAP;
    stChnAttr.stIspOpt.bNoUseLibV4L2    = RK_FALSE;

    stChnAttr.enAllocBufType            = VI_ALLOC_BUF_TYPE_EXTERNAL;

    stChnAttr.stIspOpt.stMaxSize        = {3840, 2160};
    stChnAttr.stIspOpt.u32BufSize       = 3840 * 2160 * 4;
    
    stChnAttr.stIspOpt.u32BufCount      = stChnAttr.u32Depth;

    strncpy(stChnAttr.stIspOpt.aEntityName, d->parent->device().c_str(), MAX_VI_ENTITY_NAME_LEN);

    std::lock_guard<std::mutex> locker(mutex);
    auto iter = std::find(pools.begin(), pools.end(), false);
    if(iter == pools.end()) {
        return false;
    }

    d->chn = std::distance(pools.begin(), iter);
    pools[d->chn]  = true;

    if(RK_MPI_VI_SetChnAttr(d->parent->pipe(), d->chn, &stChnAttr) != RK_SUCCESS) {
        return false;
    }

    if(RK_MPI_VI_EnableChn(d->parent->pipe(), d->chn) != RK_SUCCESS) {
        return false;
    }
    
    d->descriptor = RK_MPI_VI_GetChnFd(d->parent->pipe(), d->chn);
    return mpp::Camera::Out::resume();
}

bool Out::pause()
{
    if(isRunning()) {
        std::lock_guard<std::mutex> locker(mutex);    
        pools[d->chn] = false;

        RK_MPI_VI_CloseChnFd(d->parent->pipe(), d->chn);
        RK_MPI_VI_DisableChn(d->parent->pipe(), d->chn);

        d->chn = -1;
        d->descriptor = -1;
    }
    
    return mpp::Camera::Out::pause();
}

int Out::descriptor() const
{
    return d->descriptor;
}

mpp::Ctrl *Out::query(const std::string &iid)
{
    if(iid == Freeze_iid) {
        return d->freeze.get();
    }

    return nullptr;
}

Camera *Out::parent() const
{
    return d->parent;
}

RK_S32 Out::chn() const
{
    return d->chn;
}

std::shared_ptr<mpp::Frame> Out::receive(int timeout)
{
    if(!isRunning()) {
        return nullptr;
    }
    
    VIDEO_FRAME_INFO_S stFrame  = {};
    if(RK_MPI_VI_GetChnFrame(d->parent->pipe(), d->chn, &stFrame, timeout) != RK_SUCCESS) {
        return nullptr;
    }

    int linesize[3]  = {1920, 1920};
    uint8_t* bits[3] = {(uint8_t*)stFrame.stVFrame.pVirAddr[0], (uint8_t*)stFrame.stVFrame.pVirAddr[1]};
    auto frame = std::shared_ptr<mpp::Frame>(new mpp::Frame(
        RK_MPI_MB_Handle2Fd(stFrame.stVFrame.pMbBlk),
        bits,
        stFrame.stVFrame.u32Width,
        stFrame.stVFrame.u32Height,
        mpp::Format::YUV420SP,
        RK_MPI_MB_GetSize(stFrame.stVFrame.pMbBlk),
        linesize,
        [stFrame, this]() { RK_MPI_VI_ReleaseChnFrame(d->parent->pipe(), d->chn, &stFrame); }
    ));

    if(frame) {
        frame->setPts(stFrame.stVFrame.u64PTS);
    }

    return frame;
}
