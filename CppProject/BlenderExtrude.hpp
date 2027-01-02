#pragma once

#include <QByteArray>
#include <QHash>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QVector2D>
#include <QVector3D>
#include <algorithm>
#include <cmath>

namespace CppProject
{
// Pixels of the head skin that stand out as boxes. The head part of a skin is
// 32 by 16 pixels, once for the head and once for the hat layer next to it. A
// pixel is numbered layer*512+row*32+column. Projects store them as text with
// "number:depth" or "number:depth:part" for every pixel, the depth in skin
// pixels, and "b<part>:angle:from" for the parts that bend, such as a lock of hair
struct BlenderExtrude
{
    static constexpr int layerSize=512, count=2*layerSize, maxPart=99;
    static constexpr float maxDepth=16, unit=1.6f; // Editor pixels per skin pixel
    using V=QVector3D;

    // from is the edge that stays on the head: top, bottom, left or right as
    // the skin shows it. The angle is reached at the opposite end
    struct Bend { float angle=0; int from=0; };
    struct State {
        QMap<int,float> depths;
        QMap<int,int> parts; // Part of a pixel, for those that have one
        QMap<int,Bend> bends;

        float depth(int pixel) const { return pixel<0 ? 0.f : depths.value(pixel,0); }

        void set(int pixel, float depth)
        {
            if (pixel<0 || pixel>=count) return;
            if (depth>0) depths.insert(pixel,qMin(depth,maxDepth));
            else {
                depths.remove(pixel);
                assign(pixel,0);
            }
        }

        // Put an extruded pixel into a part, or take it out with 0
        void assign(int pixel, int part)
        {
            const int old=parts.value(pixel,0);
            if (part>0 && part<=maxPart && depths.contains(pixel)) {
                parts.insert(pixel,part);
                if (!bends.contains(part)) bends.insert(part,Bend());
            } else parts.remove(pixel);
            if (old && old!=parts.value(pixel,0) && parts.key(old,-1)<0) bends.remove(old);
        }
    };

    static State parse(const QString& text)
    {
        State state;
        const auto items=text.split(',',Qt::SkipEmptyParts);
        for (const QString& item : items) {
            const auto fields=item.split(':');
            if (item.startsWith('b')) continue;
            bool first=false, second=false;
            const int pixel=fields[0].toInt(&first);
            const float depth=fields.size()>1 ? fields[1].toFloat(&second) : 0;
            if (!first || !second || pixel<0 || !(depth>0)) continue;
            state.set(pixel,depth);
            if (fields.size()>2) state.assign(pixel,fields[2].toInt());
        }
        for (const QString& item : items) {
            const auto fields=item.split(':');
            const int part=item.startsWith('b') ? fields[0].mid(1).toInt() : 0;
            if (fields.size()<3 || !state.bends.contains(part)) continue;
            const float angle=fields[1].toFloat();
            state.bends[part]=Bend{std::isfinite(angle) ? qBound(-180.f,angle,180.f) : 0.f,qBound(0,fields[2].toInt(),3)};
        }
        return state;
    }

    static QString write(const State& state)
    {
        QStringList items;
        auto number=[](float value) { return QString::number(double(value),'g',5); };
        for (auto it=state.depths.begin(); it!=state.depths.end(); ++it) {
            const int part=state.parts.value(it.key(),0);
            items.append(QString::number(it.key())+":"+number(it.value())+(part ? ":"+QString::number(part) : QString()));
        }
        for (auto it=state.bends.begin(); it!=state.bends.end(); ++it)
            items.append("b"+QString::number(it.key())+":"+number(it.value().angle)+":"+QString::number(it.value().from));
        return items.join(',');
    }

    // The same text is read for every square that the panel shows
    static const State& known(const QString& text)
    {
        static QString last;
        static State state;
        if (text!=last) {
            last=text;
            state=parse(text);
        }
        return state;
    }

    // Text with one pixel changed, a depth of 0 makes it flat again
    static QString changed(const QString& text, int pixel, float depth)
    {
        State state=parse(text);
        state.set(pixel,depth);
        return write(state);
    }

    // Text with the same depth for everything that stands out on a layer
    static QString changedAll(const QString& text, int layer, float depth)
    {
        State state=parse(text);
        for (int pixel : state.depths.keys())
            if (pixel/layerSize==layer) state.set(pixel,depth);
        return write(state);
    }

