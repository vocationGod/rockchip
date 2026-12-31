#pragma once
#include "Processor.hpp"

class In : public mpp::Processor::In
{
public:
    explicit In(Processor* parent);
    ~In();

private:
    /** 送图回调接口 */
    bool transmit(const std::shared_ptr<mpp::Frame>& frame, int timeout);

private:
    class Private;
    std::unique_ptr<Private> d;
};