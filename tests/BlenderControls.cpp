#include "../CppProject/BlenderSkin.hpp"
#include "../CppProject/BlenderWire.hpp"
#include "../CppProject/IceEyePalette.hpp"
#include <QTransform>
#include <QPolygonF>
#include <cstdio>

// A finger joint curls from a controller that sits at rest, and its tip follows
static bool constraintTest()
{
    using Rig = CppProject::BlenderControls;
    using V = Rig::V;
    QVector<Rig::Mat> bind(3);
    QJsonObject map{{"source",0},{"source_rotation",false},{"rotation",true},{"extrapolate",false},
        {"influence",1.},{"axes",QJsonArray{1,1,1}},
        {"source_min",QJsonArray{0,0,0}},{"source_max",QJsonArray{0,1,0}},
        {"target_min",QJsonArray{0,0,-1.5707963}},{"target_max",QJsonArray{0,0,0}}};
    Rig rig;
    rig.load(QJsonObject{{"parents",QJsonArray{-1,-1,1}},
        {"constraints",QJsonArray{QJsonObject{{"bone",1},{"maps",QJsonArray{map}}}}}},bind);
    QVector<Rig::Mat> pose(3);
    rig.evaluate(pose,Rig::Mat());
    if ((pose[2].map(V(1,0,0))-V(0,-1,0)).length()>.001f) return false;
    // Moving the controller by one Blender unit straightens the joint again
    pose.fill(Rig::Mat());
    pose[0].translate(0,16,0);
    rig.evaluate(pose,Rig::Mat());
    return (pose[2].map(V(1,0,0))-V(1,0,0)).length()<.001f;
}

// Settings show parts of the mesh, fade recorded shapes in and keep bones without a track in place
static bool settingsTest()
{
    using Skin = CppProject::BlenderSkin;
    QByteArray bytes("MIR2");
    QDataStream out(&bytes,QIODevice::Append);
    out.setByteOrder(QDataStream::LittleEndian);
    out.setFloatingPointPrecision(QDataStream::SinglePrecision);
    out << quint32(3);
    for (int bone=0; bone<3; ++bone)
        for (int i=0; i<16; ++i) out << float(i%5==0);
    // Three triangles of one material on the bone without a track
    for (int i=0; i<9; ++i) {
        out << float(i%3==1) << float(i%3==2) << float(i/3) << 0.f << 0.f << 1.f << 0.f << 0.f;
        out << quint32(0) << quint32(1) << quint32(2) << 1.f;
    }
    auto property=[](const char* key, double high, double step) {
        return QJsonObject{{"key",key},{"name",key},{"low",0},{"high",high},{"initial",0},{"step",step},{"choices",QJsonArray{"A","B","C"}}};
    };
    auto shift=[](double x) { return QJsonArray{x,0,0,0,0}; };
    const QJsonObject grid{{"control",1},{"parent",-1},{"head",0},{"x",QJsonArray{-1,1}},{"y",QJsonArray{-1,1}},
        {"shapes",QJsonArray{shift(0),shift(2),shift(0),shift(2)}},{"corners",QJsonArray{0}},{"slots",QJsonArray{0}},
        {"uv_only",true},{"gain",QJsonArray{QJsonArray{1,0,1},QJsonArray{0,1,0}}}};
    const QJsonObject profile{{"inner",1},{"parents",QJsonArray{-1,-1,0}},{"expressions",QJsonArray{grid}},
        {"properties",QJsonArray{property("kind",2,1),property("amount",1,.01),property("lines",7,1)}},
        {"parts",QJsonArray{QJsonArray{3,6,QJsonArray{QJsonArray{0,0,2},QJsonArray{1,2,0}}},QJsonArray{6,9,QJsonArray{QJsonValue(QJsonArray{2,1,2})}}}},
        {"handles_when",QJsonArray{QJsonObject{{"bone",1},{"when",QJsonArray{QJsonValue(QJsonArray{0,0,1})}}}}}};
    const auto metadata=QJsonDocument(QJsonObject{{"controls",profile}}).toJson();
    Skin skin;
    // Two bones and three settings have tracks
    if (Skin::check(bytes,metadata)!=5 || !skin.load(bytes,metadata) || skin.tracked()!=2) { std::printf("Failed at line %d\n",__LINE__); return false; }
    QVector<Skin::Mat> pose(3);
    pose[0].translate(5,0,0);
    pose[1].translate(1,1,0);
    skin.update(pose,Skin::Mat());
    const auto& group=skin.groups[0];
    if (group.indices.size()!=3 || group.vertices.size()!=3 || std::abs(group.vertices[0].position.x()-5)>.001f || !skin.controls.shown(1)) { std::printf("Failed at line %d\n",__LINE__); return false; }
    // The second triangle needs the right kind and some amount of it, the third a bit
    skin.setProperty(2,1);
    skin.update(pose,Skin::Mat());
    if (group.indices.size()!=3 || skin.controls.shown(1)) { std::printf("Failed at line %d\n",__LINE__); return false; }
    skin.setProperty(3,.5);
    skin.setProperty(4,4);
    if (skin.update(pose,Skin::Mat()).isEmpty() || group.indices.size()!=9) { std::printf("Failed at line %d\n",__LINE__); return false; }
    // Half of the amount moves the first corner half way, but not for another kind
    skin.setProperty(2,0);
    skin.update(pose,Skin::Mat());
    std::printf("Settings: final indices %d, first vertex x %.4f\n",int(group.indices.size()),group.vertices[0].position.x());
    return group.indices.size()==6 && std::abs(group.vertices[0].position.x()-6)<.001f && skin.update(pose,Skin::Mat()).isEmpty();
}

