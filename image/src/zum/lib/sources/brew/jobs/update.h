// Updates Homebrew's catalog (brew update: Homebrew itself and its index of
// packages), as linuxbrew, sandboxed, after the same checks as installing
// it: linuxbrew and its home zum's, mounted without setuid; then loads it
// once, also as linuxbrew, so that users can search it (brew/brew). Run as
// root.
#pragma once

#include "job.h"

namespace Brew
{

class UpdateJob : public Job
{
    Q_OBJECT

public:
    explicit UpdateJob(const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

private:
    // The steps, in order.
    void checkAccount(const std::optional<Account> &linuxbrew);
    void updateCatalog();
    void loadCatalog();
};

}
