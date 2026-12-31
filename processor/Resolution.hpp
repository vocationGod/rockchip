#pragma once
#include <mpp/ctrls/Resolution.hpp>
#include "Out.hpp"

class Resolution : public mpp::Resolution 
{
public:
    explicit Resolution(Out* parent);
    ~Resolution();

public:
    /** override */
    int width() const override;
    /** override */
    int height() const override;
    /** override */
    mpp::Format format() const override;
    /** override */
    bool setResolution(int width, int height, mpp::Format format) override;    

private:
    class Private;
    std::unique_ptr<Private> d;
};