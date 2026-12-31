#include "Resolution.hpp"
#include "Token.hpp"

class Resolution::Private
{
    friend class Resolution;
private:
    /** 父对象 */
    Out* parent = nullptr;
    /** 尺寸 */
    int width = 1920, height = 1080;
    /** 格式 */
    mpp::Format format = mpp::Format::YUV420SP;
};

Resolution::Resolution(Out* parent)
    : d(std::unique_ptr<Private>(new Private()))
{
    d->parent = parent;
}

Resolution::~Resolution()
{

}

int Resolution::width() const
{
    return d->width;
}

int Resolution::height() const 
{
    return d->height;
}

mpp::Format Resolution::format() const
{
    return d->format;
}

bool Resolution::setResolution(int width, int height, mpp::Format format)
{
    if(!d->parent->isRunning()) {
        d->width    = width;
        d->height   = height;
        d->format   = format;
        return true;
    }

    VPSS_CHN_ATTR_S stChnAttr = {}; 
    if(RK_MPI_VPSS_GetChnAttr(d->parent->parent()->grp(), d->parent->chn(), &stChnAttr) != RK_SUCCESS) {
        return false;
    }

    PIXEL_FORMAT_E enPixelFormat = RK_FMT_BUTT;
    switch(format) {
    #define CREATE_CASE(m0, m1, ...)  case mpp::Format::m0: enPixelFormat = m1; break;
        MPP_FORMAT_MAP_TOKENS(CREATE_CASE)
    #undef  CREATE_CASE
    }

    if(enPixelFormat == RK_FMT_BUTT) {
        return false;
    }

    stChnAttr.u32Width                    = width;
    stChnAttr.u32Height                   = height;
    stChnAttr.enPixelFormat               = enPixelFormat;

    if(RK_MPI_VPSS_SetChnAttr(d->parent->parent()->grp(), d->parent->chn(), &stChnAttr) != RK_SUCCESS) {
        return false;
    }

    d->width    = width;
    d->height   = height;
    d->format   = format;
    return true;
}