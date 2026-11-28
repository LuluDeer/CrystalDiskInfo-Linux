#pragma once

// Qt 5.15 / Qt 6 compatibility shims plus small shared helpers.
// This GUI deliberately depends on QtCore + QtGui + QtWidgets only.

#include <QtGlobal>      // QT_VERSION, qMin/qMax, qulonglong
#include <QApplication>
#include <QDir>
#include <QSettings>
#include <QString>
#include <QStyle>
#include <QVariant>

// QString::SkipEmptyParts was deprecated in Qt 5.14 and removed in Qt 6;
// Qt::SkipEmptyParts exists in both Qt 5.15 and Qt 6.
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
#define CDI_SKIP_EMPTY_PARTS Qt::SkipEmptyParts
#else
#define CDI_SKIP_EMPTY_PARTS QString::SkipEmptyParts
#endif

namespace cdi_gui {

// QVariant::type() was removed in Qt 6.  Documented shim; current code reads
// settings with toInt()/toString() so this is kept only as an escape hatch.
inline int variantTypeId(const QVariant& v)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return static_cast<int>(v.typeId());
#else
    return static_cast<int>(v.type());
#endif
}

// ---- settings location -------------------------------------------------------
// Exact path required by the project: ~/.config/CrystalDiskInfoLinux.conf

inline void ensureConfigDir()
{
    QDir().mkpath(QDir::homePath() + QStringLiteral("/.config"));
}

inline QString settingsFilePath()
{
    return QDir::homePath() + QStringLiteral("/.config/CrystalDiskInfoLinux.conf");
}

// ---- theme -------------------------------------------------------------------

inline QString& rememberedSystemStyle()
{
    static QString name;
    return name;
}

// Capture the platform default before the app forces Fusion, so the
// "System" theme option can restore it later.
inline void rememberSystemStyle()
{
    if (rememberedSystemStyle().isEmpty() && QApplication::style())
        rememberedSystemStyle() = QApplication::style()->objectName();
}

inline void applyTheme(const QString& theme)
{
    rememberSystemStyle();
    if (theme.compare(QStringLiteral("Fusion"), Qt::CaseInsensitive) == 0) {
        QApplication::setStyle(QStringLiteral("Fusion"));
    } else {
        const QString sys = rememberedSystemStyle();
        if (!sys.isEmpty())
            QApplication::setStyle(sys);
    }
}

// ---- low-footprint defaults --------------------------------------------------
// No UI animations.  Shadows / QML / GPU effects are never instantiated
// anywhere in this GUI; there is no global Qt API to "disable shadows".

inline void applyLowFootprintDefaults()
{
    QApplication::setEffectEnabled(Qt::UI_General, false);
}

} // namespace cdi_gui
