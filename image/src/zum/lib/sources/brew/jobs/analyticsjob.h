// Turns Homebrew's anonymous analytics on or off (brew analytics on|off), as
// linuxbrew, sandboxed. Run as root, once Homebrew is installed.
#pragma once

#include "job.h"

namespace Brew
{

class AnalyticsJob : public Job
{
    Q_OBJECT

public:
    explicit AnalyticsJob(bool isOn, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

private:
    const bool m_isOn;
};

}