// Corners share vertices, and a pose only rebuilds the materials it changes
static bool skinTest()
{
    using Skin = CppProject::BlenderSkin;
    using V = Skin::V;
    QByteArray bytes("MIR2");
    QDataStream out(&bytes,QIODevice::Append);
    out.setByteOrder(QDataStream::LittleEndian);
    out.setFloatingPointPrecision(QDataStream::SinglePrecision);
    out << quint32(2);
    for (int bone=0; bone<2; ++bone)
        for (int i=0; i<16; ++i) out << float(i%5==0);
    // A quad on bone 0, then one lash triangle of style 1 and 2 on bone 1
    const float corners[12][2]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1},{0,0},{2,0},{0,2},{0,0},{3,0},{0,3}};
    for (int i=0; i<12; ++i) {
        out << corners[i][0] << corners[i][1] << 0.f << 0.f << 0.f << 1.f << corners[i][0] << corners[i][1];
        out << quint32(i<6 ? 1 : 2) << quint32(1) << quint32(i<6 ? 0 : 1) << 1.f;
    }
    // A separate unweighted material needs one initial upload
    for (int i=0; i<3; ++i) {
        out << corners[i][0] << corners[i][1] << 0.f << 0.f << 0.f << 1.f << corners[i][0] << corners[i][1];
        out << quint32(3) << quint32(0);
    }
    const QByteArray metadata=QJsonDocument(QJsonObject{{"controls",QJsonObject{{"styles",QJsonObject{
        {"lashes",QJsonObject{{"control",1},{"parent",0},{"default",1},
            {"ranges",QJsonArray{QJsonArray{6,9,1},QJsonArray{9,12,2}}}}}}}}}}).toJson();
    // Compressed data and the plain data of earlier projects both load
    if (Skin::check(bytes)!=2 || Skin::check(bytes.left(90)) || Skin::unpack(Skin::pack(bytes))!=bytes ||
        Skin::unpack(QString::fromLatin1(bytes.toBase64()))!=bytes) return false;
    Skin skin;
    if (!skin.load(bytes,metadata) || skin.groups.size()!=3) return false;
    if (skin.groups[0].vertices.size()!=4 || skin.groups[0].triangles.size()!=2) return false;
    QVector<Skin::Mat> pose(2);
    Skin::Mat world;
    if (skin.update(pose,world)!=QVector<int>{0,1,2} || skin.groups[0].indices.size()!=6) return false;
    if (skin.groups[1].indices.size()!=3 || skin.groups[2].indices.size()!=3) return false;
    world.translate(500,20,3);
    if (!skin.update(pose,world).isEmpty()) return false;
    pose[0].rotate(90,1,0,0);
    if (skin.update(pose,world)!=QVector<int>{0}) return false;
    const auto& corner=skin.groups[0].vertices[int(skin.groups[0].indices[2])];
    if ((corner.position-V(1,0,1)).length()>.0001f || (corner.normal-V(0,-1,0)).length()>.0001f) return false;
    // Depth 3 picks the second lash style, whose triangle replaces the first
    pose.fill(Skin::Mat());
    pose[1].translate(0,0,3);
    if (skin.update(pose,world).size()!=2 || skin.groups[1].indices.size()!=3) return false;
    return (skin.groups[1].vertices[int(skin.groups[1].indices[1])].position-V(3,0,3)).length()<.0001f;
}

// A custom property drives only X. Manual edits to Y must survive evaluation.
static bool locationTest()
{
    CppProject::BlenderGraph graph;
    const auto data=QJsonDocument::fromJson(R"json({
        "bones":[{"parent":-1,"length":1,"location":[{"d":0},0,0]}],
        "properties":[{"name":"Lift","bone":-1,"min":0,"max":1,"value":0.75}],
        "drivers":[{"expression":["*",["var",0],0.5],"variables":[{"kind":"property","property":0}]}],
        "order":[["driver",0],["bone",0]]
    })json").object();
    if (!graph.load(data)) return false;
    graph.basis[0].m[13]=2;
    graph.evaluate();
    if (std::abs(graph.pose[0].at().x-.375)>.0001) return false;
    graph.propertyValues[0]=.5;
    graph.evaluate();
    return std::abs(graph.pose[0].at().x-.25)<.0001 && graph.pose[0].at().y==2;
}

// The eyelid slider, mesh UVs and its handles must respect each blink independently.
static bool eyelidTest()
{
    using Rig = CppProject::BlenderControls;
    Rig::MorphGrid grid;
    QJsonArray shapes, path;
    for (int i=0; i<8; ++i) {
        const int y=i==3 ? 2 : 0;
        shapes.append(QJsonArray{0,y,0,y,0, 0,y,0,y,0});
        path.append(0); path.append(y); path.append(0);
    }
    QVector<Rig::Mat> pose(6);
    grid.loadMorph(QJsonObject{{"control",0},{"head",1},{"x",QJsonArray{0,1}},{"y",QJsonArray{0,1}},
        {"shapes",shapes},{"slots",QJsonArray{0,1}},{"corners",QJsonArray{0,1}},{"sides",QJsonArray{0,1}},
        {"blinks",QJsonArray{QJsonArray{2,1},QJsonArray{3,1}}},
        {"handles",QJsonArray{QJsonObject{{"bone",4},{"side",0},{"path",path}},
                              QJsonObject{{"bone",5},{"side",1},{"path",path}}}}},pose);
    pose[0].translate(1,1,0);
    auto check=[&](float left,float right) {
        grid.weighMorph(pose);
        QHash<int,Rig::V> moved;
        grid.addHandles(moved);
        for (int i=0; i<2; ++i) {
            const float expected=i ? right : left;
            if (std::abs(grid.morphOffset(i).y()-expected)>.001f ||
                std::abs(grid.morphUv(i).x()-expected)>.001f ||
                std::abs(moved.value(i+4).y()-expected)>.001f) return false;
        }
        return true;
    };
    if (!check(2,2)) return false;
    pose[2].translate(0,-3.2f,0);
    pose[3].translate(0,-1.6f,0);
    if (!check(0,1)) return false;
    pose[2].setToIdentity();
    pose[3].translate(0,-1.6f,0);
    return check(2,0);
}

