#pragma once

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QVector>
#include <algorithm>
#include <cmath>
#include <cstring>

// Evaluates the controls of any exported Blender rig: constraints, IK, drivers,
// custom properties and bendy bones. BlenderGraph.py writes the description.
// Lengths are Blender units and matrices transform column vectors
namespace CppProject
{
namespace BlenderMath
{
constexpr double pi=3.14159265358979323846;

struct V3 {
    double x=0, y=0, z=0;
    double& operator[](int i) { return (&x)[i]; }
    double operator[](int i) const { return (&x)[i]; }
    V3 operator+(const V3& o) const { return {x+o.x,y+o.y,z+o.z}; }
    V3 operator-(const V3& o) const { return {x-o.x,y-o.y,z-o.z}; }
    V3 operator*(double f) const { return {x*f,y*f,z*f}; }
    double dot(const V3& o) const { return x*o.x+y*o.y+z*o.z; }
    V3 cross(const V3& o) const { return {y*o.z-z*o.y,z*o.x-x*o.z,x*o.y-y*o.x}; }
    double length() const { return std::sqrt(dot(*this)); }
    V3 unit() const { const double l=length(); return l>1e-12 ? *this*(1/l) : V3(); }
};

struct M4 {
    double m[16]={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    V3 col(int c) const { return {m[4*c],m[4*c+1],m[4*c+2]}; }
    void set(int c, const V3& v) { m[4*c]=v.x; m[4*c+1]=v.y; m[4*c+2]=v.z; }
    V3 at() const { return col(3); }
    V3 turn(const V3& v) const { return col(0)*v.x+col(1)*v.y+col(2)*v.z; }
    V3 map(const V3& v) const { return turn(v)+at(); }
    M4 operator*(const M4& o) const {
        M4 r;
        for (int c=0; c<4; ++c)
            for (int k=0; k<4; ++k)
                r.m[4*c+k]=m[k]*o.m[4*c]+m[4+k]*o.m[4*c+1]+m[8+k]*o.m[4*c+2]+m[12+k]*o.m[4*c+3];
        return r;
    }
    double det() const { return col(0).dot(col(1).cross(col(2))); }
    M4 inverse() const {
        const V3 a=col(0), b=col(1), c=col(2);
        const double d=det();
        M4 r;
        if (std::abs(d)<1e-30) return r;
        const V3 rows[3]={b.cross(c)*(1/d),c.cross(a)*(1/d),a.cross(b)*(1/d)};
        for (int k=0; k<3; ++k) {
            for (int i=0; i<3; ++i) r.m[4*i+k]=rows[k][i];
            r.m[12+k]=-rows[k].dot(at());
        }
        return r;
    }
    V3 size() const { return {col(0).length(),col(1).length(),col(2).length()}; }
    M4 rotation() const { // Axis directions only
        M4 r;
        for (int c=0; c<3; ++c) {
            const V3 v=col(c).unit();
            r.set(c,v.length()>0 ? v : V3{double(c==0),double(c==1),double(c==2)});
        }
        return r;
    }
    M4 moved(const V3& p) const { M4 r=*this; r.set(3,p); return r; }
    M4 scaled(const V3& s) const { M4 r=*this; for (int c=0; c<3; ++c) r.set(c,col(c)*s[c]); return r; }
    static M4 translation(const V3& p) { return M4().moved(p); }
    static M4 around(const V3& axis, double angle) {
        const V3 a=axis.unit();
        const double c=std::cos(angle), s=std::sin(angle);
        M4 r;
        for (int i=0; i<3; ++i) {
            V3 e;
            e[i]=1;
            r.set(i,e*c+a.cross(e)*s+a*(a.dot(e)*(1-c)));
        }
        return r;
    }
    static M4 between(const V3& from, const V3& to) {
        const V3 a=from.unit(), b=to.unit(), n=a.cross(b);
        const double c=a.dot(b), s=n.length();
        if (s>1e-9) return around(n,std::atan2(s,c));
        if (c>=0) return M4();
        V3 side=a.cross(std::abs(a.x)<.9 ? V3{1,0,0} : V3{0,1,0});
        return around(side,pi);
    }
};

struct Quat {
    double w=1, x=0, y=0, z=0;
    double dot(const Quat& o) const { return w*o.w+x*o.x+y*o.y+z*o.z; }
    Quat operator*(double f) const { return {w*f,x*f,y*f,z*f}; }
    Quat operator+(const Quat& o) const { return {w+o.w,x+o.x,y+o.y,z+o.z}; }
    Quat operator*(const Quat& o) const {
        return {w*o.w-x*o.x-y*o.y-z*o.z, w*o.x+x*o.w+y*o.z-z*o.y, w*o.y-x*o.z+y*o.w+z*o.x, w*o.z+x*o.y-y*o.x+z*o.w};
    }
    Quat unit() const { const double l=std::sqrt(dot(*this)); return l>0 ? *this*(1/l) : Quat(); }
    M4 matrix() const {
        M4 r;
        r.set(0,{1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y)});
        r.set(1,{2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x)});
        r.set(2,{2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y)});
        return r;
    }
    static Quat from(const M4& matrix) { // Expects a pure rotation
        const double *m=matrix.m, t=m[0]+m[5]+m[10];
        Quat q;
        if (t>0) {
            const double s=2*std::sqrt(1+t);
            q={s/4,(m[6]-m[9])/s,(m[8]-m[2])/s,(m[1]-m[4])/s};
        } else if (m[0]>m[5] && m[0]>m[10]) {
            const double s=2*std::sqrt(1+m[0]-m[5]-m[10]);
            q={(m[6]-m[9])/s,s/4,(m[4]+m[1])/s,(m[8]+m[2])/s};
        } else if (m[5]>m[10]) {
            const double s=2*std::sqrt(1+m[5]-m[0]-m[10]);
            q={(m[8]-m[2])/s,(m[4]+m[1])/s,s/4,(m[9]+m[6])/s};
        } else {
            const double s=2*std::sqrt(1+m[10]-m[0]-m[5]);
            q={(m[1]-m[4])/s,(m[8]+m[2])/s,(m[9]+m[6])/s,s/4};
        }
        return q.unit();
    }
    static Quat slerp(Quat a, Quat b, double t) {
        double c=a.dot(b);
        if (c<0) { b=b*-1; c=-c; }
        if (c>.999999) return (a*(1-t)+b*t).unit();
        const double angle=std::acos(c);
        return (a*std::sin((1-t)*angle)+b*std::sin(t*angle))*(1/std::sin(angle));
    }
};

// Euler orders XYZ, XZY, YXZ, YZX, ZXY, ZYX. The first axis is applied first
static constexpr int eulerAxes[6][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};

inline M4 fromEuler(const V3& e, int order)
{
    M4 r;
    for (int k=0; k<3; ++k) {
        V3 axis;
        axis[eulerAxes[order][k]]=1;
        r=M4::around(axis,e[eulerAxes[order][k]])*r;
    }
    return r;
}

// Both solutions of a rotation matrix
inline void toEulers(const M4& r, int order, V3& first, V3& second)
{
    const int i=eulerAxes[order][0], j=eulerAxes[order][1], k=eulerAxes[order][2];
    const double sign=(j==(i+1)%3) ? 1 : -1;
    auto at=[&](int column, int row) { return r.m[4*column+row]; };
    const double c=std::hypot(at(i,i),at(i,j));
    if (c>1e-7) {
        first[i]=std::atan2(sign*at(j,k),at(k,k));
        first[j]=std::atan2(-sign*at(i,k),c);
        first[k]=std::atan2(sign*at(i,j),at(i,i));
        second[i]=std::atan2(-sign*at(j,k),-at(k,k));
        second[j]=std::atan2(-sign*at(i,k),-c);
        second[k]=std::atan2(-sign*at(i,j),-at(i,i));
    } else {
        first[i]=std::atan2(-sign*at(k,j),at(j,j));
        first[j]=std::atan2(-sign*at(i,k),c);
        first[k]=0;
        second=first;
    }
}

inline V3 toEuler(const M4& r, int order)
{
    V3 a, b;
    toEulers(r,order,a,b);
    auto total=[](const V3& v) { return std::abs(v.x)+std::abs(v.y)+std::abs(v.z); };
    return total(a)>total(b) ? b : a;
}

inline V3 nearEuler(V3 e, const V3& old)
{
    for (int i=0; i<3; ++i) e[i]-=2*pi*std::floor((e[i]-old[i])/(2*pi)+.5);
    return e;
}

inline V3 toEuler(const M4& r, int order, const V3& old)
{
    V3 a, b;
    toEulers(r,order,a,b);
    a=nearEuler(a,old);
    b=nearEuler(b,old);
    auto total=[&](const V3& v) { return std::abs(v.x-old.x)+std::abs(v.y-old.y)+std::abs(v.z-old.z); };
    return total(a)>total(b) ? b : a;
}

// Perpendicular axes that keep one axis where it is and share the rest
inline M4 straighten(const M4& source, int axis)
{
    M4 r=source.rotation();
    const int a=(axis+1)%3, b=(axis+2)%3;
    const V3 main=r.col(axis);
    V3 u=(r.col(a)-main*r.col(a).dot(main)).unit(), v=(r.col(b)-main*r.col(b).dot(main)).unit();
    const double d=u.dot(v);
    if (std::abs(d)<1-1e-9) {
        const double sum=.5/std::sqrt(1+d), diff=.5/std::sqrt(1-d);
        const V3 s=(u+v)*sum, t=(u-v)*diff;
        u=s+t;
        v=s-t;
    }
    r.set(a,u);
    r.set(b,v);
    r.set(3,source.at());
    return r;
}

// Polar decomposition: source = rotation * stretch
inline void polar(const M4& source, M4& rotation, M4& stretch)
{
    M4 u=source;
    u.set(3,{});
    for (int i=0; i<40; ++i) {
        const M4 inv=u.inverse();
        double change=0;
        M4 next;
        for (int c=0; c<3; ++c)
            for (int r=0; r<3; ++r) {
                next.m[4*c+r]=.5*(u.m[4*c+r]+inv.m[4*r+c]);
                change=std::max(change,std::abs(next.m[4*c+r]-u.m[4*c+r]));
            }
        u=next;
        if (change<1e-13) break;
    }
    rotation=u;
    M4 flat=source;
    flat.set(3,{});
    stretch=u.inverse()*flat;
}

inline M4 blend(const M4& a, const M4& b, double t)
{
    M4 ra, sa, rb, sb;
    if (std::abs(a.det())<1e-20 || std::abs(b.det())<1e-20) {
        M4 r;
        for (int i=0; i<16; ++i) r.m[i]=a.m[i]+(b.m[i]-a.m[i])*t;
        return r;
    }
    polar(a,ra,sa);
    polar(b,rb,sb);
    auto fix=[](M4& r, M4& s) {
        if (r.det()<0) for (int i=0; i<12; ++i) { r.m[i]=-r.m[i]; s.m[i]=-s.m[i]; }
    };
    fix(ra,sa);
    fix(rb,sb);
    M4 s;
    for (int i=0; i<12; ++i) s.m[i]=sa.m[i]+(sb.m[i]-sa.m[i])*t;
    return (Quat::slerp(Quat::from(ra),Quat::from(rb),t).matrix()*s).moved(a.at()+(b.at()-a.at())*t);
}

inline M4 rollMatrix(const V3& direction, double roll)
{
    // Rest orientation of a bone along this direction
    const V3 n=direction.unit();
    const double theta=1+n.y, alt=n.x*n.x+n.z*n.z;
    M4 b;
    if (theta>6.1e-3 || alt>2.5e-4*2.5e-4) {
        double t=theta;
        if (theta<=6.1e-3) t=alt*.5+alt*alt*.125; // 1+y loses its precision near the pole
        b.set(0,{1-n.x*n.x/t,-n.x,-n.x*n.z/t});
        b.set(1,n);
        b.set(2,{-n.x*n.z/t,-n.z,1-n.z*n.z/t});
    } else {
        b.set(0,{-1,0,0});
        b.set(1,{0,-1,0});
    }
    return M4::around(n,roll)*b;
}

