#include "MainWindow.hpp"

#include "DetailDialog.hpp"
#include "SettingsDialog.hpp"
#include "qt_compat.hpp"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QBrush>
#include <QColor>
#include <QDialog>
#include <QHeaderView>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QStatusBar>
#include <QStringList>
#include <QTableWidgetItem>

#include <cstddef>
#include <exception>

namespace {

QColor healthColor(cdi::Health h)
{
    switch (h) {
    case cdi::Health::Good:    return QColor(QStringLiteral("#4caf50")); // green
    case cdi::Health::Caution: return QColor(QStringLiteral("#ffb300")); // yellow
    case cdi::Health::Bad:     return QColor(QStringLiteral("#ef5350")); // red
    case cdi::Health::Unknown:
    default:                   return QColor(QStringLiteral("#9e9e9e")); // grey
    }
}

QString healthText(cdi::Health h)
{
    const char* s = cdi::healthToString(h);
    return (s && *s) ? QString::fromUtf8(s) : QStringLiteral("Unknown");
}

QString busText(cdi::Bus b)
{
    const char* s = cdi::busToString(b);
    return (s && *s) ? QString::fromUtf8(s) : QStringLiteral("Unknown");
}

QString temperatureText(int celsius)
{
    if (celsius <= -273)                       // contract sentinel for "no data"
        return QStringLiteral("N/A");
    return QString::number(celsius);
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    loadSettings();
    cdi_gui::applyTheme(m_theme);
    buildUi();

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::refreshDevices);
    m_timer->start(qMax(1, m_intervalSeconds) * 1000);

    refreshDevices();
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("CrystalDiskInfo Linux"));
    resize(880, 420);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(6);
    QStringList headers;
    headers << QStringLiteral("Path")
            << QStringLiteral("Model")
            << QStringLiteral("Bus")
            << QStringLiteral("Health")
            << QStringLiteral("Temp (C)")
            << QStringLiteral("Power-On (h)");
    m_table->setHorizontalHeaderLabels(headers);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(false);   // cheaper repaint on low-end machines
    m_table->setColumnWidth(0, 130);
    m_table->setColumnWidth(1, 250);
    m_table->setColumnWidth(2, 70);
    m_table->setColumnWidth(3, 90);
    m_table->setColumnWidth(4, 90);
    m_table->setColumnWidth(5, 110);
    m_table->horizontalHeader()->setStretchLastSection(true);
    setCentralWidget(m_table);

    connect(m_table, &QTableWidget::cellDoubleClicked,
            this, &MainWindow::onDeviceDoubleClicked);

    QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("&File"));

    QAction* refreshAction = fileMenu->addAction(QStringLiteral("&Refresh"));
    refreshAction->setShortcut(QKeySequence::Refresh);
    connect(refreshAction, &QAction::triggered, this, &MainWindow::refreshDevices);

    QAction* settingsAction = fileMenu->addAction(QStringLiteral("&Settings"));
    connect(settingsAction, &QAction::triggered, this, &MainWindow::openSettings);

    fileMenu->addSeparator();

    QAction* quitAction = fileMenu->addAction(QStringLiteral("E&xit"));
    quitAction->setShortcut(QKeySequence::Quit);
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    QMenu* helpMenu = menuBar()->addMenu(QStringLiteral("&Help"));
    QAction* aboutAction = helpMenu->addAction(QStringLiteral("&About"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);

    statusBar()->showMessage(QStringLiteral("Ready"), 3000);
}

void MainWindow::loadSettings()
{
    cdi_gui::ensureConfigDir();
    QSettings s(cdi_gui::settingsFilePath(), QSettings::IniFormat);

    m_intervalSeconds = s.value(QStringLiteral("refresh.interval.seconds"), 5).toInt();
    if (m_intervalSeconds < 1 || m_intervalSeconds > 86400)
        m_intervalSeconds = 5;

    m_theme = s.value(QStringLiteral("appearance.theme"), QStringLiteral("Fusion")).toString();
    if (m_theme.compare(QStringLiteral("Fusion"), Qt::CaseInsensitive) != 0 &&
        m_theme.compare(QStringLiteral("System"), Qt::CaseInsensitive) != 0)
        m_theme = QStringLiteral("Fusion");

    m_language = s.value(QStringLiteral("language"), QStringLiteral("en")).toString();
    if (m_language.compare(QStringLiteral("en"), Qt::CaseInsensitive) != 0 &&
        m_language.compare(QStringLiteral("zh"), Qt::CaseInsensitive) != 0)
        m_language = QStringLiteral("en");
}