    // Text with a pixel moved to a part, which also extrudes a flat one
    static QString assigned(const QString& text, int pixel, int part, float depth)
    {
        State state=parse(text);
        if (part>0 && state.depth(pixel)<=0) state.set(pixel,depth);
        state.assign(pixel,part);
        return write(state);
    }

    // Text with the angle (0) or fixed edge (1) of a part changed.
    // Anything else dissolves the part, its pixels stay extruded
    static QString bent(const QString& text, int part, int what, float value)
    {
        State state=parse(text);
        if (!state.bends.contains(part)) return text;
        Bend& bend=state.bends[part];
        if (what==0) bend.angle=qBound(-180.f,value,180.f);
        else if (what==1) bend.from=qBound(0,int(value),3);
        else for (int pixel : state.parts.keys(part)) state.assign(pixel,0);
        return write(state);
    }

    struct Corner { V position, normal; float u, v; int source; };
    struct Pixel {
        bool valid=false;
        V corner[4], normal; // Around the edge, at rest
        V right, down;       // To the next square as the skin shows it
        int column[4], row[4]; // Places of the corners on this side of the head, 0 to 8
        QVector2D uv[4];
        int source[4]={-1,-1,-1,-1};
        int triangles[2]={-1,-1}; // First corners of the triangles in the mesh
        int neighbour[4]={-1,-1,-1,-1}; // Pixel across every edge, on the same side of the head
        int around[4]={-1,-1,-1,-1};    // Pixel across an edge of the head
        float turn=1; // Side that the triangles of the mesh face
    };
    QVector<Pixel> pixels; // Empty for rigs without these meshes
    V parked;              // From the head to the copy above it
    struct Seam { int side=-1, edge=0; bool flip=false; };
    Seam seams[8][4];      // Where the left, right, top and bottom edge of a side meet another one

    // Collect the squares of a mesh by the skin pixel they show
    static QHash<int,Pixel> squares(const QVector<Corner>& corners)
    {
        QHash<int,Pixel> found;
        QHash<int,QVector<Corner>> parts;
        for (int i=0; i+2<corners.size(); i+=3) {
            const float u=(corners[i].u+corners[i+1].u+corners[i+2].u)/3, v=(corners[i].v+corners[i+1].v+corners[i+2].v)/3;
            const int column=int(std::floor(u*64)), row=int(std::floor(v*64));
            if (column<0 || column>=64 || row<0 || row>=16) continue;
            for (int k=0; k<3; ++k) parts[column/32*layerSize+row*32+column%32].append(corners[i+k]);
        }
        for (auto it=parts.begin(); it!=parts.end(); ++it) {
            const auto& list=it.value();
            if (list.size()!=6) continue;
            Pixel pixel;
            const V normal=V::crossProduct(list[1].position-list[0].position,list[2].position-list[0].position).normalized();
            pixel.normal=list[0].normal.normalized();
            pixel.triangles[0]=list[0].source;
            pixel.triangles[1]=list[3].source;
            pixel.turn=V::dotProduct(normal,pixel.normal)<0 ? -1.f : 1.f;
            QVector<Corner> ring;
            for (const Corner& c : list) {
                bool known=false;
                for (const Corner& other : ring) known=known || (other.position-c.position).lengthSquared()<1e-6f;
                if (!known) ring.append(c);
            }
            if (ring.size()!=4) continue;
            V middle;
            QVector2D center;
            for (const Corner& c : ring) { middle+=c.position/4; center+=QVector2D(c.u,c.v)/4; }
            const V across=(ring[0].position-middle).normalized(), up=V::crossProduct(pixel.normal,across)*pixel.turn;
            std::sort(ring.begin(),ring.end(),[&](const Corner& a, const Corner& b) {
                auto angle=[&](const Corner& c) {
                    const V way=c.position-middle;
                    const double turn=std::atan2(V::dotProduct(way,up),V::dotProduct(way,across));
                    return turn<-.01 ? turn+6.283185307179586 : turn;
                };
                return angle(a)<angle(b);
            });
            const int number=it.key()%layerSize, column=number%32, row=number/32;
            for (int k=0; k<4; ++k) {
                pixel.corner[k]=ring[k].position;
                pixel.uv[k]=QVector2D(ring[k].u,ring[k].v);
                pixel.source[k]=ring[k].source;
                const QVector2D way=(QVector2D(ring[k].u,ring[k].v)+QVector2D(ring[(k+1)%4].u,ring[(k+1)%4].v))/2-center;
                const int x=column+(std::abs(way.x())>std::abs(way.y()) ? (way.x()>0 ? 1 : -1) : 0);
                const int y=row+(std::abs(way.x())>std::abs(way.y()) ? 0 : (way.y()>0 ? 1 : -1));
                if (x>=0 && y>=0 && x/8==column/8 && y/8==row/8) pixel.neighbour[k]=it.key()-number+y*32+x;
                pixel.column[k]=column%8+(ring[k].u>center.x());
                pixel.row[k]=row%8+(ring[k].v>center.y());
            }
            for (int k=0; k<4; ++k) {
                const int next=(k+1)%4;
                const V way=pixel.corner[next]-pixel.corner[k];
                if (pixel.column[next]>pixel.column[k]) pixel.right=way;
                if (pixel.row[next]>pixel.row[k]) pixel.down=way;
            }
            pixel.valid=true;
            found.insert(it.key(),pixel);
        }
        return found;
    }