inline double rollAround(const M4& matrix, const V3& direction)
{
    const M4 local=rollMatrix(direction,0).inverse()*matrix.moved({});
    return std::atan2(local.m[8],local.m[10]);
}
}

struct BlenderGraph
{
    using V3 = BlenderMath::V3;
    using M4 = BlenderMath::M4;
    using Quat = BlenderMath::Quat;

    struct Number { double value=0; int driver=-1; bool opposite=false; };
    struct Ref { enum Kind { None, Bone, Object, Armature } kind=None; int index=-1; };
    struct Target { Ref ref; Number weight; };
    struct Constraint {
        enum Type { CopyLocation, CopyRotation, CopyScale, CopyTransforms, LimitLocation, LimitRotation, LimitScale,
                    LimitDistance, Transform, ChildOf, StretchTo, DampedTrack, TrackTo, LockedTrack, MaintainVolume,
                    Armature, Floor, Pivot, Action, IK } type;
        QString mix, mode, source, result;
        Number influence, mute, headTail, low[3], high[3], toLow[3], toHigh[3], amount, bulge, time;
        int own=0, space=0, order=-1, axis=0, up=0, axes[3]={0,1,2}, samples=-1;
        bool use[9]={}, invert[3]={}, limitLow[3]={}, limitHigh[3]={};
        bool offset=false, add=false, uniform=false, shear=false, extrapolate=false, negative=false, flag=false, timed=false;
        double rest=0, smooth=0;
        M4 inverse;
        Ref target, custom, pole;
        QVector<Target> targets;
        // IK
        QVector<int> chain;
        bool tail=true, location=true, rotation=false, stretch=false;
        int iterations=500;
        double weight=1, orient=1;
        Number poleAngle;
    };
    struct Limits { bool lock[3]={}, limit[3]={}; double low[3]={}, high[3]={}, stretch=0, stiffness[3]={}; };
    struct Bendy {
        int segments=1, handles[2]={-1,-1};
        QString types[2];
        bool scaleEasing=false, endRoll=false, handleScale[2][4]={};
        double rest[8]={}, restScale[6]={};
        Number pose[8], poseScale[6];
        QVector<M4> restInverse; // Of every section, in bone space
    };
    struct Bone {
        int parent=-1, flags=0, order=0, bendy=-1;
        double length=0;
        M4 rest, local; // In armature space and relative to the parent
        M4 restInverse;
        Number location[3];
        QVector<Constraint> constraints;
        Limits ik;
    };
    struct Object { Ref parent; M4 matrix, offset, basis; bool fixed=true; int order=0; double length=0; QVector<Constraint> constraints; };
    struct Variable {
        enum Kind { Value, Property, Channel, Transform, Angle, Distance } kind=Value;
        Number value;
        int index=-1, axis=0, order=0, space=0, secondSpace=0;
        QString channel, mode;
        Ref target, second;
    };
    struct Term { enum Op { Constant, Var, Add, Sub, Mul, Div, Mod, FloorDiv, Pow, Less, LessEqual, More, MoreEqual, Equal, Different,
                            Or, And, Not, If, Sum, Min, Max, Abs, Sin, Cos, Tan, Asin, Acos, Atan, Atan2, Sqrt, Exp, Log, Floor, Ceil,
                            Round, Radians, Degrees, Fmod, Trunc, Bool, Same, Lerp, Clamp, Smoothstep } op=Constant;
                  double value=0; QVector<int> args; };
    struct Driver { QVector<Term> terms; int root=-1; QVector<Variable> variables; QVector<QPair<double,double>> points; bool line=false; double slope=1, offset=0;
                    QString wave; double size=1, speed=1, phase=0; };
    struct Property { QString name; int bone=-1; double low=0, high=1, value=0, initial=0, step=1; };
    struct Handle { bool present=false; Number hide; QVector<Number> groups; };
    struct Step { enum Kind { Bone, Chain, Object, Driver } kind; int index; };
    struct Chain { QVector<int> bones; QVector<QPair<int,int>> solves; };

    bool valid=false;
    M4 world, worldInverse;
    QVector<Bone> bones;
    QVector<Bendy> bendies;
    QVector<Object> objects;
    QVector<Driver> drivers;
    QVector<Property> properties;
    QVector<Handle> handles;
    QVector<Chain> chains;
    QVector<Step> steps;
    QVector<QVector<M4>> actions;

    // Results, and the keyed values they came from
    QVector<M4> basis, pose, objectWorld;
    QVector<double> driven, propertyValues;
    QVector<QVector<M4>> sections; // Deform matrices of each bendy bone

    // ------------------------------------------------------------- loading

    static Number number(const QJsonValue& value)
    {
        Number n;
        if (value.isObject()) {
            const auto o=value.toObject();
            if (o.contains("n")) {
                n=number(o["n"]);
                n.opposite=!n.opposite;
            } else n.driver=o["d"].toInt(-1);
        } else n.value=value.isBool() ? value.toBool() : value.toDouble();
        return n;
    }

    static M4 matrix(const QJsonValue& value)
    {
        M4 m;
        const auto a=value.toArray();
        if (a.size()==16) for (int i=0; i<16; ++i) m.m[i]=a[i].toDouble();
        return m;
    }

    static Ref ref(const QJsonValue& value)
    {
        const auto o=value.toObject();
        if (o.contains("b")) return {Ref::Bone,o["b"].toInt()};
        if (o.contains("o")) return {Ref::Object,o["o"].toInt()};
        if (o.contains("a")) return {Ref::Armature,0};
        return {};
    }

    static Constraint constraint(const QJsonObject& o)
    {
        static const char* names[]={"COPY_LOCATION","COPY_ROTATION","COPY_SCALE","COPY_TRANSFORMS","LIMIT_LOCATION","LIMIT_ROTATION",
            "LIMIT_SCALE","LIMIT_DISTANCE","TRANSFORM","CHILD_OF","STRETCH_TO","DAMPED_TRACK","TRACK_TO","LOCKED_TRACK","MAINTAIN_VOLUME",
            "ARMATURE","FLOOR","PIVOT","ACTION","IK"};
        Constraint c;
        int type=0;
        for (const char* name : names) { if (o["type"].toString()==name) break; ++type; }
        c.type=Constraint::Type(type);
        auto flags=[&](const char* key, bool* out, int count) {
            const auto a=o[key].toArray();
            for (int i=0; i<count && i<a.size(); ++i) out[i]=a[i].toBool();
        };
        auto numbers=[&](const char* key, Number* out) {
            const auto a=o[key].toArray();
            for (int i=0; i<3 && i<a.size(); ++i) out[i]=number(a[i]);
        };
        c.influence=number(o["influence"]);
        c.mute=number(o["mute"]);
        c.headTail=number(o["head_tail"]);
        c.own=o["own"].toInt();
        c.space=o["space"].toInt();
        c.order=o["order"].toInt(-1);
        c.target=ref(o["target"]);
        c.custom=ref(o["custom"]);
        c.mix=o["mix"].toString();
        c.mode=o["mode"].toString();
        c.axis=o["axis"].toInt();
        c.negative=o["negative"].toBool();
        flags("use",c.use,9);
        flags("invert",c.invert,3);
        flags("low",c.limitLow,3);
        flags("high",c.limitHigh,3);
        numbers("min",c.low);
        numbers("max",c.high);
        c.offset=o["offset"].toBool();
        c.add=o["add"].toBool();
        c.uniform=o["uniform"].toBool();
        c.shear=o["shear"].toBool();
        switch (c.type) {
        case Constraint::CopyScale: c.amount=number(o["power"]); break;
        case Constraint::LimitDistance: c.amount=number(o["distance"]); break;
        case Constraint::LimitRotation: c.flag=o["legacy"].toBool(); break;
        case Constraint::ChildOf: c.inverse=matrix(o["inverse"]); break;
        case Constraint::Transform:
            c.source=o["source"].toString();
            c.result=o["result"].toString();
            c.mode=o["from_mode"].toString();
            c.extrapolate=o["extrapolate"].toBool();
            for (int i=0; i<3; ++i) c.axes[i]=qBound(0,o["axes"].toArray()[i].toInt(),2);
            numbers("from_min",c.low);
            numbers("from_max",c.high);
            numbers("to_min",c.toLow);
            numbers("to_max",c.toHigh);
            break;
        case Constraint::StretchTo: {
            c.amount=number(o["rest"]);
            c.bulge=number(o["bulge"]);
            c.mix=o["volume"].toString();
            c.mode=o["plane"].toString();
            flags("limits",c.use,2);
            const auto r=o["range"].toArray();
            for (int i=0; i<3; ++i) c.low[i]=number(r[i]);
            break;
        }
        case Constraint::TrackTo: c.up=o["up"].toInt(); c.flag=o["target_z"].toBool(); break;
        case Constraint::LockedTrack: c.up=o["lock"].toInt(); break;
        case Constraint::MaintainVolume: c.amount=number(o["volume"]); break;
        case Constraint::Floor: c.amount=number(o["offset"]); c.flag=o["rotation"].toBool(); break;
        case Constraint::Pivot:
            numbers("offset",c.low);
            c.flag=o["relative"].toBool();
            c.mode=o["range"].toString();
            break;
        case Constraint::Armature:
            for (auto value : o["targets"].toArray()) {
                const auto t=value.toObject();
                c.targets.append({ref(t["target"]),number(t["weight"])});
            }
            c.flag=o["volume"].toBool();
            c.offset=o["current"].toBool();
            break;
        case Constraint::Action:
            c.samples=o["samples"].toInt(-1);
            c.source=o["channel"].toString();
            c.low[0]=number(o["min"]);
            c.high[0]=number(o["max"]);
            c.timed=!o["time"].isNull() && !o["time"].isUndefined();
            c.time=number(o["time"]);
            break;
        case Constraint::IK:
            for (auto bone : o["bones"].toArray()) c.chain.append(bone.toInt());
            c.tail=o["tail"].toBool();
            c.location=o["location"].toBool();
            c.rotation=o["rotation"].toBool();
            c.stretch=o["stretch"].toBool();
            c.iterations=o["iterations"].toInt(500);
            c.weight=o["weight"].toDouble(1);
            c.orient=o["orient"].toDouble(1);
            c.pole=ref(o["pole"]);
            c.poleAngle=number(o["pole_angle"]);
            break;
        default: break;
        }
        return c;
    }

    static int term(Driver& driver, const QJsonValue& value)
    {
        static const QHash<QString,Term::Op> names{{"+",Term::Add},{"-",Term::Sub},{"*",Term::Mul},{"/",Term::Div},{"%",Term::Mod},
            {"//",Term::FloorDiv},{"pow",Term::Pow},{"<",Term::Less},{"<=",Term::LessEqual},{">",Term::More},{">=",Term::MoreEqual},
            {"==",Term::Equal},{"!=",Term::Different},{"or",Term::Or},{"and",Term::And},{"not",Term::Not},{"if",Term::If},{"sum",Term::Sum},
            {"min",Term::Min},{"max",Term::Max},{"abs",Term::Abs},{"sin",Term::Sin},{"cos",Term::Cos},{"tan",Term::Tan},{"asin",Term::Asin},
            {"acos",Term::Acos},{"atan",Term::Atan},{"atan2",Term::Atan2},{"sqrt",Term::Sqrt},{"exp",Term::Exp},{"log",Term::Log},
            {"floor",Term::Floor},{"ceil",Term::Ceil},{"round",Term::Round},{"radians",Term::Radians},{"degrees",Term::Degrees},
            {"fmod",Term::Fmod},{"trunc",Term::Trunc},{"int",Term::Trunc},{"bool",Term::Bool},{"float",Term::Same},{"lerp",Term::Lerp},
            {"clamp",Term::Clamp},{"smoothstep",Term::Smoothstep}};
        Term t;
        const auto a=value.toArray();
        if (a.isEmpty()) t.value=value.toDouble();
        else if (a[0].toString()=="var") { t.op=Term::Var; t.args={a[1].toInt()}; }
        else {
            t.op=names.value(a[0].toString(),Term::Same);
            for (int i=1; i<a.size(); ++i) t.args.append(term(driver,a[i]));
        }
        driver.terms.append(t);
        return driver.terms.size()-1;
    }

