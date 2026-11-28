#include "MainWindow.hpp"

#include "DetailDialog.hpp"
#include "SettingsDialog.hpp"
#include "i18n.hpp"
#include "qt_compat.hpp"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QBrush>
#include <QColor>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QSize>
#include <QStatusBar>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <cstddef>
#include <exception>
#include <string>
#include <utility>

namespace {

using cdi_gui::i18n::Key;
using cdi_gui::i18n::tr;

QColor healthColor(cdi::Health h)
{
    switch (h) {
    case cdi::Health::Good:    return QColor(QStringLiteral("#4caf50")); // green
    case cdi::Health::Caution: return QColor(QStringLiteral("#f0a500")); // amber
    case cdi::Health::Bad:     return QColor(QStringLiteral("#ef5350")); // red
    case cdi::Health::Unknown:
    default:                   return QColor(QStringLiteral("#9e9e9e")); // grey
    }
}

QColor temperatureColor(int celsius)
{
    if (celsius < 0)
        return QColor(QStringLiteral("#9e9e9e"));
    if (celsius >= 60)
        return QColor(QStringLiteral("#ef5350"));
    if (celsius >= 45)
        return QColor(QStringLiteral("#f0a500"));
    return QColor(QStringLiteral("#2e7d32"));
}

QFont biggerFont(int points, bool bold)
{
    QFont font = QApplication::font();
    font.setPointSize(font.pointSize() + points);
    font.setBold(bold);
    return font;
}

void applyTextColor(QLabel* label, const QColor& color)
{
    QPalette palette = label->palette();
    palette.setColor(QPalette::WindowText, color);
    label->setPalette(palette);
}

QString repositoryUrl()
{
    return QStringLiteral("https://github.com/LuluDeer/CrystalDiskInfo-Linux-Native");
}

QString documentationUrl()
{
    return QStringLiteral("https://github.com/LuluDeer/CrystalDiskInfo-Linux-Native/blob/main/docs/INSTALL.md");
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    loadSettings();
    cdi_gui::applyTheme(m_theme);

    buildMenus();
    rebuildCentralWidget();

    resize(1366, 820);
    setMinimumSize(960, 600);

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::refreshDevices);
    m_timer->start(qMax(1, m_intervalSeconds) * 1000);

    refreshDevices();
}

void MainWindow::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange)
        retranslateUi();
    QMainWindow::changeEvent(event);
}

void MainWindow::loadSettings()
{
    cdi_gui::ensureConfigDir();
    QSettings settings(cdi_gui::settingsFilePath(), QSettings::IniFormat);

    m_intervalSeconds = settings.value(QStringLiteral("refresh.interval.seconds"), 5).toInt();
    if (m_intervalSeconds < 1 || m_intervalSeconds > 86400)
        m_intervalSeconds = 5;

    m_theme = settings.value(QStringLiteral("appearance.theme"), QStringLiteral("Fusion")).toString();
    if (m_theme.compare(QStringLiteral("Fusion"), Qt::CaseInsensitive) != 0 &&
        m_theme.compare(QStringLiteral("System"), Qt::CaseInsensitive) != 0)
        m_theme = QStringLiteral("Fusion");

    m_language = cdi_gui::i18n::languageCode();
}

void MainWindow::saveSettings()
{
    cdi_gui::ensureConfigDir();
    QSettings settings(cdi_gui::settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("refresh.interval.seconds"), m_intervalSeconds);
    settings.setValue(QStringLiteral("appearance.theme"), m_theme);
    settings.setValue(QStringLiteral("language"), m_language);
    settings.sync();
}