    // copies are the meshes parked above the head, hat is the hat layer on it
    void load(const QVector<Corner>& headCopy, const QVector<Corner>& hatCopy, const QVector<Corner>& hat)
    {
        const auto flat=squares(headCopy), outer=squares(hatCopy), worn=squares(hat);
        if (flat.size()!=384 || outer.size()!=384 || worn.size()!=384) return;
        auto box=[](const QHash<int,Pixel>& list, V& low, V& high) {
            low=V(1e9f,1e9f,1e9f);
            high=-low;
            for (const Pixel& pixel : list)
                for (const V& p : pixel.corner)
                    for (int k=0; k<3; ++k) { low[k]=qMin(low[k],p[k]); high[k]=qMax(high[k],p[k]); }
        };
        V flatLow, flatHigh, outerLow, outerHigh, low, high;
        box(flat,flatLow,flatHigh);
        box(outer,outerLow,outerHigh);
        box(worn,low,high);
        const V center=(low+high)/2;
        parked=(outerLow+outerHigh)/2-center;
        pixels.resize(count);
        // The head itself is rounded and has holes, the hat around it has the same squares
        const float smaller=(flatHigh.z()-flatLow.z())/qMax(.001f,outerHigh.z()-outerLow.z());
        for (auto it=worn.begin(); it!=worn.end(); ++it) {
            pixels[it.key()]=it.value();
            const int inner=it.key()-layerSize;
            if (inner<0 || !flat.contains(inner)) continue;
            Pixel pixel=it.value();
            const Pixel& shown=flat[inner];
            pixel.right*=smaller;
            pixel.down*=smaller;
            for (int k=0; k<4; ++k) {
                pixel.corner[k]=center+(pixel.corner[k]-center)*smaller;
                pixel.uv[k].setX(pixel.uv[k].x()-.5f);
                if (pixel.neighbour[k]>=0) pixel.neighbour[k]-=layerSize;
            }
            pixel.valid=shown.valid;
            pixels[inner]=pixel;
        }
        // Squares of different sides meet where they share both corners
        for (int layer=0; layer<2; ++layer) {
            QMap<QPair<int,int>,QPair<int,int>> open;
            QVector<V> places;
            auto place=[&](const V& p) {
                for (int i=0; i<places.size(); ++i) if ((places[i]-p).lengthSquared()<1e-4f) return i;
                places.append(p);
                return places.size()-1;
            };
            for (int number=layer*layerSize; number<(layer+1)*layerSize; ++number)
                for (int k=0; k<4 && pixels[number].valid; ++k) {
                    if (pixels[number].neighbour[k]>=0) continue;
                    const int a=place(pixels[number].corner[k]), b=place(pixels[number].corner[(k+1)%4]);
                    const auto key=qMakePair(qMin(a,b),qMax(a,b));
                    if (!open.contains(key)) { open.insert(key,qMakePair(number,k)); continue; }
                    const auto other=open.take(key);
                    pixels[number].around[k]=other.first;
                    pixels[other.first].around[other.second]=number;
                }
        }
        for (int side=0; side<8; ++side)
            for (int edge=0; edge<4; ++edge) {
                const int number=numberAt(1,side,edge,0);
                const Pixel& pixel=pixels[number];
                for (int k=0; k<4; ++k) {
                    const int other=pixel.around[k], next=(k+1)%4;
                    if (other<0 || edgeOf(pixel,k)!=edge) continue;
                    const Pixel& second=pixels[other];
                    for (int i=0; i<4; ++i) {
                        if (second.around[i]!=number) continue;
                        // The end that both edges count from
                        const int start=(edge<2 ? pixel.row[k] : pixel.column[k])==0 ? k : next;
                        const int same=cornerAt(other,pixel.corner[start]), found=edgeOf(second,i);
                        seams[side][edge]=Seam{sideOf(other),found,(found<2 ? second.row[same] : second.column[same])!=0};
                    }
                }
            }
    }

