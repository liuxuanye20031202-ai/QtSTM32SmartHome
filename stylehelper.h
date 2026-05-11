#ifndef STYLEHELPER_H
#define STYLEHELPER_H

#include <QString>

class QApplication;

class StyleHelper
{
public:
    static void apply(QApplication &app);
    static QString styleSheet();
};

#endif // STYLEHELPER_H