    bool load(const QJsonObject& o)
    {
        *this=BlenderGraph();
        const auto list=o["bones"].toArray();
        if (list.isEmpty()) return false;
        world=matrix(o["world"]);
        worldInverse=world.inverse();
        for (auto value : list) {
            const auto b=value.toObject();
            Bone bone;
            bone.parent=b["parent"].toInt(-1);
            if (bone.parent>=bones.size()) return false;
            bone.rest=matrix(b["rest"]);
            bone.restInverse=bone.rest.inverse();
            bone.local=bone.parent>=0 ? bones[bone.parent].restInverse*bone.rest : bone.rest;
            bone.flags=b["flags"].toInt();
            const auto location=b["location"].toArray();
            for (int axis=0;axis<3 && axis<location.size();++axis)
                bone.location[axis]=number(location[axis]);
            bone.length=b["length"].toDouble();
            bone.order=qBound(0,b["order"].toInt(),5);
            for (auto c : b["constraints"].toArray()) bone.constraints.append(constraint(c.toObject()));
            const auto ik=b["ik"].toObject();
            for (auto a : ik["lock"].toArray()) bone.ik.lock[qBound(0,a.toInt(),2)]=true;
            for (auto entry : ik["limit"].toArray()) {
                const auto l=entry.toArray();
                const int axis=qBound(0,l[0].toInt(),2);
                bone.ik.limit[axis]=true;
                bone.ik.low[axis]=l[1].toDouble();
                bone.ik.high[axis]=l[2].toDouble();
            }
            bone.ik.stretch=ik["stretch"].toDouble();
            for (int i=0; i<3; ++i) bone.ik.stiffness[i]=ik["stiffness"].toArray()[i].toDouble();
            if (b["bbone"].isObject()) {
                bone.bendy=bendies.size();
                bendies.append(bendy(b["bbone"].toObject()));
            }
            bones.append(bone);
        }
        for (auto value : o["objects"].toArray()) {
            const auto b=value.toObject();
            Object object;
            object.fixed=b.contains("matrix");
            object.matrix=matrix(b["matrix"]);
            object.parent=ref(b["parent"]);
            object.offset=matrix(b["offset"]);
            object.basis=matrix(b["basis"]);
            object.order=qBound(0,b["order"].toInt(),5);
            object.length=b["length"].toDouble();
            for (auto c : b["constraints"].toArray()) object.constraints.append(constraint(c.toObject()));
            objects.append(object);
        }
        for (auto value : o["drivers"].toArray()) {
            const auto d=value.toObject();
            Driver driver;
            for (auto entry : d["variables"].toArray()) driver.variables.append(variable(entry.toObject()));
            driver.root=term(driver,d["expression"]);
            const auto curve=d["curve"].toArray();
            const auto wave=d["curve"].toObject();
            if (!wave.isEmpty()) {
                driver.wave=wave["function"].toString();
                driver.size=wave["size"].toDouble(1);
                driver.speed=wave["speed"].toDouble(1);
                driver.phase=wave["phase"].toDouble();
                driver.offset=wave["offset"].toDouble();
            } else if (curve.size()==2 && curve[0].isDouble()) {
                driver.line=true;
                driver.slope=curve[0].toDouble();
                driver.offset=curve[1].toDouble();
            } else for (auto point : curve) driver.points.append({point.toArray()[0].toDouble(),point.toArray()[1].toDouble()});
            drivers.append(driver);
        }
        for (auto value : o["properties"].toArray()) {
            const auto p=value.toObject();
            properties.append({p["name"].toString(),p["bone"].toInt(-1),p["min"].toDouble(),p["max"].toDouble(),p["value"].toDouble(),
                p["default"].toDouble(),p["step"].toDouble(1)});
        }
        for (auto value : o["actions"].toArray()) {
            QVector<M4> samples;
            for (auto sample : value.toArray()) samples.append(matrix(sample));
            actions.append(samples);
        }
        for (auto value : o["handles"].toArray()) {
            Handle handle;
            if (value.isObject()) {
                handle.present=true;
                handle.hide=number(value.toObject()["hide"]);
                for (auto group : value.toObject()["groups"].toArray()) handle.groups.append(number(group));
            }
            handles.append(handle);
        }
        for (auto value : o["chains"].toArray()) {
            Chain chain;
            for (auto bone : value.toObject()["bones"].toArray()) chain.bones.append(bone.toInt());
            for (auto solve : value.toObject()["solves"].toArray())
                chain.solves.append({solve.toArray()[0].toInt(),solve.toArray()[1].toInt()});
            chains.append(chain);
        }
        for (auto value : o["order"].toArray()) {
            const QString kind=value.toArray()[0].toString();
            steps.append({kind=="bone" ? Step::Bone : kind=="chain" ? Step::Chain : kind=="object" ? Step::Object : Step::Driver,
                value.toArray()[1].toInt()});
        }
        valid=check();
        if (!valid) return false;
        for (int i=0; i<bones.size(); ++i)
            if (bones[i].bendy>=0) {
                for (const M4& section : curve(i,true)) bendies[bones[i].bendy].restInverse.append(section.inverse());
            }
        basis.resize(bones.size());
        propertyValues.clear();
        for (const auto& p : qAsConst(properties)) propertyValues.append(p.value);
        reset();
        return true;
    }

private:
    static Variable variable(const QJsonObject& o)
    {
        Variable v;
        const QString kind=o["kind"].toString();
        v.kind=kind=="property" ? Variable::Property : kind=="channel" ? Variable::Channel : kind=="transform" ? Variable::Transform :
            kind=="angle" ? Variable::Angle : kind=="distance" ? Variable::Distance : Variable::Value;
        v.value=number(o["value"]);
        v.index=o["property"].toInt(o["bone"].toInt(-1));
        v.axis=o["axis"].toInt();
        v.order=qBound(0,o["order"].toInt(),5);
        v.space=o["space"].toInt();
        v.channel=o["channel"].toString();
        v.mode=o["mode"].toString();
        v.target=ref(o["target"]);
        const auto targets=o["targets"].toArray(), spaces=o["spaces"].toArray();
        if (targets.size()==2) { v.target=ref(targets[0]); v.second=ref(targets[1]); }
        if (spaces.size()==2) { v.space=spaces[0].toInt(); v.secondSpace=spaces[1].toInt(); }
        return v;
    }

    static Bendy bendy(const QJsonObject& o)
    {
        Bendy b;
        b.segments=qBound(1,o["segments"].toInt(1),32);
        b.handles[0]=o["start"].toInt(-1);
        b.handles[1]=o["end"].toInt(-1);
        for (int i=0; i<2; ++i) {
            b.types[i]=o["types"].toArray()[i].toString();
            for (int k=0; k<4; ++k) b.handleScale[i][k]=o["handle_scale"].toArray()[i].toArray()[k].toBool();
        }
        b.scaleEasing=o["scale_easing"].toBool();
        b.endRoll=o["end_roll"].toBool();
        for (int i=0; i<8; ++i) { b.rest[i]=o["rest"].toArray()[i].toDouble(); b.pose[i]=number(o["pose"].toArray()[i]); }
        for (int i=0; i<6; ++i) { b.restScale[i]=o["rest_scale"].toArray()[i].toDouble(1); b.poseScale[i]=number(o["pose_scale"].toArray()[i]); }
        return b;
    }

    // Reject descriptions that point outside their own lists
    bool check() const
    {
        bool good=true;
        auto isBone=[&](int i) { return i>=0 && i<bones.size(); };
        auto checkNumber=[&](const Number& n) { if (n.driver>=drivers.size()) good=false; };
        auto checkRef=[&](const Ref& r) {
            if (r.kind==Ref::Bone && !isBone(r.index)) good=false;
            if (r.kind==Ref::Object && (r.index<0 || r.index>=objects.size())) good=false;
        };
        auto checkConstraints=[&](const QVector<Constraint>& list) {
            for (const auto& c : list) {
                if (c.type>Constraint::IK || (c.samples>=actions.size())) { good=false; return; }
                for (const Number* n : {&c.influence,&c.mute,&c.headTail,&c.amount,&c.bulge,&c.time,&c.poleAngle}) checkNumber(*n);
                for (int i=0; i<3; ++i) for (const Number* n : {&c.low[i],&c.high[i],&c.toLow[i],&c.toHigh[i]}) checkNumber(*n);
                for (const Ref* r : {&c.target,&c.custom,&c.pole}) checkRef(*r);
                for (const auto& t : c.targets) { checkRef(t.ref); checkNumber(t.weight); }
                for (int b : c.chain) if (!isBone(b)) good=false;
            }
        };
        for (const auto& b : bones) {
            checkConstraints(b.constraints);
            for (const auto& n : b.location) checkNumber(n);
        }
        for (const auto& o : objects) { checkRef(o.parent); checkConstraints(o.constraints); }
        for (const auto& b : bendies) {
            for (int h : b.handles) if (h>=bones.size()) good=false;
            for (const auto& n : b.pose) checkNumber(n);
            for (const auto& n : b.poseScale) checkNumber(n);
        }
        for (const auto& d : drivers) {
            for (const auto& v : d.variables) {
                checkNumber(v.value);
                checkRef(v.target);
                checkRef(v.second);
                if (v.kind==Variable::Property && (v.index<0 || v.index>=properties.size())) good=false;
                if (v.kind==Variable::Channel && (!isBone(v.index) || v.axis<0 || v.axis>3)) good=false;
            }
            for (const auto& t : d.terms)
                if (t.op==Term::Var && (t.args[0]<0 || t.args[0]>=d.variables.size())) good=false;
        }
        for (const auto& h : handles) { checkNumber(h.hide); for (const auto& n : h.groups) checkNumber(n); }
        for (const auto& s : steps) {
            const int sizes[]={bones.size(),chains.size(),objects.size(),drivers.size()};
            if (s.index<0 || s.index>=sizes[s.kind]) good=false;
        }
        for (const auto& c : chains) {
            for (int b : c.bones) if (!isBone(b)) good=false;
            for (const auto& s : c.solves) if (!isBone(s.first) || s.second<0 || s.second>=bones[s.first].constraints.size()) good=false;
        }
        return good && (handles.isEmpty() || handles.size()==bones.size());
    }

    void reset()
    {
        pose.resize(bones.size());
        objectWorld.resize(objects.size());
        driven.resize(drivers.size());
        sections.resize(bendies.size());
        for (int i=0; i<bones.size(); ++i) pose[i]=bones[i].rest;
        for (int i=0; i<objects.size(); ++i)
            objectWorld[i]=objects[i].fixed ? objects[i].matrix : parentWorld(objects[i])*objects[i].basis;
    }

public:
    // ------------------------------------------------------------ results

    double get(const Number& n) const
    {
        const double value=n.driver>=0 ? driven[n.driver] : n.value;
        return n.opposite ? (value!=0 ? 0. : 1.) : value;
    }

    bool shown(int bone) const
    {
        if (bone<0 || bone>=handles.size() || !handles[bone].present) return true;
        if (get(handles[bone].hide)>=.5) return false;
        if (handles[bone].groups.isEmpty()) return true;
        for (const auto& group : handles[bone].groups) if (get(group)>=.5) return true;
        return false;
    }

    // The keyed part of a bone, recovered from matrices the editor composed without constraints
    M4 keyed(int i, const M4& matrix, const M4& parent) const
    {
        const Bone& b=bones[i];
        M4 m=matrix;
        if (b.parent<0) return b.restInverse*m;
        if (b.flags&128) m=m*M4().scaled(stretchOf(parent)).inverse();
        const M4 turn=frame(b,parent,false), place=frame(b,parent,true);
        return (turn.inverse()*m).moved(place.inverse().map(m.at()));
    }

