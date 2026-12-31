#include "Flip.hpp"

class Flip::Private
{
    friend class Flip;
private:
    /** 父对象 */
    Out* parent = nullptr;
    /** 翻转标记 */
    mpp::Flip::Orientations orientations = {};
};

Flip::Flip(Out *parent)
    : d(std::unique_ptr<Private>(new Private()))
{
    d->parent = parent;
}

Flip::~Flip()
{
}

mpp::Flip::Orientations Flip::flip() const
{
    return d->orientations;
}

bool Flip::setFlip(Orientations orientations)
{
    if(!d->parent->isRunning()) {
        d->orientations = orientations;
        return true;
    }

    VPSS_CHN_ATTR_S stChnAttr = {}; 
    if(RK_MPI_VPSS_GetChnAttr(d->parent->parent()->grp(), d->parent->chn(), &stChnAttr) != RK_SUCCESS) {
        return false;
    }

    stChnAttr.bFlip     = (orientations & Orientation::Vertial)    ? RK_TRUE : RK_FALSE;
    stChnAttr.bMirror   = (orientations & Orientation::Horizontal) ? RK_TRUE : RK_FALSE;

    if(RK_MPI_VPSS_SetChnAttr(d->parent->parent()->grp(), d->parent->chn(), &stChnAttr) != RK_SUCCESS) {
        return false;
    }

    d->orientations = orientations;
    return true;
}

Out *Flip::parent() const
{
    return d->parent;
}