    // Sides are numbered by their place in the skin, 4 in a row
    static int sideOf(int number) { return number%layerSize/256*4+number%32/8; }
    static int numberAt(int layer, int side, int x, int y, bool) { return layer*layerSize+(side/4*8+y)*32+side%4*8+x; }

    // Pixel along the left, right, top or bottom edge of a side
    static int numberAt(int layer, int side, int edge, int place)
    {
        return edge<2 ? numberAt(layer,side,edge*7,place,true) : numberAt(layer,side,place,(edge-2)*7,true);
    }

    static int edgeOf(const Pixel& pixel, int k)
    {
        const int next=(k+1)%4;
        if (pixel.column[k]==pixel.column[next]) return pixel.column[k]==0 ? 0 : 1;
        return pixel.row[k]==0 ? 2 : 3;
    }

    int cornerAt(int number, const V& place) const
    {
        for (int k=0; k<4; ++k) if ((pixels[number].corner[k]-place).lengthSquared()<1e-4f) return k;
        return -1;
    }

    // How a layer bends, on a grid with a few places per pixel. Every place
    // moves by shift and stands out along tilt. Pixels next to each other, also
    // around the edges of the head, read the same places and so stay connected
    struct Sheets {
        static constexpr int fine=4, last=8*fine;
        struct Point { V shift, tilt; bool used=false; };
        QVector<Point> sides[8]; // Empty where nothing bends
        QVector<bool> loose;     // Pixels that leave the head

        bool bent() const { return !loose.isEmpty(); }
        const Point* point(int side, int i, int j) const
        {
            return sides[side].isEmpty() || i<0 || j<0 || i>last || j>last ? nullptr : &sides[side][j*(last+1)+i];
        }
    };

