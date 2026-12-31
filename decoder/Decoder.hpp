#pragma once
#include <mpp/Decoder.hpp>

#include <mpp/Fragment.hpp>
#include <mpp/Frame.hpp>

#include <vector>
#include <mutex>

#include "rk_mpi_vdec.h"
#include "rk_mpi_sys.h"
#include "rk_mpi_mb.h"

class Decoder : public mpp::Decoder
{
public:
    explicit Decoder();
    ~Decoder();

public:
    /** override */
    bool start() override;
    /** override */
    bool stop() override;
    /** override */
    std::shared_ptr<In> in(int index = 0) override;
    /** override */
    std::shared_ptr<Out> out(int index = 0) override;
        /** 通道号 */
    RK_S32 chn() const;
    /** 文件描述符 */
    RK_S32 descriptor() const;

private:
    class Private;
    std::unique_ptr<Private> d;
};