void MainWindow::buildMenus()
{
    m_fileMenu = menuBar()->addMenu(QString());
    m_refreshAction = m_fileMenu->addAction(QString());
    m_refreshAction->setShortcut(QKeySequence::Refresh);
    connect(m_refreshAction, &QAction::triggered, this, &MainWindow::refreshDevices);

    m_settingsAction = m_fileMenu->addAction(QString());
    connect(m_settingsAction, &QAction::triggered, this, &MainWindow::openSettings);

    m_fileMenu->addSeparator();
    m_exitAction = m_fileMenu->addAction(QString());
    m_exitAction->setShortcut(QKeySequence::Quit);
    connect(m_exitAction, &QAction::triggered, this, &QWidget::close);

    m_diskMenu = menuBar()->addMenu(QString());
    m_previousAction = m_diskMenu->addAction(QString());
    connect(m_previousAction, &QAction::triggered, this, &MainWindow::selectPreviousDevice);
    m_nextAction = m_diskMenu->addAction(QString());
    connect(m_nextAction, &QAction::triggered, this, &MainWindow::selectNextDevice);
    m_diskMenu->addSeparator();
    m_detailsAction = m_diskMenu->addAction(QString());
    connect(m_detailsAction, &QAction::triggered, this, &MainWindow::openDetails);
    m_diskMenu->addSeparator();
    m_diskRefreshAction = m_diskMenu->addAction(QString());
    connect(m_diskRefreshAction, &QAction::triggered, this, &MainWindow::refreshDevices);

    m_helpMenu = menuBar()->addMenu(QString());
    m_permissionAction = m_helpMenu->addAction(QString());
    connect(m_permissionAction, &QAction::triggered, this, &MainWindow::showPermissionHelp);
    m_rootAction = m_helpMenu->addAction(QString());
    connect(m_rootAction, &QAction::triggered, this, &MainWindow::runAsRoot);
    m_helpMenu->addSeparator();
    m_aboutAction = m_helpMenu->addAction(QString());
    connect(m_aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
    m_helpMenu->addSeparator();
    m_githubAction = m_helpMenu->addAction(QString());
    connect(m_githubAction, &QAction::triggered, this, &MainWindow::openGitHub);
    m_docsAction = m_helpMenu->addAction(QString());
    connect(m_docsAction, &QAction::triggered, this, &MainWindow::openProjectDocs);

    m_languageMenu = menuBar()->addMenu(QString());
    for (const cdi_gui::i18n::LanguageInfo& info : cdi_gui::i18n::languageInfos()) {
        auto* action = m_languageMenu->addAction(QString());
        action->setCheckable(true);
        const QString code = QString::fromLatin1(info.code);
        connect(action, &QAction::triggered, this, [this, code]() {
            setLanguage(code);
        });
        m_languageActions.push_back(action);
    }

    retranslateMenus();
}

void MainWindow::retranslateUi()
{
    retranslateMenus();
    rebuildCentralWidget();
    showStatus(m_statusKind, m_statusDetail);
}

void MainWindow::retranslateMenus()
{
    setWindowTitle(cdi_gui::i18n::tr(Key::AppTitle) + QStringLiteral(" ") + QApplication::applicationVersion());

    m_fileMenu->setTitle(cdi_gui::i18n::tr(Key::MenuFile));
    m_diskMenu->setTitle(cdi_gui::i18n::tr(Key::MenuDisk));
    m_helpMenu->setTitle(cdi_gui::i18n::tr(Key::MenuHelp));
    m_languageMenu->setTitle(cdi_gui::i18n::tr(Key::MenuLanguage));

    m_refreshAction->setText(cdi_gui::i18n::tr(Key::ActRefresh));
    m_refreshAction->setStatusTip(cdi_gui::i18n::tr(Key::TipRefresh));
    m_settingsAction->setText(cdi_gui::i18n::tr(Key::ActSettings));
    m_settingsAction->setStatusTip(cdi_gui::i18n::tr(Key::TipSettings));
    m_exitAction->setText(cdi_gui::i18n::tr(Key::ActExit));
    m_previousAction->setText(cdi_gui::i18n::tr(Key::ActPrevDisk));
    m_previousAction->setStatusTip(cdi_gui::i18n::tr(Key::TipPrevDisk));
    m_nextAction->setText(cdi_gui::i18n::tr(Key::ActNextDisk));
    m_nextAction->setStatusTip(cdi_gui::i18n::tr(Key::TipNextDisk));
    m_detailsAction->setText(cdi_gui::i18n::tr(Key::ActDetails));
    m_detailsAction->setStatusTip(cdi_gui::i18n::tr(Key::TipDetails));
    m_diskRefreshAction->setText(cdi_gui::i18n::tr(Key::ActRefresh));
    m_diskRefreshAction->setStatusTip(cdi_gui::i18n::tr(Key::TipRefresh));
    m_permissionAction->setText(cdi_gui::i18n::tr(Key::ActPermissionHelp));
    m_permissionAction->setStatusTip(cdi_gui::i18n::tr(Key::TipPermissionHelp));
    m_rootAction->setText(cdi_gui::i18n::tr(Key::ActRunAsRoot));
    m_rootAction->setStatusTip(cdi_gui::i18n::tr(Key::TipRunAsRoot));
    m_aboutAction->setText(cdi_gui::i18n::tr(Key::ActAbout));
    m_githubAction->setText(cdi_gui::i18n::tr(Key::ActGitHub));
    m_githubAction->setStatusTip(cdi_gui::i18n::tr(Key::TipGitHub));
    m_docsAction->setText(cdi_gui::i18n::tr(Key::ActProjectDocs));
    m_docsAction->setStatusTip(cdi_gui::i18n::tr(Key::TipProjectDocs));

    const auto& languages = cdi_gui::i18n::languageInfos();
    for (std::size_t i = 0; i < languages.size() && i < m_languageActions.size(); ++i) {
        m_languageActions[static_cast<int>(i)]->setText(cdi_gui::i18n::tr(languages[i].labelKey));
        m_languageActions[static_cast<int>(i)]->setChecked(
            cdi_gui::i18n::language() == languages[i].language);
    }
}

void MainWindow::rebuildCentralWidget()
{
    if (QWidget* oldCentral = centralWidget()) {
        setCentralWidget(nullptr);
        delete oldCentral;
    }
    m_table = nullptr;

    auto* root = new QWidget(this);
    auto* layout = new QVBoxLayout(root);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);

    layout->addWidget(createDeviceStrip());
    layout->addWidget(createSummaryPanel(), 1);

    m_table = createSmartTable();
    layout->addWidget(m_table, 2);

    setCentralWidget(root);
    fillSmartTable(m_table, m_devices.empty() ? nullptr : &m_devices[static_cast<std::size_t>(currentIndex())]);
}

