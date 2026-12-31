#include "Framerate.hpp"

class Framerate::Private
{
    friend class Framerate;
private:
    /** 父对象 */
    Out* parent = nullptr;
    /** 帧率 */
    int srcFramerate = -1, dstFramerate = -1;
};

Framerate::Framerate(Out* parent)
    : d(std::unique_ptr<Private>(new Private()))
{
    d->parent = parent;
}

Framerate::~Framerate()
{

}

int Framerate::srcFramerate() const
{
    return d->srcFramerate;
}

int Framerate::dstFramerate() const
{
    return d->dstFramerate;
}

bool Framerate::setFramerate(int src, int dst)
{
    if(!d->parent->parent()->isRunning()) {
        return false;
    }

    if(!d->parent->isRunning()) {
        d->srcFramerate = src;
        d->dstFramerate = dst;
        return true;
    }

    VPSS_GRP_ATTR_S stVPSSGrpAttr = {};
    if(RK_MPI_VPSS_GetGrpAttr(d->parent->parent()->grp(), &stVPSSGrpAttr) != RK_SUCCESS) {
        return false;
    }

    stVPSSGrpAttr.stFrameRate.s32SrcFrameRate = src;
    stVPSSGrpAttr.stFrameRate.s32DstFrameRate = dst;

    if(RK_MPI_VPSS_SetGrpAttr(d->parent->parent()->grp(), &stVPSSGrpAttr) != RK_SUCCESS) {
        return false;
    }

    VPSS_CHN_ATTR_S stChnAttr = {};
    if(RK_MPI_VPSS_GetChnAttr(d->parent->parent()->grp(), d->parent->chn(), &stChnAttr) != RK_SUCCESS) {
        return false;
    }

    stChnAttr.stFrameRate.s32SrcFrameRate = dst;
    stChnAttr.stFrameRate.s32DstFrameRate = dst;

    if(RK_MPI_VPSS_SetChnAttr(d->parent->parent()->grp(), d->parent->chn(), &stChnAttr) != RK_SUCCESS) {
        return false;
    }
    
    d->srcFramerate = src;
    d->dstFramerate = dst;
    return true;
}
