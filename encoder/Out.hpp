#pragma once
#include "Encoder.hpp"

class Out : public mpp::Encoder::Out
{
public:
    explicit Out(Encoder* parent);
    ~Out();

public:
    /** override */
    int descriptor() const override;

private:
    /** 拿图回调接口 */
    std::shared_ptr<mpp::Fragment> receive(int timeout);

private:
    class Private;
    std::unique_ptr<Private> d;
};