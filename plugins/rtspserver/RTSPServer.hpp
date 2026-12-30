#pragma once
#include <mpp/RTSPServer.hpp>
#include <mpp/Fragment.hpp>

#include <unordered_map>

extern "C" {
#include "rtsp_demo/rtsp_demo.h"
}

class In;
class RTSPServer : public mpp::RTSPServer
{
public:
    explicit RTSPServer();
    ~RTSPServer();

public:
    /** override */
    bool start() override;
    /** override */
    bool stop() override;
    /** override */
    std::shared_ptr<In> in(const std::string& stream) override;
    /** 句柄 */
    rtsp_demo_handle server() const;

private:
    class Private;
    std::unique_ptr<Private> d;
};