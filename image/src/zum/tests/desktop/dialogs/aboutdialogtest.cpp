// Help > About Zum: one dialog, for the app's KAboutData, over the window,
// with only its About tab.
#include "../../../desktop/dialogs/aboutdialog.h"

#include <KAboutApplicationDialog>
#include <KAboutData>

#include <QApplication>
#include <QTabWidget>
#include <QTest>
#include <QWindow>

using namespace Qt::StringLiterals;

class AboutDialogTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        KAboutData::setApplicationData(KAboutData(u"zum-desktop"_s, u"Zum"_s, u"1.2.3"_s, u"Software Manager"_s,
                                                  KAboutLicense::GPL_V3, u"© 2026 BrescaOS"_s));
    }

    void opensOneDialogOverTheWindow()
    {
        QWindow window;
        AboutDialog about;
        about.open(&window);
        about.open(&window);

        QList<KAboutApplicationDialog *> dialogs;
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            if (auto *dialog = qobject_cast<KAboutApplicationDialog *>(widget)) {
                dialogs.append(dialog);
            }
        }
        QCOMPARE(dialogs.size(), 1);
        KAboutApplicationDialog *dialog = dialogs.first();
        QVERIFY(dialog->isVisible());
        QCOMPARE(dialog->windowTitle(), u"About Zum"_s);
        QCOMPARE(dialog->windowHandle()->transientParent(), &window);
        const auto tabWidgets = dialog->findChildren<QTabWidget *>();
        QCOMPARE(tabWidgets.size(), 1);
        QCOMPARE(tabWidgets.first()->count(), 1);
        dialog->close();
    }
};

QTEST_MAIN(AboutDialogTest)
#include "aboutdialogtest.moc"
