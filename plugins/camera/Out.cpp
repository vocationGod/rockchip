#include "Out.hpp"
#include "Freeze.hpp"
#include "Flip.hpp"

#define MPP_FORMAT_MAP_TOKENS(F) \
    F(GREY,         RK_FMT_YUV400SP)              \
    F(YUV420P,      RK_FMT_YUV420P)               \
    F(YUV422P,      RK_FMT_YUV422P)               \
    F(YUV420SP,     RK_FMT_YUV420SP)              \
    F(YUV422SP,     RK_FMT_YUV422SP)              \
    F(YUYV,         RK_FMT_YUV422_YUYV)           \
    F(UYVY,         RK_FMT_YUV422_UYVY)           \
    F(YVYU,         RK_FMT_YUV422_YVYU)           \
    F(VYUY,         RK_FMT_YUV422_VYUY)           \
    F(YVU420P,      RK_FMT_YUV420P_VU)            \
    F(YVU420SP,     RK_FMT_YUV420SP_VU)           \
    F(YVU422SP,     RK_FMT_YUV422SP_VU)           \
    F(YUV444P,      RK_FMT_YUV444P)               \
    F(YUV444SP,     RK_FMT_YUV444SP)              \
    F(YUV420SP10,   RK_FMT_YUV420SP_10BIT)        \
    F(RGB888,       RK_FMT_RGB888)                \
    F(BGR888,       RK_FMT_BGR888)                \
    F(ARGB8888,     RK_FMT_ARGB8888)              \
    F(ABGR8888,     RK_FMT_ABGR8888)              \
    F(BGRA8888,     RK_FMT_BGRA8888)              \
    F(RGBA8888,     RK_FMT_RGBA8888)              \
    F(SBGGR8,       RK_FMT_RGB_BAYER_SBGGR_8BPP)  \
    F(SGBRG8,       RK_FMT_RGB_BAYER_SGBRG_8BPP)  \
    F(SGRBG8,       RK_FMT_RGB_BAYER_SGRBG_8BPP)  \
    F(SRGGB8,       RK_FMT_RGB_BAYER_SRGGB_8BPP)  \
    F(SBGGR10,      RK_FMT_RGB_BAYER_SBGGR_10BPP) \
    F(SGBRG10,      RK_FMT_RGB_BAYER_SGBRG_10BPP) \
    F(SGRBG10,      RK_FMT_RGB_BAYER_SGRBG_10BPP) \
    F(SRGGB10,      RK_FMT_RGB_BAYER_SRGGB_10BPP) \
    F(SBGGR12,      RK_FMT_RGB_BAYER_SBGGR_12BPP) \
    F(SGBRG12,      RK_FMT_RGB_BAYER_SGBRG_12BPP) \
    F(SGRBG12,      RK_FMT_RGB_BAYER_SGRBG_12BPP) \
    F(SRGGB12,      RK_FMT_RGB_BAYER_SRGGB_12BPP) \
    F(SBGGR16,      RK_FMT_RGB_BAYER_SBGGR_16BPP) \
    F(SGBRG16,      RK_FMT_RGB_BAYER_SGBRG_16BPP) \
    F(SGRBG16,      RK_FMT_RGB_BAYER_SGRBG_16BPP) \
    F(SRGGB16,      RK_FMT_RGB_BAYER_SRGGB_16BPP)

#define MPP_FORMAT_CREATE_CASE(name, value, m0, m1, m2, m3, m4, m5)    case mpp::Format::name : planes = m0; bits = m1; hs = m2; vs = m3; wa = m4; ha = m5; break;
#define MPP_FORMAT_META_DATA(format, planes, bits, hs, vs, wa, ha) \
    switch(format) { \
        MPP_FORMAT_TOKENS(MPP_FORMAT_CREATE_CASE) \
    }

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
    /** 翻转指令 */
    std::shared_ptr<Flip> flip;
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

    /** 翻转指令 */
    d->flip = std::shared_ptr<Flip>(new Flip(this));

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
    PIXEL_FORMAT_E enPixelFormat = RK_FMT_BUTT;
    switch(d->parent->format()) {
    #define CREATE_CASE(m0, m1)  case mpp::Format::m0: enPixelFormat = m1; break;
        MPP_FORMAT_MAP_TOKENS(CREATE_CASE)
    #undef  CREATE_CASE
    }

    if(enPixelFormat == RK_FMT_BUTT) {
        return false;
    }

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
    }else if(iid == Flip_iid) {
        return d->flip.get();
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

    /** 提取元信息 */
    int planes = 0, bits = 0, hs = 0, vs = 0, wa = 0, ha = 0;
    MPP_FORMAT_META_DATA(d->parent->format(), planes, bits, hs, vs, wa, ha);

    int linesize[3]  = {0, 0, 0};
    for(int i=0; i<planes; ++i) {
        auto mbits = (planes == 2 && i > 0) ? (bits * 2) : bits;
        auto mhs   = (planes == 1 || i > 0) ? hs : 0;

        linesize[i]  = (int)(((stFrame.stVFrame.u32VirWidth >> mhs) * mbits + 7) / 8);
    }

    /** 注意Rockchip最大平面数量为2，所以Frame的save和load接口可能不适应 */
    uint8_t* address[3] = {nullptr, nullptr, nullptr};
    for(int i=0; i<RK_MAX_COLOR_COMPONENT && i<3; ++i) {
        address[i] = (uint8_t*)stFrame.stVFrame.pVirAddr[i];
    }

    auto frame = std::shared_ptr<mpp::Frame>(new mpp::Frame(
        RK_MPI_MB_Handle2Fd(stFrame.stVFrame.pMbBlk),
        address,
        (int)stFrame.stVFrame.u32Width,
        (int)stFrame.stVFrame.u32Height,
        d->parent->format(),
        (int64_t)RK_MPI_MB_GetSize(stFrame.stVFrame.pMbBlk),
        linesize,
        [stFrame, this]() { RK_MPI_VI_ReleaseChnFrame(d->parent->pipe(), d->chn, &stFrame); }
    ));

    if(frame) {
        frame->setPts(stFrame.stVFrame.u64PTS);
    }
    
    return frame;
}
