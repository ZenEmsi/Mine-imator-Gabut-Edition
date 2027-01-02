#pragma once

#include <QHash>
#include <QPair>
#include <QPointF>
#include <QSet>
#include <QVector>
#include <cmath>

namespace CppProject
{
// Lines of a rig control. Neighbouring lines share their ends, which are only
// projected once
struct BlenderWire
{
    struct Point { double x, y, z; };
    struct Line { int from, to; };
    QVector<Point> points;
    QVector<Line> lines;
    int size=-1; // Numbers it was made from, six per line

    void load(const QVector<double>& numbers)
    {
        points.clear();
        lines.clear();
        size=numbers.size();
        QHash<QPair<QPair<double,double>,double>,int> known;
        QSet<QPair<int,int>> drawn;
        auto point=[&](int i) {
            const Point p{numbers[i],numbers[i+1],numbers[i+2]};
            const auto key=qMakePair(qMakePair(p.x,p.y),p.z);
            auto it=known.constFind(key);
            if (it==known.constEnd()) {
                it=known.insert(key,points.size());
                points.append(p);
            }
            return it.value();
        };
        for (int i=0; i+5<numbers.size(); i+=6) {
            const int from=point(i), to=point(i+3);
            const auto key=qMakePair(qMin(from,to),qMax(from,to));
            if (drawn.contains(key)) continue;
            drawn.insert(key);
            lines.append(Line{from,to});
        }
    }

    // Call line(x1, y1, x2, y2) for everything in front of the camera. m goes
    // from the wire to clip space, its translation is in the last four numbers
    template <typename T> void project(const double* m, double width, double height, T&& line) const
    {
        struct Spot { double x, y; bool ahead; };
        static thread_local QVector<Spot> spots;
        spots.resize(points.size());
        for (int i=0; i<points.size(); ++i) {
            const Point& p=points[i];
            const double w=m[3]*p.x+m[7]*p.y+m[11]*p.z+m[15];
            Spot& spot=spots[i];
            spot.ahead=w>0;
            if (!spot.ahead) continue;
            spot.x=((m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12])/w+1)/2*width;
            spot.y=(1-(m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13])/w)/2*height;
        }
        for (const Line& l : lines) {
            const Spot &a=spots[l.from], &b=spots[l.to];
            if (a.ahead && b.ahead) line(a.x,a.y,b.x,b.y);
        }
    }

    // Distance of a place on the screen to the closest line, or the given limit
    double distance(const double* m, double width, double height, double x, double y, double limit) const
    {
        double best=limit*limit;
        project(m,width,height,[&](double x1, double y1, double x2, double y2) {
            const double dx=x2-x1, dy=y2-y1, length=dx*dx+dy*dy;
            const double t=length>0 ? qBound(0.,((x-x1)*dx+(y-y1)*dy)/length,1.) : 0;
            const double ox=x1+t*dx-x, oy=y1+t*dy-y;
            best=qMin(best,ox*ox+oy*oy);
        });
        return std::sqrt(best);
    }

    // Call quad(corners) with the four corners of every line that covers the
    // screen, two pixels wide and one pixel longer at its start
    template <typename T> void quads(const double* m, double width, double height, T&& quad) const
    {
        bool empty=true;
        project(m,width,height,[&](double fx, double fy, double tx, double ty) {
            if (qMax(fx,tx)<-4 || qMax(fy,ty)<-4 || qMin(fx,tx)>width+4 || qMin(fy,ty)>height+4) return;
            const double x1=std::trunc(fx), y1=std::trunc(fy), x2=std::trunc(tx), y2=std::trunc(ty);
            double dx=x2-x1, dy=y2-y1;
            const double length=std::sqrt(dx*dx+dy*dy);
            // Lines inside one pixel are covered by their neighbours, but a far control keeps a dot
            if (length==0 && !empty) return;
            empty=false;
            dx=length>0 ? dx/length : 1;
            dy=length>0 ? dy/length : 0;
            const double ax=x1-dx, ay=y1-dy, bx=x1+dx*std::trunc(length+2), by=y1+dy*std::trunc(length+2);
            const QPointF corners[4]={{ax+dy,ay-dx},{bx+dy,by-dx},{ax-dy,ay+dx},{bx-dy,by+dx}};
            quad(corners);
        });
    }
};
}
