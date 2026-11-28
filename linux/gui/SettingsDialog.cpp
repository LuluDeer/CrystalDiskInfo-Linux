#include "SettingsDialog.hpp"

#include "i18n.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <cstddef>

using cdi_gui::i18n::Key;
using cdi_gui::i18n::tr;

SettingsDialog::SettingsDialog(int intervalSeconds,
                               const QString& theme,
                               const QString& language,
                               QWidget* parent)
    : QDialog(parent)
{
    setModal(true);

    m_interval = new QSpinBox(this);
    m_interval->setRange(1, 86400);
    m_interval->setSingleStep(1);
    m_interval->setSuffix(QStringLiteral(" s"));
    m_interval->setValue(intervalSeconds);

    m_theme = new QComboBox(this);
    m_theme->addItem(QString(), QStringLiteral("Fusion"));
    m_theme->addItem(QString(), QStringLiteral("System"));
    int themeIndex = m_theme->findData(theme);
    m_theme->setCurrentIndex(themeIndex >= 0 ? themeIndex : 0);

    m_language = new QComboBox(this);
    const QString canonicalLanguage =
        cdi_gui::i18n::languageCode(cdi_gui::i18n::languageFromCode(language));
    for (const cdi_gui::i18n::LanguageInfo& info : cdi_gui::i18n::languageInfos()) {
        m_language->addItem(QString(), QString::fromLatin1(info.code));
    }
    int languageIndex = m_language->findData(canonicalLanguage);
    m_language->setCurrentIndex(languageIndex >= 0 ? languageIndex : 0);

    m_intervalLabel = new QLabel(this);
    m_themeLabel = new QLabel(this);
    m_languageLabel = new QLabel(this);

    auto* form = new QFormLayout;
    form->addRow(m_intervalLabel, m_interval);
    form->addRow(m_themeLabel, m_theme);
    form->addRow(m_languageLabel, m_language);

    m_note = new QLabel(this);
    m_note->setWordWrap(true);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(m_note);
    layout->addWidget(m_buttons);

    retranslateUi();
}

void SettingsDialog::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange)
        retranslateUi();
    QDialog::changeEvent(event);
}

void SettingsDialog::retranslateUi()
{
    setWindowTitle(cdi_gui::i18n::tr(Key::SettingsTitle));

    m_intervalLabel->setText(cdi_gui::i18n::tr(Key::LabelRefreshInterval));
    m_themeLabel->setText(cdi_gui::i18n::tr(Key::LabelTheme));
    m_languageLabel->setText(cdi_gui::i18n::tr(Key::LabelLanguage));
    m_note->setText(cdi_gui::i18n::tr(Key::SettingsNote));

    const QString selectedTheme = m_theme->currentData().toString();
    m_theme->setItemText(0, cdi_gui::i18n::tr(Key::StyleFusion));
    m_theme->setItemText(1, cdi_gui::i18n::tr(Key::StyleSystem));
    const int themeIndex = m_theme->findData(selectedTheme);
    m_theme->setCurrentIndex(themeIndex >= 0 ? themeIndex : 0);

    const QString selectedLanguage = m_language->currentData().toString();
    const auto& languages = cdi_gui::i18n::languageInfos();
    for (int i = 0; i < static_cast<int>(languages.size()); ++i) {
        m_language->setItemText(i, cdi_gui::i18n::tr(languages[static_cast<std::size_t>(i)].labelKey));
    }
    const int languageIndex = m_language->findData(selectedLanguage);
    m_language->setCurrentIndex(languageIndex >= 0 ? languageIndex : 0);

    if (QPushButton* ok = m_buttons->button(QDialogButtonBox::Ok))
        ok->setText(cdi_gui::i18n::tr(Key::BtnOk));
    if (QPushButton* cancel = m_buttons->button(QDialogButtonBox::Cancel))
        cancel->setText(cdi_gui::i18n::tr(Key::BtnCancel));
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
