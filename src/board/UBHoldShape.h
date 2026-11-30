// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QPainterPath>
#include <QTransform>
#include <QVector>
#include <QLineF>
#include <cmath>

namespace UBHoldShape {
// Rotate/scale around the fixed starting point; always transform the original
// fitted path so passing through the start and dragging back out loses no data.
inline QPainterPath moveOpenEndpoint(const QPainterPath& original, const QPointF& endpoint) {
    const QPointF start=original.pointAtPercent(0);
    const QPointF oldChord=original.pointAtPercent(1)-start, newChord=endpoint-start;
    const qreal squared=QPointF::dotProduct(oldChord,oldChord);
    if(squared<1e-12) return original;
    const qreal a=QPointF::dotProduct(oldChord,newChord)/squared;
    const qreal b=(oldChord.x()*newChord.y()-oldChord.y()*newChord.x())/squared;
    QTransform transform(a,b,-b,a,start.x()-a*start.x()+b*start.y(),start.y()-b*start.x()-a*start.y());
    return transform.map(original);
}

inline QPainterPath recognize(const QVector<QPointF>& input, qreal scale, QTransform* frame=nullptr) {
    if(frame) *frame=QTransform();
    QPainterPath result;
    if(input.size()<2 || input.size()>20000) return result;
    QVector<QPointF> points{input.first()};
    qreal length=0;
    for(int i=1;i<input.size();++i) {
        const qreal d=QLineF(input[i-1],input[i]).length(); length+=d;
        const int steps=qMax(1,int(std::ceil(d*scale/3.)));
        if(points.size()+steps>10000) return result;
        for(int j=1;j<=steps;++j) points.append(input[i-1]+(input[i]-input[i-1])*(qreal(j)/steps));
    }
    if(length*scale<35) return result;
    const QPointF chord=points.last()-points.first();
    const qreal distance=std::hypot(chord.x(),chord.y());
    qreal error=0;
    if(distance>0) for(auto p:points) { p-=points.first(); error=qMax(error,qAbs(p.x()*chord.y()-p.y()*chord.x())/distance); }
    QRectF extent; QPainterPath raw; raw.moveTo(points.first());
    for(auto p:points) raw.lineTo(p);
    extent=raw.boundingRect();
    const bool closed=distance<qMax(extent.width(),extent.height())*.45;
    if(!closed) {
        result.moveTo(points.first());
        if(error<qMax(5./scale,distance*.12)) result.lineTo(points.last());
        else {
            // A single quadratic arc: fit its signed height along the endpoint chord.
            // Projected parameters retain geometry regardless of drawing speed.
            const QPointF normal(-chord.y()/distance,chord.x()/distance);
            qreal numerator=0, denominator=0;
            for(auto p:points) {
                const QPointF offset=p-points.first();
                const qreal t=qBound(0.,QPointF::dotProduct(offset,chord)/(distance*distance),1.);
                const qreal weight=2*t*(1-t);
                numerator+=weight*QPointF::dotProduct(offset,normal); denominator+=weight*weight;
            }
            const qreal height=denominator>1e-6 ? numerator/denominator : 0;
            result.quadTo((points.first()+points.last())/2+normal*qBound(-2*length,height,2*length),points.last());
        }
        return result;
    }
    QRectF bounds; QTransform rotation; qreal area=1e100;
    for(int degrees=0;degrees<180;degrees+=2) {
        QTransform candidate; candidate.rotate(degrees);
        qreal left=1e100,top=1e100,right=-1e100,bottom=-1e100;
        for(auto p:points) { p=candidate.map(p); left=qMin(left,p.x());right=qMax(right,p.x());top=qMin(top,p.y());bottom=qMax(bottom,p.y()); }
        QRectF box(QPointF(left,top),QPointF(right,bottom));
        if(box.width()*box.height()<area) {area=box.width()*box.height();bounds=box;rotation=candidate;}
    }
    const qreal small=qMin(bounds.width(),bounds.height()), large=qMax(bounds.width(),bounds.height());
    if(small*scale<16 || length>3.5*(small+large)) return result;
    // Triangle: find the longest side and its most distant corner, then require
    // the entire trace to lie near the three finite edges (not their extensions).
    QVector<QPointF> candidates;
    const auto& source=input.size()<=256 ? input : points;
    const int stride=qMax(1,int(std::ceil(source.size()/256.)));
    for(int i=0;i<source.size();i+=stride) candidates.append(source[i]);
    QPointF a,b,c; qreal longest=0;
    for(int i=0;i<candidates.size();++i) for(int j=i+1;j<candidates.size();++j) {
        const qreal d=QLineF(candidates[i],candidates[j]).length();
        if(d>longest) { longest=d; a=candidates[i]; b=candidates[j]; }
    }
    qreal altitude=0;
    const QPointF ab=b-a;
    for(auto p:candidates) {
        const QPointF ap=p-a;
        const qreal h=qAbs(ab.x()*ap.y()-ab.y()*ap.x())/qMax(.001,longest);
        if(h>altitude) {altitude=h; c=p;}
    }
    auto segmentDistance=[](QPointF p,QPointF start,QPointF end) {
        const QPointF edge=end-start;
        const qreal t=qBound(0.,QPointF::dotProduct(p-start,edge)/qMax(.001,QPointF::dotProduct(edge,edge)),1.);
        return QLineF(p,start+t*edge).length();
    };
    qreal triangleError=0, maxTriangleError=0;
    for(auto p:points) {
        const qreal d=qMin(segmentDistance(p,a,b),qMin(segmentDistance(p,b,c),segmentDistance(p,c,a)));
        triangleError+=d; maxTriangleError=qMax(maxTriangleError,d);
    }
    if(altitude*scale>=16 && triangleError/points.size()<altitude*.055 && maxTriangleError<altitude*.17) {
        result.moveTo(a);result.lineTo(b);result.lineTo(c);result.closeSubpath();return result;
    }
    qreal edgeError=0, radialError=0; bool corners[4]={false,false,false,false};
    const QPointF vertices[]={bounds.topLeft(),bounds.topRight(),bounds.bottomRight(),bounds.bottomLeft()};
    for(auto p:points) {
        p=rotation.map(p);
        edgeError+=qMin(qMin(p.x()-bounds.left(),bounds.right()-p.x()),qMin(p.y()-bounds.top(),bounds.bottom()-p.y()))/small;
        for(int i=0;i<4;++i) if(QLineF(p,vertices[i]).length()<small*.14) corners[i]=true;
        p-=bounds.center(); radialError+=qAbs(std::hypot(p.x()*2/bounds.width(),p.y()*2/bounds.height())-1);
    }
    if(edgeError/points.size()<.065 && corners[0]&&corners[1]&&corners[2]&&corners[3]) {
        // All recognized rectangles align with the page, even when drawn tilted.
        result.addRect(extent); return result;
    }
    else if(radialError/points.size()<.15) {
        if(large/small<1.12) { const qreal radius=(small+large)/4; result.addEllipse(rotation.inverted().map(bounds.center()),radius,radius); return result; }
        else result.addEllipse(bounds);
    }
    if(frame) *frame=rotation;
    return rotation.inverted().map(result);
}
}
