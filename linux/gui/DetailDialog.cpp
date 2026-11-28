#include "DetailDialog.hpp"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPalette>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <cstddef>

namespace {

QColor statusColor(cdi::Health h)
{
    switch (h) {
    case cdi::Health::Good:    return QColor(QStringLiteral("#4caf50")); // green
    case cdi::Health::Caution: return QColor(QStringLiteral("#ffb300")); // yellow
    case cdi::Health::Bad:     return QColor(QStringLiteral("#ef5350")); // red
    case cdi::Health::Unknown:
    default:                   return QColor(QStringLiteral("#9e9e9e")); // grey
    }
}

QString statusText(cdi::Health h)
{
    const char* s = cdi::healthToString(h);
    return (s && *s) ? QString::fromUtf8(s) : QStringLiteral("Unknown");
}

} // namespace

DetailDialog::DetailDialog(const cdi::SmartData& data, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Disk details - %1")
                       .arg(QString::fromStdString(data.device.path)));
    resize(760, 500);
    buildUi(data);
}

void DetailDialog::buildUi(const cdi::SmartData& data)
{
    auto* summary = new QFormLayout();

    summary->addRow(QStringLiteral("Path:"),
                    new QLabel(QString::fromStdString(data.device.path), this));
    summary->addRow(QStringLiteral("Model:"),
                    new QLabel(QString::fromStdString(data.device.model), this));
    summary->addRow(QStringLiteral("Serial:"),
                    new QLabel(QString::fromStdString(data.device.serial), this));
    summary->addRow(QStringLiteral("Firmware:"),
                    new QLabel(QString::fromStdString(data.device.firmware), this));

    const char* bus = cdi::busToString(data.device.bus);
    summary->addRow(QStringLiteral("Bus:"),
                    new QLabel((bus && *bus) ? QString::fromUtf8(bus) : QStringLiteral("Unknown"), this));
    summary->addRow(QStringLiteral("Transport:"),
                    new QLabel(QString::fromStdString(data.transport), this));

    auto* healthLabel = new QLabel(statusText(data.health), this);
    QPalette healthPalette = healthLabel->palette();
    healthPalette.setColor(QPalette::WindowText, statusColor(data.health));
    healthLabel->setPalette(healthPalette);
    summary->addRow(QStringLiteral("Health:"), healthLabel);

    const QString temp = (data.temperature_c <= -273)
                       ? QStringLiteral("N/A")
                       : QStringLiteral("%1 C").arg(data.temperature_c);
    summary->addRow(QStringLiteral("Temperature:"), new QLabel(temp, this));
    summary->addRow(QStringLiteral("Power-on hours:"),
                    new QLabel(QString::number(static_cast<qulonglong>(data.power_on_hours)), this));

    auto* table = new QTableWidget(this);
    table->setColumnCount(5);
    QStringList headers;
    headers << QStringLiteral("ID")
            << QStringLiteral("Name")
            << QStringLiteral("Normalized")
            << QStringLiteral("Raw")
            << QStringLiteral("Status");
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(false);
    table->setColumnWidth(0, 50);
    table->setColumnWidth(2, 95);
    table->setColumnWidth(3, 140);
    table->setColumnWidth(4, 90);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    if (data.attributes.empty()) {
        table->setRowCount(1);
        table->setItem(0, 0, new QTableWidgetItem(QStringLiteral("-")));
        table->setItem(0, 1, new QTableWidgetItem(QStringLiteral("No SMART attributes available")));
    } else {
        table->setRowCount(static_cast<int>(data.attributes.size()));
        for (int row = 0; row < table->rowCount(); ++row) {
            const cdi::SmartAttribute& a = data.attributes[static_cast<std::size_t>(row)];

            QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(static_cast<int>(a.id)));
            QTableWidgetItem* nameItem = new QTableWidgetItem(QString::fromStdString(a.name));
            QTableWidgetItem* normItem = new QTableWidgetItem(
                (a.normalized < 0) ? QStringLiteral("N/A") : QString::number(a.normalized));
            QTableWidgetItem* rawItem = new QTableWidgetItem(
                QStringLiteral("0x") + QString::number(static_cast<qulonglong>(a.raw), 16).toUpper());
            QTableWidgetItem* statusItem = new QTableWidgetItem(statusText(a.status));
            statusItem->setForeground(QBrush(statusColor(a.status)));

            table->setItem(row, 0, idItem);
            table->setItem(row, 1, nameItem);
            table->setItem(row, 2, normItem);
            table->setItem(row, 3, rawItem);
            table->setItem(row, 4, statusItem);
        }
    }

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(summary);
    layout->addWidget(table);
}
