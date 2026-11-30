// Frozen preview.7 contour for default compatibility tests only.
namespace LegacyFountainReference {
inline QPainterPath fountain(const QList<QPair<QPointF,qreal>>& input,const QPen& pen,bool finished)
{
    QPainterPath outline;
    if(input.isEmpty())return outline;
    const qreal width=qMax(.05,pen.widthF());
    QList<QPointF> points;QList<qreal> pressures,distances;
    points.append(input.first().first);pressures.append(qBound(0.,input.first().second,1.));distances.append(0);
    // Distance-based interpolation makes sparse tablet packets and fast mouse strokes taper too.
    for(int i=1;i<input.size();++i){
        const auto a=input[i-1].first,b=input[i].first;
        const qreal length=QLineF(a,b).length();if(length<.001)continue;
        const int count=qBound(1,int(std::ceil(length/qMax(.5,width*.5))),2048);
        for(int j=1;j<=count;++j){
            const qreal t=qreal(j)/count;
            points.append(a+(b-a)*t);
            const qreal target=qBound(0.,input[i-1].second+(input[i].second-input[i-1].second)*t,1.);
            const qreal blend=1.-std::exp(-length/count/qMax(.5,width));
            pressures.append(pressures.last()+(target-pressures.last())*blend);
            distances.append(distances.last()+length/count);
        }
    }
    const qreal total=distances.last();
    if(points.size()==1 || total<width*.1){
        const qreal r=width*(.16+.84*std::pow(pressures.first(),1.5))*.5;
        outline.addEllipse(points.first(),r,r);return outline;
    }
    const qreal taper=qMin(total*.35,width*4.);
    QList<qreal> radii;
    for(int i=0;i<points.size();++i){
        qreal envelope=.20+.80*qMin(1.,distances[i]/qMax(.001,taper));
        if(finished)envelope=qMin(envelope,.14+.86*qMin(1.,(total-distances[i])/qMax(.001,taper)));
        radii.append(width*.5*(.16+.84*std::pow(pressures[i],1.5))*envelope);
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

}
