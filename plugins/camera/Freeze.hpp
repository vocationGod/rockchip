#pragma once
#include <mpp/ctrls/Freeze.hpp>
#include "Out.hpp"

class Freeze : public mpp::Freeze
{
public:
    explicit Freeze(Out* parent);
    ~Freeze();

public:
    /** override */
    bool isFrozen() const override;
    /** override */
    bool setFrozen(bool frozen) override;
    /** 父对象 */
    Out* parent() const;

private:
    class Private;
    std::unique_ptr<Private> d;
};