QWidget* MainWindow::createDeviceStrip()
{
    auto* strip = new QFrame;
    strip->setObjectName(QStringLiteral("deviceStrip"));
    strip->setStyleSheet(QStringLiteral(
        "#deviceStrip { background: #f2f5f9; border: 1px solid #d0d7e2; border-radius: 6px; }"));

    auto* layout = new QHBoxLayout(strip);
    layout->setContentsMargins(8, 6, 8, 6);
    layout->setSpacing(6);

    if (m_devices.empty()) {
        auto* empty = new QLabel(cdi_gui::i18n::tr(Key::NoDisks), strip);
        QFont font = biggerFont(0, false);
        font.setItalic(true);
        empty->setFont(font);
        applyTextColor(empty, QColor(QStringLiteral("#777777")));
        layout->addWidget(empty);
        layout->addStretch(1);
        return strip;
    }

    for (int i = 0; i < static_cast<int>(m_devices.size()); ++i) {
        const cdi::SmartData& disk = m_devices[static_cast<std::size_t>(i)];

        auto* button = new QPushButton(strip);
        button->setCheckable(true);
        button->setChecked(i == currentIndex());
        button->setMinimumWidth(112);

        QPixmap dot(14, 14);
        dot.fill(Qt::transparent);
        QPainter painter(&dot);
        painter.setPen(Qt::NoPen);
        painter.setBrush(healthColor(disk.health));
        painter.drawEllipse(1, 1, 12, 12);
        painter.end();
        button->setIcon(QIcon(dot));
        button->setIconSize(QSize(14, 14));

        const QString label = QStringLiteral("%1\n%2\n%3")
            .arg(cdi_gui::i18n::healthName(disk.health),
                 cdi_gui::i18n::temperatureText(disk.temperature_c),
                 QString::fromStdString(disk.device.path));
        button->setText(label);
        button->setToolTip(QStringLiteral("%1 | %2")
            .arg(QString::fromStdString(disk.device.model), label));

        const QString border = (i == currentIndex())
            ? QStringLiteral("2px solid #4a90d9")
            : QStringLiteral("1px solid #c9d2de");
        button->setStyleSheet(QStringLiteral(
            "QPushButton { border: %1; border-radius: 6px; padding: 4px 8px; text-align: left; }")
            .arg(border));

        connect(button, &QPushButton::clicked, this, [this, i]() { selectDevice(i); });
        layout->addWidget(button);
    }

    layout->addStretch(1);
    return strip;
}

