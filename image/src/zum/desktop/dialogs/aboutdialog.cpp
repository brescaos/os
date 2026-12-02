#include "aboutdialog.h"

#include <KAboutApplicationDialog>
#include <KAboutData>

void AboutDialog::open(QWindow *transientParent)
{
    if (!m_dialog) {
        // No libraries' tab; no authors or translators in the KAboutData, so
        // no tabs of theirs either.
        m_dialog = new KAboutApplicationDialog(KAboutData::applicationData(), KAboutApplicationDialog::HideLibraries);
        m_dialog->setAttribute(Qt::WA_DeleteOnClose);
        // Its native window, so that it opens over transientParent, as a dialog
        // of a widgets' window does.
        m_dialog->winId();
        m_dialog->windowHandle()->setTransientParent(transientParent);
    }
    m_dialog->show();
    m_dialog->raise();
    m_dialog->activateWindow();
}