// Batched control lines cover the same pixels as drawing them one by one
static bool wireTest()
{
    using CppProject::BlenderWire;
    // A closed polygon, with one line stored twice and one behind the camera
    QVector<double> numbers;
    auto corner=[](int i) { return QPointF(std::cos(i*.7)*5,std::sin(i*.7)*4); };
    for (int i=0; i<9; ++i) {
        const QPointF a=corner(i), b=corner((i+1)%9);
        numbers << a.x() << a.y() << i*.5 << b.x() << b.y() << ((i+1)%9)*.5;
    }
    numbers += numbers.mid(0,6);
    numbers << 0 << 0 << 500 << 1 << 1 << 500;
    BlenderWire wire;
    wire.load(numbers);
    if (wire.points.size()!=11 || wire.lines.size()!=10 || wire.size!=numbers.size()) return false;
    // Columns are x, y, z and w of clip space, w falls with z
    const double m[16]={.3,.05,0,0, -.1,.4,0,0, .02,.01,1,-.1, .5,-.3,0,9}, width=800, height=600;
    QVector<QPolygonF> expected, found;
    double nearest=1e9;
    for (int i=0; i<9; ++i) {
        QPointF ends[2];
        for (int k=0; k<2; ++k) {
            const double* p=numbers.constData()+6*i+3*k;
            double clip[4];
            for (int j=0; j<4; ++j) clip[j]=m[j]*p[0]+m[4+j]*p[1]+m[8+j]*p[2]+m[12+j];
            ends[k]=QPointF((clip[0]/clip[3]+1)/2*width,(1-clip[1]/clip[3])/2*height);
        }
        const QPointF way=ends[1]-ends[0], off=QPointF(300,280)-ends[0];
        const double t=qBound(0.,QPointF::dotProduct(off,way)/QPointF::dotProduct(way,way),1.);
        const QPointF gap=off-way*t;
        nearest=qMin(nearest,std::sqrt(QPointF::dotProduct(gap,gap)));
        const double x=std::trunc(ends[0].x()), y=std::trunc(ends[0].y()), dx=std::trunc(ends[1].x())-x, dy=std::trunc(ends[1].y())-y;
        QTransform turn;
        turn.translate(x,y);
        turn.rotate(std::atan2(dy,dx)*57.29577951308232);
        turn.translate(0,-1);
        const double length=std::trunc(std::hypot(dx,dy)+2);
        expected.append(turn.map(QPolygonF({{-1,0},{length,0},{-1,2},{length,2}})));
    }
    wire.quads(m,width,height,[&](const QPointF* c) { found.append(QPolygonF({c[0],c[1],c[2],c[3]})); });
    if (found.size()!=expected.size()) return false;
    for (int i=0; i<found.size(); ++i)
        for (int k=0; k<4; ++k)
            if ((found[i][k]-expected[i][k]).manhattanLength()>.001) return false;
    if (std::abs(wire.distance(m,width,height,300,280,1e6)-nearest)>.0001) return false;
    // A horizontal segment through screen centre, its reverse and a hidden
    // segment that would project onto the pointer if negative w were accepted.
    const double view[16]={1,0,0,0, 0,1,0,0, 0,0,1,-1, 0,0,0,1};
    wire.load({-.5,0,0, .5,0,0, .5,0,0, -.5,0,0, 0,.05,2, 1,.05,2});
    return wire.lines.size()==2 && wire.distance(view,width,height,400,300,12)==0 &&
        wire.distance(view,width,height,400,311,12)==11 &&
        wire.distance(view,width,height,400,315,12)==12 &&
        wire.distance(view,width,height,606,308,12)==10;
}

