// src/presentation/ThemeManager.cpp
#include "presentation/ThemeManager.h"

namespace NpmMirror::Presentation {

ThemeManager::ThemeManager(QObject* parent) : QObject(parent) {}

void ThemeManager::toggleTheme()
{
    m_isDarkMode = !m_isDarkMode;
    emit themeChanged();
}

} // namespace NpmMirror::Presentation