    Sheets sheets(int layer, const State& state) const
    {
        using Point=Sheets::Point;
        constexpr int fine=Sheets::fine, last=Sheets::last;
        Sheets result;
        bool any=false;
        for (auto it=state.parts.begin(); it!=state.parts.end(); ++it)
            any=any || (it.key()/layerSize==layer && state.bends.value(it.value()).angle!=0);
        if (!any || pixels.isEmpty()) return result;

        // First and last place of every part along its bend. The sides around
        // the head share their rows, so that a fringe can go around a corner
        struct Reach { int low=99, high=-1; };
        QHash<int,Reach> reaches;
        auto key=[](int part, int from, int side) { return part*16+(from<2 && side>=4 ? 8 : side); };
        for (auto it=state.parts.begin(); it!=state.parts.end(); ++it) {
            const int number=it.key(), from=state.bends.value(it.value()).from;
            if (number/layerSize!=layer) continue;
            const int place=from<2 ? number%layerSize/32%8 : number%8;
            Reach& reach=reaches[key(it.value(),from,sideOf(number))];
            reach.low=qMin(reach.low,place);
            reach.high=qMax(reach.high,place+1);
        }
        struct Way { bool valid=false, still=true; V normal, step; float size=0, angle=0, length=1; int start=0, sign=1; bool upright=true; };
        QVector<Way> ways(layerSize);
        for (int i=0; i<layerSize; ++i) {
            const int number=layer*layerSize+i;
            Way& way=ways[i];
            if (!pixels[number].valid || state.depth(number)<=0) continue;
            way.valid=true;
            way.normal=pixels[number].normal;
            const int part=state.parts.value(number,0);
            const Bend bend=state.bends.value(part);
            if (!part || bend.angle==0) continue;
            const Reach reach=reaches.value(key(part,bend.from,sideOf(number)));
            way.still=false;
            way.upright=bend.from<2;
            way.sign=bend.from%2==0 ? 1 : -1;
            way.step=(way.upright ? pixels[number].down : pixels[number].right)*way.sign;
            way.size=way.step.length();
            way.step/=way.size;
            way.start=way.sign>0 ? reach.low : reach.high;
            way.length=reach.high-reach.low;
            way.angle=bend.angle*.0174532925f;
        }
        // Roll the part up along a circle that touches the head at the fixed edge
        auto rolled=[](const Way& way, float x, float y) {
            Point point{V(),way.normal,true};
            if (way.still) return point;
            const float distance=qBound(0.f,((way.upright ? y : x)-way.start)*way.sign,way.length);
            const float turn=way.angle*distance/way.length, radius=way.length/way.angle;
            point.shift=(way.step*(radius*std::sin(turn)-distance)+way.normal*(radius*(1-std::cos(turn))))*way.size;
            point.tilt=way.normal*std::cos(turn)-way.step*std::sin(turn);
            return point;
        };
        auto ease=[](float t) { return t*t*(3-2*t); };
        auto wayAt=[&](int side, int x, int y)->const Way* {
            if (x<0 || y<0 || x>7 || y>7) return nullptr;
            const Way& way=ways[numberAt(0,side,x,y,true)];
            return way.valid ? &way : nullptr;
        };
        // Pixels hand over to each other between their centers
        auto inside=[&](int side, int i, int j) {
            const float x=float(i)/fine, y=float(j)/fine;
            const int column=int(std::floor(x-.5f)), row=int(std::floor(y-.5f));
            const float across=ease(x-.5f-column), along=ease(y-.5f-row);
            Point point;
            float total=0;
            for (int k=0; k<4; ++k) {
                const Way* way=wayAt(side,column+k%2,row+k/2);
                const float weight=(k%2 ? across : 1-across)*(k/2 ? along : 1-along);
                if (!way || weight<=0) continue;
                const Point one=rolled(*way,x,y);
                point.shift+=one.shift*weight;
                point.tilt+=one.tilt*weight;
                total+=weight;
            }
            if (total<=0) return point;
            point.used=true;
            point.shift/=total;
            point.tilt/=total;
            return point;
        };
        // The same along an edge of the head. Where pixels are missing it goes
        // on to the next one, or back to rest at the corner of the head
        auto border=[&](int side, int edge, int place) {
            const int i=edge<2 ? edge*last : place, j=edge<2 ? place : (edge-2)*last;
            const float x=float(i)/fine, y=float(j)/fine, at=float(place)/fine;
            const Way* before=nullptr;
            const Way* after=nullptr;
            float from=0, to=8;
            for (int k=0; k<8; ++k) {
                const Way* way=edge<2 ? wayAt(side,edge*7,k) : wayAt(side,k,(edge-2)*7);
                if (!way) continue;
                if (k<=at && at<=k+1) return inside(side,i,j);
                if (k+1<at) { before=way; from=k+1; }
                else if (!after) { after=way; to=k; }
            }
            const V rest=pixels[numberAt(layer,side,0,0,true)].normal;
            const Point a=before ? rolled(*before,x,y) : Point{V(),rest,true}, b=after ? rolled(*after,x,y) : Point{V(),rest,true};
            const float t=ease((at-from)/(to-from));
            return Point{a.shift*(1-t)+b.shift*t,a.tilt*(1-t)+b.tilt*t,true};
        };
        QVector<Point> borders[8][4];
        int group[8];
        for (int side=0; side<8; ++side) {
            group[side]=side;
            if (!pixels[numberAt(layer,side,0,0,true)].valid) continue;
            for (int edge=0; edge<4; ++edge)
                for (int place=0; place<=last; ++place) borders[side][edge].append(border(side,edge,place));
        }
        // Sides that share extruded pixels along an edge move together
        for (int side=0; side<8; ++side)
            for (int edge=0; edge<4; ++edge) {
                const Seam& seam=seams[side][edge];
                if (seam.side<0) continue;
                bool shared=false;
                for (int k=0; k<8; ++k)
                    shared=shared || (ways[numberAt(0,side,edge,k)].valid && ways[numberAt(0,seam.side,seam.edge,seam.flip ? 7-k : k)].valid);
                const int old=group[side];
                for (int k=0; shared && k<8; ++k) if (group[k]==old) group[k]=group[seam.side];
            }
        bool moving[8]={};
        for (int i=0; i<layerSize; ++i) if (ways[i].valid && !ways[i].still) moving[group[sideOf(i)]]=true;
        for (int side=0; side<8; ++side) {
            if (!moving[group[side]] || borders[side][0].isEmpty()) continue;
            auto& grid=result.sides[side];
            grid.resize((last+1)*(last+1));
            for (int j=0; j<=last; ++j)
                for (int i=0; i<=last; ++i) grid[j*(last+1)+i]=inside(side,i,j);
            const Pixel& pixel=pixels[numberAt(layer,side,0,0,true)];
            for (int edge=0; edge<4; ++edge) {
                // Follow the other side of an edge, less and less further away
                const Seam& seam=seams[side][edge];
                if (seam.side<0 || group[seam.side]!=group[side]) continue;
                const V line=(edge<2 ? pixel.down : pixel.right).normalized();
                for (int place=0; place<=last; ++place) {
                    const V own=borders[side][edge][place].shift;
                    V pull=borders[seam.side][seam.edge][seam.flip ? last-place : place].shift;
                    pull-=line*(V::dotProduct(own+pull,line)*.5f*alone(group,side,edge,place));
                    if (pull.lengthSquared()<1e-10f) continue;
                    for (int away=0; away<3*fine; ++away) {
                        const int i=edge==0 ? away : edge==1 ? last-away : place, j=edge==2 ? away : edge==3 ? last-away : place;
                        const float fade=1-float(away)/(3*fine);
                        grid[j*(last+1)+i].shift+=pull*(fade*fade);
                    }
                }
            }
        }
        result.loose.fill(false,layerSize);
        for (int i=0; i<layerSize; ++i) {
            const int side=sideOf(i);
            if (!ways[i].valid || result.sides[side].isEmpty()) continue;
            for (int k=0; k<(fine+1)*(fine+1); ++k) {
                const Point* point=result.point(side,i%8*fine+k%(fine+1),i/32%8*fine+k/(fine+1));
                if (point->shift.lengthSquared()>1e-6f || (point->tilt-ways[i].normal).lengthSquared()>1e-6f) result.loose[i]=true;
            }
        }
        return result;
    }