QWidget* MainWindow::createSummaryPanel()
{
    auto* panel = new QFrame;
    panel->setObjectName(QStringLiteral("summaryPanel"));
    panel->setStyleSheet(QStringLiteral(
        "#summaryPanel { background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        " stop:0 #eaf2fb, stop:1 #ffffff);"
        " border: 1px solid #d0d7e2; border-radius: 6px; }"));

    auto* outer = new QVBoxLayout(panel);
    outer->setContentsMargins(18, 12, 18, 12);
    outer->setSpacing(10);

    auto* model = new QLabel(panel);
    model->setObjectName(QStringLiteral("modelLabel"));
    model->setFont(biggerFont(8, true));
    outer->addWidget(model);

    auto* columns = new QHBoxLayout;
    columns->setSpacing(28);

    auto* left = new QVBoxLayout;
    left->setSpacing(4);

    auto* healthTitle = new QLabel(cdi_gui::i18n::tr(Key::LabelHealthStatus), panel);
    healthTitle->setFont(biggerFont(1, false));
    left->addWidget(healthTitle);

    auto* healthValue = new QLabel(panel);
    healthValue->setObjectName(QStringLiteral("healthValue"));
    healthValue->setFont(biggerFont(10, true));
    left->addWidget(healthValue);

    left->addStretch(1);

    auto* temperatureTitle = new QLabel(cdi_gui::i18n::tr(Key::LabelTemperature), panel);
    temperatureTitle->setFont(biggerFont(1, false));
    left->addWidget(temperatureTitle);

    auto* temperatureValue = new QLabel(panel);
    temperatureValue->setObjectName(QStringLiteral("temperatureValue"));
    temperatureValue->setFont(biggerFont(12, true));
    left->addWidget(temperatureValue);

    columns->addLayout(left, 2);

    const auto addField = [panel](QFormLayout* form, const char* objectName, Key labelKey) {
        auto* value = new QLabel(panel);
        value->setObjectName(QString::fromLatin1(objectName));
        form->addRow(new QLabel(cdi_gui::i18n::tr(labelKey), panel), value);
    };

    auto* middle = new QFormLayout;
    middle->setLabelAlignment(Qt::AlignRight);
    middle->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    middle->setHorizontalSpacing(18);
    middle->setVerticalSpacing(7);
    addField(middle, "fieldFirmware", Key::LabelFirmware);
    addField(middle, "fieldSerial", Key::LabelSerial);
    addField(middle, "fieldInterface", Key::LabelInterface);
    addField(middle, "fieldTransport", Key::LabelTransferMode);
    addField(middle, "fieldDriveLetter", Key::DriveLetter);
    addField(middle, "fieldStandard", Key::Standard);
    addField(middle, "fieldFeatures", Key::Features);
    columns->addLayout(middle, 3);

    auto* right = new QFormLayout;
    right->setLabelAlignment(Qt::AlignRight);
    right->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    right->setHorizontalSpacing(18);
    right->setVerticalSpacing(7);
    addField(right, "fieldTotalHostReads", Key::TotalHostReads);
    addField(right, "fieldTotalHostWrites", Key::TotalHostWrites);
    addField(right, "fieldRotationRate", Key::RotationRate);
    addField(right, "fieldPowerOnCount", Key::PowerOnCount);
    addField(right, "fieldPowerOnHours", Key::PowerOnHours);
    columns->addLayout(right, 3);

    outer->addLayout(columns, 1);

    fillSummary(panel, m_devices.empty() ? nullptr : &m_devices[static_cast<std::size_t>(currentIndex())]);
    return panel;
}

