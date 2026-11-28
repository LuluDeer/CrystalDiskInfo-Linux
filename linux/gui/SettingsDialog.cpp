#include "SettingsDialog.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(int intervalSeconds,
                               const QString& theme,
                               const QString& language,
                               QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Settings"));
    setModal(true);

    m_interval = new QSpinBox(this);
    m_interval->setRange(1, 86400);
    m_interval->setSingleStep(1);
    m_interval->setSuffix(QStringLiteral(" s"));
    m_interval->setValue(intervalSeconds);

    m_theme = new QComboBox(this);
    m_theme->addItem(QStringLiteral("Fusion"), QStringLiteral("Fusion"));
    m_theme->addItem(QStringLiteral("System"), QStringLiteral("System"));
    const int themeIndex = m_theme->findData(theme);
    m_theme->setCurrentIndex(themeIndex >= 0 ? themeIndex : 0);

    m_language = new QComboBox(this);
    m_language->addItem(QStringLiteral("English"), QStringLiteral("en"));
    m_language->addItem(QStringLiteral("中文"), QStringLiteral("zh"));
    const int languageIndex = m_language->findData(language);
    m_language->setCurrentIndex(languageIndex >= 0 ? languageIndex : 0);

    auto* form = new QFormLayout();
    form->addRow(QStringLiteral("Refresh interval:"), m_interval);
    form->addRow(QStringLiteral("Theme:"), m_theme);
    form->addRow(QStringLiteral("Language (placeholder):"), m_language);

    auto* note = new QLabel(QStringLiteral(
        "Language switching is a placeholder in this build; full i18n is not wired yet."), this);
    note->setWordWrap(true);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(note);
    layout->addWidget(buttons);
}

int SettingsDialog::intervalSeconds() const
{
    return m_interval->value();
}

QString SettingsDialog::theme() const
{
    return m_theme->currentData().toString();
}

QString SettingsDialog::language() const
{
    return m_language->currentData().toString();
}