    void evaluate()
    {
        for (const Step& step : qAsConst(steps))
            switch (step.kind) {
            case Step::Bone: place(step.index); break;
            case Step::Chain: solve(chains[step.index]); break;
            case Step::Object: placeObject(step.index); break;
            case Step::Driver: driven[step.index]=drive(drivers[step.index]); break;
            }
        for (int i=0; i<bones.size(); ++i)
            if (bones[i].bendy>=0) {
                const Bendy& b=bendies[bones[i].bendy];
                const auto shape=curve(i,false);
                auto& out=sections[bones[i].bendy];
                out.resize(shape.size());
                for (int k=0; k<shape.size(); ++k) out[k]=pose[i]*shape[k]*b.restInverse[k]*bones[i].restInverse;
            }
    }

private:
    // ------------------------------------------------- bones and parents

    // How much an axis-aligned child stretches with a sheared parent
    static M4 unshear(const M4& m)
    {
        const M4 ortho=BlenderMath::straighten(m,1);
        V3 lengths;
        for (int i=0; i<3; ++i) {
            const V3 v=m.col(i);
            const double y=i==1 ? 0 : v.dot(ortho.col(1));
            lengths[i]=std::sqrt(std::abs(v.dot(v)-y*y));
        }
        const double volume=lengths.x*lengths.y*lengths.z;
        const double fix=volume>1e-12 ? std::sqrt(std::abs(m.det())/volume) : 1;
        return ortho.scaled({lengths.x*fix,lengths.y,lengths.z*fix});
    }

    static V3 stretchOf(const M4& parent) { return unshear(parent).size(); }

public:
    static M4 frame(const Bone& b, const M4& parent, bool location)
    {
        const M4 full=parent*b.local;
        if (location && (b.flags&2)) return parent.moved(full.at());
        if (location || !(b.flags&(4|8|16|32|64|128))) return full;
        M4 adjusted=((b.flags&32) ? parent.rotation().moved(parent.at()) : BlenderMath::straighten(parent,1))*b.local;
        if (b.flags&4) {
            adjusted=b.rest;
            if (!(b.flags&(8|16|32|128))) {
                M4 relative=b.rest*b.local.inverse();
                relative=relative.scaled(parent.size());
                adjusted=relative*b.local;
            }
        }
        if (b.flags&64) adjusted=unshear((b.flags&4) ? adjusted : parent*b.local);
        if (b.flags&16) {
            const double factor=std::cbrt(std::abs(parent.det()));
            adjusted=adjusted.scaled({factor,factor,factor});
        }
        return adjusted.moved(full.at());
    }

private:
    M4 toPose(int i, const M4& local) const
    {
        const Bone& b=bones[i];
        if (b.parent<0) {
            M4 r=b.rest*local;
            if (b.flags&2) r.set(3,b.rest.at()+local.at());
            return r;
        }
        const M4& parent=pose[b.parent];
        M4 r=(frame(b,parent,false)*local).moved(frame(b,parent,true).map(local.at()));
        return (b.flags&128) ? r*M4().scaled(stretchOf(parent)) : r;
    }

    M4 toLocal(int i, const M4& matrix) const
    {
        const Bone& b=bones[i];
        if (b.parent<0) {
            M4 r=b.restInverse*matrix;
            if (b.flags&2) r.set(3,matrix.at()-b.rest.at());
            return r;
        }
        return keyed(i,matrix,pose[b.parent]);
    }

    M4 parentWorld(const Object& o) const
    {
        M4 parent;
        if (o.parent.kind==Ref::Bone) parent=world*pose[o.parent.index];
        else if (o.parent.kind==Ref::Object) parent=objectWorld[o.parent.index];
        else if (o.parent.kind==Ref::Armature) parent=world;
        return parent*o.offset;
    }

    void place(int i)
    {
        M4 key=basis[i];
        if (bones[i].flags&1) key.set(3,{});
        else for (int axis=0;axis<3;++axis) {
            const Number& n=bones[i].location[axis];
            if (n.driver>=0) key.m[12+axis]=get(n);
        }
        pose[i]=toPose(i,key);
        if (!bones[i].constraints.isEmpty())
            pose[i]=worldInverse*constrained({Ref::Bone,i},world*pose[i],bones[i].constraints);
    }

    void placeObject(int i)
    {
        const Object& o=objects[i];
        if (o.fixed) return;
        objectWorld[i]=parentWorld(o)*o.basis;
        if (!o.constraints.isEmpty()) objectWorld[i]=constrained({Ref::Object,i},objectWorld[i],o.constraints);
    }

    M4 worldOf(const Ref& r, double along=0) const
    {
        if (r.kind==Ref::Bone) {
            const M4& m=pose[r.index];
            return world*(along!=0 ? m.moved(m.at()+m.col(1)*(bones[r.index].length*along)) : m);
        }
        return r.kind==Ref::Object ? objectWorld[r.index] : world;
    }

    int orderOf(const Ref& r) const
    {
        return r.kind==Ref::Bone ? bones[r.index].order : r.kind==Ref::Object ? objects[r.index].order : 0;
    }

    // ------------------------------------------------------------- spaces

    M4 toSpace(const Ref& r, const M4& matrix, int space, const Constraint& c, const Ref& owner) const
    {
        if (space==0) return matrix;
        if (space==4) return worldOf(c.custom).inverse()*matrix;
        if (r.kind==Ref::Bone) {
            const M4 m=worldInverse*matrix;
            if (space==1) return m;
            if (space==3) return bones[r.index].restInverse*m;
            const M4 local=toLocal(r.index,m);
            if (space==5 && owner.kind==Ref::Bone) {
                const M4 turn=(bones[owner.index].restInverse*bones[r.index].rest).moved({});
                return turn*local*turn.inverse();
            }
            return local;
        }
        return space==1 ? matrix : objectFrame(r).inverse()*matrix;
    }

    M4 fromSpace(const Ref& r, const M4& matrix, int space, const Constraint& c) const
    {
        if (space==0) return matrix;
        if (space==4) return worldOf(c.custom)*matrix;
        if (r.kind==Ref::Bone) {
            if (space==1) return world*matrix;
            if (space==3) return world*bones[r.index].rest*matrix;
            return world*toPose(r.index,matrix);
        }
        return space==1 ? matrix : objectFrame(r)*matrix;
    }

    M4 objectFrame(const Ref& r) const
    {
        if (r.kind!=Ref::Object) return world.rotation();
        const Object& o=objects[r.index];
        return o.parent.kind!=Ref::None ? parentWorld(o) : (o.fixed ? o.matrix : o.basis).rotation();
    }

    // -------------------------------------------------------- constraints

    M4 constrained(const Ref& owner, M4 matrix, const QVector<Constraint>& list) const
    {
        for (const Constraint& c : list) {
            if (c.type==Constraint::IK || get(c.mute)>=.5) continue;
            const double influence=qBound(0.,get(c.influence),1.);
            if (influence==0) continue;
            const M4 own=toSpace(owner,matrix,c.own,c,owner);
            M4 target;
            if (c.target.kind!=Ref::None) target=toSpace(c.target,worldOf(c.target,get(c.headTail)),c.space,c,owner);
            const M4 result=fromSpace(owner,apply(c,owner,own,target),c.own,c);
            matrix=influence<1 ? BlenderMath::blend(matrix,result,influence) : result;
        }
        return matrix;
    }

    static V3 mul(const V3& a, const V3& b) { return {a.x*b.x,a.y*b.y,a.z*b.z}; }

    // Keep an angle in its range by going to the closest end around the circle
    static double limitAngle(double angle, bool low, double lowest, bool high, double highest, bool legacy)
    {
        using BlenderMath::pi;
        if (!low && !high) return angle;
        if (legacy) return qBound(lowest,angle,std::max(lowest,highest));
        if (highest-lowest>=2*pi) return angle;
        if (highest<=lowest) return lowest;
        auto wrap=[](double a) { return a-2*pi*std::floor((a+pi)/(2*pi)); };
        const double a=wrap(lowest-angle), b=wrap(highest-angle);
        if (a<b) return angle+qBound(a,0.,b);
        if (b>=0 || a<=0) return angle;
        return std::abs(b)<std::abs(a) ? angle+b : angle+a;
    }