void MainWindow::fillSummary(QWidget* panel, const cdi::SmartData* data)
{
    auto* model = panel->findChild<QLabel*>(QStringLiteral("modelLabel"));
    auto* health = panel->findChild<QLabel*>(QStringLiteral("healthValue"));
    auto* temperature = panel->findChild<QLabel*>(QStringLiteral("temperatureValue"));

    const auto setField = [panel](const char* name, const QString& text) {
        if (auto* label = panel->findChild<QLabel*>(QString::fromLatin1(name)))
            label->setText(text);
    };
    const auto setFieldTooltip = [panel](const char* name, const QString& text) {
        if (auto* label = panel->findChild<QLabel*>(QString::fromLatin1(name)))
            label->setToolTip(text);
    };

    const QString na = cdi_gui::i18n::naText();
    const auto resetFields = [&setField, &na]() {
        setField("fieldFirmware", na);
        setField("fieldSerial", na);
        setField("fieldInterface", cdi_gui::i18n::busName(cdi::Bus::Unknown));
        setField("fieldTransport", na);
        setField("fieldDriveLetter", na);
        setField("fieldStandard", na);
        setField("fieldFeatures", na);
        setField("fieldTotalHostReads", na);
        setField("fieldTotalHostWrites", na);
        setField("fieldRotationRate", na);
        setField("fieldPowerOnCount", na);
        setField("fieldPowerOnHours", na);
    };

    if (!data) {
        model->setText(cdi_gui::i18n::tr(Key::NoDisks));
        model->setToolTip(cdi_gui::i18n::tr(Key::NoDisksHint).arg(QCoreApplication::applicationFilePath()));
        health->setText(cdi_gui::i18n::healthLifeText(cdi::Health::Unknown, -1));
        applyTextColor(health, healthColor(cdi::Health::Unknown));
        temperature->setText(na);
        applyTextColor(temperature, healthColor(cdi::Health::Unknown));
        resetFields();
        setFieldTooltip("fieldTotalHostReads", QString());
        setFieldTooltip("fieldTotalHostWrites", QString());
        return;
    }

    const QString modelName = cdi_gui::i18n::valueOrNa(data->device.model);
    const QString capacity = cdi_gui::i18n::capacityText(data->capacity_bytes);
    model->setText(capacity == na ? modelName : modelName + QStringLiteral(" : ") + capacity);
    model->setToolTip(QString::fromStdString(data->device.path) + QStringLiteral("\n") +
                      cdi_gui::i18n::exactBytesText(data->capacity_bytes));

    health->setText(cdi_gui::i18n::healthLifeText(data->health, data->health_percent));
    applyTextColor(health, healthColor(data->health));
    temperature->setText(cdi_gui::i18n::temperatureText(data->temperature_c));
    applyTextColor(temperature, data->temperature_c <= -273
                                    ? healthColor(cdi::Health::Unknown)
                                    : temperatureColor(data->temperature_c));

    setField("fieldFirmware", cdi_gui::i18n::valueOrNa(data->device.firmware));
    setField("fieldSerial", cdi_gui::i18n::valueOrNa(data->device.serial));
    setField("fieldInterface", cdi_gui::i18n::interfaceText(*data));
    setField("fieldTransport", cdi_gui::i18n::transferText(*data));
    setField("fieldDriveLetter", cdi_gui::i18n::valueOrNa(data->drive_letter));
    setField("fieldStandard", cdi_gui::i18n::valueOrNa(data->standard));
    setField("fieldFeatures", cdi_gui::i18n::valueOrNa(data->features));
    setField("fieldTotalHostReads", cdi_gui::i18n::byteCountText(data->host_reads_bytes));
    setField("fieldTotalHostWrites", cdi_gui::i18n::byteCountText(data->host_writes_bytes));
    setFieldTooltip("fieldTotalHostReads", data->host_reads_bytes == 0
                                               ? QString()
                                               : cdi_gui::i18n::byteDetailsTooltip(data->host_reads_bytes));
    setFieldTooltip("fieldTotalHostWrites", data->host_writes_bytes == 0
                                                ? QString()
                                                : cdi_gui::i18n::byteDetailsTooltip(data->host_writes_bytes));
    setField("fieldRotationRate", cdi_gui::i18n::rotationRateText(data->rotation_rate));
    setField("fieldPowerOnCount", cdi_gui::i18n::countText(data->power_on_count));
    setField("fieldPowerOnHours", cdi_gui::i18n::hoursText(data->power_on_hours));
}

