#pragma once

#include <QDialog>
#include <QString>

class QComboBox;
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

private:
    QSpinBox* m_interval = nullptr;
    QComboBox* m_theme = nullptr;
    QComboBox* m_language = nullptr;
};