    M4 apply(const Constraint& c, const Ref& owner, const M4& own, const M4& target) const
    {
        using namespace BlenderMath;
        M4 out=own;
        const int ownerOrder=orderOf(owner);
        switch (c.type) {
        case Constraint::CopyLocation: {
            V3 p=own.at(), t=target.at();
            for (int i=0; i<3; ++i)
                if (c.use[i]) p[i]=(c.invert[i] ? -t[i] : t[i])+(c.offset ? p[i] : 0);
            out.set(3,p);
            break;
        }
        case Constraint::CopyRotation: {
            const int order=c.order>=0 ? c.order : ownerOrder;
            const V3 old=toEuler(own.rotation(),order);
            V3 e=toEuler(straighten(target,1),order,old);
            const bool replace=c.mix=="REPLACE", offset=c.mix=="OFFSET";
            for (int i=0; i<3; ++i) {
                if (!c.use[i]) e[i]=replace || offset ? old[i] : 0;
                else {
                    if (offset) {
                        V3 extra;
                        extra[i]=old[i];
                        e=toEuler(fromEuler(e,order)*fromEuler(extra,order),order);
                    }
                    if (c.invert[i]) e[i]=-e[i];
                }
            }
            if (c.mix=="ADD") e=e+old;
            e=nearEuler(e,old);
            M4 turn=fromEuler(e,order);
            if (c.mix=="BEFORE") turn=turn*own.rotation();
            if (c.mix=="AFTER") turn=own.rotation()*turn;
            out=turn.moved({}).scaled(own.size()).moved(own.at());
            break;
        }
        case Constraint::CopyScale: {
            V3 size=target.size(), old=own.size();
            const double power=get(c.amount);
            if (c.uniform) {
                double total=1;
                if (c.use[0] && c.use[1] && c.use[2]) total=std::abs(target.det());
                else for (int i=0; i<3; ++i) if (c.use[i]) total*=size[i];
                size={std::cbrt(total),std::cbrt(total),std::cbrt(total)};
            }
            for (int i=0; i<3; ++i) {
                if (power!=1) size[i]=std::pow(size[i],power);
                if (!c.use[i] && !c.uniform) continue;
                double value=size[i];
                if (c.offset) value=c.add ? value+old[i]-1 : value*old[i];
                if (old[i]!=0) out.set(i,own.col(i)*(value/old[i]));
            }
            break;
        }
        case Constraint::CopyTransforms: {
            const M4 t=c.shear ? target : unshear(target);
            if (c.mix=="REPLACE") { out=t; break; }
            const bool before=c.mix.startsWith("BEFORE");
            const M4 a=before ? t : own, b=before ? own : t;
            out=a*b;
            if (c.mix.endsWith("FULL")) break;
            // Otherwise rotation and scale are combined on their own
            const V3 place=c.mix.endsWith("SPLIT") ? a.at()+b.at() : out.at();
            out=(a.rotation().moved({})*b.rotation().moved({})).scaled(mul(a.size(),b.size())).moved(place);
            break;
        }
        case Constraint::LimitLocation: {
            V3 p=own.at();
            for (int i=0; i<3; ++i) {
                if (c.limitLow[i]) p[i]=std::max(p[i],get(c.low[i]));
                if (c.limitHigh[i]) p[i]=std::min(p[i],get(c.high[i]));
            }
            out.set(3,p);
            break;
        }
        case Constraint::LimitRotation: {
            const int order=c.order>=0 ? c.order : ownerOrder;
            const M4 even=unshear(own);
            out=even;
            if (!c.limitLow[0] && !c.limitLow[1] && !c.limitLow[2]) break;
            V3 e=toEuler(even.rotation(),order);
            for (int i=0; i<3; ++i)
                e[i]=limitAngle(e[i],c.limitLow[i],get(c.low[i]),c.limitHigh[i],get(c.high[i]),c.flag);
            out=fromEuler(e,order).scaled(even.size()).moved(own.at());
            break;
        }
        case Constraint::LimitScale: {
            const V3 old=own.size();
            for (int i=0; i<3; ++i) {
                double s=old[i];
                if (c.limitLow[i]) s=std::max(s,get(c.low[i]));
                if (c.limitHigh[i]) s=std::min(s,get(c.high[i]));
                if (old[i]!=0) out.set(i,own.col(i)*(s/old[i]));
            }
            break;
        }
        case Constraint::LimitDistance: {
            const V3 delta=own.at()-target.at();
            const double distance=delta.length(), limit=get(c.amount);
            double wanted=distance;
            if (c.mode=="LIMITDIST_ONSURFACE") wanted=limit;
            else if (c.mode=="LIMITDIST_OUTSIDE") wanted=std::max(distance,limit);
            else wanted=std::min(distance,limit);
            if (distance>0) out.set(3,target.at()+delta*(wanted/distance));
            break;
        }
        case Constraint::Transform: out=transformed(c,own,target,ownerOrder); break;
        case Constraint::ChildOf: {
            bool all=true;
            for (bool u : c.use) all=all && u;
            const M4 back=c.own==1 && owner.kind==Ref::Bone ? worldInverse : M4();
            if (all) { out=back*target*c.inverse*own; break; }
            auto part=[&](const M4& m, int order) {
                V3 move=m.at(), e=toEuler(m.rotation(),order), size=m.size();
                for (int i=0; i<3; ++i) {
                    if (!c.use[i]) move[i]=0;
                    if (!c.use[3+i]) e[i]=0;
                    if (!c.use[6+i]) size[i]=1;
                }
                return fromEuler(e,order).scaled(size).moved(move);
            };
            out=part(target,orderOf(c.target))*part(c.inverse,ownerOrder)*own;
            V3 p=out.at();
            for (int i=0; i<3; ++i) if (!c.use[i]) p[i]=own.at()[i];
            out=back*out.moved(p);
            break;
        }
        case Constraint::StretchTo: out=stretched(c,own,target); break;
        case Constraint::DampedTrack: {
            V3 axis=own.rotation().col(c.axis)*(c.negative ? -1 : 1);
            const V3 way=target.at()-own.at();
            if (way.length()<1e-12) break;
            V3 normal=axis.cross(way.unit());
            const double angle=std::atan2(normal.length(),axis.dot(way.unit()));
            if (normal.length()<1e-9) {
                if (angle<1) break;
                normal=own.rotation().col((c.axis+1)%3).cross(axis); // Opposite directions turn around a free axis
            }
            out=(M4::around(normal,angle)*own.moved({})).moved(own.at());
            break;
        }
        case Constraint::TrackTo: {
            V3 way=(own.at()-target.at()).unit();
            if (way.length()==0) break;
            const V3 up=c.flag ? target.rotation().col(2) : V3{0,0,1};
            // Build axes that look along -way, then assign them to the tracked and upward axis
            const V3 forward=way*-1;
            V3 side=forward.cross(up);
            if (side.length()<1e-6) side=forward.cross(V3{0,1,0});
            side=side.unit();
            const V3 top=side.cross(forward).unit();
            M4 r;
            const V3 main=c.negative ? way : forward;
            r.set(c.axis,main);
            r.set(c.up,top);
            const int last=3-c.axis-c.up;
            if (c.up==c.axis) break;
            r.set(last,(last==(c.axis+1)%3) ? top.cross(main) : main.cross(top));
            if (last==(c.up+1)%3) r.set(last,main.cross(top)*((c.axis+1)%3==c.up ? 1 : -1));
            if (r.det()<0) r.set(last,r.col(last)*-1);
            out=r.scaled(own.size()).moved(own.at());
            break;
        }
        case Constraint::LockedTrack: {
            const M4 axes=own.rotation();
            const V3 lock=axes.col(c.up);
            V3 way=target.at()-own.at();
            way=way-lock*way.dot(lock);
            if (way.length()<1e-9 || c.axis==c.up) break;
            M4 r;
            const int last=3-c.axis-c.up;
            const V3 main=way.unit()*(c.negative ? -1 : 1);
            r.set(c.up,lock);
            r.set(c.axis,main);
            r.set(last,(c.axis+1)%3==c.up ? main.cross(lock) : lock.cross(main));
            out=r.scaled(own.size()).moved(own.at());
            break;
        }
        case Constraint::MaintainVolume: {
            const V3 size=own.size();
            const double volume=get(c.amount), free=size[c.axis];
            double factor=1;
            if (c.mode=="STRICT" && free!=0) factor=std::sqrt(std::abs(volume/(size.x*size.y*size.z)));
            else if (c.mode=="UNIFORM" && free!=0) factor=std::sqrt(std::abs(volume/(free*free*free)));
            else if (free!=0) factor=std::sqrt(std::abs(volume/free));
            for (int i=0; i<3; ++i) if (i!=c.axis) out.set(i,own.col(i)*factor);
            break;
        }
        case Constraint::Armature: out=followed(c,owner,own); break;
        case Constraint::Floor: {
            M4 plane=target;
            if (!c.flag) plane=M4::translation(target.at());
            M4 local=plane.inverse()*own;
            V3 p=local.at();
            const double edge=get(c.amount);
            const double side=c.negative ? -1 : 1;
            if (p[c.axis]*side<edge*side) { p[c.axis]=edge; local.set(3,p); out=plane*local; }
            break;
        }
        case Constraint::Pivot: {
            V3 pivot, offset{get(c.low[0]),get(c.low[1]),get(c.low[2])};
            if (c.target.kind!=Ref::None) pivot=target.at()+offset;
            else pivot=c.flag ? own.at()+offset : offset;
            const V3 e=toEuler(own.rotation(),ownerOrder);
            bool active=c.mode=="ALWAYS_ACTIVE";
            if (!active && (c.mode.endsWith("X") || c.mode.endsWith("Y") || c.mode.endsWith("Z"))) {
                const double angle=e[c.mode[c.mode.size()-1].toLatin1()-'X'];
                active=c.mode.startsWith("N") ? angle<0 : angle>0;
            }
            if (!active) break;
            const M4 turn=own.rotation().moved({});
            const Quat q=Quat::from(turn);
            // Only the part across the rotation axis moves the owner
            const V3 axis=V3{q.x,q.y,q.z}.unit(), delta=pivot-own.at();
            pivot=pivot-axis*delta.dot(axis);
            out.set(3,pivot+turn.turn(own.at()-pivot));
            break;
        }
        case Constraint::Action: {
            const auto& samples=actions[c.samples];
            double t=0;
            if (c.timed) t=get(c.time);
            else {
                const int axis=c.source.isEmpty() ? 0 : c.source[c.source.size()-1].toLatin1()-'X';
                double value;
                if (c.source.startsWith("LOC")) value=target.at()[axis];
                else if (c.source.startsWith("ROT")) value=toEuler(target.rotation(),orderOf(c.target))[axis]*180/pi;
                else value=target.size()[axis];
                const double low=get(c.low[0]), high=get(c.high[0]);
                t=high!=low ? (value-low)/(high-low) : 0;
            }
            t=qBound(0.,t,1.)*(samples.size()-1);
            const int k=qMin(int(t),samples.size()-2);
            const M4 action=samples.size()<2 ? samples.value(0) : blend(samples[k],samples[k+1],t-k);
            if (owner.kind!=Ref::Bone) break;
            out=c.mix.startsWith("BEFORE") ? action*own : own*action;
            break;
        }
        default: break;
        }
        return out;
    }

    M4 transformed(const Constraint& c, const M4& own, const M4& target, int ownerOrder) const
    {
        using namespace BlenderMath;
        V3 value;
        if (c.source=="LOCATION") value=target.at();
        else if (c.source=="SCALE") value=target.size();
        else value=angles(target,c.mode,ownerOrder,true);
        V3 mapped;
        for (int i=0; i<3; ++i) {
            const int from=c.axes[i];
            const double low=get(c.low[from]), high=get(c.high[from]), range=high-low;
            double x=value[from];
            // A reversed range only ever gives one of its ends
            if (!c.extrapolate) x=x<low ? low : x>high ? high : x;
            const double t=range!=0 ? (x-low)/range : 0;
            mapped[i]=get(c.toLow[i])+t*(get(c.toHigh[i])-get(c.toLow[i]));
        }
        M4 out=own;
        if (c.result=="LOCATION") out.set(3,c.mix=="ADD" ? own.at()+mapped : mapped);
        else if (c.result=="SCALE") {
            const M4 axes=own.rotation().moved(own.at());
            out=axes.scaled(c.mix=="MULTIPLY" ? mul(own.size(),mapped) : mapped);
        } else {
            const int order=c.order>=0 ? c.order : ownerOrder;
            M4 turn;
            if (c.mix=="ADD") turn=fromEuler(toEuler(own.rotation(),order)+mapped,order);
            else {
                turn=fromEuler(mapped,order);
                if (c.mix=="BEFORE") turn=turn*own.rotation().moved({});
                if (c.mix=="AFTER") turn=own.rotation().moved({})*turn;
            }
            out=turn.scaled(own.size()).moved(own.at());
        }
        return out;
    }

    // Rotation of a matrix as three channels. Mapping constraints want angles
    // where drivers read the plain quaternion
    static V3 angles(const M4& m, const QString& mode, int order, bool mapping)
    {
        using namespace BlenderMath;
        const M4 r=m.rotation().moved({});
        const bool twisting=mode.startsWith("SWING_TWIST");
        if (mode=="QUATERNION" || twisting) {
            Quat q=Quat::from(r);
            if (q.w<0) q=q*-1;
            V3 part{q.x,q.y,q.z};
            int axis=-1;
            double twist=0;
            if (twisting) {
                axis=mode[mode.size()-1].toLatin1()-'X';
                twist=2*std::atan2(part[axis],q.w);
                V3 around;
                around[axis]=1;
                q=Quat::from(r*M4::around(around,-twist));
                if (q.w<0) q=q*-1;
                part={q.x,q.y,q.z};
            }
            if (mapping || twisting) for (int i=0; i<3; ++i) part[i]=2*std::asin(qBound(-1.,part[i],1.));
            if (twisting) part[axis]=twist;
            return part;
        }
        static const char* orders[]={"XYZ","XZY","YXZ","YZX","ZXY","ZYX"};
        for (int i=0; i<6; ++i) if (mode==orders[i]) order=i;
        return toEuler(r,order);
    }

    M4 stretched(const Constraint& c, const M4& own, const M4& target) const
    {
        const V3 size=own.size();
        const M4 axes=own.rotation();
        const V3 way=target.at()-own.at();
        // Only the scale along the bone counts, so that its length stays right
        const double distance=size.y!=0 ? way.length()/size.y : way.length();
        if (distance<1e-12) return own;
        double rest=get(c.amount);
        if (rest==0) rest=distance;
        double bulge=std::pow(rest/distance,get(c.bulge));
        const double low=get(c.low[0]), high=get(c.low[1]), smooth=get(c.low[2]);
        auto soften=[&](double edge, double hard) {
            const double range=std::abs(edge-1), scale=range>0 ? 1/range : 0;
            const double soft=edge>=1 ? 1+range*std::atan((bulge-1)*scale)*2/BlenderMath::pi : 1-range*std::atan((1-bulge)*scale)*2/BlenderMath::pi;
            return hard+(soft-hard)*smooth;
        };
        if (bulge>1 && c.use[1]) { const double edge=std::max(high,1.); bulge=soften(edge,std::min(bulge,edge)); }
        if (bulge<1 && c.use[0]) { const double edge=qBound(0.,low,1.); bulge=soften(edge,std::max(bulge,edge)); }
        V3 scale{1,distance/rest,1};
        if (c.mix=="VOLUME_XZX") scale.x=scale.z=std::sqrt(bulge);
        else if (c.mix=="VOLUME_X") scale.x=bulge;
        else if (c.mix=="VOLUME_Z") scale.z=bulge;
        const V3 y=way.unit();
        M4 out;
        out.set(1,y);
        if (c.mode=="SWING_Y") { const M4 even=BlenderMath::straighten(own,1).moved({}); out=M4::between(even.col(1),y)*even; }
        else if (c.mode=="PLANE_Z") {
            V3 x=y.cross(axes.col(2)).unit();
            out.set(0,x);
            out.set(2,x.cross(y).unit());
        } else {
            V3 z=axes.col(0).cross(y).unit();
            out.set(2,z);
            out.set(0,y.cross(z).unit());
        }
        return out.scaled(mul(scale,size)).moved(own.at());
    }

