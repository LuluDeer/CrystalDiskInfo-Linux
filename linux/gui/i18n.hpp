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
#include <QWidget>

#include <cstddef>

#include <cdi/cdi.hpp>   // only for the Health / Bus enums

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
    LabelPowerOnCount, LabelPowerOnHours, LabelPath, LabelHealthStatus,
    LabelTemperature,
    DetailTitle, DetailNoAttributes,
    TableId, TableAttributeName, TableCurrent, TableWorst, TableThreshold,
    TableRawValues, TableStatus, UnavailableTooltip,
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
        { "Transfer Mode / Transport", u8"传输模式 / 通道" },                    // LabelTransferMode
        { "Power On Count", u8"通电次数" },                                      // LabelPowerOnCount
        { "Power On Hours", u8"通电时间" },                                      // LabelPowerOnHours
        { "Device Path", u8"设备路径" },                                         // LabelPath
        { "Health Status", u8"健康状态" },                                       // LabelHealthStatus
        { "Temperature", u8"温度" },                                             // LabelTemperature
        { "Disk details - %1", u8"磁盘详情 - %1" },                              // DetailTitle
        { "No SMART attributes available", u8"没有可用的 SMART 属性" },          // DetailNoAttributes
        { "ID", u8"ID" },                                                        // TableId
        { "Attribute Name", u8"属性名称" },                                      // TableAttributeName
        { "Current", u8"当前值" },                                               // TableCurrent
        { "Worst", u8"最差值" },                                                 // TableWorst
        { "Threshold", u8"阈值" },                                               // TableThreshold
        { "Raw Values", u8"原始值" },                                            // TableRawValues
        { "Status", u8"状态" },                                                  // TableStatus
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
