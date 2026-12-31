#pragma once
#include <mpp/ctrls/Framerate.hpp>
#include "Out.hpp"

class Framerate : public mpp::Framerate 
{
public:
    explicit Framerate(Out* parent);
    ~Framerate();

public:
    /** override */
    int srcFramerate() const override;
    /** override */
    int dstFramerate() const override;
    /** override */
    bool setFramerate(int src, int dst) override;    

private:
    class Private;
    std::unique_ptr<Private> d;
};