    // The Armature constraint: deform the owner like a vertex at its head
    M4 followed(const Constraint& c, const Ref& owner, const M4& own) const
    {
        if (owner.kind!=Ref::Bone) return own;
        M4 sum;
        for (double& v : sum.m) v=0;
        double total=0;
        for (const auto& t : c.targets) {
            const double weight=get(t.weight);
            if (weight<=0) continue;
            const M4 delta=pose[t.ref.index]*bones[t.ref.index].restInverse;
            for (int i=0; i<16; ++i) sum.m[i]+=delta.m[i]*weight;
            total+=weight;
        }
        if (total<=0) return own;
        for (double& v : sum.m) v/=total;
        return world*sum*worldInverse*own;
    }

    // ------------------------------------------------------------ drivers

    double evaluate(const Driver& d, int i, const QVector<double>& values) const
    {
        const Term& t=d.terms[i];
        auto arg=[&](int k) { return k<t.args.size() ? evaluate(d,t.args[k],values) : 0.; };
        switch (t.op) {
        case Term::Constant: return t.value;
        case Term::Var: return values[t.args[0]];
        case Term::Add: return arg(0)+arg(1);
        case Term::Sub: return arg(0)-arg(1);
        case Term::Mul: return arg(0)*arg(1);
        case Term::Div: { const double b=arg(1); return b!=0 ? arg(0)/b : 0; }
        case Term::Mod: { const double b=arg(1); return b!=0 ? arg(0)-b*std::floor(arg(0)/b) : 0; }
        case Term::FloorDiv: { const double b=arg(1); return b!=0 ? std::floor(arg(0)/b) : 0; }
        case Term::Pow: return std::pow(arg(0),arg(1));
        case Term::Less: return arg(0)<arg(1);
        case Term::LessEqual: return arg(0)<=arg(1);
        case Term::More: return arg(0)>arg(1);
        case Term::MoreEqual: return arg(0)>=arg(1);
        case Term::Equal: return arg(0)==arg(1);
        case Term::Different: return arg(0)!=arg(1);
        case Term::Or: { double v=0; for (int k=0; k<t.args.size() && v==0; ++k) v=arg(k); return v; }
        case Term::And: { double v=1; for (int k=0; k<t.args.size() && v!=0; ++k) v=arg(k); return v; }
        case Term::Not: return arg(0)==0;
        case Term::If: return arg(0)!=0 ? arg(1) : arg(2);
        case Term::Sum: { double v=0; for (int k=0; k<t.args.size(); ++k) v+=arg(k); return v; }
        case Term::Min: { double v=arg(0); for (int k=1; k<t.args.size(); ++k) v=std::min(v,arg(k)); return v; }
        case Term::Max: { double v=arg(0); for (int k=1; k<t.args.size(); ++k) v=std::max(v,arg(k)); return v; }
        case Term::Abs: return std::abs(arg(0));
        case Term::Sin: return std::sin(arg(0));
        case Term::Cos: return std::cos(arg(0));
        case Term::Tan: return std::tan(arg(0));
        case Term::Asin: return std::asin(qBound(-1.,arg(0),1.));
        case Term::Acos: return std::acos(qBound(-1.,arg(0),1.));
        case Term::Atan: return std::atan(arg(0));
        case Term::Atan2: return std::atan2(arg(0),arg(1));
        case Term::Sqrt: return std::sqrt(std::max(0.,arg(0)));
        case Term::Exp: return std::exp(arg(0));
        case Term::Log: { const double v=arg(0); if (v<=0) return 0; return t.args.size()>1 ? std::log(v)/std::log(arg(1)) : std::log(v); }
        case Term::Floor: return std::floor(arg(0));
        case Term::Ceil: return std::ceil(arg(0));
        case Term::Round: { const double f=std::pow(10.,t.args.size()>1 ? arg(1) : 0); return std::nearbyint(arg(0)*f)/f; }
        case Term::Radians: return arg(0)*BlenderMath::pi/180;
        case Term::Degrees: return arg(0)*180/BlenderMath::pi;
        case Term::Fmod: { const double b=arg(1); return b!=0 ? std::fmod(arg(0),b) : 0; }
        case Term::Trunc: return std::trunc(arg(0));
        case Term::Bool: return arg(0)!=0;
        case Term::Same: return arg(0);
        case Term::Lerp: return arg(0)*(1-arg(2))+arg(1)*arg(2);
        case Term::Clamp: return t.args.size()>1 ? std::min(std::max(arg(0),arg(1)),arg(2)) : qBound(0.,arg(0),1.);
        case Term::Smoothstep: {
            const double a=arg(0), b=arg(1), x=b!=a ? qBound(0.,(arg(2)-a)/(b-a),1.) : 0;
            return x*x*(3-2*x);
        }
        }
        return 0;
    }

    // A target as a driver sees it: in the world, before constraints or after them
    M4 seen(const Ref& r, int space) const
    {
        if (r.kind==Ref::Bone) {
            if (space==0) return world*pose[r.index];
            return space==1 ? basis[r.index] : toLocal(r.index,pose[r.index]);
        }
        if (r.kind==Ref::Object) {
            if (space==0) return objectWorld[r.index];
            return space==1 && !objects[r.index].fixed ? objects[r.index].basis : objectFrame(r).inverse()*objectWorld[r.index];
        }
        return world;
    }

    double read(const Variable& v) const
    {
        using namespace BlenderMath;
        switch (v.kind) {
        case Variable::Value: return get(v.value);
        case Variable::Property: return propertyValues[v.index];
        case Variable::Channel: {
            const M4& m=basis[v.index];
            if (v.channel=="location") return m.at()[qMin(v.axis,2)];
            if (v.channel=="scale") return m.size()[qMin(v.axis,2)];
            if (v.channel=="rotation_euler") return toEuler(m.rotation(),v.order)[qMin(v.axis,2)];
            const Quat q=Quat::from(m.rotation());
            const double parts[4]={q.w,q.x,q.y,q.z};
            if (v.channel=="rotation_axis_angle" && v.axis==0) return 2*std::acos(qBound(-1.,q.w,1.));
            return parts[v.axis];
        }
        case Variable::Transform: {
            const M4 m=seen(v.target,v.space);
            const int axis=v.channel.isEmpty() ? 0 : v.channel[v.channel.size()-1].toLatin1()-'X';
            if (v.channel=="SCALE_AVG") return std::cbrt(std::abs(m.det()));
            if (v.channel.startsWith("LOC")) return m.at()[qBound(0,axis,2)];
            if (v.channel.startsWith("SCALE")) return m.size()[qBound(0,axis,2)]*(m.det()<0 ? -1 : 1);
            if (v.channel=="ROT_W") {
                // Only quaternions have a fourth channel
                if (v.mode=="QUATERNION") return std::abs(Quat::from(m.rotation()).w);
                if (!v.mode.startsWith("SWING_TWIST")) return 0;
                const Quat q=Quat::from(m.rotation());
                const double part[3]={q.x,q.y,q.z};
                return 2*std::acos(qBound(-1.,std::hypot(q.w,part[v.mode[v.mode.size()-1].toLatin1()-'X']),1.));
            }
            return angles(m,v.mode=="AUTO" ? QString() : v.mode,v.order,false)[qBound(0,axis,2)];
        }
        case Variable::Angle: {
            const Quat a=Quat::from(seen(v.target,0).rotation()), b=Quat::from(seen(v.second,0).rotation());
            return 2*std::acos(qBound(0.,std::abs(a.dot(b)),1.));
        }
        case Variable::Distance: return (seen(v.target,v.space).at()-seen(v.second,v.secondSpace).at()).length();
        }
        return 0;
    }

    double drive(const Driver& d) const
    {
        QVector<double> values;
        for (const auto& v : d.variables) values.append(read(v));
        double x=evaluate(d,d.root,values);
        if (d.line) x=x*d.slope+d.offset;
        else if (!d.wave.isEmpty()) {
            const double at=x*d.speed+d.phase;
            x=d.wave=="SIN" ? std::sin(at) : d.wave=="COS" ? std::cos(at) : d.wave=="TAN" ? std::tan(at) :
                d.wave=="SQRT" ? std::sqrt(std::max(0.,at)) : d.wave=="LN" ? (at>0 ? std::log(at) : 0) :
                std::abs(at)<1e-9 ? 1 : std::sin(BlenderMath::pi*at)/(BlenderMath::pi*at);
            x=x*d.size+d.offset;
        }
        else if (d.points.size()>1) {
            int k=int(std::upper_bound(d.points.begin(),d.points.end(),x,[](double a, const QPair<double,double>& p) { return a<p.first; })-d.points.begin());
            k=qBound(1,k,d.points.size()-1);
            const auto& a=d.points[k-1];
            const auto& b=d.points[k];
            x=a.second+(b.second-a.second)*(x-a.first)/(b.first-a.first);
        }
        return std::isfinite(x) ? x : 0;
    }

    // ------------------------------------------------------------------ IK

    // A joint turns freely (Ball), without twisting (Swing), bends and twists
    // (Elbow), around one axis (Hinge) or not at all
    struct Joint {
        enum Kind { Fixed, Hinge, Elbow, Swing, Ball } kind=Fixed;
        int bone=-1, axis=0;    // The axis that a hinge or an elbow bends around
        BlenderMath::M4 frame;  // Rest orientation relative to the joint before
        BlenderMath::M4 turn, next;
        BlenderMath::V3 offset; // From the end of the joint before, in that joint's axes
        double length=0, stretch=0, nextStretch=0;
        bool free[3]={}, held[4]={}, stretches=false;
        double angle=0, twist=0, nextAngle=0, nextTwist=0;
        double heldX=0, heldY=0, heldZ=0;
    };

    void solve(const Chain& chain)
    {
        // A bone is placed when the first chain that holds it is solved. Later
        // chains continue from the result
        QVector<int> waiting=chain.bones;
        for (const auto& s : chain.solves) {
            const Constraint& c=bones[s.first].constraints[s.second];
            for (int bone : c.chain) if (waiting.removeOne(bone)) place(bone);
            reach(c);
        }
        for (int bone : waiting) place(bone);
    }

