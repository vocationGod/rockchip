#include "Freeze.hpp"

class Freeze::Private
{
    friend class Freeze;
private:
    /** 父对象 */
    Out* parent = nullptr;
};

Freeze::Freeze(Out *parent)
    : d(std::unique_ptr<Private>(new Private()))
{
    /** 设置父对象 */
    d->parent = parent;
}

Freeze::~Freeze()
{
}

bool Freeze::isFrozen() const
{
    if(!d->parent->isRunning()) {
        return false;
    }
    
    RK_BOOL frozen = RK_FALSE;
    if(RK_MPI_VI_GetChnFreeze(d->parent->parent()->pipe(), d->parent->chn(), &frozen) != RK_SUCCESS) {
        return false;
    }

    return (frozen == RK_TRUE);
}

bool Freeze::setFrozen(bool frozen)
{
    if(!d->parent->isRunning()) {
        return false;
    }
    
    return (RK_MPI_VI_SetChnFreeze(d->parent->parent()->pipe(), d->parent->chn(), frozen ? RK_TRUE : RK_FALSE) == RK_SUCCESS);
}

Out *Freeze::parent() const
{
    return d->parent;
}