// Skin pixels of the head become closed boxes of the chosen depth
static bool pixelTest()
{
    using Extrude=CppProject::BlenderExtrude;
    using V=QVector3D;
    QString text=Extrude::changed(Extrude::changed("",264,1),265,2.5f);
    if (text!="264:1,265:2.5" || Extrude::changed(text,264,0)!="265:2.5" || Extrude::changed(text,5000,1)!=text) return false;
    if (Extrude::changedAll(text+",776:3",0,4)!="264:4,265:4,776:3" || Extrude::changedAll(text+",776:3",0,0)!="776:3") return false;
    if (Extrude::parse("a,1:,-4:2,9:-1,7:99").depth(7)!=16 || Extrude::parse("a,1:,-4:2,9:-1,7:99").depths.size()!=1) return false;
    // Parts take flat pixels along and disappear with their last pixel
    QString lock=Extrude::bent(Extrude::assigned(Extrude::assigned(text,265,3,1),297,3,1),3,0,45);
    if (lock!="264:1,265:2.5:3,297:1:3,b3:45:0" || Extrude::write(Extrude::parse(lock))!=lock) return false;
    if (Extrude::bent(lock,3,2,0)!="264:1,265:2.5,297:1" || Extrude::changed(Extrude::changed(lock,265,0),297,0)!="264:1") return false;
    // A cube with the layout of a skin, 8 squares along every edge
    auto cube=[](float half, float z, float column) {
        struct Side { V normal, right, down; int x, y; };
        const Side sides[]={{{0,-1,0},{1,0,0},{0,0,-1},8,8},{{0,1,0},{-1,0,0},{0,0,-1},24,8},{{-1,0,0},{0,-1,0},{0,0,-1},0,8},
                            {{1,0,0},{0,1,0},{0,0,-1},16,8},{{0,0,1},{1,0,0},{0,-1,0},8,0},{{0,0,-1},{1,0,0},{0,1,0},16,0}};
        QVector<Extrude::Corner> list;
        for (const Side& s : sides)
            for (int y=0; y<8; ++y)
                for (int x=0; x<8; ++x)
                    for (int k : {0,1,2,0,2,3}) {
                        const int cx=x+(k==1 || k==2), cy=y+(k>1);
                        list.append({V(0,0,z)+(s.normal+s.right*(cx/4.f-1)+s.down*(cy/4.f-1))*half,s.normal,(column+s.x+cx)/64.f,(s.y+cy)/64.f,-1});
                    }
        return list;
    };
    Extrude head;
    head.load(cube(6.4f,76.8f,0),cube(7.04f,76.8f,32),cube(7.04f,44.8f,32));
    if (head.pixels.size()!=1024 || (head.parked-V(0,0,32)).length()>.001f) return false;
    // Row 1 of the front, two neighbours with different depths
    const auto depths=Extrude::parse("296:1,297:2.5");
    double volume=0;
    V low(99,99,99), high(-99,-99,-99);
    QVector<V> points;
    bool outward=true;
    head.build(0,depths,false,[](int) { return V(); },[&](const V& p, const V& normal, const QVector2D& uv) {
        points.append(p);
        for (int k=0; k<3; ++k) { low[k]=qMin(low[k],p[k]); high[k]=qMax(high[k],p[k]); }
        outward=outward && std::abs(normal.length()-1)<.001f && uv.x()>=8/64.f && uv.x()<=10/64.f && uv.y()>=9/64.f && uv.y()<=10/64.f;
    });
    const float turn=head.pixels[296].turn;
    for (int i=0; i<points.size(); i+=3)
        volume+=turn*V::dotProduct(points[i]-V(0,-6.15f,44.8f),V::crossProduct(points[i+1]-V(0,-6.15f,44.8f),points[i+2]-V(0,-6.15f,44.8f)))/6;
    // Both boxes start a quarter pixel inside and only share the wall between them
    if (!outward || points.size()!=54) return false;
    if (std::abs(volume-1.6*1.6*(1.6*3.5+2*.25))>.01) return false;
    if ((low-V(-6.4f,-10.4f,48)).length()>.001f || (high-V(-3.2f,-6.15f,49.6f)).length()>.001f) return false;
    // Everything extruded makes one closed cube, whatever side a pixel is on
    Extrude::State state;
    for (int i=0; i<512; ++i) if (head.pixels[i].valid) state.set(i,2);
    auto measure=[&](double& size, V& area) {
        QVector<V> p;
        size=0;
        area=V();
        head.build(0,state,false,[](int) { return V(); },[&](const V& at, const V&, const QVector2D&) { p.append(at-V(0,0,44.8f)); });
        for (int i=0; i<p.size(); i+=3) {
            size+=turn*V::dotProduct(p[i],V::crossProduct(p[i+1],p[i+2]))/6;
            area+=V::crossProduct(p[i+1]-p[i],p[i+2]-p[i]);
        }
    };
    double size=0;
    V area;
    measure(size,area);
    if (std::abs(size-std::pow(12.8+2*2*1.6,3))>.5 || area.length()>.01f) return false;
    // A lock of hair keeps hold of the head while it bends like an arc
    for (int row=0; row<5; ++row) state.assign(256+row*32+10,1);
    state.bends[1]=Extrude::Bend{90,0};
    using Sheets=Extrude::Sheets;
    Sheets sheet=head.sheets(0,state);
    const int front=Extrude::sideOf(266), middle=2*Sheets::fine+Sheets::fine/2, tip=5*Sheets::fine;
    const float radius=5*1.6f/1.5707963f;
    if (!sheet.loose[266] || sheet.loose[256+6*32+10] || sheet.loose[24]) return false;
    if (sheet.point(front,middle,0)->shift.length()>.001f || (sheet.point(front,middle,0)->tilt-V(0,-1,0)).length()>.001f) return false;
    // Half of the last place belongs to the pixel below, which stays
    const auto* late=sheet.point(front,middle,tip-Sheets::fine/2);
    const float angle=.9f*1.5707963f;
    if ((late->shift-V(0,-radius*(1-std::cos(angle)),4.5f*1.6f-radius*std::sin(angle))).length()>.001f) return false;
    // Whatever bends, sides of the head stay connected along their edges
    unsigned random=7;
    auto pick=[&](int amount) { random=random*1103515245u+12345u; return int((random>>16)%unsigned(amount)); };
    int compared=0;
    for (int round=0; round<60; ++round) {
        Extrude::State mixed;
        for (int i=0; i<512; ++i) {
            if (!head.pixels[i].valid || (round%2 && pick(3)==0)) continue;
            mixed.set(i,1+pick(3));
            mixed.assign(i,pick(5));
        }
        for (auto& bend : mixed.bends) bend=Extrude::Bend{float(pick(300)-150),pick(4)};
        sheet=head.sheets(0,mixed);
        for (int side=0; side<8; ++side)
            for (int edge=0; edge<4; ++edge) {
                const auto& seam=head.seams[side][edge];
                if (seam.side<0) continue;
                for (int place=0; place<=Sheets::last; ++place) {
                    auto get=[&](int s, int e, int t) { return sheet.point(s,e<2 ? e*Sheets::last : t,e<2 ? t : (e-2)*Sheets::last); };
                    const auto* one=get(side,edge,place);
                    const auto* two=get(seam.side,seam.edge,seam.flip ? Sheets::last-place : place);
                    if (!one || !two) return false;
                    auto covered=[&](int s, int e, int t) {
                        for (int cell : {t/Sheets::fine,(t-1)/Sheets::fine})
                            if (cell<8 && mixed.depth(Extrude::numberAt(0,s,e,cell))>0) return true;
                        return false;
                    };
                    if (!covered(side,edge,place) || !covered(seam.side,seam.edge,seam.flip ? Sheets::last-place : place)) continue;
                    if ((one->shift-two->shift).length()>.002f) return false;
                    ++compared;
                }
            }
        // With the same depth everywhere, every edge of the shell has two sides
        if (round%2==0) {
            for (int i : mixed.depths.keys()) {
                mixed.set(i,1.5f);
                mixed.assign(i,1+pick(4));
            }
            for (auto& bend : mixed.bends) bend=Extrude::Bend{float(pick(40)+10),pick(4)};
            QMap<QByteArray,int> places;
            QMap<QPair<int,int>,int> edges;
            QVector<int> shell;
            head.build(0,mixed,false,[](int) { return V(); },[&](const V& p, const V&, const QVector2D&) {
                const qint64 rounded[3]={qRound64(p.x()*20.),qRound64(p.y()*20.),qRound64(p.z()*20.)};
                const QByteArray place(reinterpret_cast<const char*>(rounded),sizeof(rounded));
                if (!places.contains(place)) places.insert(place,places.size());
                shell.append(places[place]);
            });
            for (int i=0; i<shell.size(); ++i) {
                const int a=shell[i], c=shell[i%3==2 ? i-2 : i+1];
                if (a!=c) ++edges[qMakePair(qMin(a,c),qMax(a,c))];
            }
            int open=0;
            for (int amount : edges) open+=amount%2;
            if (open*1000>edges.size()) return false; // Rounding may split a place
        }
        bool finite=true;
        head.build(0,mixed,false,[](int) { return V(); },[&](const V& p, const V& normal, const QVector2D&) {
            finite=finite && std::isfinite(p.lengthSquared()) && std::isfinite(normal.lengthSquared());
        });
        if (!finite) return false;
    }
    if (compared<1000) return false;
    // The copy above the head shows all pixels
    int corners=0;
    head.build(1,{},true,[](int) { return V(); },[&](const V& p, const V&, const QVector2D&) { corners+=p.z()>60; });
    return corners==384*6;
}