    void reach(const Constraint& c)
    {
        using namespace BlenderMath;
        const double influence=qBound(0.,get(c.influence),1.);
        if (c.chain.isEmpty() || get(c.mute)>=.5 || influence==0 || c.target.kind==Ref::None || (!c.location && !c.rotation)) return;
        const int count=c.chain.size(), root=c.chain.first();
        const int above=bones[root].parent;
        QVector<Joint> joints(count);
        QVector<M4> original(count), channel(count);
        // The chain is solved in the space of its parent. Axes lose their scale
        // there but may stay slanted, like in Blender
        const M4 space=(above>=0 ? pose[above].rotation() : M4()).moved(pose[root].at());
        const M4 inside=space.inverse();
        V3 end=pose[root].at();
        for (int i=0; i<count; ++i) {
            Joint& j=joints[i];
            const Bone& b=bones[c.chain[i]];
            j.bone=c.chain[i];
            const M4 parent=b.parent>=0 ? pose[b.parent].rotation().moved({}) : M4(), now=pose[j.bone].rotation().moved({});
            channel[i]=b.parent>=0 ? pose[b.parent].inverse()*pose[j.bone] : pose[j.bone];
            j.frame=b.local.rotation().moved({});
            original[i]=j.turn=j.frame.inverse()*parent.inverse()*now;
            j.length=b.length*pose[j.bone].col(1).length();
            j.offset=parent.inverse().turn(pose[j.bone].at()-end);
            end=pose[j.bone].at()+pose[j.bone].col(1)*b.length;
            int free=0;
            for (int a=0; a<3; ++a) free+=j.free[a]=!b.ik.lock[a] && b.ik.stiffness[a]<1;
            j.stretches=c.stretch && b.ik.stretch>0;
            settle(j,free);
        }
        // The goal, pulled towards the current end while the influence is partial
        const M4 tip=inside*pose[c.chain.last()];
        const M4 goal=inside*worldInverse*worldOf(c.target,get(c.headTail));
        const V3 tipEnd=tip.at()+tip.col(1)*bones[c.chain.last()].length;
        const bool poled=c.pole.kind!=Ref::None && c.location;
        // With a pole the result is blended instead of the goal
        const double pull=poled ? 1 : influence;
        const V3 wanted=tipEnd+(goal.at()-tipEnd)*pull;
        M4 wantedTurn=straighten(goal,1).moved({});
        if (pull<1) wantedTurn=Quat::slerp(Quat::from(straighten(tip,1).moved({})),Quat::from(wantedTurn),pull).matrix();
        const V3 pole=poled ? inside.map(worldInverse.map(worldOf(c.pole).at())) : V3();
        M4 swing; // Rotates the chain as a whole

        auto points=[&](QVector<V3>& heads, QVector<M4>& turns) {
            V3 at;
            M4 axes=swing;
            heads.resize(count+1);
            turns.resize(count);
            for (int i=0; i<count; ++i) {
                at=at+(i ? axes.turn(joints[i].offset) : V3());
                axes=axes*joints[i].frame*joints[i].turn;
                heads[i]=at;
                turns[i]=axes;
                at=at+axes.col(1)*(joints[i].length+joints[i].stretch);
            }
            heads[count]=at;
        };
        QVector<V3> heads;
        QVector<M4> turns;
        auto look=[](const V3& way, const V3& up) {
            M4 m;
            const V3 side=way.cross(up).unit();
            m.set(0,side);
            m.set(1,side.cross(way));
            m.set(2,way*-1);
            return m;
        };
        if (poled) {
            // Face the goal with the chosen side of the first bone towards the pole
            points(heads,turns);
            const double angle=get(c.poleAngle);
            const V3 up=turns[0].col(0)*std::cos(angle)+turns[0].col(2)*std::sin(angle);
            const M4 from=look(heads[count].unit(),up), to=look(wanted.unit(),pole.unit());
            if (from.col(0).length()>0 && to.col(0).length()>0) swing=to*from.inverse();
        }
        iterate(c,joints,wanted,wantedTurn,points);
        // Hand the rotations back to the bones, which keep their own scale
        double before=1;
        for (int i=0; i<count; ++i) {
            const int b=joints[i].bone;
            M4 now=joints[i].turn;
            if (i==0) now=joints[0].frame.inverse()*swing*joints[0].frame*now;
            M4 change;
            for (int k=0; k<3; ++k)
                for (int r=0; r<3; ++r) change.m[4*k+r]=original[i].col(r).dot(now.col(k));
            const double grown=joints[i].length>0 ? 1+joints[i].stretch/joints[i].length : 1;
            const double own=grown/before;
            before=grown;
            change=change.scaled({own,own,own});
            if (poled && influence<1) {
                const V3 size=change.size();
                change=Quat::slerp(Quat(),Quat::from(change.rotation()),influence).matrix()
                    .scaled({1+(size.x-1)*influence,1+(size.y-1)*influence,1+(size.z-1)*influence});
            }
            M4 m=bones[b].parent>=0 ? pose[bones[b].parent]*channel[i] : channel[i];
            const V3 size=m.size();
            m.set(0,m.col(0).unit()*size.y);
            m.set(2,m.col(2).unit()*size.y);
            m=m*change;
            m.set(0,m.col(0).unit()*(size.x*change.col(0).length()));
            m.set(2,m.col(2).unit()*(size.z*change.col(2).length()));
            pose[b]=m;
        }
    }

    // Bring a joint into the form that its remaining freedom allows
    static void settle(Joint& j, int free)
    {
        using namespace BlenderMath;
        if (!free) return;
        j.kind=free==3 ? Joint::Ball : free==1 ? Joint::Hinge : j.free[1] ? Joint::Elbow : Joint::Swing;
        if (j.kind==Joint::Ball) return;
        j.axis=j.free[0] ? 0 : j.free[2] ? 2 : 1;
        const double* m=j.turn.m;
        j.twist=2*std::atan2(m[8]-m[2],m[0]+m[5]+m[10]+1);
        if (j.kind==Joint::Swing) { j.turn=j.turn*M4::around({0,1,0},-j.twist); return; }
        if (j.axis==1) j.angle=j.twist;
        else if (j.axis==0) j.angle=-std::atan2(m[9],m[10]);
        else j.angle=-std::atan2(m[4],m[0]);
        if (j.kind==Joint::Hinge) j.twist=0;
        j.turn=bent(j,j.angle,j.twist);
    }

    static M4 bent(const Joint& j, double angle, double twist)
    {
        V3 axis;
        axis[j.axis]=1;
        return M4::around(axis,angle)*M4::around({0,1,0},twist);
    }

    // Selectively damped least squares after Buss and Kim (2005). Redundant
    // chains have many answers, and the steps taken decide which one is found
    struct Column { int joint, axis; double value[6], weight, norm, change; bool held; };

    template<class Points> void iterate(const Constraint& c, QVector<Joint>& joints, const V3& wanted, const M4& wantedTurn,
        const Points& points) const
    {
        using namespace BlenderMath;
        double total=0;
        for (const Joint& j : qAsConst(joints)) total+=j.length+j.offset.length();
        if (total<=0) return;
        const int count=joints.size(), rows=(c.location ? 3 : 0)+(c.rotation ? 3 : 0);
        constexpr double most=pi/4;
        const double weights=(c.location ? c.weight : 0)+(c.rotation ? c.orient : 0);
        if (weights<=0) return;
        const double placing=c.weight/weights, turning=c.orient/weights;
        int parts=count;
        for (const Joint& j : qAsConst(joints)) parts+=j.stretches;
        QVector<V3> heads;
        QVector<M4> turns;
        for (int step=0; step<c.iterations; ++step) {
            points(heads,turns);
            double error[6]={};
            int row=0;
            if (c.location) {
                V3 e=(wanted-heads[count])*(1/total);
                const double furthest=.5/parts;
                if (e.length()>furthest) e=e*(furthest/e.length());
                for (int i=0; i<3; ++i) error[row++]=e[i]*placing;
            }
            if (c.rotation) {
                const M4 r=wantedTurn*turns[count-1].inverse();
                for (int i=0; i<3; ++i) error[row++]=.5*turning*(r.m[4*((i+1)%3)+(i+2)%3]-r.m[4*((i+2)%3)+(i+1)%3]);
            }
            QVector<Column> columns;
            for (int i=0; i<count; ++i) {
                Joint& j=joints[i];
                std::fill(j.held,j.held+4,false);
                const Limits& limits=bones[j.bone].ik;
                for (int a=0; a<4; ++a) {
                    if (a<3 ? !j.free[a] : !j.stretches) continue;
                    Column column{};
                    column.joint=i;
                    column.axis=a;
                    column.weight=1-qMin(.999,a<3 ? limits.stiffness[a] : 1-limits.stretch*limits.stretch);
                    column.norm=a<3 ? 1 : 100;
                    V3 axis=turns[i].col(a<3 ? a : 1);
                    // An elbow bends before it twists
                    if (j.kind==Joint::Elbow && a==j.axis) { V3 e; e[a]=1; axis=(turns[i]*M4::around({0,1,0},-j.twist)).turn(e); }
                    const V3 move=a<3 ? axis.cross(heads[count]-heads[i])*(1/total) : axis;
                    const double root=std::sqrt(column.weight);
                    int k=0;
                    if (c.location) for (int d=0; d<3; ++d) column.value[k++]=move[d]*placing*root;
                    if (c.rotation) for (int d=0; d<3; ++d) column.value[k++]=a<3 ? axis[d]*turning*root : 0;
                    columns.append(column);
                }
            }
            double largest=0;
            for (bool again=true; again;) {
                again=false;
                damped(columns,error,rows,most);
                // Whatever reaches a limit stops there, and the rest make up for it
                Joint* worst=nullptr;
                int part=0;
                double least=1e10;
                V3 rest;
                auto stop=[&](Joint& j, int axis, const V3& delta) {
                    for (Column& column : columns) {
                        if (&joints[column.joint]!=&j) continue;
                        const bool same=axis==column.axis || (j.kind>=Joint::Swing && axis!=1 && axis<3 && column.axis!=1 && column.axis<3);
                        if (!same || column.held) continue;
                        const double amount=(axis==3 ? delta.x : delta[column.axis])/std::sqrt(column.weight);
                        for (int r=0; r<rows; ++r) { error[r]-=column.value[r]*amount; column.value[r]=0; }
                        column.held=true;
                        column.change=0;
                        j.held[column.axis]=true;
                    }
                    again=true;
                };
                for (Joint& j : joints) {
                    V3 asked;
                    double grow=0;
                    for (const Column& column : qAsConst(columns))
                        if (&joints[column.joint]==&j) { if (column.axis<3) asked[column.axis]=column.change; else grow=column.change*total; }
                    V3 delta;
                    bool clamped[3]={};
                    advance(j,bones[j.bone].ik,asked,delta,clamped);
                    for (int a=0; a<3; ++a) {
                        if (!clamped[a] || j.held[a]) continue;
                        if (std::abs(delta[a])<1e-20) stop(j,a,delta);
                        else if (std::abs(delta[a])<least) { least=std::abs(delta[a]); worst=&j; part=a; rest=delta; }
                    }
                    if (j.stretches && !j.held[3]) {
                        j.nextStretch=j.stretch+grow;
                        const double lowest=.001*total-j.length;
                        if (j.nextStretch<lowest) {
                            j.nextStretch=lowest;
                            const double d=(lowest-j.stretch)/total;
                            if (std::abs(d)<least) { least=std::abs(d); worst=&j; part=3; rest={d,0,0}; }
                        }
                    }
                }
                if (worst) {
                    stop(*worst,part,rest);
                    largest=std::max(largest,least);
                }
            }
            for (const Column& column : qAsConst(columns)) if (!column.held) largest=std::max(largest,std::abs(column.change)*column.norm);
            for (Joint& j : joints) {
                j.turn=j.next;
                j.angle=j.nextAngle;
                j.twist=j.nextTwist;
                j.stretch=j.nextStretch;
            }
            if (largest<1e-3 && step>10) break;
        }
    }

