#include <QApplication>

#include <cdi/version.hpp>

#include "MainWindow.hpp"
#include "i18n.hpp"
#include "qt_compat.hpp"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("CrystalDiskInfoLinux"));
    QCoreApplication::setApplicationName(QStringLiteral("CrystalDiskInfoLinux"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(CDI_VERSION_STRING));

    // Language is read once from ~/.config/CrystalDiskInfoLinux.conf before
    // any window is constructed; subsequent switches are instant and in-place.
    cdi_gui::i18n::loadFromSettings();

    // Remember the platform default, then force the lightweight Fusion style.
    cdi_gui::rememberSystemStyle();
    cdi_gui::applyLowFootprintDefaults();
    cdi_gui::applyTheme(QStringLiteral("Fusion"));

    MainWindow window;
    window.show();

    return QApplication::exec();
}
