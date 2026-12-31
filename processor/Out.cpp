#include "Out.hpp"
#include "Token.hpp"
#include "Flip.hpp"
#include "Framerate.hpp"
#include "Resolution.hpp"

class Out::Private 
{
    friend class Out;
private:
    /** 通道号 */
    RK_S32 chn = -1;
    /** 文件描述符 */
    RK_S32 descriptor = -1;
    /** 父对象 */
    Processor* parent = nullptr;
    /** 输出分辨率与格式 */
    std::shared_ptr<Resolution> resolution;
    /** 帧率控制 */
    std::shared_ptr<Framerate> framerate;
    /** 翻转指令 */
    std::shared_ptr<Flip> flip;
};

Out::Out(Processor* parent, int chn)
    : d(std::unique_ptr<Private>(new Private()))
{
    /** 设置父对象 */
    d->parent = parent;

    /** 设置占用通道号 */
    d->chn = chn;

    /** 分辨率、格式 */
    d->resolution = std::shared_ptr<Resolution>(new Resolution(this));

    /** 帧率控制 */
    d->framerate = std::shared_ptr<Framerate>(new Framerate(this));

    /** 翻转指令 */
    d->flip = std::shared_ptr<Flip>(new Flip(this));

    /** 设置获取码流回调 */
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
    switch(d->resolution->format()) {
    #define CREATE_CASE(m0, m1, ...)  case mpp::Format::m0: enPixelFormat = m1; break;
        MPP_FORMAT_MAP_TOKENS(CREATE_CASE)
    #undef  CREATE_CASE
    }

    if(enPixelFormat == RK_FMT_BUTT) {
        return false;
    }

    VPSS_CHN_ATTR_S stVPSSChnAttr   = {};  

    stVPSSChnAttr.u32Width                    = 1920;
    stVPSSChnAttr.u32Height                   = 1080;
    stVPSSChnAttr.enPixelFormat               = RK_FMT_YUV420SP;
    stVPSSChnAttr.enCompressMode              = COMPRESS_MODE_NONE;
    stVPSSChnAttr.bFlip                       = RK_FALSE;
    stVPSSChnAttr.bMirror                     = RK_FALSE;
    stVPSSChnAttr.stFrameRate.s32SrcFrameRate = -1;   
    stVPSSChnAttr.stFrameRate.s32DstFrameRate = -1;   
    stVPSSChnAttr.u32Depth                    = d->parent->capacity();   
    stVPSSChnAttr.u32FrameBufCnt              = stVPSSChnAttr.u32Depth + 2;

    if(RK_MPI_VPSS_EnableChn(d->parent->grp(), d->chn) != RK_SUCCESS) {
        return false;
    }

    if(RK_MPI_VPSS_SetChnAttr(d->parent->grp(), d->chn, &stVPSSChnAttr) != RK_SUCCESS) {
        RK_MPI_VPSS_DisableChn(d->parent->grp(), d->chn);
        return false;
    }

    d->descriptor = RK_MPI_VPSS_GetChnFd(d->parent->grp(), d->chn);

    setRunning(true);

    d->flip->setFlip(d->flip->flip());
    d->framerate->setFramerate(d->framerate->srcFramerate(), d->framerate->dstFramerate());
    d->resolution->setResolution(d->resolution->width(), d->resolution->height(), d->resolution->format());

    return true;
}

bool Out::pause()
{
    if(isRunning()) {
        d->resolution->setResolution(1920, 1080, mpp::Format::YUV420SP);
        d->framerate->setFramerate(-1, -1);
        d->flip->setFlip(mpp::Flip::Orientations());

        RK_MPI_VPSS_CloseFd(d->parent->grp(), d->chn);
        RK_MPI_VPSS_DisableChn(d->parent->grp(), d->chn);
    }

    setRunning(false);
    return true;
}

int Out::descriptor() const
{
    return (d && d->parent) ? d->descriptor : -1;
}

mpp::Ctrl* Out::query(const std::string& iid)
{
    if(iid == Resolution_iid) {
        return d->resolution.get();
    }else if(iid == Flip_iid) {
        return d->flip.get();
    }else if(iid == Framerate_iid) {
        return d->framerate.get();
    }

    return nullptr;
}

Processor* Out::parent() const
{
    return d->parent;
}

RK_S32 Out::chn() const
{
    return d->chn;
}

std::shared_ptr<mpp::Frame> Out::receive(int timeout)
{
    VIDEO_FRAME_INFO_S stFrame  = {};
    if(RK_MPI_VPSS_GetChnFrame(d->parent->grp(), d->chn, &stFrame, timeout) != RK_SUCCESS) {
        return nullptr;
    }

    /** 提取元信息 */
    mpp::Format format = mpp::Format::NONE;
    switch(stFrame.stVFrame.enPixelFormat) {
    #define CREATE_CASE(m0, m1, ...)  case PIXEL_FORMAT_E::m1: format = mpp::Format::m0; break;
        MPP_FORMAT_MAP_TOKENS(CREATE_CASE)
    #undef  CREATE_CASE
    }

    int planes = 0, bits = 0, hs = 0, vs = 0, wa = 0, ha = 0;
    MPP_FORMAT_META_DATA(format, planes, bits, hs, vs, wa, ha);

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
        format,
        (int64_t)RK_MPI_MB_GetSize(stFrame.stVFrame.pMbBlk),
        linesize,
        [stFrame, this]() { RK_MPI_VPSS_ReleaseChnFrame(d->parent->grp(), d->chn, &stFrame); }
    ));

    if(frame) {
        frame->setPts(stFrame.stVFrame.u64PTS);
    }
    
    return frame;
}