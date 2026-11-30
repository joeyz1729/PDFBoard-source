// SPDX-License-Identifier: GPL-3.0-only
#ifndef UBPAPERSTYLE_H
#define UBPAPERSTYLE_H
#include <QPainter>
namespace UBPaperStyle {
inline QColor color(int tone) {
    return QColor(tone == 1 ? "#faf9f5" : tone == 2 ? "#f0eee6" : "#ffffff");
}
// Geometry is anchored to the full sheet, never the repaint rectangle.
// Physical spacing: 8 mm ruled, 5 mm grid; all widths are PDF points.
inline void paint(QPainter* p, const QRectF& page, int pattern, int tone) {
    p->save(); p->setClipRect(page, Qt::IntersectClip);
    p->fillRect(page, color(tone));
    if (pattern == 0) { p->restore(); return; }
    const qreal mm = page.width() / (page.width() > page.height() ? 297. : 210.);
    QRectF body = page.adjusted(15*mm, 22*mm, -15*mm, -15*mm);
    const qreal step = (pattern == 1 ? 8 : 5)*mm;
    const int rows = int(body.height()/step), cols = int(body.width()/step);
    const qreal right = pattern == 2 ? body.left()+cols*step : body.right();
    const qreal bottom = body.top()+rows*step;
    p->setRenderHint(QPainter::Antialiasing, true);
    for (int i=0; i<=rows; ++i) {
        const bool major = pattern == 2 && i%5 == 0;
        p->setPen(QPen(QColor(major ? "#bbb6a8" : "#d5d0c4"), major ? .55 : .35));
        p->drawLine(QPointF(body.left(),body.top()+i*step),QPointF(right,body.top()+i*step));
    }
    if (pattern == 2) for (int i=0; i<=cols; ++i) {
        const bool major=i%5==0;
        p->setPen(QPen(QColor(major ? "#bbb6a8" : "#d5d0c4"), major ? .55 : .35));
        p->drawLine(QPointF(body.left()+i*step,body.top()),QPointF(body.left()+i*step,bottom));
    }
    if (pattern == 1) {
        p->setPen(QPen(QColor("#d9ab97"), .55));
        p->drawLine(QPointF(body.left()+8*mm,body.top()),QPointF(body.left()+8*mm,bottom));
    }
    p->restore();
}
}
#endif
