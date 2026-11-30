// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QGraphicsPolygonItem>
#include <QPainterPathStroker>
#include <QDataStream>
#include <QPen>
#include <QLineF>
#include <QIODevice>
#include <QtMath>
namespace UBEditableShape {
constexpr int DataKey=0x504446;
constexpr int AspectKey=0x504447;
enum Kind { None, Line, Arc, Rectangle, Ellipse };
inline QPointF point(const QPainterPath& p,int i) {auto e=p.elementAt(i);return QPointF(e.x,e.y);}
inline Kind kind(const QPainterPath& p) {
    const int n=p.elementCount();if(n==2)return Line;
    if(n==4 && p.elementAt(1).isCurveTo())return Arc;
    if(n==5 && p.elementAt(1).isLineTo() && point(p,0)==point(p,4))return Rectangle;
    if(n==13 && p.elementAt(1).isCurveTo() && QLineF(point(p,0),point(p,12)).length()<.001)return Ellipse;
    return None;
}
inline qreal inkArea(const QGraphicsItem* group) {
    qreal area=0;
    for(auto child:group->childItems()) if(auto item=dynamic_cast<QGraphicsPolygonItem*>(child)) {
        const auto p=item->mapToParent(item->polygon());qreal a=0;
        for(int i=0;i<p.size();++i){const auto b=p[(i+1)%p.size()];a+=p[i].x()*b.y()-b.x()*p[i].y();}area+=qAbs(a)/2;
    }
    return area;
}
inline void store(QGraphicsItem* item,const QPainterPath& path,const QPen& pen) {
    if(kind(path)==None)return;
    QByteArray bytes;QDataStream stream(&bytes,QIODevice::WriteOnly);stream.setVersion(QDataStream::Qt_5_15);
    stream<<quint32(1)<<path<<pen<<inkArea(item);item->setData(DataKey,bytes);
}
inline bool read(QGraphicsItem* item,QPainterPath& path,QPen& pen) {
    if(!item || item->data(DataKey).toByteArray().isEmpty())return false;
    QDataStream stream(item->data(DataKey).toByteArray());stream.setVersion(QDataStream::Qt_5_15);quint32 version=0;qreal area=0;stream>>version>>path>>pen>>area;
    // Partial erasure invalidates editing until undo restores the original ink.
    return stream.status()==QDataStream::Ok && version==1 && kind(path)!=None && area>0 && qAbs(inkArea(item)-area)<qMax(.02,area*.0001);
}
inline QVector<QPointF> handles(const QPainterPath& p,qreal scale) {
    switch(kind(p)) {
    case Line:return {point(p,0),point(p,1)};
    case Arc:return {point(p,0),point(p,3),p.pointAtPercent(.5)};
    case Rectangle:{QVector<QPointF> r;for(int i=0;i<4;++i)r<<point(p,i);for(int i=0;i<4;++i)r<<(point(p,i)+point(p,(i+1)%4))/2;return r;}
    case Ellipse:{QVector<QPointF> r{point(p,0),point(p,3),point(p,6),point(p,9)};auto c=(r[0]+r[2])/2;for(int i:{0,3}){auto d=r[i]-c;r<<r[i]+d*(28/qMax(.001,QLineF(c,r[i]).length()*scale));}return r;}
    default:return {};
    }
}
inline bool keepAspect(QGraphicsItem* item,const QPainterPath& p) {
    if(item->data(AspectKey).isValid())return item->data(AspectKey).toBool();
    if(kind(p)!=Ellipse)return false;
    const auto h=handles(p,1);auto c=(h[0]+h[2])/2;
    return qAbs(QLineF(c,h[0]).length()-QLineF(c,h[1]).length())<.01;
}
inline QPainterPath dragged(const QPainterPath& p,int handle,QPointF target,qreal scale,bool proportional=false) {
    QPainterPath result;const auto k=kind(p);auto h=handles(p,scale);if(handle<0||handle>=h.size())return p;
    if(k==Line){h[handle]=target;result.moveTo(h[0]);result.lineTo(h[1]);}
    else if(k==Arc){h[handle]=target;result.moveTo(h[0]);result.quadTo(2*h[2]-(h[0]+h[1])/2,h[1]);}
    else if(k==Rectangle){
        auto u=h[1]-h[0],v=h[3]-h[0];qreal w=QLineF(h[0],h[1]).length(),height=QLineF(h[0],h[3]).length();if(w<.001||height<.001)return p;u/=w;v/=height;
        auto d=target-h[0];qreal x=QPointF::dotProduct(d,u),y=QPointF::dotProduct(d,v),l=0,r=w,t=0,b=height,min=2/qMax(.01,scale);
        if(handle==0||handle==3||handle==7)l=qMin(x,r-min);
        if(handle==1||handle==2||handle==5)r=qMax(x,l+min);
        if(handle==0||handle==1||handle==4)t=qMin(y,b-min);
        if(handle==2||handle==3||handle==6)b=qMax(y,t+min);
        result.moveTo(h[0]+l*u+t*v);result.lineTo(h[0]+r*u+t*v);result.lineTo(h[0]+r*u+b*v);result.lineTo(h[0]+l*u+b*v);result.closeSubpath();
    } else if(k==Ellipse){
        auto c=(h[0]+h[2])/2,u=h[0]-c,v=h[1]-c;
        if(handle<4){auto& axis=(handle%2==0)?u:v;const qreal length=QLineF(QPointF(),axis).length();if(length<.001)return p;auto direction=axis/length;const qreal sign=handle<2?1:-1;const qreal next=qMax(2/qMax(.01,scale),sign*QPointF::dotProduct(target-c,direction)); if(proportional){u*=next/length;v*=next/length;}else axis=direction*next;}
        else {auto start=h[handle]-c,end=target-c;if(QLineF(QPointF(),end).length()<1)return p;qreal delta=qRadiansToDegrees(std::atan2(end.y(),end.x())-std::atan2(start.y(),start.x()));const qreal original=qRadiansToDegrees(std::atan2(u.y(),u.x()));const qreal angle=original+delta,cardinal=qRound(angle/90)*90.;if(qAbs(angle-cardinal)<5)delta=cardinal-original;QTransform rotate;rotate.rotate(delta);u=rotate.map(u);v=rotate.map(v);}
        result.addEllipse(QRectF(-1,-1,2,2));result=QTransform(u.x(),u.y(),v.x(),v.y(),c.x(),c.y()).map(result);
    }
    return result;
}
}
