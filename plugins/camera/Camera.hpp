#pragma once
#include <mpp/Camera.hpp>
#include <mpp/Frame.hpp>

#include <cstring>
#include <vector>
#include <mutex>

#include "rk_mpi_sys.h"
#include "rk_mpi_mb.h"
#include "rk_mpi_vi.h"

class Out;
class Camera : public mpp::Camera
{
public:
    explicit Camera();
    ~Camera();

public:
    /** override */
    bool start() override;
    /** override */
    bool stop() override;
    /** override */
    std::shared_ptr<Out> out(int index = 0) override;
    /** 设备号 */
    RK_S32 dev() const;
    /** 管道号 */
    RK_S32 pipe() const;

private:
    class Private;
    std::unique_ptr<Private> d;
};