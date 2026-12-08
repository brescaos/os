#include "packagedetails.h"

#include "../../lib/sources/sources.h"

using namespace Qt::StringLiterals;

PackageDetails::~PackageDetails()
{
    if (m_job) {
        m_job->disconnect(this);
        m_job->cancel();
    }
}

bool PackageDetails::isLoading() const
{
    return m_job;
}

QString PackageDetails::errorText() const
{
    return m_errorText;
}

QString PackageDetails::version() const
{
    return m_info.package.version;
}

bool PackageDetails::isInstalled() const
{
    return m_info.isInstalled;
}

QString PackageDetails::installedVersion() const
{
    return m_info.installedVersion;
}

bool PackageDetails::isUpdateAvailable() const
{
    return m_info.isUpdateAvailable.value_or(false);
}

QString PackageDetails::license() const
{
    return m_info.license;
}

QString PackageDetails::downloadSize() const
{
    return m_info.downloadSize;
}

QUrl PackageDetails::homepage() const
{
    const QUrl url(m_info.homepage);
    return url.scheme() == u"https"_s || url.scheme() == u"http"_s ? url : QUrl();
}

QStringList PackageDetails::dependencies() const
{
    return m_info.dependencies;
}

QString PackageDetails::fullDescription() const
{
    return m_info.fullDescription;
}

QList<QUrl> PackageDetails::screenshots() const
{
    QList<QUrl> screenshots;
    for (const QString &screenshot : m_info.screenshots) {
        const QUrl url(screenshot);
        if (url.scheme() == u"https"_s && url.host() == u"dl.flathub.org"_s) {
            screenshots << url;
        }
    }
    return screenshots;
}

TaskQueue *PackageDetails::taskQueue() const
{
    return m_taskQueue;
}

void PackageDetails::setTaskQueue(TaskQueue *taskQueue)
{
    if (taskQueue == m_taskQueue) {
        return;
    }
    if (m_taskQueue) {
        m_taskQueue->disconnect(this);
    }
    m_taskQueue = taskQueue;
    if (m_taskQueue) {
        connect(m_taskQueue, &TaskQueue::packageChanged, this, [this](const QString &source, const QString &packageId) {
            if (source == m_source && packageId == m_packageId) {
                Q_EMIT taskStateChanged();
            }
        });
        // Installed or uninstalled: what the page shows of it follows,
        // without asking its source again.
        connect(m_taskQueue, &TaskQueue::installed, this, [this](const QString &source, const QString &packageId) {
            if (source == m_source && packageId == m_packageId) {
                m_isInstalledAfterTask = true;
                applyTaskResult();
                Q_EMIT infoChanged();
            }
        });
        connect(m_taskQueue, &TaskQueue::uninstalled, this, [this](const QString &source, const QString &packageId) {
            if (source == m_source && packageId == m_packageId) {
                m_isInstalledAfterTask = false;
                applyTaskResult();
                Q_EMIT infoChanged();
            }
        });
    }
    Q_EMIT taskQueueChanged();
    Q_EMIT taskStateChanged();
}

void PackageDetails::applyTaskResult()
{
    if (!m_isInstalledAfterTask) {
        return;
    }
    m_info.isInstalled = *m_isInstalledAfterTask;
    // What it installed is the catalog's version, the newest: no update
    // either way. Wrong only if zum found it already installed (outside
    // Zum, maybe older), which TaskQueue::installed doesn't tell apart:
    // rare, accepted.
    m_info.installedVersion = m_info.isInstalled ? m_info.package.version : QString();
    m_info.isUpdateAvailable = false;
}

bool PackageDetails::isQueued() const
{
    return m_taskQueue && m_taskQueue->contains(m_source, m_packageId);
}

int PackageDetails::taskPercent() const
{
    return m_taskQueue ? m_taskQueue->percent(m_source, m_packageId) : -1;
}

TaskQueue::Action PackageDetails::taskAction() const
{
    return m_taskQueue ? m_taskQueue->action(m_source, m_packageId) : TaskQueue::Install;
}

bool PackageDetails::isTaskRunning() const
{
    return m_taskQueue && m_taskQueue->isRunning(m_source, m_packageId);
}

bool PackageDetails::isTaskCancellable() const
{
    return m_taskQueue && m_taskQueue->isCancellable(m_source, m_packageId);
}

void PackageDetails::load(InfoJob *job)
{
    // A task that ended before the job starts is already in what it reads.
    m_isInstalledAfterTask.reset();
    m_job = job;
    Q_EMIT isLoadingChanged();
    connect(job, &KJob::result, this, [this, job] {
        if (job->error()) {
            m_errorText = job->errorText();
            Q_EMIT errorTextChanged();
        } else {
            m_info = job->info();
            // The job may have read the package before its task ended.
            applyTaskResult();
            Q_EMIT infoChanged();
            if (!m_info.package.description.isEmpty()) {
                m_description = m_info.package.description;
                Q_EMIT packageChanged();
            }
        }
        // A finished job deletes itself.
        m_job.clear();
        Q_EMIT isLoadingChanged();
    });
    job->start();
}

void PackageDetails::classBegin()
{
}

void PackageDetails::componentComplete()
{
    const Package package{.source = m_source, .id = m_packageId, .name = m_name, .version = {},
                               .description = m_description, .shortId = {}};
    // An unknown source has no job: nothing loads.
    if (const Source *source = Sources::find(m_source)) {
        load(source->createInfoJob(package).release());
    }
}
