#pragma once
#include <QRect>
#include <QSizeF>

namespace Geometry {
enum Edge { None = 0, Left = 1, Right = 2, Top = 4, Bottom = 8 };
int hit(QPoint local, QSize size, int band);
QSizeF sizeForManualWindow(QSize media, QSize reference);
QRect place(QSizeF pixels, double dpr, QRect work, QPoint center, double fraction, bool original);
QRect resize(QRect proposed, QRect initial, int edge, double aspect, QSize limit, int minimum);
}
