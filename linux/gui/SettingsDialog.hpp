#pragma once

#include <QDialog>
#include <QEvent>
#include <QString>

class QComboBox;
class QDialogButtonBox;
class QLabel;
class QSpinBox;

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(int intervalSeconds,
                            const QString& theme,
                            const QString& language,
                            QWidget* parent = nullptr);

    int intervalSeconds() const;
    QString theme() const;
    QString language() const;

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslateUi();

    QSpinBox* m_interval = nullptr;
    QComboBox* m_theme = nullptr;
    QComboBox* m_language = nullptr;
    QLabel* m_intervalLabel = nullptr;
    QLabel* m_themeLabel = nullptr;
    QLabel* m_languageLabel = nullptr;
    QLabel* m_note = nullptr;
    QDialogButtonBox* m_buttons = nullptr;
};
