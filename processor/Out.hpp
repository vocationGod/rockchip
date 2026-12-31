#pragma once
#include "Processor.hpp"

class Out : public mpp::Processor::Out
{
public:
    explicit Out(Processor* parent, int chn);
    ~Out();

public:
    /** override */
    bool resume() override;
    /** override */
    bool pause() override;
    /** override */
    int descriptor() const override;
    /** override */
    mpp::Ctrl* query(const std::string& iid) override;
    /** 父对象 */
    Processor* parent() const;
    /** 通道号 */
    RK_S32 chn() const;

private:
    /** 拿图回调接口 */
    std::shared_ptr<mpp::Frame> receive(int timeout);

private:
    class Private;
    std::unique_ptr<Private> d;
};