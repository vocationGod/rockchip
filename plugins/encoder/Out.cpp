#include "Out.hpp"
#include "Token.hpp"

class Out::Private
{
    friend class Out;
private:
    /** 父对象 */
    Encoder* parent = nullptr;
};

Out::Out(Encoder* parent)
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

std::shared_ptr<mpp::Fragment> Out::receive(int timeout)
{
    VENC_STREAM_S stStream  = {};
    stStream.u32PackCount   = 1;
    stStream.pstPack        = new VENC_PACK_S[stStream.u32PackCount];

    if(RK_MPI_VENC_GetStream(d->parent->chn(), &stStream, timeout) != RK_SUCCESS) {
        delete [] stStream.pstPack;
        return nullptr;
    }
    
    mpp::Fragment::Type type = mpp::Fragment::NONE;
    if(d->parent->media() == mpp::Media::H264) {
        switch(stStream.pstPack->DataType.enH264EType) {
        #define CREATE_CASE(m0, m1)    case H264E_NALU_TYPE_E::m1: type = mpp::Fragment::m0; break;
            MPP_H264_NALU_MAP_TOKENS(CREATE_CASE)
        #undef  CREATE_CASE
        }
    } else if(d->parent->media() == mpp::Media::H265) {
        switch(stStream.pstPack->DataType.enH265EType) {
        #define CREATE_CASE(m0, m1)    case H265E_NALU_TYPE_E::m1: type = mpp::Fragment::m0; break;
            MPP_H265_NALU_MAP_TOKENS(CREATE_CASE)
        #undef  CREATE_CASE
        }
    }

    auto fragment = std::shared_ptr<mpp::Fragment>(new mpp::Fragment(
        (uint8_t *)(RK_MPI_MB_Handle2VirAddr(stStream.pstPack->pMbBlk)),
        (int)stStream.pstPack->u32Len,
        d->parent->media(),
        type,
        [stStream, this]() mutable {
            RK_MPI_VENC_ReleaseStream(d->parent->chn(), &stStream);
            delete [] stStream.pstPack;
        }
    ));

    if(fragment) {
        fragment->setPts((int64_t)stStream.pstPack->u64PTS);
    }

    return fragment;
}