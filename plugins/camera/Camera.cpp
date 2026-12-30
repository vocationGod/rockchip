#include "Camera.hpp"
#include "Out.hpp"

class Camera::Private
{
    friend class Camera;
private:
    /** 设备号(0) */
    RK_S32 dev = -1;
    /** 管道号(0) */
    RK_S32 pipe = -1;
    /** 输出端口 */
    std::shared_ptr<Out> out;
};

Camera::Camera()
    : d(std::unique_ptr<Private>(new Private()))
{
}

Camera::~Camera()
{
    if(isRunning()) {
        stop();
    }
}

bool Camera::start()
{
    if(RK_MPI_SYS_Init() != RK_SUCCESS) {
        return false;
    }

    d->pipe = 0;
    d->dev  = 0;

    VI_DEV_ATTR_S stDevAttr = {};
    if(RK_MPI_VI_GetDevAttr(d->dev, &stDevAttr) == RK_ERR_VI_NOT_CONFIG) {
        if(RK_MPI_VI_SetDevAttr(d->dev,&stDevAttr) != RK_SUCCESS) {
            return false;
        }
    }

    if(RK_MPI_VI_GetDevIsEnable(d->dev) != RK_SUCCESS) {
        if(RK_MPI_VI_EnableDev(d->dev) != RK_SUCCESS) {
            return false;
        }

        VI_DEV_BIND_PIPE_S stDevBindPipe = {};
        stDevBindPipe.u32Num     = 1;
        stDevBindPipe.PipeId[0]  = d->pipe;
        if(RK_MPI_VI_SetDevBindPipe(d->dev, &stDevBindPipe) != RK_SUCCESS) {
            RK_MPI_VI_DisableDev(d->dev);
            RK_MPI_SYS_Exit();
            return false;
        }

        if(RK_MPI_VI_StartPipe(d->pipe) != RK_SUCCESS) {
            RK_MPI_VI_StopPipe(d->pipe);
            RK_MPI_VI_DisableDev(d->dev);
            RK_MPI_SYS_Exit();
            return false;
        }
    }

    setRunning(true);
    return true;
}

bool Camera::stop()
{
    if(isRunning()) {
        d->out = nullptr;

        RK_MPI_VI_StopPipe(d->pipe);
        RK_MPI_VI_DisableDev(d->dev);
        RK_MPI_SYS_Exit();

        d->pipe = -1;
        d->dev  = -1;
    }

    setRunning(false);
    return true;
}

std::shared_ptr<mpp::Camera::Out> Camera::out(int index)
{
    if(index != 0) {
        return nullptr;
    }

    if(!isRunning()) {
        return nullptr;
    }

    if(!d->out) {
        d->out = std::shared_ptr<Out>(new ::Out(this));
    }

    return d->out;
}

RK_S32 Camera::dev() const
{
    return d->dev;
}

RK_S32 Camera::pipe() const
{
    return d->pipe;
}

MPP_REGISTER_CAMERA(Camera)