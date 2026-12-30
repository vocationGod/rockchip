#include "Flip.hpp"

class Flip::Private
{
    friend class Flip;
private:
    /** 父对象 */
    Out* parent = nullptr;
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
    Orientations orientations = {};
    if(!d->parent->isRunning()) {
        return orientations;
    }

    VI_CHN_ATTR_S stChnAttr = {};
    if(RK_MPI_VI_GetChnAttr(d->parent->parent()->pipe(), d->parent->chn(), &stChnAttr) != RK_SUCCESS) {
        return orientations;
    }

    orientations &= (stChnAttr.bFlip == RK_TRUE);
    orientations &= (stChnAttr.bMirror == RK_TRUE);

    return orientations;
}

bool Flip::setFlip(Orientations orientations)
{
    if(!d->parent->isRunning()) {
        return false;
    }

    VI_CHN_ATTR_S stChnAttr = {};
    if(RK_MPI_VI_GetChnAttr(d->parent->parent()->pipe(), d->parent->chn(), &stChnAttr) != RK_SUCCESS) {
        return false;
    }

    stChnAttr.bFlip     = (orientations & Orientation::Vertial)    ? RK_TRUE : RK_FALSE;
    stChnAttr.bMirror   = (orientations & Orientation::Horizontal) ? RK_TRUE : RK_FALSE;

    return (RK_MPI_VI_SetChnAttr(d->parent->parent()->pipe(), d->parent->chn(), &stChnAttr) == RK_SUCCESS);
}

Out *Flip::parent() const
{
    return d->parent;
}