QTableWidget* MainWindow::createSmartTable()
{
    auto* table = new QTableWidget;
    table->setColumnCount(6);

    QStringList headers;
    headers << cdi_gui::i18n::tr(Key::TableId)
            << cdi_gui::i18n::tr(Key::TableAttributeName)
            << cdi_gui::i18n::tr(Key::TableCurrent)
            << cdi_gui::i18n::tr(Key::TableWorst)
            << cdi_gui::i18n::tr(Key::TableThreshold)
            << cdi_gui::i18n::tr(Key::TableRawValues);
    table->setHorizontalHeaderLabels(headers);

    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(false);   // cheaper repaint on low-end machines
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setMinimumSectionSize(40);
    table->setColumnWidth(0, 50);
    table->setColumnWidth(2, 90);
    table->setColumnWidth(3, 90);
    table->setColumnWidth(4, 90);
    table->setColumnWidth(5, 180);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    connect(table, &QTableWidget::cellDoubleClicked, this, &MainWindow::openDetails);
    return table;
}

void MainWindow::fillSmartTable(QTableWidget* table, const cdi::SmartData* data)
{
    if (!table)
        return;

    const bool nvme = data && data->device.bus == cdi::Bus::Nvme;

    table->clearSpans();
    if (!data || data->attributes.empty()) {
        table->setRowCount(1);
        table->setSpan(0, 0, 1, 6);
        const QString hint = data
            ? cdi_gui::i18n::tr(Key::DetailNoAttributes)
            : cdi_gui::i18n::tr(Key::NoDisksHint).arg(QCoreApplication::applicationFilePath());
        auto* item = new QTableWidgetItem(hint);
        item->setForeground(QBrush(QColor(QStringLiteral("#777777"))));
        item->setToolTip(hint);
        table->setItem(0, 0, item);
        return;
    }

    const int rows = static_cast<int>(data->attributes.size());
    table->setRowCount(rows);

    for (int row = 0; row < rows; ++row) {
        const cdi::SmartAttribute& attr = data->attributes[static_cast<std::size_t>(row)];

        auto* idItem = new QTableWidgetItem(cdi_gui::i18n::smartIdText(attr.id));
        auto* nameItem = new QTableWidgetItem(cdi_gui::i18n::smartAttributeName(attr, nvme));
        auto* currentItem = new QTableWidgetItem(cdi_gui::i18n::smartCurrentText(attr, nvme));
        auto* worstItem = new QTableWidgetItem(cdi_gui::i18n::smartWorstText(attr, nvme));
        auto* thresholdItem = new QTableWidgetItem(
            cdi_gui::i18n::smartThresholdText(attr, nvme, data->attributes));
        auto* rawItem = new QTableWidgetItem(cdi_gui::i18n::smartRawText(attr.raw));

        if (!nvme) {
            worstItem->setToolTip(cdi_gui::i18n::tr(Key::UnavailableTooltip));
            thresholdItem->setToolTip(cdi_gui::i18n::tr(Key::UnavailableTooltip));
        } else {
            const QString dash = cdi_gui::i18n::notApplicableDashText();
            const QString tip = cdi_gui::i18n::nvmeAtaFieldsTooltip();
            if (currentItem->text() == dash)
                currentItem->setToolTip(tip);
            if (worstItem->text() == dash)
                worstItem->setToolTip(tip);
            if (thresholdItem->text() == dash)
                thresholdItem->setToolTip(tip);
        }
        idItem->setTextAlignment(Qt::AlignVCenter | Qt::AlignRight);
        currentItem->setTextAlignment(Qt::AlignVCenter | Qt::AlignRight);
        worstItem->setTextAlignment(Qt::AlignVCenter | Qt::AlignRight);
        thresholdItem->setTextAlignment(Qt::AlignVCenter | Qt::AlignRight);
        rawItem->setTextAlignment(Qt::AlignVCenter | Qt::AlignRight);

        table->setItem(row, 0, idItem);
        table->setItem(row, 1, nameItem);
        table->setItem(row, 2, currentItem);
        table->setItem(row, 3, worstItem);
        table->setItem(row, 4, thresholdItem);
        table->setItem(row, 5, rawItem);
    }
}

