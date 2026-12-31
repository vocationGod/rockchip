#pragma once
#include "Decoder.hpp"

class Out : public mpp::Decoder::Out
{
public:
    explicit Out(Decoder* parent);
    ~Out();

public:
    /** override */
    int descriptor() const override;

private:
    /** 拿图回调接口 */
    std::shared_ptr<mpp::Frame> receive(int timeout);

private:
    class Private;
    std::unique_ptr<Private> d;
};