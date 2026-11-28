#include "DetailDialog.hpp"

#include "i18n.hpp"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QKeySequence>
#include <QLabel>
#include <QLayoutItem>
#include <QPalette>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

#include <cstddef>
#include <string>

namespace {

using cdi_gui::i18n::Key;
using cdi_gui::i18n::tr;

QColor statusColor(cdi::Health h)
{
    switch (h) {
    case cdi::Health::Good:    return QColor(QStringLiteral("#4caf50"));
    case cdi::Health::Caution: return QColor(QStringLiteral("#f0a500"));
    case cdi::Health::Bad:     return QColor(QStringLiteral("#ef5350"));
    case cdi::Health::Unknown:
    default:                   return QColor(QStringLiteral("#9e9e9e"));
    }
}

void applyTextColor(QLabel* label, const QColor& color)
{
    QPalette palette = label->palette();
    palette.setColor(QPalette::WindowText, color);
    label->setPalette(palette);
}

} // namespace

DetailDialog::DetailDialog(const cdi::SmartData& data, QWidget* parent)
    : QDialog(parent)
    , m_data(data)
{
    m_root = new QVBoxLayout(this);
    retranslateUi();
    resize(900, 620);
}

void DetailDialog::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange)
        retranslateUi();
    QDialog::changeEvent(event);
}

void DetailDialog::retranslateUi()
{
    setWindowTitle(cdi_gui::i18n::tr(Key::DetailTitle).arg(QString::fromStdString(m_data.device.path)));
    rebuildUi();
}

void DetailDialog::rebuildUi()
{
    while (m_root->count() > 0) {
        QLayoutItem* item = m_root->takeAt(0);
        if (!item)
            continue;
        delete item->widget();
        delete item;
    }

    auto* summary = new QFrame(this);
    summary->setObjectName(QStringLiteral("detailSummary"));
    summary->setStyleSheet(QStringLiteral(
        "#detailSummary { background: #f3f7fc; border: 1px solid #d0d7e2; border-radius: 6px; }"));

    auto* form = new QFormLayout(summary);
    form->setContentsMargins(16, 10, 16, 10);
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(18);
    form->setVerticalSpacing(6);

    const auto addField = [&](Key labelKey, const QString& value, bool colored = false,
                              const QColor& color = QColor(), const QString& tooltip = QString()) {
        auto* label = new QLabel(value, summary);
        if (colored)
            applyTextColor(label, color);
        if (!tooltip.isEmpty())
            label->setToolTip(tooltip);
        form->addRow(new QLabel(cdi_gui::i18n::tr(labelKey), summary), label);
    };

    addField(Key::Capacity, cdi_gui::i18n::capacityText(m_data.capacity_bytes),
             false, QColor(), cdi_gui::i18n::exactBytesText(m_data.capacity_bytes));
    addField(Key::LabelFirmware, cdi_gui::i18n::valueOrNa(m_data.device.firmware));
    addField(Key::LabelSerial, cdi_gui::i18n::valueOrNa(m_data.device.serial));
    addField(Key::LabelInterface, cdi_gui::i18n::interfaceText(m_data));
    addField(Key::LabelTransferMode, cdi_gui::i18n::transferText(m_data));
    addField(Key::DriveLetter, cdi_gui::i18n::valueOrNa(m_data.drive_letter));
    addField(Key::Standard, cdi_gui::i18n::valueOrNa(m_data.standard));
    addField(Key::Features, cdi_gui::i18n::valueOrNa(m_data.features));
    addField(Key::TotalHostReads, cdi_gui::i18n::byteCountText(m_data.host_reads_bytes),
             false, QColor(), m_data.host_reads_bytes == 0
                                   ? QString()
                                   : cdi_gui::i18n::byteDetailsTooltip(m_data.host_reads_bytes));
    addField(Key::TotalHostWrites, cdi_gui::i18n::byteCountText(m_data.host_writes_bytes),
             false, QColor(), m_data.host_writes_bytes == 0
                                   ? QString()
                                   : cdi_gui::i18n::byteDetailsTooltip(m_data.host_writes_bytes));
    addField(Key::RotationRate, cdi_gui::i18n::rotationRateText(m_data.rotation_rate));
    addField(Key::PowerOnCount, cdi_gui::i18n::countText(m_data.power_on_count));
    addField(Key::PowerOnHours, cdi_gui::i18n::hoursText(m_data.power_on_hours));
    addField(Key::LabelPath, cdi_gui::i18n::valueOrNa(m_data.device.path));
    addField(Key::LabelHealthStatus,
             cdi_gui::i18n::healthLifeText(m_data.health, m_data.health_percent),
             true, statusColor(m_data.health));
    addField(Key::LabelTemperature, cdi_gui::i18n::temperatureText(m_data.temperature_c));

    auto* table = new QTableWidget(this);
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
    table->setAlternatingRowColors(false);
    table->horizontalHeader()->setMinimumSectionSize(40);
    table->setColumnWidth(0, 50);
    table->setColumnWidth(2, 90);
    table->setColumnWidth(3, 90);
    table->setColumnWidth(4, 90);
    table->setColumnWidth(5, 180);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    table->clearSpans();
    if (m_data.attributes.empty()) {
        table->setRowCount(1);
        table->setSpan(0, 0, 1, 6);
        auto* hint = new QTableWidgetItem(cdi_gui::i18n::tr(Key::DetailNoAttributes));
        hint->setForeground(QBrush(QColor(QStringLiteral("#777777"))));
        table->setItem(0, 0, hint);
    } else {
        const bool nvme = m_data.device.bus == cdi::Bus::Nvme;
        const int rows = static_cast<int>(m_data.attributes.size());
        table->setRowCount(rows);
        for (int row = 0; row < rows; ++row) {
            const cdi::SmartAttribute& attr = m_data.attributes[static_cast<std::size_t>(row)];

            auto* idItem = new QTableWidgetItem(cdi_gui::i18n::smartIdText(attr.id));
            auto* nameItem = new QTableWidgetItem(cdi_gui::i18n::smartAttributeName(attr, nvme));
            auto* currentItem = new QTableWidgetItem(cdi_gui::i18n::smartCurrentText(attr, nvme));
            auto* worstItem = new QTableWidgetItem(cdi_gui::i18n::smartWorstText(attr, nvme));
            auto* thresholdItem = new QTableWidgetItem(
                cdi_gui::i18n::smartThresholdText(attr, nvme, m_data.attributes));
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

    auto* closeButton = new QPushButton(cdi_gui::i18n::tr(Key::BtnOk), this);
    closeButton->setShortcut(QKeySequence(Qt::Key_Escape));
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    m_root->addWidget(summary);
    m_root->addWidget(table, 1);
    m_root->addWidget(closeButton, 0, Qt::AlignRight);
}
