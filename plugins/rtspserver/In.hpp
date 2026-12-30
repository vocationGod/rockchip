#pragma once
#include "RTSPServer.hpp"

class In : public mpp::RTSPServer::In
{
public:
    explicit In(RTSPServer* parent, const std::string& stream);
    ~In();

public:
    /** override */
    bool resume() override;
    /** override */
    bool pause() override;
    /** 地址 */
    std::string stream() const;

private:
    /** 送图回调接口 */
    bool transmit(const std::shared_ptr<mpp::Fragment>& fragment, int timeout);

private:
    class Private;
    std::unique_ptr<Private> d;
};