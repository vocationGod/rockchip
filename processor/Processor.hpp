#pragma once
#include <mpp/Processor.hpp>
#include <mpp/Frame.hpp>

#include <unordered_map>
#include <vector>
#include <mutex>

#include "rk_mpi_vpss.h"
#include "rk_mpi_sys.h"
#include "rk_mpi_mb.h"

class Processor : public mpp::Processor
{
public:
    explicit Processor();
    ~Processor();

public:
    /** override */
    bool start() override;
    /** override */
    bool stop() override;
    /** override */
    std::shared_ptr<In> in(int index = 0) override;
    /** override */
    std::shared_ptr<Out> out(int index = 0) override;
    /** 分组通道 */
    RK_S32 grp() const;

private:
    class Private;
    std::unique_ptr<Private> d;
};