int main()
{
    {
        CppProject::IceEyePalette palette;
        QImage src(4,1,QImage::Format_ARGB32);
        src.setPixel(0,0,qRgb(70,51,130));
        src.setPixel(1,0,qRgb(13,13,13));
        src.setPixel(2,0,qRgba(245,245,245,128));
        src.setPixel(3,0,qRgba(1,2,3,0));
        if (palette.active(false) || palette.active(true)) return 112;
        palette.colors={0x0000ff,0xff0000,0x00ff00,0x00ffff,0xff00ff};
        palette.amounts.fill(255);
        const auto atlas=palette.paint(src,false);
        if (atlas.height()!=2 || atlas.pixel(0,0)!=qRgb(255,0,0) || atlas.pixel(0,1)!=qRgb(0,0,255)
            || atlas.pixel(1,0)!=qRgb(0,255,0) || atlas.pixel(2,1)!=qRgba(255,0,255,128)
            || atlas.pixel(3,1)!=src.pixel(3,0)) return 113;
        src.fill(qRgb(190,190,190));
        if (palette.paint(src,true).pixel(0,0)!=qRgb(190,190,0)) return 114;
        palette.amounts.fill(0);
        if (palette.paint(src,true)!=src) return 115;
        std::puts("PASS independent Ice Cube irises, pupil, glints, alpha, shaded whites and reset");
    }
    if (!pixelTest()) return 57;
    std::puts("PASS extruded skin pixels");
    if (!wireTest()) return 56;
    std::puts("PASS batched control lines and their distance");
    if (!eyelidTest()) return 50;
    std::puts("PASS independent eyelid deformation, UVs and control handles");
    if (!locationTest()) return 48;
    std::puts("PASS Blender property-driven location and manual axes");
    if (!constraintTest()) { std::puts("FAIL constraintTest"); return 40; }
    if (!skinTest()) { std::puts("FAIL skinTest"); return 47; }
    if (!settingsTest()) { std::puts("FAIL settingsTest"); return 48; }
    std::puts("PASS settings that show parts, fade shapes in and hide handles");
    std::puts("PASS shared skin vertices, partial rebuilds, lash styles and compressed data");
    using Rig = CppProject::BlenderControls;
    using V = Rig::V;
    using Mat = Rig::Mat;
    QVector<Mat> bind(12);
    bind[1].translate(-1,0,0);
    bind[2].translate(-2,0,0);
    bind[3].translate(-1,-2,0);
    bind[4].translate(-2,0,0);
    bind[9].translate(-1,0,0);
    bind[10].translate(-2,0,0);
    QJsonObject limb{{"upper",0},{"lower",1},{"target",2},{"pole",3},
                     {"end",4},{"tip",11},{"twist",5},{"base",6},{"root",7},{"ik",true},
                     {"spline",QJsonArray{8,9,10}}};
    // New rigs use a keyable influence. Old rigs below keep their fixed mode.
    {
        Rig keyed;
        auto chain=limb;
        chain["influence"]=0;
        QJsonObject prop{{"key","arm_ik"},{"low",0},{"high",1},{"initial",0},{"step",.01}};
        keyed.load(QJsonObject{{"chains",QJsonArray{chain}},{"properties",QJsonArray{prop}}},bind);
        if (!keyed.shown(0) || keyed.shown(2) || keyed.shown(3)) return 51;
        keyed.setProperty(0,.5);
        if (!keyed.shown(0) || !keyed.shown(2) || !keyed.shown(3)) return 52;
        keyed.setProperty(0,1);
        if (keyed.shown(0) || !keyed.shown(2) || !keyed.shown(3)) return 53;
        QVector<Mat> positions(12);
        positions[2].translate(-1,0,0);
        keyed.evaluate(positions,Mat());
        Mat upper,lower;
        if (!keyed.limbPose(2,0,upper) || !keyed.limbPose(2,1,lower)) return 54;
        const Mat fkLower=upper*bind[1].inverted()*lower*bind[1];
        if ((fkLower.map(V(2,0,0))-V(1,0,0)).length()>.001f) return 55;
        std::puts("PASS keyed IK/FK visibility and hand position after conversion to FK");
    }
    Rig rig;
    rig.load(QJsonObject{{"chains",QJsonArray{limb}}},bind);
    if (rig.limbs.size()!=1) return 1;
    QVector<Mat> pose(12);
    rig.evaluate(pose,Mat());
    for (auto m : pose) if (Rig::changed(m)) return 2;
    pose[2].translate(-1,0,0);
    rig.evaluate(pose,Mat());
    V joint=pose[8].map(V(1,0,0));
    if ((joint-V(.5f,.8660254f,0)).length()>.0001f) return 3;
    if ((pose[9].map(V(2,0,0))-V(1,0,0)).length()>.0001f) return 4;
    pose.fill(Mat());
    pose[3].translate(0,-4,0);
    pose[2].translate(-1,0,0);
    rig.evaluate(pose,Mat());
    if (pose[8].map(V(1,0,0)).y()>-.86f) return 5;
    // Moving only the pole must move the elbow bend plane while the IK target
    // stays fixed. This catches a visible-but-disconnected pole controller.
    pose.fill(Mat());
    pose[2].translate(-1,0,0);
    rig.evaluate(pose,Mat());
    V elbowBefore=pose[8].map(V(1,0,0));
    pose.fill(Mat());
    pose[2].translate(-1,0,0);
    pose[3].translate(0,-4,0);
    rig.evaluate(pose,Mat());
    if ((pose[8].map(V(1,0,0))-elbowBefore).length()<0.1f) return 22;
    // Ice Cube's arm pole is a child of the IK target. Its local offset must
    // rotate with the hand target before selecting the elbow bend plane.
    auto linkedPole=limb;
    linkedPole.insert("pole_parent",2);
    Rig linked;
    linked.load(QJsonObject{{"chains",QJsonArray{linkedPole}}},bind);
    pose.fill(Mat());
    pose[2].translate(1.5f,-2.f,0);
    pose[2].rotate(90,0,0,1);
    pose[3]=pose[2]; // Child timeline already includes the hand rotation.
    linked.evaluate(pose,Mat());
    if ((linked.display.value(3).map(V())-pose[2].map(V(1,2,0))).length()>.001f) return 26;
    if (linked.display.value(1).map(V()).y()>-.5f) return 25;
    pose.fill(Mat());
    pose[2].translate(8,0,0);
    rig.evaluate(pose,Mat());
    if ((pose[9].map(V(2,0,0))-V(2,0,0)).length()>.0001f) return 6;
    auto stretching=limb;
    stretching.insert("stretch",true);
    Rig stretchRig;
    stretchRig.load(QJsonObject{{"chains",QJsonArray{stretching}}},bind);
    pose.fill(Mat());
    pose[2].translate(8,0,0);
    stretchRig.evaluate(pose,Mat());
    if ((pose[11].map(V(2,0,0))-V(10,0,0)).length()>.001f) return 20;
    pose.fill(Mat());
    pose[2].translate(8,0,0);
    rig.stretchModes[2]=true;
    rig.evaluate(pose,Mat());
    if ((pose[11].map(V(2,0,0))-V(10,0,0)).length()>.001f) return 23;
    rig.stretchModes[2]=false;
    pose.fill(Mat());
    pose[2].translate(8,0,0);
    rig.evaluate(pose,Mat());
    if ((pose[11].map(V(2,0,0))-V(2,0,0)).length()>.001f) return 24;
    pose.fill(Mat());
    pose[0].rotate(90,0,0,1);
    pose[1]=pose[0];
    rig.evaluate(pose,Mat());
    if ((pose[9].map(V(2,0,0))-V(0,2,0)).length()>.0001f) return 7;
    rig.modes[2]=2;
    pose.fill(Mat());
    pose[2].translate(-1,0,0);
    rig.evaluate(pose,Mat());
    if ((pose[11].map(V(2,0,0))-V(1,0,0)).length()>.0001f) return 8;
    rig.modes[2]=1;
    pose.fill(Mat());
    pose[2].translate(-1,0,0);
    rig.evaluate(pose,Mat());
    if (Rig::changed(pose[11])) return 9;
    Rig facial;
    bind[6]=Mat();
    bind[7]=Mat();
    bind[7].translate(0,-2,0);
    facial.load(QJsonObject{{"chains",QJsonArray{limb}},{"head",6},{"squish",7},
                            {"face",QJsonArray{5}}},bind);
    pose.fill(Mat());
    pose[7].translate(0,-1,0);
    pose[5].translate(0,.5f,0);
    facial.evaluate(pose,Mat());
    if (std::abs(pose[5].map(V(0,1,0)).y()-.75f)>.0001f) return 10;
    // A foot yaw must also turn the thigh and shin around their long axis.
    Rig leg;
    auto legProfile=limb;
    legProfile.insert("roll",11);
    leg.load(QJsonObject{{"chains",QJsonArray{legProfile}}},bind);
    pose.fill(Mat());
    pose[2].rotate(90,1,0,0);
    pose[3]=pose[11]=pose[2];
    leg.evaluate(pose,Mat());
    for (int i : {8,9,10})
        if ((pose[i].mapVector(V(0,1,0))-V(0,0,1)).length()>.001f) return 14;
    Rig body;
    Mat chest;
    chest.translate(0,6,0);
    chest.rotate(55,0,0,1);
    chest.translate(0,-6,0);
    V end(0,10,0);
    body.bendSpine(Mat(),chest,V(),end);
    if (body.spine.size()!=33 || Rig::changed(body.spine.front())) return 15;
    if ((body.spine.back().map(end)-chest.map(end)).length()>.001f) return 16;
    if (std::abs(body.spine[16].map(end*.5f).x())<.1f) return 17;
    body.bendSpine(Mat(),Mat(),V(),end);
    for (auto m : body.spine) if (Rig::changed(m)) return 18;
    Mat hinge=Rig::bendJoint(Mat(),chest,V(0,6,0),V(0,1,0),0,2);
    if (std::abs(hinge.mapVector(V(1,0,0)).length()-1.f)>.001f) return 19;
    QJsonObject controls;
    int next=12;
    for (const char* key : {"Face Panel","Left Eye","Left Iris","Right Eye","Right Iris",
            "Left Eye Blink","Right Eye Blink","Mouth Control","Mouth","Mouth Upper",
            "Mouth Lower","Mouth Left","Mouth Right","Teeth Upper","Teeth Lower",
            "Teeth Upper M","Teeth Lower M","Tongue Bendy","Tongue Bendy Tail"})
        controls.insert(key,next++);
    Rig panel;
    bind.resize(next);
    panel.load(QJsonObject{{"chains",QJsonArray{limb}},{"head",6},{"drivers",controls}},bind);
    auto bone=[&](const char* name)->Mat& {return pose[controls.value(name).toInt()];};
    Mat parent;
    parent.translate(5,3,4);
    parent.rotate(37,0,0,1);
    pose.fill(parent,next);
    bone("Left Eye Blink").translate(0,-3.2f,0);
    bone("Mouth Control").translate(0,-4.8f,0);
    panel.evaluate(pose,Mat());
    auto y=[&](const char* name){return parent.inverted().map(bone(name).map(V())).y();};
    if (std::abs(y("Left Iris")+.776f)>.001f || std::abs(y("Right Iris"))>.001f) return 11;
    if (std::abs(y("Mouth Lower")+2.4f)>.001f || std::abs(y("Mouth Upper")-.32f)>.001f) return 12;
    if (!(y("Teeth Upper")>y("Tongue Bendy") && y("Tongue Bendy")>y("Teeth Lower"))) return 13;
    Rig mappedPanel;
    QJsonObject mapping{{"bone",controls.value("Left Eye").toInt()},
                        {"source",controls.value("Left Eye Blink").toInt()},
                        {"parent",controls.value("Face Panel").toInt()},
                        {"input_axis",1},{"output_axis",1},{"source_min",0.0},
                        {"source_max",-1.0},{"target_min",0.0},{"target_max",-1.0},
                        {"extrapolate",false}};
    mappedPanel.load(QJsonObject{{"chains",QJsonArray{limb}}, {"head",6}, {"drivers",controls},
                                 {"facial_mappings",QJsonArray{mapping}}},bind);
    pose.fill(Mat());
    bone("Left Eye Blink").translate(0,-8,0);
    bone("Right Eye Blink").translate(0,-3.2f,0);
    mappedPanel.evaluate(pose,Mat());
    auto mappedY=[&](const char* name){return bone(name).map(V()).y();};
    if (std::abs(mappedY("Left Eye")+8.f)>.001f || std::abs(mappedY("Left Iris"))>.001f ||
        std::abs(mappedY("Right Iris")+.776f)>.001f) return 21;
    std::puts("PASS limb IK/FK, face mappings, independent blink and mouth panel under rotation");
    // Recorded mouth shapes: bone 0 is the control, bone 1 the head. The first
    // corner moves down when the control is halfway to the bottom row.
    QVector<Mat> mouthBind(2);
    {
        Rig facial;
        facial.load(QJsonObject{{"properties",QJsonArray{QJsonObject{{"key","mouth_depth"},{"initial",.25}}}},
            {"shapes",QJsonArray{QJsonObject{{"property",0},{"start",-1},{"end",0}},
                                QJsonObject{{"property",0},{"start",0},{"end",1}}}}},mouthBind);
        QVector<Mat> pose(2);
        if (facial.shapes.size()!=2) return 110;
        for (float v : {-.5f,.75f,.25f}) {
            facial.setProperty(0,v);
            facial.evaluate(pose,Mat());
            if (facial.shapes[0].value!=qMin(0.f,v) || facial.shapes[1].value!=qMax(0.f,v)-.25f) return 111;
        }
        std::puts("PASS keyed facial settings across segments and back to rest");
    }
    QJsonArray shapes;
    for (int i=0; i<9; ++i)
        shapes.append(QJsonArray{0,0,i<3 ? -2 : 0,i<3 ? .5 : 0,0});
    Rig mouth;
    mouth.load(QJsonObject{{"morph",QJsonObject{{"control",0},{"parent",-1},{"head",1},
        {"x",QJsonArray{-4,0,4}},{"y",QJsonArray{-4,0,4}},{"corners",QJsonArray{0}},
        {"slots",QJsonArray{0}},{"shapes",shapes}}}},mouthBind);
    QVector<Mat> mouthPose(2);
    mouth.evaluate(mouthPose,Mat());
    if (mouth.morphOffset(0).length()>.0001f) return 30;
    mouthPose[0].translate(0,-2,0);
    mouth.evaluate(mouthPose,Mat());
    if ((mouth.morphOffset(0)-V(0,0,-1)).length()>.0001f) return 31;
    if (std::abs(mouth.morphUv(0).x()-.25f)>.0001f) return 32;
    if (mouth.morphOffset(1).length()>.0001f) return 33;
    // A wire can move even when the sampled vertices and UVs stay still.
    QJsonArray path, stationary;
    for (int i=0; i<9; ++i) {
        path.append(0); path.append(i<3 ? -2 : 0); path.append(0);
        stationary.append(QJsonArray{0,0,0,0,0});
    }
    Rig wires;
    wires.load(QJsonObject{{"head",1},{"morph",QJsonObject{{"control",0},{"parent",-1},{"head",1},
        {"x",QJsonArray{-4,0,4}},{"y",QJsonArray{-4,0,4}},{"corners",QJsonArray{0}},
        {"slots",QJsonArray{0}},{"shapes",stationary},
        {"handles",QJsonArray{QJsonObject{{"bone",2},{"path",path}}}}}}},QVector<Mat>(3));
    QVector<Mat> wirePose(3);
    wirePose[0].translate(0,-2,0);
    wires.evaluate(wirePose,Mat());
    if ((wires.display.value(2).map(V())-V(0,-1,0)).length()>.001f) return 49;
    std::puts("PASS interpolated facial control position without mesh motion");
    // A moving panel must not trigger a blink. Each eye reads its own
    // control in the panel frame and leaves the other eye unchanged.
    QJsonArray eyes;
    for (int i=0; i<2; ++i)
        eyes.append(QJsonObject{{"control",i},{"parent",2},{"head",2},
            {"x",QJsonArray{-4,0,4}},{"y",QJsonArray{-4,0,4}},
            {"corners",QJsonArray{i}},{"slots",QJsonArray{0}},{"shapes",shapes}});
    Rig blink;
    blink.load(QJsonObject{{"expressions",eyes}},QVector<Mat>(3));
    QVector<Mat> eyePose(3,parent);
    eyePose[0].translate(0,-4,0);
    blink.evaluate(eyePose,Mat());
    if (blink.expressions.size()!=2 ||
        (blink.expressions[0].morphOffset(0)-V(0,0,-2)).length()>.001f ||
        blink.expressions[1].morphOffset(1).length()>.001f) return 34;
    // The v2 mouth uses 49 samples. Exercise an intermediate cell on
    // asymmetric axes, then clamp outside the range of the recorded shapes.
    QJsonArray dense;
    for (int row=0; row<7; ++row)
        for (int col=0; col<7; ++col)
            dense.append(QJsonArray{col,row,0,col * row,0});
    QJsonObject detail{{"control",0},{"parent",-1},{"head",1},
        {"x",QJsonArray{-6,-4,-2,0,2,4,6}},{"y",QJsonArray{-6,-4,-2,0,1,2,3}},
        {"corners",QJsonArray{0}},{"slots",QJsonArray{0}},{"shapes",dense}};
    Rig detailed;
    detailed.load(QJsonObject{{"morph",detail}},mouthBind);
    QVector<Mat> detailPose(2);
    detailPose[0].translate(3,-1,0);
    detailed.evaluate(detailPose,Mat());
    if ((detailed.morphOffset(0)-V(4.5f,2.5f,0)).length()>.001f ||
        std::abs(detailed.morphUv(0).x()-11.25f)>.001f) return 35;
    detailPose[0].translate(10,10,0);
    detailed.evaluate(detailPose,Mat());
    if ((detailed.morphOffset(0)-V(6,6,0)).length()>.001f) return 36;
    detail["uv_only"]=true;
    Rig correction;
    correction.load(QJsonObject{{"expressions",QJsonArray{detail}}},mouthBind);
    if (correction.sampled.contains(0) || correction.expressions.size()!=1) return 37;
    auto limitedChain=limb;
    limitedChain["bend"]=1.5707963268;
    Rig limited;
    limited.load(QJsonObject{{"chains",QJsonArray{limitedChain}}},bind);
    QVector<Mat> closePose(bind.size());
    closePose[2].translate(-1.9f,0,0);
    limited.evaluate(closePose,Mat());
    if (std::abs(closePose[11].map(V(2,0,0)).length()-std::sqrt(2.f))>.001f) return 41;
    std::puts("PASS IK minimum reach and finger constraint hierarchy");
    // A keyed finger keeps its own offset relative to the solved wrist
    QJsonObject handChain=limb;
    handChain["hand"]=QJsonArray{12};
    QVector<Mat> handBind=bind.mid(0,12);
    handBind.append(Mat());
    Rig handRig;
    handRig.load(QJsonObject{{"chains",QJsonArray{handChain}}},handBind);
    QVector<Mat> handPose(13);
    handPose[2].translate(-1,0,0);
    handPose[12].translate(0,.3f,0);
    handRig.evaluate(handPose,Mat());
    if ((handPose[12].map(V(2,0,0))-handPose[11].map(V(2,.3f,0))).length()>.001f ||
        !Rig::changed(handPose[11])) return 38;
    QJsonObject plane{{"u",QJsonArray{1,0,0,0}},{"v",QJsonArray{0,0,1,0}},
        {"min",QJsonArray{.1,.2}},{"max",QJsonArray{.8,.9}}};
    handRig.loadProjection(QJsonObject{{"planes",QJsonArray{plane}},
        {"corners",QJsonArray{7}},{"ids",QJsonArray{0}}});
    V mappedUv;
    if (!handRig.projectUv(7,V(2,0,.25f),mappedUv) ||
        (mappedUv-V(.8f,.75f,0)).length()>.001f || handRig.projectUv(8,V(),mappedUv)) return 39;
    std::puts("PASS finger offsets under IK and head skin UV projection");
    // Style selectors use local depth even when the panel is animated
    QJsonObject eyeStyles{{"control",1},{"parent",0},{"groups",QJsonArray{7}},{"count",7}};
    QJsonObject lashStyles{{"control",2},{"parent",1},{"default",2},
        {"ranges",QJsonArray{QJsonArray{0,3,1},QJsonArray{3,6,2},QJsonArray{6,9,3}}}};
    Rig styled;
    styled.loadStyles(QJsonObject{{"eyes",eyeStyles},{"lashes",lashStyles}},QVector<Mat>(3));
    QVector<Mat> stylePose(3,parent);
    styled.readStyles(stylePose);
    if (!styled.hiddenCorner(0) || styled.hiddenCorner(3) || !styled.hiddenCorner(6)) return 42;
    for (int i=0; i<7; ++i) {
        stylePose[1]=parent;
        stylePose[1].translate(0,0,i);
        stylePose[2]=stylePose[1];
        stylePose[2].translate(0,-3,4);
        styled.readStyles(stylePose);
        if (std::abs(styled.styledU(7,.5f)-(i+.5f)/7.f)>.0001f ||
            styled.styledU(2,.5f)!=.5f || !styled.hiddenCorner(3) || styled.hiddenCorner(6)) return 43;
    }
    auto unlocked=limb;
    unlocked["lock"]=false;
    Rig armFree;
    armFree.load(QJsonObject{{"chains",QJsonArray{unlocked}}},bind);
    QVector<Mat> freePose(bind.size());
    freePose[2].translate(-1,0,0);
    armFree.evaluate(freePose,Mat());
    if ((freePose[11].map(V(2,0,0))-V(1,0,0)).length()>.001f ||
        (freePose[11].mapVector(V(1,0,0))-V(1,0,0)).length()<.1f) return 44;
    std::puts("PASS seven eye styles, eyelash switching and unlocked wrist under IK");
    std::puts("PASS 7x7 mouth interpolation, clamping and UV-only facial controls");
    Rig::MouthBounds bounds;
    bounds.include(V(-4,-6,38.55f));
    bounds.include(V(4,-5,51));
    if (bounds.clip(V(1,-5.5f,40))!=V(1,-5.5f,40) ||
        bounds.clip(V(1,-7,35))!=V(1,-6,38.55f) ||
        bounds.clip(V(-1,-4,52))!=V(-1,-5,51)) return 45;
    if (bounds.clipTongue(V(1,-7,35))!=V(1,-7,38.55f) ||
        bounds.clipTongue(V(1,-7,41))!=V(1,-7,41)) return 46;
    std::puts("PASS dental and tongue clipping in head space");
    std::puts("PASS mouth position, UV and independent eye grids");
    return 0;
}

