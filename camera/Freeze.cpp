#include "Freeze.hpp"

class Freeze::Private
{
    friend class Freeze;
private:
    /** 父对象 */
    Out* parent = nullptr;
    /** 冻结标记 */
    bool frozen = false;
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
    return d->frozen;
}

bool Freeze::setFrozen(bool frozen)
{
    if(!d->parent->isRunning()) {
        d->frozen = frozen;
        return true;
    }

    if(RK_MPI_VI_SetChnFreeze(d->parent->parent()->pipe(), d->parent->chn(), frozen ? RK_TRUE : RK_FALSE) != RK_SUCCESS) {
        return false;
    }   

    d->frozen = frozen;
    return true;
}

Out *Freeze::parent() const
{
    return d->parent;
}