void MainWindow::showStatus(StatusKind kind, const QString& detail)
{
    m_statusKind = kind;
    m_statusDetail = detail;

    switch (kind) {
    case StatusKind::Ready:
        statusBar()->showMessage(cdi_gui::i18n::tr(Key::StatusReady), 3000);
        break;
    case StatusKind::DisksFound:
        statusBar()->showMessage(cdi_gui::i18n::tr(Key::StatusDisksFound).arg(m_lastDiskCount), 5000);
        break;
    case StatusKind::ReadFailed:
        statusBar()->showMessage(cdi_gui::i18n::tr(Key::StatusReadFailed).arg(m_lastError), 8000);
        break;
    case StatusKind::Selected:
        statusBar()->showMessage(cdi_gui::i18n::tr(Key::StatusSelected).arg(detail), 5000);
        break;
    }
}

void MainWindow::setLanguage(const QString& code)
{
    cdi_gui::i18n::setLanguageCode(code);
    m_language = cdi_gui::i18n::languageCode();
    saveSettings();
    cdi_gui::i18n::notifyLanguageChange();
}

void MainWindow::selectDevice(int index)
{
    if (m_devices.empty())
        return;
    m_currentIndex = qBound(0, index, static_cast<int>(m_devices.size()) - 1);
    rebuildCentralWidget();
    showStatus(StatusKind::Selected, QString::fromStdString(m_devices[static_cast<std::size_t>(m_currentIndex)].device.path));
}

int MainWindow::currentIndex()
{
    if (m_devices.empty())
        return -1;
    if (m_currentIndex < 0 || m_currentIndex >= static_cast<int>(m_devices.size()))
        m_currentIndex = 0;
    return m_currentIndex;
}

