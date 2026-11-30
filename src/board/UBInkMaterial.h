// SPDX-License-Identifier: GPL-3.0-only
#ifndef UB_INK_MATERIAL_H
#define UB_INK_MATERIAL_H
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QLineF>
#include <cmath>

namespace UBInkMaterial {
struct FountainOptions {
    qreal tipPercent = 100.; // Relative to the original start/end taper.
    qreal sensitivity = 1.;
    bool smoothing = false;
};
// Conservative, bounded spatial smoothing. Endpoints, sharp corners and pressure stay intact.
inline QList<QPair<QPointF,qreal>> lightSmooth(const QList<QPair<QPointF,qreal>>& input, qreal width)
{
    auto result=input;
    for(int i=1;i+1<input.size();++i){
        const QPointF a=input[i].first-input[i-1].first,b=input[i+1].first-input[i].first;
        const qreal la=std::hypot(a.x(),a.y()),lb=std::hypot(b.x(),b.y());
        if(la<.01 || lb<.01 || QPointF::dotProduct(a,b)/(la*lb)<.5)continue;
        const QPointF target=(input[i-1].first*lb+input[i+1].first*la)/(la+lb);
        QPointF delta=(target-input[i].first)*.25;
        const qreal length=std::hypot(delta.x(),delta.y()),limit=qMin(width*.15,qMin(la,lb)*.15);
        if(length>limit && length>0)delta*=limit/length;
        result[i].first+=delta;
    }
    return result;
}
// Geometry, not a raster texture: the same contour is used by preview, erase and export.
inline QPainterPath fountain(const QList<QPair<QPointF,qreal>>& input,const QPen& pen,bool finished, const FountainOptions& options = FountainOptions())
{
    QPainterPath outline;
    if(input.isEmpty())return outline;
    const qreal width=qMax(.05,pen.widthF());
    QList<QPointF> points;QList<qreal> pressures,distances;
    points.append(input.first().first);pressures.append(qBound(0.,input.first().second,1.));distances.append(0);
    const auto filtered=options.smoothing?lightSmooth(input,width):input;
    const auto& samples=filtered;
    const qreal exponent=1.5/qBound(.5,options.sensitivity,2.);
    const qreal tipScale=qBound(.25,options.tipPercent/100.,2.);
    // Distance-based interpolation makes sparse tablet packets and fast mouse strokes taper too.
    for(int i=1;i<samples.size();++i){
        const auto a=samples[i-1].first,b=samples[i].first;
        const qreal length=QLineF(a,b).length();if(length<.001)continue;
        const int count=qBound(1,int(std::ceil(length/qMax(.5,width*.5))),2048);
        for(int j=1;j<=count;++j){
            const qreal t=qreal(j)/count;
            points.append(a+(b-a)*t);
            const qreal target=qBound(0.,samples[i-1].second+(samples[i].second-samples[i-1].second)*t,1.);
            const qreal blend=1.-std::exp(-length/count/qMax(.5,width));
            pressures.append(pressures.last()+(target-pressures.last())*blend);
            distances.append(distances.last()+length/count);
        }
    }
    const qreal total=distances.last();
    if(points.size()==1 || total<width*.1){
        const qreal r=width*(.16+.84*std::pow(pressures.first(),exponent))*.5;
        outline.addEllipse(points.first(),r,r);return outline;
    }
    const qreal taper=qMin(total*.35,width*4.);
    QList<qreal> radii;
    for(int i=0;i<points.size();++i){
        qreal envelope=.20+.80*qMin(1.,distances[i]/qMax(.001,taper));
        if(finished)envelope=qMin(envelope,.14+.86*qMin(1.,(total-distances[i])/qMax(.001,taper)));
        if(tipScale!=1.)envelope=qBound(0.,envelope+(tipScale-1.)*.20*(1.-envelope),1.);
        radii.append(width*.5*(.16+.84*std::pow(pressures[i],exponent))*envelope);
    }
    // A swept disk union, with all contours wound in the same direction.
    // A single left/right ribbon folds over itself at reversals and can cancel its ink.
    outline.setFillRule(Qt::WindingFill);
    for(int i=0;i<points.size();++i){
        outline.addEllipse(points[i],radii[i],radii[i]);
        if(i==0)continue;
        auto d=points[i]-points[i-1];const qreal length=std::hypot(d.x(),d.y());
        if(length<.001)continue;
        const QPointF n(-d.y()/length,d.x()/length);
        outline.moveTo(points[i-1]+n*radii[i-1]);
        outline.lineTo(points[i-1]-n*radii[i-1]);
        outline.lineTo(points[i]-n*radii[i]);
        outline.lineTo(points[i]+n*radii[i]);outline.closeSubpath();
    }
    // Resolve overlaps before serializing polygons; preview can render the winding path directly.
    if(finished)outline=outline.simplified();
    if(pen.style()!=Qt::SolidLine){
        QPainterPath center(points.first());for(int i=1;i<points.size();++i)center.lineTo(points[i]);
        QPainterPathStroker stroker(pen);outline=outline.intersected(stroker.createStroke(center));
    }
    return outline;
}

inline void laser(QPainter* painter,const QPainterPath& path,qreal unit)
{
    // Soft halo, saturated beam and luminous core. No scene item, blur surface or saved ink.
    painter->save();painter->setBrush(Qt::NoBrush);
    const qreal widths[]={16,12,8,4.5,1.6};
    const QColor colors[]={QColor(255,35,65,15),QColor(255,35,65,30),QColor(255,25,50,65),QColor(255,35,60,240),QColor(255,225,225,255)};
    for(int i=0;i<5;++i){painter->setPen(QPen(colors[i],widths[i]*unit,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));painter->drawPath(path);}
    painter->restore();
}
}
#endif
