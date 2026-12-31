#pragma once
#include "Decoder.hpp"

class In : public mpp::Decoder::In
{
public:
    explicit In(Decoder* parent);
    ~In();

private:
    /** 送码流回调接口 */
    bool transmit(const std::shared_ptr<mpp::Fragment>& fragment, int timeout);

private:
    class Private;
    std::unique_ptr<Private> d;
};