void MainWindow::refreshDevices()
{
    std::vector<cdi::SmartData> devices;
    QString error;
    const int index = currentIndex();
    const QString previousPath = (index >= 0)
        ? QString::fromStdString(m_devices[static_cast<std::size_t>(index)].device.path)
        : QString();

    try {
        devices = cdi::collectAll();
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
    } catch (...) {
        error = cdi_gui::i18n::tr(Key::StatusReadFailed).arg(cdi_gui::i18n::tr(Key::HealthUnknown));
    }

    int newIndex = 0;
    if (!previousPath.isEmpty()) {
        for (std::size_t i = 0; i < devices.size(); ++i) {
            if (QString::fromStdString(devices[i].device.path) == previousPath) {
                newIndex = static_cast<int>(i);
                break;
            }
        }
    }

    m_devices = std::move(devices);
    m_currentIndex = newIndex;
    m_lastDiskCount = static_cast<int>(m_devices.size());

    rebuildCentralWidget();

    if (!error.isEmpty()) {
        m_lastError = error;
        showStatus(StatusKind::ReadFailed);
    } else {
        m_lastError.clear();
        showStatus(StatusKind::DisksFound);
    }

    const bool hasDevices = !m_devices.empty();
    m_previousAction->setEnabled(hasDevices);
    m_nextAction->setEnabled(hasDevices);
    m_detailsAction->setEnabled(hasDevices);
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(m_intervalSeconds, m_theme, cdi_gui::i18n::languageCode(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    m_intervalSeconds = dialog.intervalSeconds();
    m_theme = dialog.theme();
    const QString newLanguage = dialog.language();

    saveSettings();
    cdi_gui::applyTheme(m_theme);
    m_timer->setInterval(qMax(1, m_intervalSeconds) * 1000);

    if (newLanguage != cdi_gui::i18n::languageCode())
        setLanguage(newLanguage);
}

void MainWindow::showAbout()
{
    const QString languageName =
        cdi_gui::i18n::tr(cdi_gui::i18n::languageLabelKey(cdi_gui::i18n::language()));
    const QString text = cdi_gui::i18n::tr(Key::AboutText)
        .arg(QApplication::applicationVersion())
        .arg(repositoryUrl())
        .arg(languageName)
        .arg(m_intervalSeconds);

    QMessageBox::about(this, cdi_gui::i18n::tr(Key::AboutTitle), text);
}

void MainWindow::showPermissionHelp()
{
    QMessageBox::information(this, cdi_gui::i18n::tr(Key::PermissionTitle), cdi_gui::i18n::tr(Key::PermissionText));
}

void MainWindow::runAsRoot()
{
    const QString app = QCoreApplication::applicationFilePath();
    // pkexec sanitizes the environment; pass the session variables explicitly
    // so the elevated GUI can connect to the same display/session bus.
    QStringList args{QStringLiteral("env")};
    const char* names[] = {"DISPLAY", "XAUTHORITY", "WAYLAND_DISPLAY",
                           "XDG_RUNTIME_DIR", "DBUS_SESSION_BUS_ADDRESS"};
    for (const char* name : names) {
        const QString value = QString::fromLocal8Bit(qgetenv(name));
        if (!value.isEmpty()) {
            args << (QString::fromLatin1(name) + QStringLiteral("=") + value);
        }
    }
    args << app;

    auto* process = new QProcess(this);
    connect(process, &QProcess::errorOccurred, this,
            [this, process, app](QProcess::ProcessError) {
                process->deleteLater();
                QMessageBox::warning(this, cdi_gui::i18n::tr(Key::RootTitle),
                                     cdi_gui::i18n::tr(Key::RootFail).arg(app));
            });
    process->start(QStringLiteral("pkexec"), args);
}

void MainWindow::openDetails()
{
    const int index = currentIndex();
    if (index < 0)
        return;

    DetailDialog dialog(m_devices[static_cast<std::size_t>(index)], this);
    dialog.exec();
}

void MainWindow::selectPreviousDevice()
{
    if (m_devices.empty())
        return;
    selectDevice((currentIndex() - 1 + static_cast<int>(m_devices.size())) % static_cast<int>(m_devices.size()));
}

void MainWindow::selectNextDevice()
{
    if (m_devices.empty())
        return;
    selectDevice((currentIndex() + 1) % static_cast<int>(m_devices.size()));
}

void MainWindow::openGitHub()
{
    openHelpUrl(repositoryUrl());
}

void MainWindow::openProjectDocs()
{
    openHelpUrl(documentationUrl());
}

void MainWindow::openHelpUrl(const QString& url)
{
    if (!QDesktopServices::openUrl(QUrl(url))) {
        QMessageBox::warning(this, cdi_gui::i18n::tr(Key::OpenUrlTitle),
                             cdi_gui::i18n::tr(Key::OpenUrlFail).arg(url));
    }
}
