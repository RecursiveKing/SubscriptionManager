#pragma once

#include <QString>
#include <QIcon>

enum class Theme {
    Light,
    Dark
};

class ThemeManager {
public:
    static Theme loadTheme();
    static void saveTheme(Theme theme);
    static void applyTheme(Theme theme);
    static Theme currentTheme();
    static QIcon createAppIcon();

private:
    static QString lightStyleSheet();
    static QString darkStyleSheet();

    static Theme s_currentTheme;
};