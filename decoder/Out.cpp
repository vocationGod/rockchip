#include "Out.hpp"
#include "Token.hpp"

class Out::Private
{
    friend class Out;
private:
    /** 父对象 */
    Decoder* parent = nullptr;
};

Out::Out(Decoder* parent)
    : d(std::unique_ptr<Private>(new Private()))
{
    /** 设置父对象 */
    d->parent = parent;

    /** 设置获取码流回调 */
    setDelegator(std::bind(&Out::receive, this, std::placeholders::_1));
}

Out::~Out()
{
    if(isRunning()) {
        pause();
    }
}

int Out::descriptor() const
{
    return (d && d->parent) ? d->parent->descriptor() : -1;
}

std::shared_ptr<mpp::Frame> Out::receive(int timeout)
{
    VIDEO_FRAME_INFO_S stFrame  = {};
    if(RK_MPI_VDEC_GetFrame(d->parent->chn(), &stFrame, timeout) != RK_SUCCESS) {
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
        [stFrame, this]() { RK_MPI_VDEC_ReleaseFrame(d->parent->chn(), &stFrame); }
    ));

    if(frame) {
        frame->setPts(stFrame.stVFrame.u64PTS);
    }
    
    return frame;
}