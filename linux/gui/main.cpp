#include <QApplication>

#include "MainWindow.hpp"
#include "qt_compat.hpp"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("CrystalDiskInfoLinux"));
    QCoreApplication::setApplicationName(QStringLiteral("CrystalDiskInfoLinux"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    // Remember the platform default, then force the lightweight Fusion style.
    cdi_gui::rememberSystemStyle();
    cdi_gui::applyLowFootprintDefaults();
    cdi_gui::applyTheme(QStringLiteral("Fusion"));

    MainWindow window;
    window.show();

    return QApplication::exec();
}
