// src/presentation/ThemeManager.h
#pragma once

#include <QColor>
#include <QObject>

namespace NpmMirror::Presentation {

class ThemeManager final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool isDarkMode READ isDarkMode NOTIFY themeChanged)
    Q_PROPERTY(QColor bg READ bg NOTIFY themeChanged)
    Q_PROPERTY(QColor sidebar READ sidebar NOTIFY themeChanged)
    Q_PROPERTY(QColor cardBg READ cardBg NOTIFY themeChanged)
    Q_PROPERTY(QColor cardBorder READ cardBorder NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceMuted READ surfaceMuted NOTIFY themeChanged)
    Q_PROPERTY(QColor inputBg READ inputBg NOTIFY themeChanged)
    Q_PROPERTY(QColor textPrimary READ textPrimary NOTIFY themeChanged)
    Q_PROPERTY(QColor textSecondary READ textSecondary NOTIFY themeChanged)
    Q_PROPERTY(QColor textMuted READ textMuted NOTIFY themeChanged)
    Q_PROPERTY(QColor divider READ divider NOTIFY themeChanged)
    Q_PROPERTY(QColor terminalBg READ terminalBg NOTIFY themeChanged)
    Q_PROPERTY(QColor terminalText READ terminalText NOTIFY themeChanged)
    Q_PROPERTY(QColor accentPrimary READ accentPrimary NOTIFY themeChanged)
    Q_PROPERTY(QColor accentSuccess READ accentSuccess NOTIFY themeChanged)
    Q_PROPERTY(QColor accentWarning READ accentWarning NOTIFY themeChanged)
    Q_PROPERTY(QColor navActive READ navActive NOTIFY themeChanged)

public:
    explicit ThemeManager(QObject* parent = nullptr);

    Q_INVOKABLE void toggleTheme();

    bool isDarkMode() const { return m_isDarkMode; }
    QColor bg() const { return m_isDarkMode ? QColor::fromRgbF(0.06, 0.08, 0.11) : QColor::fromRgbF(0.97, 0.98, 0.99); }
    QColor sidebar() const { return m_isDarkMode ? QColor::fromRgbF(0.08, 0.10, 0.14) : QColor(Qt::white); }
    QColor cardBg() const { return m_isDarkMode ? QColor::fromRgbF(0.10, 0.13, 0.18) : QColor(Qt::white); }
    QColor cardBorder() const { return m_isDarkMode ? QColor::fromRgbF(0.16, 0.20, 0.27, 0.6) : QColor::fromRgbF(0.91, 0.93, 0.95); }
    QColor surfaceMuted() const { return m_isDarkMode ? QColor::fromRgbF(0.13, 0.16, 0.22) : QColor::fromRgbF(0.94, 0.96, 0.98); }
    QColor inputBg() const { return m_isDarkMode ? QColor::fromRgbF(0.08, 0.10, 0.15) : QColor::fromRgbF(0.94, 0.95, 0.97); }
    QColor textPrimary() const { return m_isDarkMode ? QColor::fromRgbF(0.95, 0.96, 0.98) : QColor::fromRgbF(0.09, 0.12, 0.17); }
    QColor textSecondary() const { return m_isDarkMode ? QColor::fromRgbF(0.60, 0.67, 0.77) : QColor::fromRgbF(0.38, 0.45, 0.55); }
    QColor textMuted() const { return m_isDarkMode ? QColor::fromRgbF(0.40, 0.47, 0.56) : QColor::fromRgbF(0.58, 0.64, 0.72); }
    QColor divider() const { return m_isDarkMode ? QColor::fromRgbF(0.14, 0.17, 0.24) : QColor::fromRgbF(0.92, 0.93, 0.96); }
    QColor terminalBg() const { return m_isDarkMode ? QColor::fromRgbF(0.04, 0.05, 0.08) : QColor::fromRgbF(0.08, 0.10, 0.14); }
    QColor terminalText() const { return QColor::fromRgbF(0.35, 0.90, 0.65); }
    QColor accentPrimary() const { return m_isDarkMode ? QColor::fromRgbF(0.30, 0.55, 0.98) : QColor::fromRgbF(0.15, 0.45, 0.92); }
    QColor accentSuccess() const { return m_isDarkMode ? QColor::fromRgbF(0.10, 0.75, 0.50) : QColor::fromRgbF(0.05, 0.65, 0.42); }
    QColor accentWarning() const { return m_isDarkMode ? QColor::fromRgbF(0.96, 0.65, 0.20) : QColor::fromRgbF(0.88, 0.52, 0.12); }
    QColor navActive() const { return m_isDarkMode ? QColor::fromRgbF(0.16, 0.22, 0.32) : QColor::fromRgbF(0.92, 0.95, 0.99); }

signals:
    void themeChanged();

private:
    bool m_isDarkMode = false;
};

} // namespace NpmMirror::Presentation