void MainWindow::saveSettings()
{
    cdi_gui::ensureConfigDir();
    QSettings s(cdi_gui::settingsFilePath(), QSettings::IniFormat);
    s.setValue(QStringLiteral("refresh.interval.seconds"), m_intervalSeconds);
    s.setValue(QStringLiteral("appearance.theme"), m_theme);
    s.setValue(QStringLiteral("language"), m_language);
    s.sync();
}

void MainWindow::refreshDevices()
{
    std::vector<cdi::SmartData> devices;
    QString error;
    try {
        devices = cdi::collectAll();
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
    } catch (...) {
        error = QStringLiteral("unknown error");
    }

    populateTable(devices);

    if (!error.isEmpty())
        statusBar()->showMessage(QStringLiteral("SMART read failed: %1").arg(error), 8000);
    else
        statusBar()->showMessage(QStringLiteral("%1 disk(s) found").arg(devices.size()), 5000);
}

void MainWindow::populateTable(const std::vector<cdi::SmartData>& devices)
{
    m_devices = devices;

    m_table->clearContents();   // keeps the header labels
    m_table->clearSpans();
    m_table->setColumnCount(6);
    m_table->setRowCount(1);

    if (devices.empty()) {
        QTableWidgetItem* hint = new QTableWidgetItem(QStringLiteral(
            "No disks detected. Check CAP_SYS_RAWIO / device permissions, or run with sudo."));
        hint->setForeground(QBrush(QColor(QStringLiteral("#9e9e9e"))));
        m_table->setItem(0, 0, hint);
        m_table->setSpan(0, 0, 1, 6);
        return;
    }

    m_table->setRowCount(static_cast<int>(devices.size()));

    for (int row = 0; row < static_cast<int>(devices.size()); ++row) {
        const cdi::SmartData& d = devices[static_cast<std::size_t>(row)];

        QTableWidgetItem* pathItem = new QTableWidgetItem(QString::fromStdString(d.device.path));
        QTableWidgetItem* modelItem = new QTableWidgetItem(QString::fromStdString(d.device.model));
        QTableWidgetItem* busItem = new QTableWidgetItem(busText(d.device.bus));
        QTableWidgetItem* healthItem = new QTableWidgetItem(healthText(d.health));
        healthItem->setForeground(QBrush(healthColor(d.health)));
        QTableWidgetItem* tempItem = new QTableWidgetItem(temperatureText(d.temperature_c));
        QTableWidgetItem* hoursItem = new QTableWidgetItem(
            QString::number(static_cast<qulonglong>(d.power_on_hours)));

        m_table->setItem(row, 0, pathItem);
        m_table->setItem(row, 1, modelItem);
        m_table->setItem(row, 2, busItem);
        m_table->setItem(row, 3, healthItem);
        m_table->setItem(row, 4, tempItem);
        m_table->setItem(row, 5, hoursItem);
    }
}

void MainWindow::onDeviceDoubleClicked(int row, int /* column */)
{
    if (row < 0 || static_cast<std::size_t>(row) >= m_devices.size())
        return;                                  // the "no disks" placeholder row

    DetailDialog dialog(m_devices[static_cast<std::size_t>(row)], this);
    dialog.exec();
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(m_intervalSeconds, m_theme, m_language, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    m_intervalSeconds = dialog.intervalSeconds();
    m_theme = dialog.theme();
    m_language = dialog.language();

    saveSettings();
    cdi_gui::applyTheme(m_theme);
    m_timer->setInterval(qMax(1, m_intervalSeconds) * 1000);
}

void MainWindow::showAbout()
{
    const QString lang = (m_language.compare(QStringLiteral("zh"), Qt::CaseInsensitive) == 0)
                       ? QStringLiteral("中文")
                       : QStringLiteral("English");
    const QString text =
        QStringLiteral("CrystalDiskInfo Linux %1\n\n").arg(QApplication::applicationVersion()) +
        QStringLiteral("Qt Widgets front-end backed by cdi_core.\n") +
        QStringLiteral("Language (placeholder): %1\n").arg(lang) +
        QStringLiteral("Refresh interval: %1 s\n").arg(m_intervalSeconds);

    QMessageBox::about(this, QStringLiteral("About CrystalDiskInfo Linux"), text);
}