    // Where a joint ends up after a step, and which of its limits it ran into
    static void advance(Joint& j, const Limits& limits, const V3& asked, V3& delta, bool* clamped)
    {
        using namespace BlenderMath;
        if (j.kind==Joint::Fixed) { j.next=j.turn; return; }
        auto bound=[&](int axis, double now, double change, double& next) {
            if (j.held[axis]) return;
            next=now+change;
            if (!limits.limit[axis] || (next>=limits.low[axis] && next<=limits.high[axis])) return;
            next=next>limits.high[axis] ? limits.high[axis] : limits.low[axis];
            delta[axis]=next-now;
            clamped[axis]=true;
        };
        if (j.kind==Joint::Hinge || j.kind==Joint::Elbow) {
            bound(j.axis,j.angle,asked[j.axis],j.nextAngle);
            if (j.kind==Joint::Elbow) bound(1,j.twist,asked.y,j.nextTwist);
            j.next=bent(j,j.nextAngle,j.nextTwist);
            return;
        }
        const bool ball=j.kind==Joint::Ball;
        if (j.held[0] && j.held[2] && (!ball || j.held[1])) return;
        j.next=asked.length()>1e-15 ? j.turn*M4::around(asked,asked.length()) : j.turn;
        auto twistOf=[](const M4& r) { return 2*std::atan2(r.m[8]-r.m[2],r.m[0]+r.m[5]+r.m[10]+1); };
        if (!ball) j.next=j.next*M4::around({0,1,0},-twistOf(j.next));
        if (!limits.limit[0] && !limits.limit[2] && !(ball && limits.limit[1])) return;
        // The swing is the sine of half its angle on each axis, and the twist an angle
        double twist=ball ? twistOf(j.next) : 0;
        const double root=std::sqrt(std::max(1e-20,2*(1+j.next.m[5])));
        double x=j.next.m[6]/root, z=-j.next.m[4]/root;
        if (j.held[0]) { x=j.heldX; z=j.heldZ; }
        if (j.held[1]) twist=j.heldY;
        auto half=[](double angle) { return std::sin(qBound(-pi,angle,pi)*.5); };
        const double low[2]={half(limits.low[0]),half(limits.low[2])}, high[2]={half(limits.high[0]),half(limits.high[2])};
        if (ball && limits.limit[1]) {
            const double kept=qBound(limits.low[1],twist,limits.high[1]);
            clamped[1]=kept!=twist;
            twist=kept;
        }
        bool leaning=false;
        if (limits.limit[0] && limits.limit[2]) leaning=oval(x,z,low,high);
        else if (limits.limit[0]) { const double kept=qBound(low[0],x,high[0]); leaning=kept!=x; x=kept; }
        else if (limits.limit[2]) { const double kept=qBound(low[1],z,high[1]); leaning=kept!=z; z=kept; }
        clamped[0]=clamped[2]=leaning;
        if (!leaning && !clamped[1] && !j.held[0] && !j.held[1]) return;
        const double sine=x*x+z*z;
        M4 lean=Quat{std::sqrt(std::max(0.,1-sine)),x,0,z}.unit().matrix();
        j.next=lean*M4::around({0,1,0},twist);
        if (!leaning && !clamped[1]) return;
        Quat q=Quat::from(j.turn.rotation().inverse()*j.next);
        if (q.w<0) q=q*-1;
        const V3 part{q.x,q.y,q.z};
        delta=part.unit()*(2*std::atan2(part.length(),q.w));
        if (!j.held[0] && leaning) { j.heldX=x; j.heldZ=z; }
        if (!j.held[1] && clamped[1]) j.heldY=twist;
    }

    // Limits on both sides of a swing form an oval
    static bool oval(double& x, double& z, const double* low, const double* high)
    {
        const double a=x<0 ? -low[0] : high[0], b=z<0 ? -low[1] : high[1], px=std::abs(x), pz=std::abs(z);
        double nx=px, nz=pz;
        if (std::abs(a)<1e-10 || std::abs(b)<1e-10) {
            nx=std::min(px,a);
            nz=std::min(pz,b);
        } else {
            const double ratio=px*px/(a*a)+pz*pz/(b*b);
            if (ratio>1) { nx=px/std::sqrt(ratio); nz=pz/std::sqrt(ratio); }
        }
        if (nx==px && nz==pz) return false;
        x=x<0 ? -nx : nx;
        z=z<0 ? -nz : nz;
        return true;
    }

    // One step: every direction of the error is damped by how far it would throw the joints
    template<class Columns> static void damped(Columns& columns, const double* error, int rows, double most)
    {
        double square[6][6]={}, axes[6][6]={};
        for (int r=0; r<rows; ++r) {
            axes[r][r]=1;
            for (int k=0; k<rows; ++k) for (const auto& column : columns) square[r][k]+=column.value[r]*column.value[k];
        }
        // Eigenvectors of J Jt are the left singular vectors of J
        for (int sweep=0; sweep<30; ++sweep) {
            double rest=0;
            for (int r=0; r<rows; ++r) for (int k=r+1; k<rows; ++k) rest+=square[r][k]*square[r][k];
            if (rest<1e-30) break;
            for (int r=0; r<rows; ++r)
                for (int k=r+1; k<rows; ++k) {
                    if (std::abs(square[r][k])<1e-300) continue;
                    const double angle=.5*std::atan2(2*square[r][k],square[k][k]-square[r][r]), co=std::cos(angle), si=std::sin(angle);
                    for (int d=0; d<rows; ++d) { const double a=square[d][r], b=square[d][k]; square[d][r]=co*a-si*b; square[d][k]=si*a+co*b; }
                    for (int d=0; d<rows; ++d) { const double a=square[r][d], b=square[k][d]; square[r][d]=co*a-si*b; square[k][d]=si*a+co*b; }
                    for (int d=0; d<rows; ++d) { const double a=axes[d][r], b=axes[d][k]; axes[d][r]=co*a-si*b; axes[d][k]=si*a+co*b; }
                }
        }
        QVector<double> total(columns.size(),0), part(columns.size());
        for (int i=0; i<rows; ++i) {
            const double value=std::sqrt(std::max(0.,square[i][i]));
            if (value<=1e-8) continue;
            double alpha=0, reach=0;
            for (int r=0; r<rows; r+=3) {
                alpha+=axes[r][i]*error[r]+axes[r+1][i]*error[r+1]+axes[r+2][i]*error[r+2];
                reach+=std::sqrt(axes[r][i]*axes[r][i]+axes[r+1][i]*axes[r+1][i]+axes[r+2][i]*axes[r+2][i]);
            }
            double motion=0, biggest=0;
            for (int k=0; k<columns.size(); ++k) {
                const auto& column=columns[k];
                double v=0, size=0;
                for (int r=0; r<rows; ++r) v+=column.value[r]*axes[r][i];
                for (int r=0; r<rows; r+=3) size+=std::sqrt(column.value[r]*column.value[r]+column.value[r+1]*column.value[r+1]+column.value[r+2]*column.value[r+2]);
                v/=value;
                motion+=std::abs(v)*size;
                part[k]=v*alpha/value;
                biggest=std::max(biggest,std::abs(part[k])*std::sqrt(column.weight));
            }
            motion/=value;
            const double allowed=reach<motion ? most*reach/motion : most;
            const double damp=.8*(allowed<biggest ? allowed/biggest : 1);
            for (int k=0; k<columns.size(); ++k) total[k]+=part[k]*damp;
        }
        double highest=0;
        for (int k=0; k<columns.size(); ++k) {
            total[k]*=columns[k].weight;
            if (!columns[k].held) highest=std::max(highest,std::abs(total[k]));
        }
        const double shrink=highest>most ? most/(most+highest) : 1;
        for (int k=0; k<columns.size(); ++k) if (!columns[k].held) columns[k].change=total[k]*shrink;
    }

    // -------------------------------------------------------- bendy bones

    // Sections along a bendy bone in its own space, at rest or as posed
    QVector<M4> curve(int i, bool resting) const
    {
        using namespace BlenderMath;
        const Bone& bone=bones[i];
        const Bendy& b=bendies[bone.bendy];
        const M4 own=resting ? bone.rest : pose[i];
        const V3 size=resting ? V3{1,1,1} : own.size();
        const bool sized=std::abs(size.x-1)>1e-6 || std::abs(size.y-1)>1e-6 || std::abs(size.z-1)>1e-6;
        const M4 inverse=(sized ? own.rotation().moved(own.at()) : own).inverse();
        const double length=bone.length*size.y;
        auto tailOf=[&](int k, bool rest) {
            const M4& m=rest ? bones[k].rest : pose[k];
            return m.at()+m.col(1)*bones[k].length;
        };
        auto value=[&](int k) { return b.rest[k]+(resting ? 0 : get(b.pose[k])); };
        double ease[2]={value(0),value(1)}, roll[2]={value(2),value(3)};
        double bendX[2]={value(4),value(6)}, bendZ[2]={value(5),value(7)};
        V3 scale[2];
        for (int k=0; k<6; ++k) scale[k/3][k%3]=b.restScale[k]*(resting ? 1 : get(b.poseScale[k]));
        V3 tangent[2]={{0,1,0},{0,1,0}};
        double turn[2]={0,0};
        for (int side=0; side<2; ++side) {
            const int h=b.handles[side];
            if (h<0) continue;
            const M4& handle=resting ? bones[h].rest : pose[h];
            V3 point;
            bool joined=false;
            const V3 corner=side ? tailOf(i,resting) : own.at();
            if (b.types[side]=="RELATIVE") point=resting ? corner : side ? corner+(handle.at()-bones[h].rest.at()) : corner-(handle.at()-bones[h].rest.at());
            else if (b.types[side]=="TANGENT") point=side ? corner+(tailOf(h,resting)-handle.at()) : corner-(tailOf(h,resting)-handle.at());
            else {
                // Neighbouring bendy bones flow into each other
                joined=bones[h].bendy>=0;
                point=side ? tailOf(h,resting) : handle.at();
            }
            V3 way=inverse.map(point);
            if (side) { if (!joined) way.y-=length; }
            else if (joined) way.y-=length;
            way=way.length()<1e-5*length ? V3{0,side ? 1. : -1.,0} : way.unit();
            if (!side) way=way*-1;
            tangent[side]=way;
            if (!joined) turn[side]=rollAround(inverse*handle,way);
            if (!resting) {
                const V3 s=handle.size();
                for (int k=0; k<3; ++k) if (b.handleScale[side][k]) scale[side][k]*=s[k];
                if (b.handleScale[side][3]) ease[side]*=s.y;
            }
        }
        if (b.endRoll && b.handles[0]>=0 && bones[b.handles[0]].bendy>=0) {
            const Bendy& other=bendies[bones[b.handles[0]].bendy];
            roll[0]+=other.rest[3]+(resting ? 0 : get(other.pose[3]));
        }
        if (b.scaleEasing)
            for (int side=0; side<2; ++side) { ease[side]*=scale[side].y; bendX[side]*=scale[side].y; bendZ[side]*=scale[side].y; }
        // Handle lengths that make two equal tangents a circle
        const double angle=std::acos(qBound(-1.,tangent[0].dot(tangent[1]),1.));
        const double circle=angle<1e-3 ? 1./3 : angle>pi-1e-3 ? 2./3 : (4./3)*std::tan(angle/4)/(2*std::sin(angle/2));
        V3 control[4];
        control[3]={0,length,0};
        control[1]=tangent[0]*(ease[0]*length*circle);
        control[2]=tangent[1]*(-ease[1]*length*circle);
        control[1]=control[1]+V3{bendX[0]*size.x,0,bendZ[0]*size.z};
        control[2]=control[2]+V3{bendX[1]*size.x,0,bendZ[1]*size.z}+control[3];
        for (int side=0; side<2; ++side) turn[side]+=roll[side];
        auto at=[&](double t, V3& direction) {
            const double u=1-t;
            direction=((control[1]-control[0])*(u*u)+(control[2]-control[1])*(2*u*t)+(control[3]-control[2])*(t*t))*3;
            return control[0]*(u*u*u)+control[1]*(3*u*u*t)+control[2]*(3*u*t*t)+control[3]*(t*t*t);
        };
        // Equal steps along the curve
        constexpr int fine=32;
        double distance[fine+1]={};
        V3 previous, unused;
        for (int k=1; k<=fine; ++k) {
            const V3 p=at(k/double(fine),unused);
            distance[k]=distance[k-1]+(p-previous).length();
            previous=p;
        }
        QVector<M4> out(b.segments+1);
        for (int k=0; k<=b.segments; ++k) {
            const double fraction=k/double(b.segments), goal=distance[fine]*fraction;
            int n=1;
            while (n<fine && goal>distance[n]) ++n;
            const double span=distance[n]-distance[n-1];
            const double t=k==0 ? 0 : k==b.segments ? 1 : (n-(span>0 ? (distance[n]-goal)/span : 0))/fine;
            V3 direction;
            const V3 p=at(t,direction);
            if (k==0 || k==b.segments) {
                // Without a handle the next control point gives the direction
                const V3 second=k==0 ? control[2]-control[1] : control[2]-control[1];
                const double ratio=second.dot(second)>0 ? direction.dot(direction)/9/second.dot(second) : 1;
                if (ratio<1e-6) direction=direction+second*(3*(1-ratio*1e6));
            }
            M4 m=rollMatrix(direction,turn[0]+(turn[1]-turn[0])*fraction).moved(p);
            if (sized) m=M4().scaled({1/size.x,1/size.y,1/size.z})*m*M4().scaled(size);
            const V3 s=scale[0]+(scale[1]-scale[0])*fraction;
            m.set(0,m.col(0)*s.x);
            m.set(2,m.col(2)*s.z);
            out[k]=m;
        }
        return out;
    }
};
}
