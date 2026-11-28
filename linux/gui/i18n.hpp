#pragma once

// Lightweight runtime i18n for the Qt Widgets front-end.
//
// No .qm files, no Qt linguistic system: a small explicit string table keeps
// the GUI dependency set at QtCore / QtGui / QtWidgets and makes language
// switching instant.  Every UI string goes through cdi_gui::i18n::tr().
//
// QEvent::LanguageChange is dispatched to all top-level widgets (and their
// children); each window retranslates itself in changeEvent().

#include <QApplication>
#include <QCoreApplication>
#include <QEvent>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <cdi/cdi.hpp>   // core data types (Health / Bus / SmartData)

#include "qt_compat.hpp"

namespace cdi_gui {
namespace i18n {

enum class Language { English, Chinese };

enum class Key {
    AppTitle,
    MenuFile, MenuDisk, MenuHelp, MenuLanguage,
    ActRefresh, ActSettings, ActExit, ActDetails, ActPrevDisk, ActNextDisk,
    ActPermissionHelp, ActRunAsRoot, ActAbout,
    LangEnglish, LangChinese,
    StatusReady, StatusDisksFound, StatusReadFailed, StatusSelected,
    HealthGood, HealthCaution, HealthBad, HealthUnknown,
    BusSata, BusNvme, BusUsb, BusSas, BusUnknown,
    NA, NoDisks, NoDisksHint,
    LabelFirmware, LabelSerial, LabelInterface, LabelTransferMode,
    LabelPath, LabelHealthStatus, LabelTemperature,
    Capacity, Life, LifePercent, TotalHostReads, TotalHostWrites,
    RotationRate, SsdText, PowerOnCount, PowerOnHours,
    DriveLetter, Standard, Features,
    UnitGB, UnitTB, ExactBytes, ByteDetails,
    RpmText, HoursText, HoursDaysText, TemperatureValue,
    DetailTitle, DetailNoAttributes,
    TableId, TableAttributeName, TableCurrent, TableWorst, TableThreshold,
    TableRawValues, TableStatus,
    NvmeCriticalWarning, NvmeCompositeTemperature, NvmeAvailableSpare,
    NvmeAvailableSpareThreshold, NvmePercentageUsed, NvmeDataUnitsRead,
    NvmeDataUnitsWritten, NvmeHostReadCommands, NvmeHostWriteCommands,
    NvmeControllerBusyTime, NvmePowerCycles, NvmePowerOnHours,
    NvmeUnsafeShutdowns, NvmeMediaDataIntegrityErrors, NvmeErrorLogEntries,
    UnavailableTooltip,
    SettingsTitle, LabelRefreshInterval, LabelTheme, LabelLanguage,
    SettingsNote, StyleFusion, StyleSystem, BtnOk, BtnCancel,
    AboutTitle, AboutText,
    PermissionTitle, PermissionText,
    RootTitle, RootFail,
    KeyCount
};

struct Entry {
    const char* en;
    const char* zh;
};

inline const Entry& entry(Key key)
{
    static constexpr Entry kEntries[] = {
        { "CrystalDiskInfo Linux", u8"CrystalDiskInfo Linux" },                 // AppTitle
        { "&File", u8"文件(&F)" },                                               // MenuFile
        { "&Disk", u8"磁盘(&D)" },                                               // MenuDisk
        { "&Help", u8"帮助(&H)" },                                               // MenuHelp
        { "&Language", u8"语言(&L)" },                                           // MenuLanguage
        { "&Refresh", u8"刷新(&R)" },                                            // ActRefresh
        { "&Settings...", u8"设置(&S)..." },                                     // ActSettings
        { "E&xit", u8"退出(&X)" },                                               // ActExit
        { "Disk &details...", u8"磁盘详情(&D)..." },                             // ActDetails
        { "&Previous disk", u8"上一块磁盘(&P)" },                                // ActPrevDisk
        { "&Next disk", u8"下一块磁盘(&N)" },                                    // ActNextDisk
        { "&Permission help", u8"权限帮助(&P)" },                                // ActPermissionHelp
        { "&Run as root (pkexec)", u8"以 root 运行 (pkexec)(&R)" },              // ActRunAsRoot
        { "&About", u8"关于(&A)" },                                              // ActAbout
        { "English", u8"English" },                                              // LangEnglish
        { "\u4e2d\u6587", u8"\u4e2d\u6587" },                                    // LangChinese
        { "Ready", u8"就绪" },                                                   // StatusReady
        { "%1 disk(s) found", u8"找到 %1 块磁盘" },                              // StatusDisksFound
        { "SMART read failed: %1", u8"SMART 读取失败：%1" },                     // StatusReadFailed
        { "Selected: %1", u8"已选择：%1" },                                      // StatusSelected
        { "Good", u8"良好" },                                                    // HealthGood
        { "Caution", u8"注意" },                                                 // HealthCaution
        { "Bad", u8"损坏" },                                                     // HealthBad
        { "Unknown", u8"未知" },                                                 // HealthUnknown
        { "SATA", u8"SATA" },                                                    // BusSata
        { "NVMe", u8"NVMe" },                                                    // BusNvme
        { "USB", u8"USB" },                                                      // BusUsb
        { "SAS", u8"SAS" },                                                      // BusSas
        { "Unknown", u8"未知" },                                                 // BusUnknown
        { "N/A", u8"N/A" },                                                      // NA
        { "No disks", u8"无磁盘" },                                              // NoDisks
        { "No disks detected. Try:\n"
          "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
          "  sudo usermod -aG disk $USER  (then log in again)\n"
          "  sudo %1\n"
          "See Help > Permission help for details.",
          u8"未检测到磁盘。可尝试：\n"
          "  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep %1\n"
          "  sudo usermod -aG disk $USER  （然后重新登录）\n"
          "  sudo %1\n"
          "详见“帮助 > 权限帮助”。" },                                         // NoDisksHint
        { "Firmware", u8"固件版本" },                                            // LabelFirmware
        { "Serial Number", u8"序列号" },                                         // LabelSerial
        { "Interface / Bus", u8"接口 / 总线" },                                  // LabelInterface
        { "Transfer Mode", u8"传输模式" },                                        // LabelTransferMode
        { "Device Path", u8"设备路径" },                                         // LabelPath
        { "Health Status", u8"健康状态" },                                       // LabelHealthStatus
        { "Temperature", u8"温度" },                                             // LabelTemperature
        { "Capacity", u8"容量" },                                                // Capacity
        { "Life", u8"寿命" },                                                    // Life
        { "%1%", u8"%1%" },                                                      // LifePercent
        { "Total Host Reads", u8"主机总读取" },                                  // TotalHostReads
        { "Total Host Writes", u8"主机总写入" },                                 // TotalHostWrites
        { "Rotation Rate", u8"转速" },                                           // RotationRate
        { "----- (SSD)", u8"----- (SSD)" },                                      // SsdText
        { "Power On Count", u8"通电次数" },                                      // PowerOnCount
        { "Power On Hours", u8"通电时间" },                                      // PowerOnHours
        { "Drive Letter", u8"驱动器号" },                                        // DriveLetter
        { "Standard", u8"标准" },                                                // Standard
        { "Features", u8"特性" },                                                // Features
        { "%1 GB", u8"%1 GB" },                                                  // UnitGB
        { "%1 TB", u8"%1 TB" },                                                  // UnitTB
        { "%1 bytes", u8"%1 字节" },                                             // ExactBytes
        { "%1 GB\n%2", u8"%1 GB\n%2" },                                          // ByteDetails
        { "%1 RPM", u8"%1 RPM" },                                                // RpmText
        { "%1 h", u8"%1 小时" },                                                 // HoursText
        { "%1 hours (%2 days)", u8"%1 小时 (%2 天)" },                           // HoursDaysText
        { "%1 °C", u8"%1 °C" },                                                  // TemperatureValue
        { "Disk details - %1", u8"磁盘详情 - %1" },                              // DetailTitle
        { "No SMART attributes available", u8"没有可用的 SMART 属性" },          // DetailNoAttributes
        { "ID", u8"ID" },                                                        // TableId
        { "Attribute Name", u8"属性名称" },                                      // TableAttributeName
        { "Current", u8"当前值" },                                               // TableCurrent
        { "Worst", u8"最差值" },                                                 // TableWorst
        { "Threshold", u8"阈值" },                                               // TableThreshold
        { "Raw Values", u8"原始值" },                                            // TableRawValues
        { "Status", u8"状态" },                                                  // TableStatus
        { "Critical Warning", u8"严重警告标志" },                                // NvmeCriticalWarning
        { "Composite Temperature", u8"综合温度" },                               // NvmeCompositeTemperature
        { "Available Spare", u8"可用备用空间" },                                 // NvmeAvailableSpare
        { "Available Spare Threshold", u8"可用备用空间阈值" },                    // NvmeAvailableSpareThreshold
        { "Percentage Used", u8"已用寿命百分比" },                               // NvmePercentageUsed
        { "Data Units Read", u8"读取数据单位数" },                               // NvmeDataUnitsRead
        { "Data Units Written", u8"写入数据单位数" },                             // NvmeDataUnitsWritten
        { "Host Read Commands", u8"主机读取命令数" },                             // NvmeHostReadCommands
        { "Host Write Commands", u8"主机写入命令数" },                            // NvmeHostWriteCommands
        { "Controller Busy Time", u8"控制器忙碌状态时间" },                       // NvmeControllerBusyTime
        { "Power Cycles", u8"启动-关闭循环次数" },                               // NvmePowerCycles
        { "Power-On Hours", u8"通电时间" },                                      // NvmePowerOnHours
        { "Unsafe Shutdowns", u8"不安全关机计数" },                               // NvmeUnsafeShutdowns
        { "Media and Data Integrity Errors", u8"介质与数据完整性错误计数" },       // NvmeMediaDataIntegrityErrors
        { "Error Information Log Entries", u8"错误日志项数" },                    // NvmeErrorLogEntries
        { "Not provided by cdi_core; shown as \"-\".",
          u8"cdi_core 未提供该字段，显示为“-”。" },                             // UnavailableTooltip
        { "Settings", u8"设置" },                                                // SettingsTitle
        { "Refresh interval:", u8"刷新间隔：" },                                // LabelRefreshInterval
        { "Theme:", u8"主题：" },                                                // LabelTheme
        { "Language:", u8"语言：" },                                             // LabelLanguage
        { "Language changes apply immediately to every open window.",
          u8"切换语言后会立即更新所有已打开的窗口。" },                         // SettingsNote
        { "Fusion", u8"Fusion" },                                                // StyleFusion
        { "System", u8"系统" },                                                  // StyleSystem
        { "OK", u8"确定" },                                                      // BtnOk
        { "Cancel", u8"取消" },                                                  // BtnCancel
        { "About CrystalDiskInfo Linux", u8"关于 CrystalDiskInfo Linux" },       // AboutTitle
        { "CrystalDiskInfo Linux %1\n\n"
          "Qt Widgets front-end backed by cdi_core.\n"
          "Language: %2\n"
          "Refresh interval: %3 s",
          u8"CrystalDiskInfo Linux %1\n\n"
          "基于 cdi_core 的 Qt Widgets 前端。\n"
          "语言：%2\n"
          "刷新间隔：%3 秒" },                                                   // AboutText
        { "Permission help", u8"权限帮助" },                                     // PermissionTitle
        { "SMART needs raw device access. Choose one of these fixes:\n\n"
          "1) Reinstall the .deb (v0.1.5+): postinst sets\n"
          "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search on the binaries.\n\n"
          "2) One-off fix for an installed binary:\n"
          "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
          "3) Add your account to the disk group and log in again:\n"
          "   sudo usermod -aG disk $USER\n\n"
          "4) Or just run it as root:\n"
          "   sudo crystaldiskinfo\n\n"
          "Help > Run as root (pkexec) can do option 4 for you.",
          u8"读取 SMART 需要原始设备访问权限。可选以下任一方式：\n\n"
          "1) 重新安装 .deb（v0.1.5+）：postinst 会为程序设置\n"
          "   cap_sys_admin,cap_sys_rawio,cap_dac_read_search 能力。\n\n"
          "2) 对已安装的程序一次性赋权：\n"
          "   sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep /usr/bin/crystaldiskinfo\n\n"
          "3) 将当前账户加入 disk 组并重新登录：\n"
          "   sudo usermod -aG disk $USER\n\n"
          "4) 或直接用 root 运行：\n"
          "   sudo crystaldiskinfo\n\n"
          "也可通过“帮助 > 以 root 运行 (pkexec)”执行方式 4。" },              // PermissionText
        { "Run as root", u8"以 root 运行" },                                     // RootTitle
        { "Could not start pkexec. Use:\n  sudo %1",
          u8"无法启动 pkexec。请手动执行：\n  sudo %1" },                        // RootFail
    };
    static_assert(sizeof(kEntries) / sizeof(kEntries[0]) ==
                      static_cast<std::size_t>(Key::KeyCount),
                  "i18n table must cover every Key");
    return kEntries[static_cast<std::size_t>(key)];
}

inline Language readLanguageFromSettings()
{
    QSettings settings(cdi_gui::settingsFilePath(), QSettings::IniFormat);
    const QString code = settings.value(QStringLiteral("language"),
                                        QStringLiteral("en")).toString();
    return code.startsWith(QStringLiteral("zh"), Qt::CaseInsensitive)
         ? Language::Chinese : Language::English;
}

inline Language& languageRef()
{
    static Language current = readLanguageFromSettings();
    return current;
}

inline void loadFromSettings()
{
    (void)languageRef();
}

inline Language language()
{
    return languageRef();
}

inline QString languageCode()
{
    return language() == Language::Chinese ? QStringLiteral("zh") : QStringLiteral("en");
}

inline void setLanguageCode(const QString& code, bool persist = true)
{
    languageRef() = code.startsWith(QStringLiteral("zh"), Qt::CaseInsensitive)
                  ? Language::Chinese : Language::English;
    if (persist) {
        cdi_gui::ensureConfigDir();
        QSettings settings(cdi_gui::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("language"), languageCode());
        settings.sync();
    }
}

inline QString tr(Key key)
{
    const Entry& e = entry(key);
    return QString::fromUtf8(language() == Language::Chinese ? e.zh : e.en);
}

inline QString naText()
{
    return tr(Key::NA);
}

inline QString valueOrNa(const std::string& value)
{
    return value.empty() ? naText() : QString::fromUtf8(value.c_str());
}

inline QString labeledValue(Key labelKey, const QString& value)
{
    return tr(labelKey) + QStringLiteral(": ") + value;
}

inline QString capacityText(std::uint64_t bytes)
{
    if (bytes == 0)
        return naText();
    const double gb = static_cast<double>(bytes) / 1000000000.0;
    return tr(Key::UnitGB).arg(QString::number(gb, 'f', 1));
}

inline QString byteCountText(std::uint64_t bytes)
{
    if (bytes == 0)
        return naText();
    const double gb = static_cast<double>(bytes) / 1000000000.0;
    if (gb >= 1000.0)
        return tr(Key::UnitTB).arg(QString::number(gb / 1000.0, 'f', 2));
    return tr(Key::UnitGB).arg(QString::number(gb, 'f', 1));
}

inline QString exactBytesText(std::uint64_t bytes)
{
    return tr(Key::ExactBytes).arg(QString::number(static_cast<qulonglong>(bytes)));
}

inline QString byteDetailsTooltip(std::uint64_t bytes)
{
    const double gb = static_cast<double>(bytes) / 1000000000.0;
    return tr(Key::ByteDetails).arg(QString::number(gb, 'f', 2), exactBytesText(bytes));
}

inline QString lifeText(int percent)
{
    if (percent < 0 || percent > 100)
        return naText();
    return tr(Key::LifePercent).arg(QString::number(percent));
}

inline QString rotationRateText(int rate)
{
    if (rate == 0)
        return tr(Key::SsdText);
    if (rate < 0)
        return naText();
    return tr(Key::RpmText).arg(QString::number(rate));
}

inline QString countText(std::uint64_t count)
{
    return count == 0 ? naText() : QString::number(static_cast<qulonglong>(count));
}

inline QString hoursText(std::uint64_t hours)
{
    if (hours == 0)
        return naText();
    const QString hourCount = QString::number(static_cast<qulonglong>(hours));
    if (hours > 24) {
        return tr(Key::HoursDaysText)
            .arg(hourCount, QString::number(static_cast<double>(hours) / 24.0, 'f', 1));
    }
    return tr(Key::HoursText).arg(hourCount);
}

inline QString temperatureText(int celsius)
{
    if (celsius <= -273)
        return naText();
    return tr(Key::TemperatureValue).arg(QString::number(celsius));
}

inline QString transferText(const cdi::SmartData& data)
{
    return valueOrNa(data.transfer_mode);
}

inline QString smartIdText(std::uint8_t id)
{
    return QString::number(static_cast<int>(id), 16)
        .toUpper()
        .rightJustified(2, QLatin1Char('0'));
}

inline QString smartRawText(std::uint64_t raw)
{
    return QString::number(static_cast<qulonglong>(raw), 16)
        .toUpper()
        .rightJustified(16, QLatin1Char('0'));
}

inline QString smartCurrentText(const cdi::SmartAttribute& attr, bool nvme)
{
    if (!nvme)
        return attr.normalized < 0 ? naText() : QString::number(attr.normalized);

    switch (attr.id) {
    case 0x01:
        if (attr.normalized >= 0)
            return QString::number(attr.normalized);
        return attr.raw == 0 ? QStringLiteral("100") : QStringLiteral("0");
    case 0x03:
        return attr.normalized < 0 ? naText() : QString::number(attr.normalized);
    case 0x05:
        return attr.raw <= 100 ? QString::number(100 - static_cast<int>(attr.raw)) : naText();
    default:
        return naText();
    }
}

inline QString smartWorstText(const cdi::SmartAttribute& attr, bool nvme)
{
    if (!nvme)
        return QStringLiteral("-");
    return attr.id == 0x01 ? QStringLiteral("100") : naText();
}

inline QString smartThresholdText(const cdi::SmartAttribute& attr, bool nvme,
                                  const std::vector<cdi::SmartAttribute>& attrs)
{
    if (!nvme)
        return QStringLiteral("-");
    if (attr.id == 0x01)
        return QStringLiteral("0");
    if (attr.id == 0x03) {
        for (const cdi::SmartAttribute& other : attrs) {
            if (other.id == 0x04)
                return QString::number(static_cast<qulonglong>(other.raw));
        }
    }
    return naText();
}

inline QString healthName(cdi::Health h)
{
    switch (h) {
    case cdi::Health::Good:    return tr(Key::HealthGood);
    case cdi::Health::Caution: return tr(Key::HealthCaution);
    case cdi::Health::Bad:     return tr(Key::HealthBad);
    case cdi::Health::Unknown:
    default:                   return tr(Key::HealthUnknown);
    }
}

inline QString busName(cdi::Bus b)
{
    switch (b) {
    case cdi::Bus::Sata:    return tr(Key::BusSata);
    case cdi::Bus::Nvme:    return tr(Key::BusNvme);
    case cdi::Bus::Usb:     return tr(Key::BusUsb);
    case cdi::Bus::Sas:     return tr(Key::BusSas);
    case cdi::Bus::Unknown:
    default:                return tr(Key::BusUnknown);
    }
}

inline QString interfaceText(const cdi::SmartData& data)
{
    if (!data.interface_name.empty())
        return valueOrNa(data.interface_name);
    return busName(data.device.bus);
}

inline QString healthLifeText(cdi::Health h, int percent)
{
    return healthName(h) + QStringLiteral(" (") + lifeText(percent) + QStringLiteral(")");
}

inline QString smartAttributeName(const cdi::SmartAttribute& attr, bool nvme)
{
    if (language() == Language::Chinese && nvme) {
        switch (attr.id) {
        case 0x01: return tr(Key::NvmeCriticalWarning);
        case 0x02: return tr(Key::NvmeCompositeTemperature);
        case 0x03: return tr(Key::NvmeAvailableSpare);
        case 0x04: return tr(Key::NvmeAvailableSpareThreshold);
        case 0x05: return tr(Key::NvmePercentageUsed);
        case 0x06: return tr(Key::NvmeDataUnitsRead);
        case 0x07: return tr(Key::NvmeDataUnitsWritten);
        case 0x08: return tr(Key::NvmeHostReadCommands);
        case 0x09: return tr(Key::NvmeHostWriteCommands);
        case 0x0A: return tr(Key::NvmeControllerBusyTime);
        case 0x0B: return tr(Key::NvmePowerCycles);
        case 0x0C: return tr(Key::NvmePowerOnHours);
        case 0x0D: return tr(Key::NvmeUnsafeShutdowns);
        case 0x0E: return tr(Key::NvmeMediaDataIntegrityErrors);
        case 0x0F: return tr(Key::NvmeErrorLogEntries);
        default: break;
        }
    }
    return valueOrNa(attr.name);
}

// Retranslate every existing window in place.  Widgets that override
// changeEvent() call their own retranslateUi() handler.
inline void notifyLanguageChange()
{
    QEvent event(QEvent::LanguageChange);
    const QWidgetList windows = QApplication::topLevelWidgets();
    for (QWidget* window : windows) {
        if (!window)
            continue;
        QCoreApplication::sendEvent(window, &event);
        const QList<QWidget*> children =
            window->findChildren<QWidget*>(QString(), Qt::FindChildrenRecursively);
        for (QWidget* child : children)
            QCoreApplication::sendEvent(child, &event);
    }
}

} // namespace i18n
} // namespace cdi_gui
