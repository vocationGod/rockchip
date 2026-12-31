#pragma once
#include <mpp/ctrls/Flip.hpp>
#include "Out.hpp"

class Flip : public mpp::Flip
{
public:
    explicit Flip(Out* parent);
    ~Flip();

public:
    /** override */
    Orientations flip() const override;
    /** override */
    bool setFlip(Orientations orientations) override;
    /** 父对象 */
    Out* parent() const;

private:
    class Private;
    std::unique_ptr<Private> d;
};