    // Two sides that bend alike both get shorter along their common edge, which
    // counts once. At the corners of the head a third side has to agree
    float alone(const int (&group)[8], int side, int edge, int place) const
    {
        const float at=float(place)/Sheets::fine;
        const int first=seams[side][edge<2 ? 2 : 0].side, second=seams[side][edge<2 ? 3 : 1].side;
        float amount=1;
        if (first>=0 && group[first]==group[side]) amount=qMin(amount,at);
        if (second>=0 && group[second]==group[side]) amount=qMin(amount,8-at);
        return amount;
    }

    // Draw the boxes of a layer, and with flats the other pixels as well. move
    // gives the movement of a corner by body settings, add receives triangles.
    // Neighbours share one surface, also around the edges of the head
    template <typename Move, typename Add> void build(int layer, const State& state, bool flats, Move&& move, Add&& add) const
    {
        if (pixels.isEmpty()) return;
        constexpr int fine=Sheets::fine;
        const Sheets sheet=sheets(layer,state);
        auto deep=[&](int number) { return state.depth(number)*unit; };
        auto isLoose=[&](int number) { return sheet.bent() && sheet.loose[number%layerSize]; };
        // A place on a pixel, across and down in steps of the grid
        struct Spot { int i, j; };
        auto spot=[&](int number, int k) { return Spot{pixels[number].column[k]*fine,pixels[number].row[k]*fine}; };
        auto between=[](const Spot& a, const Spot& b, int step, int steps) { return Spot{a.i+(b.i-a.i)*step/steps,a.j+(b.j-a.j)*step/steps}; };
        // Mix something known at the corners of a pixel
        auto mixed=[&](int number, const Spot& s, auto&& value) {
            const Pixel& pixel=pixels[number];
            const float x=float(s.i)/fine-number%8, y=float(s.j)/fine-number%layerSize/32%8;
            auto sum=value(0)*0.f;
            for (int k=0; k<4; ++k)
                sum+=value(k)*((pixel.column[k]>number%8 ? x : 1-x)*(pixel.row[k]>number%layerSize/32%8 ? y : 1-y));
            return sum;
        };
        auto uvAt=[&](int number, const Spot& s) { return mixed(number,s,[&](int k) { return pixels[number].uv[k]; }); };
        auto tiltAt=[&](int number, const Spot& s) {
            const auto* point=isLoose(number) ? sheet.point(sideOf(number),s.i,s.j) : nullptr;
            return point ? point->tilt : pixels[number].normal;
        };
        auto at=[&](int number, const Spot& s, float height) {
            const Pixel& pixel=pixels[number];
            V place=mixed(number,s,[&](int k) { return pixel.corner[k]+move(pixel.source[k]); })+(flats ? parked : V());
            if (const auto* point=isLoose(number) ? sheet.point(sideOf(number),s.i,s.j) : nullptr) place+=point->shift;
            return place+tiltAt(number,s)*height;
        };
        // Direction of the bent surface across (1,0) or down (0,1)
        auto slope=[&](int number, const Spot& s, int di, int dj, float height) {
            const int side=sideOf(number);
            const auto* a=sheet.point(side,s.i-di,s.j-dj);
            const auto* b=sheet.point(side,s.i+di,s.j+dj);
            const auto* middle=sheet.point(side,s.i,s.j);
            if (!a || !a->used) a=middle;
            if (!b || !b->used) b=middle;
            const V flat=di ? pixels[number].right : pixels[number].down;
            const int steps=(a!=middle)+(b!=middle);
            return flat*(float(steps)/fine)+b->shift-a->shift+(b->tilt-a->tilt)*height;
        };
        float turn=1;
        auto face=[&](const V (&p)[4], const V (&normal)[4], const V& outside, const QVector2D (&uv)[4]) {
            const bool against=V::dotProduct(V::crossProduct(p[2]-p[0],p[3]-p[1]),outside)<0;
            for (int k : {0,1,2,0,2,3}) {
                const int i=against!=(turn<0) ? 3-k : k;
                add(p[i],V::dotProduct(normal[i],outside)<0 ? -normal[i] : normal[i],uv[i]);
            }
        };
        auto plain=[&](const V& a, const V& b, const V& c, const V& d, const V& outside, const QVector2D& ua, const QVector2D& ub, const QVector2D& uc, const QVector2D& ud) {
            const V normal=V::crossProduct(c-a,d-b).normalized();
            face({a,b,c,d},{normal,normal,normal,normal},outside,{ua,ub,uc,ud});
        };
        // Pixel around the edge of the head that grows together with this one
        auto joined=[&](int number, int k) {
            const int other=pixels[number].around[k];
            return other<0 || deep(number)<=0 || deep(other)<=0 ? -1 : other;
        };
        for (int number=layer*layerSize; number<(layer+1)*layerSize; ++number) {
            const Pixel& pixel=pixels[number];
            const float depth=deep(number);
            if (!pixel.valid || (depth<=0 && !flats)) continue;
            turn=pixel.turn;
            const bool loose=isLoose(number);
            const int steps=loose ? fine : 1, size=fine/steps;
            const auto& uv=pixel.uv;
            auto surface=[&](float height, bool back) {
                const Spot start=between(spot(number,0),spot(number,2),1,2);
                const int left=start.i-fine/2, top=start.j-fine/2;
                for (int cell=0; cell<steps*steps; ++cell) {
                    V p[4], normal[4], outside;
                    QVector2D shown[4];
                    for (int k=0; k<4; ++k) {
                        const Spot s{left+(cell%steps+(k==1 || k==2))*size,top+(cell/steps+(k>1))*size};
                        p[k]=at(number,s,height);
                        normal[k]=loose ? V::crossProduct(slope(number,s,1,0,height),slope(number,s,0,1,height)).normalized() : pixel.normal;
                        shown[k]=uvAt(number,s);
                        outside+=tiltAt(number,s);
                    }
                    face(p,normal,back ? -outside : outside,shown);
                }
            };
            surface(depth,false);
            if (depth<=0) continue;
            // Pixels that leave the head can be seen from behind
            if (loose) surface(0,true);
            for (int k=0; k<4; ++k) {
                const int next=(k+1)%4, oppositeCorner=(k+2)%4, last=(k+3)%4;
                const int other=joined(number,k);
                const Spot a=spot(number,k), b=spot(number,next);
                if (other<0) {
                    const float held=deep(pixel.neighbour[k]);
                    if (held>=depth) continue;
                    // Start a little inside the head, so that no light comes through below
                    const float foot=held>0 ? held : loose ? 0.f : -.25f;
                    const V outside=at(number,a,0)+at(number,b,0)-at(number,spot(number,oppositeCorner),0)-at(number,spot(number,last),0);
                    for (int step=0; step<steps; ++step) {
                        const Spot s[2]={between(a,b,step,steps),between(a,b,step+1,steps)};
                        const float t[2]={float(step)/steps,float(step+1)/steps};
                        const V p[4]={at(number,s[0],foot),at(number,s[1],foot),at(number,s[1],depth),at(number,s[0],depth)};
                        V normal[4];
                        for (int i=0; i<4; ++i) {
                            const Spot& here=s[i==1 || i==2];
                            normal[i]=loose ? V::crossProduct(slope(number,here,a.i!=b.i,a.j!=b.j,i<2 ? foot : depth),tiltAt(number,here)).normalized()
                                            : V::crossProduct(p[2]-p[0],p[3]-p[1]).normalized();
                        }
                        const QVector2D shown[4]={uv[k]*(1-t[0])+uv[next]*t[0],uv[k]*(1-t[1])+uv[next]*t[1],
                                                  uv[last]*(1-t[1])+uv[oppositeCorner]*t[1],uv[last]*(1-t[0])+uv[oppositeCorner]*t[0]};
                        face(p,normal,outside,shown);
                    }
                    continue;
                }
                if (other<number) continue;
                // Fill the corner between two sides of the head
                const Pixel& second=pixels[other];
                const int others[2]={cornerAt(other,pixel.corner[k]),cornerAt(other,pixel.corner[next])};
                const int pieces=loose || isLoose(other) ? fine : 1;
                const V line=(pixel.corner[next]-pixel.corner[k]).normalized();
                // Edge of each pixel that goes on from the ends of the shared
                // one, and the pixel that both may meet there
                const int mine[2]={last,next};
                int theirs[2], thirds[2];
                for (int end=0; end<2; ++end) {
                    theirs[end]=others[end]==(others[1-end]+1)%4 ? others[end] : (others[end]+3)%4;
                    const int third=joined(number,mine[end]);
                    thirds[end]=third>=0 && joined(other,theirs[end])==third ? third : -1;
                }
                struct Post { V foot, one, two, both; };
                auto post=[&](int step) {
                    const Spot here=between(a,b,step,pieces), there=between(spot(other,others[0]),spot(other,others[1]),step,pieces);
                    const V foot=at(number,here,0), one=tiltAt(number,here)*depth, two=tiltAt(other,there)*deep(other);
                    // Count what both sides lean along the edge once, except
                    // where a third side joins
                    const float t=float(step)/pieces, amount=qMin(thirds[0]>=0 ? t : 1.f,thirds[1]>=0 ? 1-t : 1.f);
                    return Post{foot,foot+one,foot+two,foot+one+two-line*(V::dotProduct(one+two,line)*.5f*amount)};
                };
                auto across=[&](int corner) {
                    // Corner of the other pixel on the far side of the shared edge
                    for (int step : {1,3}) if ((others[corner]+step)%4!=others[1-corner]) return (others[corner]+step)%4;
                    return others[corner];
                };
                const Post ends[2]={post(0),post(pieces)};
                for (int step=0; step<pieces; ++step) {
                    const Post from=post(step), to=post(step+1);
                    const float t[2]={float(step)/pieces,float(step+1)/pieces};
                    auto shade=[&](const QVector2D& start, const QVector2D& end, int i) { return start*(1-t[i])+end*t[i]; };
                    plain(from.one,to.one,to.both,from.both,from.one-from.foot,shade(uv[k],uv[next],0),shade(uv[k],uv[next],1),shade(uv[last],uv[oppositeCorner],1),shade(uv[last],uv[oppositeCorner],0));
                    const QVector2D nearUV[2]={second.uv[others[0]],second.uv[others[1]]}, away[2]={second.uv[across(0)],second.uv[across(1)]};
                    plain(from.two,to.two,to.both,from.both,from.two-from.foot,shade(nearUV[0],nearUV[1],0),shade(nearUV[0],nearUV[1],1),shade(away[0],away[1],1),shade(away[0],away[1],0));
                }
                for (int end=0; end<2; ++end) {
                    const int third=thirds[end];
                    const Post& p=ends[end];
                    if (third>=0) {
                        // Three sides meet, close the corner once
                        if (third<other) continue;
                        const V three=tiltAt(third,spot(third,cornerAt(third,pixel.corner[end ? next : k])))*deep(third);
                        const QVector2D c=(uv[0]+uv[2])/2, d=(second.uv[0]+second.uv[2])/2, e=(pixels[third].uv[0]+pixels[third].uv[2])/2;
                        plain(p.one+three,p.both+three,p.both,p.one,p.one-p.foot,c,c,c,c);
                        plain(p.two+three,p.both+three,p.both,p.two,p.two-p.foot,d,d,d,d);
                        plain(p.foot+three,p.one+three,p.both+three,p.two+three,three,e,e,e,e);
                        continue;
                    }
                    const int beside=pixel.neighbour[mine[end]], beyond=second.neighbour[theirs[end]];
                    bool goesOn=false;
                    for (int i=0; i<4 && beside>=0 && beyond>=0; ++i)
                        goesOn=goesOn || (pixels[beside].around[i]==beyond && joined(beside,i)==beyond && deep(beside)>=depth && deep(beyond)>=deep(other));
                    const QVector2D& shown=uv[end ? next : k];
                    if (!goesOn) plain(p.foot,p.one,p.both,p.two,end ? line : -line,shown,shown,shown,shown);
                }
            }
        }
    }
};
}
