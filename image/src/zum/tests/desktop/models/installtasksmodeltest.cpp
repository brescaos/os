// The Installed page's installs: a task queue's (a fake pkexec) without its
// uninstalls, in the queue's order, with the queue's roles.
#include "../../../desktop/models/installtasksmodel.h"
#include "../../../desktop/models/taskqueue.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class InstallTasksModelTest : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_fakes;

    QString fake(const QString &name) const
    {
        return m_fakes->filePath(name);
    }

private Q_SLOTS:
    void init()
    {
        qputenv("LANGUAGE", "en");
        // The fakes keep their state in their own folder: a copy of them.
        m_fakes = std::make_unique<QTemporaryDir>();
        QVERIFY(m_fakes->isValid());
        const QDir sources(QStringLiteral(FAKES_DIR));
        for (const QString &name : sources.entryList(QDir::Files)) {
            QVERIFY(QFile::copy(sources.filePath(name), fake(name)));
        }
    }

    void testKeepsOnlyTheInstallsInOrder()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        InstallTasksModel installs;
        installs.setSourceModel(&queue);
        queue.enqueue(TaskQueue::Uninstall, {.source = u"brew"_s, .packageId = u"git"_s, .name = u"git"_s});
        queue.enqueue(TaskQueue::Install,
                      {.source = u"flatpak"_s,
                       .packageId = u"org.kde.kate"_s,
                       .name = u"Kate"_s,
                       .version = {},
                       .description = u"Advanced text editor"_s,
                       .iconSource = u"file:///kate.png"_s});
        queue.enqueue(TaskQueue::Install, {.source = u"brew"_s, .packageId = u"htop"_s, .name = u"htop"_s});

        QCOMPARE(installs.rowCount(), 2);
        QCOMPARE(installs.roleNames(), queue.roleNames());
        const QModelIndex kate = installs.index(0, 0);
        QCOMPARE(kate.data(TaskQueue::NameRole).toString(), u"Kate"_s);
        QCOMPARE(kate.data(TaskQueue::DescriptionRole).toString(), u"Advanced text editor"_s);
        QCOMPARE(kate.data(TaskQueue::IconSourceRole).toString(), u"file:///kate.png"_s);
        // The uninstall runs first.
        QVERIFY(!kate.data(TaskQueue::IsRunningRole).toBool());
        QCOMPARE(installs.index(1, 0).data(TaskQueue::NameRole).toString(), u"htop"_s);

        // They leave it as they end.
        QTRY_COMPARE_WITH_TIMEOUT(installs.rowCount(), 0, 10000);
    }
};

QTEST_GUILESS_MAIN(InstallTasksModelTest)
#include "installtasksmodeltest.moc"
