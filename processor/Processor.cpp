#include "Processor.hpp"
#include "Token.hpp"
#include "Out.hpp"
#include "In.hpp"

class Processor::Private
{
    friend class Processor;
private:
    /** 组号(0) */
    RK_S32 grp = -1;
     /** 输出端口 */
    std::shared_ptr<In> in;
    /** 输出端口 */
    std::unordered_map<int, std::shared_ptr<Out>> outs;
};

static std::mutex mutex;
static std::vector<bool> pools(VPSS_MAX_GRP_NUM, false);

Processor::Processor()
    : d(std::unique_ptr<Private>(new Private()))
{
}

Processor::~Processor()
{
    if(isRunning()) {
        stop();
    }
}

bool Processor::start()
{
    if(RK_MPI_SYS_Init() != RK_SUCCESS) {
        return false;
    }

    VPSS_GRP_ATTR_S stVPSSGrpAttr               = {};

    stVPSSGrpAttr.u32MaxW                       = 4096;                     // MPI NO USE
    stVPSSGrpAttr.u32MaxH                       = 2160;                     // MPI NO USE
    stVPSSGrpAttr.enPixelFormat                 = RK_FMT_YUV420SP;          // MPI NO USE
    stVPSSGrpAttr.enDynamicRange                = DYNAMIC_RANGE_SDR8;       // MPI NO USE
    stVPSSGrpAttr.enCompressMode                = COMPRESS_MODE_NONE;       
    stVPSSGrpAttr.stFrameRate.s32SrcFrameRate   = -1;   
    stVPSSGrpAttr.stFrameRate.s32DstFrameRate   = -1;

    std::lock_guard<std::mutex> locker(mutex);
    auto iter = std::find(pools.begin(), pools.end(), false);
    if(iter == pools.end()) {
        RK_MPI_SYS_Exit();
        return false;
    }

    d->grp = std::distance(pools.begin(), iter);
    pools[d->grp]  = true;

    if(RK_MPI_VPSS_CreateGrp(d->grp, &stVPSSGrpAttr) != RK_SUCCESS) {
        RK_MPI_SYS_Exit();
        return false;
    }

    if(RK_MPI_VPSS_StartGrp(d->grp) != RK_SUCCESS) {
        RK_MPI_VPSS_DestroyGrp(d->grp);
        RK_MPI_SYS_Exit();
        return false;
    }

    setRunning(true);
    return true;
}

bool Processor::stop()
{
    if(isRunning()) {
        std::lock_guard<std::mutex> locker(mutex);
        pools[d->grp] = false;

        d->in = nullptr;
        d->outs.clear();

        RK_MPI_VPSS_StopGrp(d->grp);
        RK_MPI_VPSS_DestroyGrp(d->grp);

        d->grp = -1;
    }

    setRunning(false);
    return true;
}

std::shared_ptr<mpp::Processor::In> Processor::in(int index)
{
    if(index != 0) {
        return nullptr;
    }

    if(!isRunning()) {
        return nullptr;
    }

    if(!d->in) {
        d->in = std::shared_ptr<In>(new ::In(this));
    }

    return d->in;
}

std::shared_ptr<mpp::Processor::Out> Processor::out(int index)
{
    if(!isRunning()) {
        return nullptr;
    }

    if(index < 0 || index >= VPSS_MAX_CHN_NUM) {
        return nullptr;
    }

    auto iter = d->outs.find(index);
    if(iter == d->outs.end()) {
        auto out = std::shared_ptr<Out>(new ::Out(this, index));
        d->outs[index] = out;
    }

    return d->outs[index];
}

RK_S32 Processor::grp() const
{
    return d->grp;
}

MPP_REGISTER_PROCESSOR(Processor)