#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QMatrix4x4>
#include <QVector4D>
#include <QQuaternion>
#include <QVector>
#include <QSet>
#include <cmath>
#include <utility>

namespace CppProject
{
struct BlenderControls
{
    using Mat = QMatrix4x4;
    using V = QVector3D;
    struct Limb {
        int upper, lower, target, pole, end, twist, base, root, roll, tip;
        bool ik, stretch;
        QVector<int> spline;
        float maxBend=3.14159265f;
        bool lockEnd=true; // IK target also turns the hand/foot
        QVector<int> hand; // Finger bones hanging from the wrist cage sample
        int influence=-1;  // Property that blends from FK to IK, or -1 for the modes of earlier exports
        QVector<V> shifts;  // Sideways movement by the arm type
        V shiftWide;        // The same for one unit of body width
        QVector<int> below; // The base and every bone that hangs from it
        V foldAxis;         // Hinge of the elbow or knee
        QVector<float> foldAngles;
        QVector<QVector<Mat>> foldFixes; // Per angle, what a plain hinge misses at each spline bone
        QVector<QVector<Mat>> smoothFixes; // The same for a completely smooth bend
        QVector<float> foldCrease; // Per angle, the strength of the crease correction
        float crease=0;
    };
    struct Property {
        QString key; float low, high, initial, step;
        QStringList choices; // Names of the values, or of the bits when it is a set of flags
        bool flags=false;
    };
    QVector<Property> properties;
    QVector<float> values; // Keyed values of the properties
    int widthProperty=-1, armProperty=-1, smoothProperty=-1, bendProperty=-1, blushProperty=-1, sizeProperty=-1;
    float sizes[2]={1,1}; // Scale of the rig with its own and with Minecraft proportions
    int inner=0;          // Bones without a track, they are behind all others

    int propertyIndex(const QString& key) const
    {
        for (int i=0; i<properties.size(); ++i)
            if (properties[i].key==key) return i;
        return -1;
    }

    float propertyValue(int i, float fallback=0) const { return i>=0 && i<values.size() ? values[i] : fallback; }

    // A factor of something recorded that fades in between two values of a property
    struct Gain { int property; float none, all; };
    using Gains=QVector<Gain>;

    Gains readGains(const QJsonValue& list) const
    {
        Gains result;
        for (auto value : list.toArray()) {
            const auto a=value.toArray();
            const Gain gain{a.size()==3 ? a[0].toInt(-1) : -1,float(a[1].toDouble()),float(a[2].toDouble())};
            if (gain.property>=0 && gain.property<properties.size() && gain.none!=gain.all) result.append(gain);
        }
        return result;
    }

    float gained(const Gains& gains) const
    {
        float result=1;
        for (const Gain& g : gains) result*=qBound(0.f,(values[g.property]-g.none)/(g.all-g.none),1.f);
        return result;
    }

    // What a property has to be for something to exist: one of the values in a
    // mask (0), a set bit (1) or more than a bound (2)
    struct Rule { int property, kind; int operand; };
    using Rules=QVector<Rule>;

    Rules readRules(const QJsonValue& list) const
    {
        Rules result;
        for (auto value : list.toArray()) {
            const auto a=value.toArray();
            if (a.size()==3 && a[0].toInt(-1)>=0 && a[0].toInt()<properties.size())
                result.append(Rule{a[0].toInt(),a[1].toInt(),a[2].toInt()});
        }
        return result;
    }

    bool met(const Rules& rules) const
    {
        for (const Rule& rule : rules) {
            const float value=values[rule.property];
            const int whole=qBound(0,qRound(value),1<<20);
            if (rule.kind==0 && (whole>30 || !(rule.operand>>whole&1))) return false;
            if (rule.kind==1 && !(whole>>qBound(0,rule.operand,20)&1)) return false;
            if (rule.kind==2 && value<=rule.operand+.0005f) return false;
        }
        return true;
    }

    // Corners of the mesh that only exist with some settings, and such handles
    struct Part { int start, end; Rules rules; };
    QVector<Part> parts;
    QHash<int,Rules> handleRules;
    // Movement of mesh corners by a body setting, or by a stretched head or torso
    struct Shape {
        int property=-1;
        bool head=false;
        float start=0, end=0, base=0; // The mesh was exported with the base value
        Gains gains;
        QHash<int,int> corners;
        QVector<V> offsets;
        float value=0;
    };
    QVector<Shape> shapes;
    // Limbs as they were last evaluated, to hand their pose from one system to the other
    struct Solved { Mat base, upper, lower, end, root, target, roll; float blend=0; };
    QVector<Solved> solved;
    // Clip after adding manual and sampled offsets, in head rest space
    struct MouthBounds {
        V low, high;
        bool valid=false;
        void include(const V& point) {
            if (!valid) { low=high=point; valid=true; return; }
            for (int k=0;k<3;++k) {
                low[k]=qMin(low[k],point[k]);
                high[k]=qMax(high[k],point[k]);
            }
        }
        V clipTongue(V point) const {
            if (valid) point.setZ(qBound(low.z(),point.z(),high.z()));
            return point;
        }
        V clip(V point) const {
            if (valid)
                for (int k=0;k<3;++k) point[k]=qBound(low[k],point[k],high[k]);
            return point;
        }
    };
    struct MouthSegment {
        int bone, round;
        V sourceMin, sourceMax, targetMin, targetMax;
    };
    struct FacialMapping {
        int bone, source, parent, inputAxis, outputAxis;
        float sourceMin, sourceMax, targetMin, targetMax;
        bool extrapolate;
        int inputType; // 0 location, 1 rotation, 2 scale
        bool scale;    // Resizes the bone instead of moving it
        int blink, blinkParent; // A blink of this control takes the movement away
    };
    QVector<Limb> limbs;
    QVector<MouthSegment> mouthSegments;
    QVector<FacialMapping> facialMappings;
    float teethFollow=0;
    QVector<QVector4D> lipMotion, teethMotion; // Ranges of the mouth control and their results
    QVector<int> face;
    QHash<QString,int> drivers;
    QVector<Mat> rest;
    QHash<int,Mat> display;
    QHash<int,int> modes;
    QHash<int,bool> stretchModes;
    int head=-1, squish=-1, chest=-1, torso=-1;

    struct MorphGrid {
        // Facial shapes evaluated by Blender for a grid of control
        // positions. Offsets are relative to the neutral pose, in rest space.
        int morphControl=-1, morphParent=-1, morphHead=-1;
        QVector<float> morphX, morphY;
        QVector<QPair<int,float>> morphActive; // Shapes the current pose blends
        QVector<bool> morphStill; // Shapes without any offset
        QHash<int,int> morphCorners;
        QVector<QVector<V>> morphShapes, morphUvs; // UV offsets use x and y
        Mat morphRest;
        QVector<int> morphFollow;
        QHash<int,QVector<V>> morphHandles; // Where each shape puts the other controls
        QVector<QPair<int,int>> morphBlinks; // Blink controls of both eyes and their parents
        QHash<int,int> handleSides;
        QVector<int> morphSides; // Eye that each slot belongs to
        Mat blinkRest[2];
        float shut[2]={0,0};     // How far both eyes are closed
        Gains gains;             // Settings that this grid depends on
        int morphCount=0;        // Shapes with open eyes, those with shut eyes follow
        bool morphTurning=false; // The horizontal positions are angles of the control

        void loadMorph(const QJsonObject& morph, const QVector<Mat>& bind)
        {
            int control=morph["control"].toInt(-1), parent=morph["parent"].toInt(-1), owner=morph["head"].toInt(-1);
            auto x=morph["x"].toArray(), y=morph["y"].toArray(), shapes=morph["shapes"].toArray();
            auto corners=morph["corners"].toArray(), slotList=morph["slots"].toArray();
            if (control<0 || control>=bind.size() || parent>=bind.size() || owner<0 || owner>=bind.size() ||
                x.size()<2 || y.size()<2 || x.size()>17 || y.size()>17 ||
                corners.size()!=slotList.size()) return;
            morphCount=x.size()*y.size();
            morphTurning=morph["turning"].toBool();
            for (auto value : morph["blinks"].toArray()) {
                const auto pair=value.toArray();
                const int blink=pair[0].toInt(-1), frame=pair[1].toInt(-1);
                if (blink<0 || frame<0 || blink>=bind.size() || frame>=bind.size() || morphBlinks.size()>1) return;
                blinkRest[morphBlinks.size()]=bind[blink].inverted();
                morphBlinks.append(qMakePair(blink,frame));
            }
            if (shapes.size()!=morphCount*(morphBlinks.isEmpty() ? 1 : 2)) return;
            for (auto value : morph["sides"].toArray()) morphSides.append(qBound(0,value.toInt(),1));
            morphX.clear();
            morphY.clear();
            for (auto value : x) morphX.append(float(value.toDouble()));
            for (auto value : y) morphY.append(float(value.toDouble()));
            for (auto value : morph["handles"].toArray()) {
                const auto path=value.toObject()["path"].toArray();
                const int bone=value.toObject()["bone"].toInt(-1);
                if (bone<0 || bone>=bind.size() || path.size()!=3*shapes.size()) continue;
                handleSides[bone]=qBound(0,value.toObject()["side"].toInt(),1);
                QVector<V>& places=morphHandles[bone];
                for (int i=0; i+2<path.size(); i+=3)
                    places.append(V(path[i].toDouble(),path[i+1].toDouble(),path[i+2].toDouble()));
            }
            const int size=shapes[0].toArray().size();
            if (morphBlinks.size()==1 || (!morphBlinks.isEmpty() && morphSides.size()!=size/5)) return;
            for (auto value : shapes) {
                auto flat=value.toArray();
                if (flat.size()!=size || size%5) { morphShapes.clear(); morphUvs.clear(); return; }
                QVector<V> shape(size/5), uv(size/5);
                bool still=true;
                for (int i=0; i<shape.size(); ++i) {
                    auto number=[&](int k) { return float(flat[5*i+k].toDouble()); };
                    shape[i]=V(number(0),number(1),number(2));
                    uv[i]=V(number(3),number(4),0);
                    still=still && shape[i].isNull() && uv[i].isNull();
                }
                for (const auto& places : qAsConst(morphHandles)) still=still && places[morphStill.size()].isNull();
                morphStill.append(still);
                morphShapes.append(shape);
                morphUvs.append(uv);
            }
            for (int i=0; i<corners.size(); ++i) {
                int slot=slotList[i].toInt(-1);
                if (slot>=0 && slot<size/5) morphCorners.insert(corners[i].toInt(-1),slot);
            }
            for (auto value : morph["follow"].toArray()) {
                int bone=value.toInt(-1);
                if (bone>=0 && bone<bind.size()) morphFollow.append(bone);
            }
            morphControl=control;
            morphParent=parent;
            morphHead=owner;
            morphRest=bind[control].inverted();
        }

        // Movement of other controls, before they follow the head
        void addHandles(QHash<int,V>& moved) const
        {
            for (auto it=morphHandles.begin(); it!=morphHandles.end(); ++it)
                for (const auto& shape : morphActive) moved[it.key()]+=closed(it.value(),shape.first,handleSides.value(it.key()))*shape.second;
        }

        // Bilinear weights of the sampled shapes for the current control position
        void weighMorph(const QVector<Mat>& palette, float gain=1)
        {
            if (morphControl<0) return;
            morphActive.clear();
            if (gain<=0) return;
            V pivot=morphRest.column(3).toVector3D();
            Mat frame=(morphParent>=0 ? palette[morphParent] : Mat())*morphRest;
            V drag=frame.inverted().map(palette[morphControl].map(pivot));
            if (morphTurning) {
                const Mat own=frame.inverted()*palette[morphControl]*morphRest;
                drag=V(std::atan2(own(1,0),own(0,0))*57.2957795f,0,0);
            }
            auto axis=[](float value,const QVector<float>& grid) {
                QVector<float> weight(grid.size(),0);
                int low=0;
                while (low<grid.size()-2 && value>=grid[low+1]) ++low;
                float span=grid[low+1]-grid[low];
                float t=std::abs(span)<.00001f ? 0.f : qBound(0.f,(value-grid[low])/span,1.f);
                weight[low]=1-t;
                weight[low+1]=t;
                return weight;
            };
            for (int i=0; i<morphBlinks.size(); ++i) {
                const V at=blinkRest[i].column(3).toVector3D();
                const Mat place=palette[morphBlinks[i].second]*blinkRest[i];
                shut[i]=qBound(0.f,-place.inverted().map(palette[morphBlinks[i].first].map(at)).y()/3.2f,1.f);
            }
            const auto x=axis(drag.x(),morphX), y=axis(drag.y(),morphY);
            for (int i=0; i<morphCount && i<morphStill.size(); ++i) {
                const float weight=x[i%x.size()]*y[i/x.size()]*gain;
                const bool still=morphStill[i] && (morphBlinks.isEmpty() || morphStill[i+morphCount]);
                if (!still && weight>.00001f) morphActive.append(qMakePair(i,weight));
            }
        }

        // Call after evaluate: face bones outside the Head move rigidly with it
        void followHead(QVector<Mat>& palette) const
        {
            for (int bone : morphFollow) palette[bone]=palette[morphHead];
        }

        // Rest space offset of one mesh corner, before it follows the head
        V morphOffset(int corner) const { return blendMorph(morphShapes,corner); }

        // Texture offset of one mesh corner, in x and y
        V morphUv(int corner) const { return blendMorph(morphUvs,corner); }

        V blendMorph(const QVector<QVector<V>>& shapes,int corner) const
        {
            auto slot=morphCorners.constFind(corner);
            return slot==morphCorners.constEnd() ? V() : blendSlot(shapes,slot.value());
        }

        V blendSlot(const QVector<QVector<V>>& shapes,int slot) const
        {
            V offset;
            const int side=morphBlinks.isEmpty() ? 0 : morphSides[slot];
            for (const auto& shape : morphActive) {
                const V open=shapes[shape.first][slot];
                offset+=(morphBlinks.isEmpty() ? open : open+(shapes[shape.first+morphCount][slot]-open)*shut[side])*shape.second;
            }
            return offset;
        }

        // One of the recorded values for how far an eye is closed
        V closed(const QVector<V>& values,int shape,int side) const
        {
            return morphBlinks.isEmpty() ? values[shape] : values[shape]+(values[shape+morphCount]-values[shape])*shut[side];
        }

    };
    // Skin UV projected from the front/sides of the head, like Blender's UV Project
    struct UvPlane { float u[4], v[4], low[2], high[2]; };
    QVector<UvPlane> uvPlanes;
    QHash<int,int> uvCorners;

    void loadProjection(const QJsonObject& projection)
    {
        uvPlanes.clear();
        uvCorners.clear();
        for (auto item : projection["planes"].toArray()) {
            const auto o=item.toObject();
            if (o["u"].toArray().size()!=4 || o["v"].toArray().size()!=4 ||
                o["min"].toArray().size()!=2 || o["max"].toArray().size()!=2) return;
            UvPlane plane;
            for (int i=0; i<4; ++i) {
                plane.u[i]=float(o["u"].toArray()[i].toDouble());
                plane.v[i]=float(o["v"].toArray()[i].toDouble());
            }
            for (int i=0; i<2; ++i) {
                plane.low[i]=float(o["min"].toArray()[i].toDouble());
                plane.high[i]=float(o["max"].toArray()[i].toDouble());
                if (plane.low[i]>plane.high[i]) return;
            }
            uvPlanes.append(plane);
        }
        const auto corners=projection["corners"].toArray(), ids=projection["ids"].toArray();
        for (int i=0; i<qMin(corners.size(),ids.size()); ++i) {
            const int id=ids[i].toInt(-1);
            if (id>=0 && id<uvPlanes.size()) uvCorners.insert(corners[i].toInt(-1),id);
        }
    }

    // point is the deformed position in head rest space. Texture V is flipped.
    bool projectUv(int corner,const V& point,V& uv) const
    {
        const auto found=uvCorners.constFind(corner);
        if (found==uvCorners.constEnd()) return false;
        projectPlane(found.value(),point,uv);
        return true;
    }

    void projectPlane(int id,const V& point,V& uv) const
    {
        const UvPlane& plane=uvPlanes[id];
        auto map=[&](const float* m) { return m[0]*point.x()+m[1]*point.y()+m[2]*point.z()+m[3]; };
        uv=V(qBound(plane.low[0],map(plane.u),plane.high[0]),
             1.f-qBound(plane.low[1],map(plane.v),plane.high[1]),0);
    }

    MorphGrid mouthGrid;
    QVector<MorphGrid> expressions;
    QHash<int,bool> sampled;
    void followHead(QVector<Mat>& palette) const { mouthGrid.followHead(palette); }
    V morphOffset(int corner) const { return mouthGrid.morphOffset(corner); }
    V morphUv(int corner) const { return mouthGrid.morphUv(corner); }

    // Blender Transformation constraints, used to pose the fingers
    struct ConstraintMap {
        int source, axes[3];
        bool sourceRotation, rotation, extrapolate;
        float sourceMin[3], sourceMax[3], targetMin[3], targetMax[3], influence;
    };
    struct Constrained {
        int bone;
        QVector<ConstraintMap> maps;
        QVector<int> children; // Every bone below this one
    };
    QVector<QVector<Constrained>> constrained; // By arm type, unless there is only one
    QVector<int> parents;

    void loadConstraints(const QJsonObject& profile, const QVector<Mat>& bind)
    {
        parents.clear();
        constrained.clear();
        const auto list=profile["parents"].toArray();
        if (list.size()!=bind.size()) return;
        for (int i=0; i<list.size(); ++i) {
            int parent=list[i].toInt(-1);
            parents.append(parent>=0 && parent<bind.size() && parent!=i ? parent : -1);
        }
        // Earlier exports have one list instead of one per arm type
        auto sets=profile["constraints"].toArray();
        if (!sets.isEmpty() && sets[0].isObject()) sets=QJsonArray{QJsonValue(sets)};
        for (auto set : sets) {
          constrained.append(QVector<Constrained>());
          for (auto item : set.toArray()) {
            auto data=item.toObject();
            Constrained bone{data["bone"].toInt(-1),{},{}};
            if (bone.bone<0 || bone.bone>=bind.size()) continue;
            for (int i=0; i<parents.size(); ++i)
                if (below(i,bone.bone)) bone.children.append(i);
            for (auto value : data["maps"].toArray()) {
                auto entry=value.toObject();
                ConstraintMap map{};
                map.source=entry["source"].toInt(-1);
                map.sourceRotation=entry["source_rotation"].toBool();
                map.rotation=entry["rotation"].toBool();
                map.extrapolate=entry["extrapolate"].toBool();
                map.influence=float(entry["influence"].toDouble(1.));
                for (int k=0; k<3; ++k) {
                    map.axes[k]=qBound(0,entry["axes"].toArray()[k].toInt(),2);
                    map.sourceMin[k]=float(entry["source_min"].toArray()[k].toDouble());
                    map.sourceMax[k]=float(entry["source_max"].toArray()[k].toDouble());
                    map.targetMin[k]=float(entry["target_min"].toArray()[k].toDouble());
                    map.targetMax[k]=float(entry["target_max"].toArray()[k].toDouble());
                }
                if (map.source>=0 && map.source<bind.size()) bone.maps.append(map);
            }
            constrained.last().append(bone);
          }
        }
    }

    // A bone pose relative to its parent, split like Blender's channels.
    // Rotation uses XYZ Euler angles in radians.
    struct Channels { V location, rotation, scale; };
    Channels channels(const QVector<Mat>& palette, int bone) const
    {
        Mat basis=rest[bone];
        int parent=parents[bone];
        Mat local=(parent>=0 ? palette[parent]*basis : basis).inverted()*(palette[bone]*basis);
        Channels result;
        result.location=local.column(3).toVector3D();
        for (int axis=0; axis<3; ++axis) {
            V column=local.column(axis).toVector3D();
            float length=column.length();
            result.scale[axis]=length;
            if (length>.000001f) local.setColumn(axis,QVector4D(column/length,0));
        }
        result.rotation=V(std::atan2(local(2,1),local(2,2)),
                          std::asin(qBound(-1.f,-local(2,0),1.f)),
                          std::atan2(local(1,0),local(0,0)));
        return result;
    }

    bool below(int bone, int ancestor) const
    {
        for (int i=parents[bone], steps=0; i>=0 && steps<parents.size(); i=parents[i], ++steps)
            if (i==ancestor) return true;
        return false;
    }

    int armType(int count) const { return qBound(0,qRound(propertyValue(armProperty)),count-1); }

    void applyConstraints(QVector<Mat>& palette) const
    {
        if (parents.size()!=palette.size() || rest.size()!=palette.size() || constrained.isEmpty()) return;
        for (const Constrained& item : constrained[armType(constrained.size())]) {
            V move, turn;
            for (const ConstraintMap& map : item.maps) {
                Channels source=channels(palette,map.source);
                // Locations are stored in Blender units, the palette in pixels
                V input=map.sourceRotation ? source.rotation : source.location/16.f;
                for (int axis=0; axis<3; ++axis) {
                    int from=map.axes[axis];
                    float range=map.sourceMax[from]-map.sourceMin[from];
                    float t=std::abs(range)>.000001f ? (input[from]-map.sourceMin[from])/range : 0.f;
                    if (!map.extrapolate) t=qBound(0.f,t,1.f);
                    float value=(map.targetMin[axis]+(map.targetMax[axis]-map.targetMin[axis])*t)*map.influence;
                    if (map.rotation) turn[axis]+=value;
                    else move[axis]+=value*16.f;
                }
            }
            if (move.length()<.0001f && turn.length()<.0001f) continue;
            const int i=item.bone, parent=parents[i];
            Channels own=channels(palette,i);
            Mat local;
            local.translate(own.location+move);
            V angle=(own.rotation+turn)*57.2957795f;
            local.rotate(angle.z(),0,0,1);
            local.rotate(angle.y(),0,1,0);
            local.rotate(angle.x(),1,0,0);
            local.scale(own.scale);
            Mat posed=(parent>=0 ? palette[parent]*rest[i] : rest[i])*local*rest[i].inverted();
            Mat delta=posed*palette[i].inverted();
            for (int child : item.children) palette[child]=delta*palette[child];
            palette[i]=posed;
        }
    }

    // Eye textures and lash meshes chosen by the depth (Z) of two panel bones,
    // which nothing else reads, so the choice can be keyframed
    struct Choice { int control=-1, parent=-1; Mat rest; int value=0; };
    Choice eyeChoice, lashChoice;
    QSet<int> eyeGroups;
    int eyeCount=0, lashDefault=0;
    struct LashRange { int start, end, style; };
    QVector<LashRange> lashes;

    void loadStyles(const QJsonObject& styles, const QVector<Mat>& bind)
    {
        auto choice=[&](const QJsonObject& item) {
            Choice c;
            const int control=item["control"].toInt(-1), parent=item["parent"].toInt(-1);
            if (control>=0 && control<bind.size() && parent>=0 && parent<bind.size()) {
                c.control=control;
                c.parent=parent;
                c.rest=bind[control].inverted();
            }
            return c;
        };
        const auto eyes=styles["eyes"].toObject(), lash=styles["lashes"].toObject();
        eyeChoice=choice(eyes);
        lashChoice=choice(lash);
        eyeCount=eyes["count"].toInt(0);
        eyeGroups.clear();
        for (auto group : eyes["groups"].toArray()) eyeGroups.insert(group.toInt(-1));
        lashDefault=lash["default"].toInt(0);
        lashes.clear();
        for (auto item : lash["ranges"].toArray()) {
            const auto r=item.toArray();
            if (r.size()==3 && r[0].toInt()>=0 && r[1].toInt()>r[0].toInt())
                lashes.append({r[0].toInt(),r[1].toInt(),r[2].toInt()});
        }
    }

    void readStyles(const QVector<Mat>& palette)
    {
        auto read=[&](Choice& c) {
            if (c.control<0) return;
            const Mat local=c.rest.inverted()*palette[c.parent].inverted()*palette[c.control]*c.rest;
            c.value=qRound(local(2,3));
        };
        read(eyeChoice);
        read(lashChoice);
    }

    // Lash choice 0 is the imported one, 1 is none, 2 to 4 are the three styles
    int shownLash() const { return lashChoice.value>0 ? qMin(3,lashChoice.value-1) : lashDefault; }

    // Style that a corner belongs to, or -1 when it is always visible
    int lashStyle(int corner) const
    {
        for (const auto& r : lashes)
            if (corner>=r.start && corner<r.end) return r.style;
        return -1;
    }

    bool hiddenCorner(int corner) const
    {
        const int style=lashStyle(corner);
        return style>=0 && style!=shownLash();
    }

    float styledU(int group, float u) const
    {
        if (eyeCount<2 || !eyeGroups.contains(group)) return u;
        const int style=qBound(0,eyeChoice.value,eyeCount-1);
        return (qBound(.001f,u,.999f)+style)/eyeCount;
    }

    static V vector3(const QJsonValue& value)
    {
        const auto a=value.toArray();
        return a.size()==3 ? V(a[0].toDouble(),a[1].toDouble(),a[2].toDouble()) : V();
    }

    void loadProperties(const QJsonObject& profile)
    {
        for (auto value : profile["properties"].toArray()) {
            const auto o=value.toObject();
            Property property{o["key"].toString(),float(o["low"].toDouble()),float(o["high"].toDouble()),
                              float(o["initial"].toDouble()),float(o["step"].toDouble()),{},o["flags"].toBool()};
            for (auto name : o["choices"].toArray()) property.choices.append(name.toString());
            properties.append(property);
            values.append(property.initial);
        }
        widthProperty=propertyIndex("upper_body_width");
        armProperty=propertyIndex("arm_type");
        smoothProperty=propertyIndex("bend_smoothness");
        bendProperty=propertyIndex("body_bend_shape");
        blushProperty=propertyIndex("blush_strength");
        const auto size=profile["sizes"].toArray();
        if (size.size()==2 && size[0].toDouble()>0 && size[1].toDouble()>0) {
            sizeProperty=propertyIndex("minecraft_accurate_scaling");
            for (int i=0; i<2; ++i) sizes[i]=float(size[i].toDouble());
        }
        for (auto value : profile["parts"].toArray()) {
            const auto a=value.toArray();
            if (a.size()==3) parts.append(Part{a[0].toInt(),a[1].toInt(),readRules(a[2])});
        }
        for (auto value : profile["handles_when"].toArray())
            handleRules.insert(value.toObject()["bone"].toInt(-1),readRules(value.toObject()["when"]));
        for (auto value : profile["shapes"].toArray()) {
            const auto o=value.toObject();
            const auto corners=o["corners"].toArray(), slots_=o["slots"].toArray();
            Shape shape;
            shape.property=o["property"].toInt(-1);
            shape.start=float(o["start"].toDouble());
            shape.end=float(o["end"].toDouble());
            shape.head=o["key"].toString()=="head_squish";
            shape.gains=readGains(o["gain"]);
            if (shape.property>=properties.size() || corners.size()!=slots_.size()) continue;
            shape.base=float(o["base"].toDouble(shape.property>=0 ? properties[shape.property].initial : 0.));
            for (auto offset : o["offsets"].toArray()) shape.offsets.append(vector3(offset));
            for (int i=0; i<corners.size(); ++i) {
                const int slot=slots_[i].toInt(-1);
                if (slot>=0 && slot<shape.offsets.size()) shape.corners.insert(corners[i].toInt(-1),slot);
            }
            shapes.append(shape);
        }
    }

    bool setProperty(int i, double value)
    {
        if (i<0 || i>=values.size() || values[i]==float(value)) return false;
        values[i]=float(value);
        return true;
    }

    float influence(const Limb& limb) const
    {
        const float blend=qBound(0.f,values[limb.influence],1.f);
        return blend<.0005f ? 0.f : (blend>.9995f ? 1.f : blend);
    }

    // Whether the handle of a bone does something in the current mix of IK and FK
    bool shown(int bone) const
    {
        const auto rules=handleRules.constFind(bone);
        if (rules!=handleRules.constEnd() && !met(rules.value())) return false;
        for (const Limb& c : limbs) {
            if (c.influence<0) continue;
            if (bone==c.target || bone==c.pole || (bone==c.roll && bone>=0)) return influence(c)>0;
            if (bone==c.upper || bone==c.lower) return influence(c)<1;
        }
        return true;
    }

    // Recorded places of the spline bones, as the difference to what a hinge gives
    void loadFold(Limb& c, const QJsonObject& fold, bool smooth=false)
    {
        const auto angles=fold["angles"].toArray(), places=fold["places"].toArray();
        const V axis=vector3(fold["axis"]);
        if (c.spline.size()<8 || angles.size()<2 || places.size()!=angles.size() || axis.isNull()) return;
        QVector<QVector<Mat>> fixes;
        for (int k=0; k<angles.size(); ++k) {
            const auto row=places[k].toArray();
            if (row.size()!=12*c.spline.size()) return;
            const V joint=rest[c.lower].column(3).toVector3D();
            Mat hinge;
            hinge.translate(joint);
            hinge.rotate(float(angles[k].toDouble()),axis);
            hinge.translate(-joint);
            QVector<Mat> fix;
            for (int i=0; i<c.spline.size(); ++i) {
                Mat place;
                for (int r=0; r<3; ++r)
                    for (int column=0; column<4; ++column) place(r,column)=float(row[12*i+4*r+column].toDouble());
                fix.append(limbDriver(c,c.spline[i],Mat(),hinge,hinge).inverted()*place);
            }
            fixes.append(fix);
        }
        if (smooth) {
            if (fixes.size()==c.foldFixes.size()) c.smoothFixes=fixes;
            return;
        }
        c.foldAxis=axis.normalized();
        for (auto angle : angles) c.foldAngles.append(float(angle.toDouble()));
        const auto crease=fold["fixes"].toArray();
        if (crease.size()==angles.size())
            for (auto value : crease) c.foldCrease.append(float(value.toDouble()));
        c.foldFixes=fixes;
    }

    // Movement of a spline bone that follows the two parts of its limb and the hand or foot
    Mat limbDriver(const Limb& c, int bone, const Mat& upper, const Mat& lower, const Mat& hand) const
    {
        auto pivot=[&](int i) { return rest[i].column(3).toVector3D(); };
        const V start=pivot(c.upper), mid=pivot(c.lower), tip=pivot(c.end), axis=tip-start, forward=axis.normalized();
        const float a=(mid-start).length(), b=(tip-mid).length();
        // Retain the source cage weights and any keyed spline adjustments
        const float along=V::dotProduct(pivot(bone)-start,forward);
        if (c.spline.size()>=8) {
            const float step=axis.length()/float(c.spline.size());
            const float center=along+.5f*step;
            const float radius=qMin(2.5f*step,.48f*qMin(a,b));
            if (std::abs(center-a)<radius) return bendJoint(upper,lower,mid,forward,center-a,radius);
            if (std::abs(center-a-b)<radius) return bendJoint(lower,hand,tip,forward,center-a-b,radius);
        }
        return along<a-0.001f ? upper : (along<a+b-0.001f ? lower : hand);
    }

    // How far a limb bends around its hinge, in degrees
    static float foldAngle(const Limb& c, const Mat& upper, const Mat& lower)
    {
        Mat relative=upper.inverted()*lower;
        for (int k=0; k<3; ++k) relative.setColumn(k,QVector4D(relative.column(k).toVector3D().normalized(),0));
        const auto q=QQuaternion::fromRotationMatrix(relative.toGenericMatrix<3,3>());
        float angle=2*std::atan2(V::dotProduct(q.vector(),c.foldAxis),q.scalar())*57.2957795f;
        if (angle>180) angle-=360;
        if (angle<-180) angle+=360;
        return angle;
    }

    // Recorded angles around the current one, and how far it is between them
    static QPair<int,float> foldStep(const Limb& c, float angle)
    {
        const auto& angles=c.foldAngles;
        int k=0;
        while (k<angles.size()-2 && angle>=angles[k+1]) ++k;
        return qMakePair(k,qBound(0.f,(angle-angles[k])/(angles[k+1]-angles[k]),1.f));
    }

    // Blend the pose of a bone like the influence of a Blender constraint does
    Mat mixed(const Mat& from, const Mat& to, int bone, float amount, bool keepPlace=false) const
    {
        if (amount<=0) return from;
        const Mat a=from*rest[bone], b=to*rest[bone];
        QQuaternion turn[2];
        V size[2];
        for (int side=0; side<2; ++side) {
            Mat m=side ? b : a;
            for (int k=0; k<3; ++k) {
                const V column=m.column(k).toVector3D();
                size[side][k]=column.length();
                m.setColumn(k,QVector4D(column/qMax(.000001f,column.length()),0));
            }
            turn[side]=QQuaternion::fromRotationMatrix(m.toGenericMatrix<3,3>()).normalized();
        }
        const V start=a.column(3).toVector3D(), end=keepPlace ? start : b.column(3).toVector3D();
        Mat result;
        result.translate(start+(end-start)*amount);
        result.rotate(QQuaternion::slerp(turn[0],turn[1],amount));
        result.scale(size[0]+(size[1]-size[0])*amount);
        return result*rest[bone].inverted();
    }

    // Bones of a limb: upper, lower, hand or foot, IK target, pole and foot roll
    int limbPart(int target, int part) const
    {
        for (const Limb& c : limbs)
            if (c.target==target && c.influence>=0) {
                const int bones[]={c.upper,c.lower,c.end,c.target,c.pole,c.roll};
                return part>=0 && part<6 ? bones[part] : -1;
            }
        return -1;
    }

    // Own movement that puts a part of a limb where the limb is right now,
    // whichever system holds it there
    bool limbPose(int target, int part, Mat& basis) const
    {
        for (int i=0; i<limbs.size() && i<solved.size(); ++i) {
            const Limb& c=limbs[i];
            const Solved& now=solved[i];
            if (c.target!=target || c.influence<0) continue;
            const Mat goal=now.root.inverted()*now.end*(now.target.inverted()*now.roll).inverted();
            auto own=[&](const Mat& parent, const Mat& place, int bone) {
                basis=(parent*rest[bone]).inverted()*place*rest[bone];
                return true;
            };
            if (part==0) return own(now.base,now.upper,c.upper);
            if (part==1) return own(now.upper,now.lower,c.lower);
            if (part==2) return own(now.lower,now.end,c.end);
            if (part==3) return own(Mat(),goal,c.target);
            if (part==4) return own(goal,now.root.inverted()*now.lower,c.pole);
        }
        return false;
    }

    void load(const QJsonObject& profile, const QVector<Mat>& bind)
    {
        auto index = [&](QJsonValue value) {
            int i=value.toInt(-1);
            return i>=0 && i<bind.size() ? i : -1;
        };
        loadProperties(profile);
        mouthGrid.loadMorph(profile["morph"].toObject(),bind);
        mouthGrid.gains=readGains(profile["morph"].toObject()["gain"]);
        loadConstraints(profile,bind);
        if (parents.size()==bind.size()) inner=qBound(0,profile["inner"].toInt(),bind.size());
        loadProjection(profile["projection"].toObject());
        loadStyles(profile["styles"].toObject(),bind);
        if (mouthGrid.morphControl>=0) sampled.insert(mouthGrid.morphControl,true);
        for (auto item : profile["expressions"].toArray()) {
            MorphGrid grid;
            grid.loadMorph(item.toObject(),bind);
            if (grid.morphControl<0 || grid.morphCorners.isEmpty()) continue;
            // A texture-only grid does not replace the control's constraints
            if (!item.toObject()["uv_only"].toBool()) sampled.insert(grid.morphControl,true);
            grid.gains=readGains(item.toObject()["gain"]);
            expressions.append(grid);
        }
        for (auto value : profile["chains"].toArray()) {
            auto c=value.toObject();
            Limb limb{index(c["upper"]),index(c["lower"]),index(c["target"]),index(c["pole"]),
                      index(c["end"]),index(c["twist"]),index(c["base"]),index(c["root"]),
                      index(c["roll"]),index(c["tip"]),c["ik"].toBool(),c["stretch"].toBool(),{},3.14159265f,c["lock"].toBool(true),{},
                      -1,{},{},{},{},{},{},{},{},0};
            if (limb.upper<0 || limb.lower<0 || limb.target<0 || limb.pole<0 ||
                limb.end<0 || limb.twist<0 || limb.base<0 || limb.root<0) continue;
            for (auto item : c["spline"].toArray())
                if (index(item)>=0) limb.spline.append(index(item));
            limb.maxBend=qBound(0.f,float(c["bend"].toDouble(3.14159265)),3.14159265f);
            for (auto item : c["hand"].toArray())
                if (index(item)>=0) limb.hand.append(index(item));
            const int influence=c["influence"].toInt(-1);
            if (influence>=0 && influence<properties.size()) limb.influence=influence;
            for (auto shift : c["shifts"].toArray()) limb.shifts.append(vector3(shift));
            if (limb.shifts.isEmpty()) limb.shifts.append(vector3(c["shift"]));
            limb.shiftWide=vector3(c["shift_width"]);
            if (parents.size()==bind.size())
                for (int i=0; i<parents.size(); ++i)
                    if (i==limb.base || below(i,limb.base)) limb.below.append(i);
            limbs.append(limb);
        }
        for (const auto& m : bind) rest.append(m.inverted());
        int number=0;
        for (auto value : profile["chains"].toArray()) {
            const auto c=value.toObject();
            if (number<limbs.size() && limbs[number].upper==index(c["upper"])) {
                loadFold(limbs[number],c["fold"].toObject());
                loadFold(limbs[number++],c["fold_smooth"].toObject(),true);
            }
        }
        head=index(profile["head"]);
        if (limbs.isEmpty() && head<0) return;
        for (auto item : profile["face"].toArray())
            if (index(item)>=0 && index(item)!=head) face.append(index(item));
        auto map=profile["drivers"].toObject();
        for (auto it=map.begin(); it!=map.end(); ++it)
            if (index(it.value())>=0) drivers.insert(it.key(),index(it.value()));
        for (auto value : profile["mouth_segments"].toArray()) {
            auto item=value.toObject();
            auto vector=[](QJsonValue value) {
                auto a=value.toArray();
                return a.size()==2 ? V(a[0].toDouble()*16.f,a[1].toDouble()*16.f,0) : V();
            };
            int bone=index(item["bone"]), round=index(item["round"]);
            if (bone>=0 && round>=0)
                mouthSegments.append({bone,round,vector(item["source_min"]),vector(item["source_max"]),
                                      vector(item["target_min"]),vector(item["target_max"])});
        }
        for (auto value : profile["facial_mappings"].toArray()) {
            auto item=value.toObject();
            int bone=index(item["bone"]), source=index(item["source"]), parent=index(item["parent"]);
            int inputAxis=item["input_axis"].toInt(-1), outputAxis=item["output_axis"].toInt(-1);
            float sourceMin=float(item["source_min"].toDouble()), sourceMax=float(item["source_max"].toDouble());
            if (bone>=0 && source>=0 && (parent>=0 || item["parent"].toInt(-1)<0) &&
                inputAxis>=0 && inputAxis<3 && outputAxis>=0 && outputAxis<3 &&
                std::abs(sourceMax-sourceMin)>0.00001f) {
                const int type=item["input_type"].toInt(0);
                const float unit=type==0 ? 16.f : 1.f; // Angles and scales have no pixel unit
                const bool scale=item["scale"].toBool();
                const float out=scale ? 1.f : 16.f;
                facialMappings.append({bone,source,parent,inputAxis,outputAxis,sourceMin*unit,sourceMax*unit,
                    float(item["target_min"].toDouble())*out,float(item["target_max"].toDouble())*out,
                    item["extrapolate"].toBool(),type,scale,
                    index(item["blink"].toArray()[0]),index(item["blink"].toArray()[1])});
            }
        }
        for (const char* key : {"Face Panel","Left Eye","Left Iris","Right Eye","Right Iris",
                "Left Eye Blink","Right Eye Blink","Mouth Control","Mouth","Mouth Upper",
                "Mouth Lower","Mouth Left","Mouth Right","Teeth Upper","Teeth Lower",
                "Teeth Upper M","Teeth Lower M","Tongue Bendy","Tongue Bendy Tail"})
            if (!drivers.contains(key)) { drivers.clear(); break; }
        const auto teeth=profile["teeth"].toObject();
        teethFollow=float(teeth["follow"].toDouble());
        for (auto pair : {qMakePair(QString("lip"),&lipMotion),qMakePair(QString("upper"),&teethMotion)})
            for (auto value : teeth[pair.first].toArray()) {
                const auto a=value.toArray();
                if (a.size()==4 && a[0].toDouble()!=a[1].toDouble())
                    pair.second->append(QVector4D(a[0].toDouble(),a[1].toDouble(),a[2].toDouble(),a[3].toDouble()));
            }
        squish=index(profile["squish"]);
        chest=index(profile["chest"]);
        torso=index(profile["torso"]);
        const auto ease=profile["spine_ease"].toArray();
        const auto full=profile["spine_ease_full"].toArray();
        for (int i=0; i<2 && ease.size()==2; ++i) {
            spineEase[i]=float(ease[i].toDouble());
            spineEaseFull[i]=full.size()==2 ? float(full[i].toDouble()) : spineEase[i];
        }
    }

    static bool changed(const Mat& m)
    {
        for (int i=0; i<16; ++i)
            if (std::abs(m.constData()[i]-(i%5==0 ? 1.f : 0.f))>0.0001f) return true;
        return false;
    }

    static Mat align(V origin, V direction, V target)
    {
        Mat m;
        m.translate(origin);
        m.rotate(QQuaternion::rotationTo(direction.normalized(),target.normalized()));
        m.translate(-origin);
        return m;
    }

    // Evaluate the Ice Cube spine as 32 B-Bone segments. Build the
    // cross-section frames once per pose, shared by both skin layers.
    QVector<Mat> spine;
    QVector<QMatrix3x3> spineNormals;
    V spineStart, spineAxis;
    float spineLength=0;
    float spineEase[2]={0,0}; // Curve handles of the bendy bone, unknown in earlier exports
    float spineEaseFull[2]={0,0}; // The same with all of the body bend shape

    void bendSpine(const Mat& bottom,const Mat& top,V origin,V end)
    {
        spine.clear();
        spineNormals.clear();
        spineStart=origin;
        spineLength=(end-origin).length();
        if (spineLength<.0001f) return;
        spineAxis=(end-origin)/spineLength;
        Mat relative=bottom.inverted()*top;
        V finish=relative.map(end);
        float distance=(finish-origin).length();
        if (distance<.0001f) return;
        V startTangent=spineAxis*distance;
        V endTangent=relative.mapVector(spineAxis).normalized()*distance;
        QQuaternion rotation=QQuaternion::fromRotationMatrix(relative.normalMatrix()).normalized();
        float ease[2];
        for (int i=0; i<2; ++i) ease[i]=spineEase[i]+(spineEaseFull[i]-spineEase[i])*propertyValue(bendProperty);
        const bool eased=ease[0]>0 && ease[1]>0;
        if (eased) {
            // Handle lengths that make two equal tangents a circle
            const float angle=std::acos(qBound(-1.f,V::dotProduct(startTangent.normalized(),endTangent.normalized()),1.f));
            const float circle=angle<.001f ? 1.f : angle>3.14f ? 2.f : 2*std::tan(angle/4)/std::sin(angle/2);
            startTangent*=ease[0]*circle;
            endTangent*=ease[1]*circle;
        }
        auto along=[&](float t) {
            const float u=1.f-t;
            return origin*(u*u*(1+2*t))+finish*(t*t*(1+2*u))+startTangent*(t*u*u)-endTangent*(u*t*t);
        };
        // Blender spaces the segments evenly along the curve
        float reached[33]={};
        for (int k=1;k<=32;++k) reached[k]=reached[k-1]+(along(k/32.f)-along((k-1)/32.f)).length();
        for (int k=0;k<=32;++k) {
            float t=k/32.f;
            if (eased && k>0 && k<32) {
                const float goal=reached[32]*t;
                int n=1;
                while (n<32 && goal>reached[n]) ++n;
                const float span=reached[n]-reached[n-1];
                t=(n-(span>0 ? (reached[n]-goal)/span : 0))/32.f;
            }
            const float u=1.f-t, share=k/32.f;
            V center=along(t);
            V tangent=(finish-origin)*(6*t*u)+startTangent*(u*(1-3*t))+endTangent*(t*(3*t-2));
            Mat frame;
            frame.translate(center);
            auto q=QQuaternion::slerp(QQuaternion(),rotation,share);
            if (tangent.lengthSquared()>.000001f)
                frame.rotate(QQuaternion::rotationTo(q.rotatedVector(spineAxis),tangent.normalized()));
            frame.rotate(q);
            frame.translate(-(origin+(end-origin)*share));
            Mat result=k==0 ? bottom : (k==32 ? top : bottom*frame);
            spine.append(result);
            spineNormals.append(result.normalMatrix());
        }
    }

    float spineRow(V position) const
    {
        return qBound(0.f,V::dotProduct(position-spineStart,spineAxis)*32.f/spineLength,32.f);
    }

    // Round a hinge over adjacent spline segments while keeping the
    // orientation of each cross section orthogonal to the bend.
    static Mat bendJoint(const Mat& before,const Mat& after,V joint,V axis,float offset,float radius)
    {
        if (offset<=-radius) return before;
        if (offset>=radius) return after;
        Mat rel=before.inverted()*after;
        if (!changed(rel)) return before;
        float t=.5f+.5f*offset/radius;
        V incoming=joint-axis*radius, outgoing=rel.map(joint+axis*radius);
        V center=incoming*((1-t)*(1-t))+joint*(2*t*(1-t))+outgoing*(t*t);
        Mat frame;
        frame.translate(center);
        frame.rotate(QQuaternion::slerp(QQuaternion(),QQuaternion::fromRotationMatrix(rel.normalMatrix()).normalized(),t));
        frame.translate(-(joint+axis*offset));
        return before*frame;
    }



    void evaluate(QVector<Mat>& palette, const Mat& world)
    {
        readStyles(palette);
        mouthGrid.weighMorph(palette,gained(mouthGrid.gains));
        for (auto& grid : expressions) grid.weighMorph(palette,gained(grid.gains));
        applyConstraints(palette);
        for (Shape& shape : shapes)
            if (shape.property>=0) {
                // Integrate each sampled slope only over its interval, relative to the exported mesh.
                const auto limit=[&](float v) { return shape.start<shape.end ? qBound(shape.start,v,shape.end) : v; };
                shape.value=limit(values[shape.property])-limit(shape.base);
            }
        if (limbs.isEmpty() && head<0) return;
        // Slim arms and a wider chest place the arms differently
        for (const Limb& c : limbs) {
            V shift=c.shifts[armType(c.shifts.size())];
            if (widthProperty>=0) shift+=c.shiftWide*values[widthProperty];
            if (shift.length()<.0001f) continue;
            Mat move;
            move.translate(shift);
            move=palette[c.base]*move*palette[c.base].inverted();
            for (int i : c.below) palette[i]=move*palette[i];
        }
        solved.resize(limbs.size());
        display.clear();
        const auto raw=palette;
        auto pivot=[&](int i) { return rest[i].column(3).toVector3D(); };
        auto show=[&](int i,const Mat& m) { display[i]=world*m*rest[i]; };
        for (int number=0; number<limbs.size(); ++number) {
            Limb& c=limbs[number];
            V start=pivot(c.upper), mid=pivot(c.lower), tip=pivot(c.end);
            V axis=tip-start;
            float a=(mid-start).length(), b=(tip-mid).length();
            if (a<0.001f || b<0.001f || axis.lengthSquared()<0.001f) continue;
            Mat base=raw[c.base], invBase=base.inverted(), upper=raw[c.upper], lower=raw[c.lower];
            Mat goal=raw[c.root]*raw[c.target];
            Mat pole=raw[c.root]*raw[c.pole];
            // The timeline has already composed the pole with its IK parent.
            // Only the target's Child Of constraint to Root is absent.
            Mat foot;
            if (c.roll>=0) foot=raw[c.target].inverted()*raw[c.roll];
            bool fkEdited=changed(base.inverted()*upper) || changed(upper.inverted()*lower);
            bool ikEdited=changed(raw[c.target]) || changed(raw[c.pole]) || changed(foot);
            int mode=modes.value(c.target,0);
            bool useIK=mode==2 || (mode==0 && (ikEdited || (c.ik && !fkEdited)));
            const float blend=c.influence>=0 ? influence(c) : float(useIK);
            if (c.influence>=0) {
                useIK=blend>0;
                show(c.upper,upper);
                show(c.lower,lower);
            }
            Mat wrist=base.inverted()*raw[c.end];
            Mat turn=raw[c.end].inverted()*raw[c.twist];
            show(c.target,goal);
            show(c.pole,pole);
            if (c.roll>=0) show(c.roll,goal*foot);
            if (useIK) {
                // Solve the triangle in the shoulder/hip space, preserving parent scale
                Mat local=base.inverted()*goal*foot;
                V delta=local.map(tip)-start;
                const float closest=std::sqrt(qMax(0.f,a*a+b*b+2*a*b*std::cos(c.maxBend)));
                float reach=qBound(qMax(std::abs(a-b)+0.00001f,closest),delta.length(),a+b);
                V dir=delta.lengthSquared()<1e-9f ? axis.normalized() : delta.normalized();
                V side=base.inverted().map(pole.map(pivot(c.pole)))-start;
                side-=dir*V::dotProduct(dir,side);
                if (side.lengthSquared()<1e-8f) {
                    side=V::crossProduct(dir,V(0,0,1));
                    if (side.lengthSquared()<1e-8f) side=V::crossProduct(dir,V(1,0,0));
                }
                float along=(a*a-b*b+reach*reach)/(2*reach);
                float height=std::sqrt(qMax(0.f,a*a-along*along));
                if (reach>=a+b-0.00001f) height=0;
                V joint=start+dir*along+side.normalized()*height;
                // Blender's IK stretch extends both bones uniformly once the
                // goal passes their combined rest length. Keep each joint
                // transform anchored at its own rest pivot.
                bool stretchEnabled=stretchModes.value(c.target,c.stretch);
                float stretch=stretchEnabled && delta.length()>a+b ? delta.length()/(a+b) : 1.f;
                if (stretch>1.f) joint=start+dir*(a*stretch);
                V solvedEnd=start+dir*(stretch>1.f ? delta.length() : reach);
                // The pole sets the twist of both limb segments. Matching
                // segment directions alone loses axial rotation when turning
                // a straight leg. Match the bend plane normal as well.
                auto orientSegment=[&](V origin,V from,V to) {
                    Mat swing=align(origin,from,to);

                    V restNormal=V::crossProduct(axis,pivot(c.pole)-start);
                    V posedNormal=V::crossProduct(dir,side);
                    if (restNormal.lengthSquared()<1e-8f || posedNormal.lengthSquared()<1e-8f)
                        return swing;
                    V normal=swing.mapVector(restNormal).normalized();
                    V targetNormal=posedNormal.normalized();
                    float sine=V::dotProduct(to.normalized(),V::crossProduct(normal,targetNormal));
                    float cosine=V::dotProduct(normal,targetNormal);
                    Mat twist;
                    twist.translate(origin);
                    twist.rotate(std::atan2(sine,cosine)*57.2957795f,to.normalized());
                    twist.translate(-origin);
                    return twist*swing;
                };
                auto segment=[&](V origin,V from,V to) {
                    Mat result=orientSegment(origin,from,to);
                    if (stretch>1.f) {
                        V axis=from.normalized();
                        Mat scale;
                        for (int row=0;row<3;++row)
                            for (int col=0;col<3;++col)
                                scale(row,col)=(row==col ? 1.f : 0.f)+(stretch-1.f)*axis[row]*axis[col];
                        Mat around;
                        around.translate(origin);
                        around=around*scale;
                        Mat inverse;
                        inverse.translate(-origin);
                        result=result*around*inverse;
                    }
                    return result;
                };
                upper=base*segment(start,mid-start,joint-start);
                Mat shift;
                shift.translate(joint-mid);
                lower=base*shift*segment(mid,tip-mid,solvedEnd-joint);
                if (c.influence<0) {
                    show(c.upper,upper);
                    show(c.lower,lower);
                } else if (blend<1) {
                    // Both systems pull at the unposed limb, one after the other
                    upper=mixed(mixed(base,raw[c.upper],c.upper,1-blend),upper,c.upper,blend);
                    lower=mixed(mixed(upper,raw[c.lower],c.lower,1-blend),lower,c.lower,blend);
                }
            }
            Mat extremity=lower*wrist;
            if (useIK && c.lockEnd && c.influence>=0) extremity=mixed(extremity,goal*foot,c.end,blend,true);
            else if (useIK && c.lockEnd) {
                Mat orient=goal*foot;
                Mat offset;
                offset.translate(lower.map(tip)-orient.map(tip));
                extremity=offset*orient*wrist;
            }
            // End cage samples are parented to the wrist/ankle, not the spline
            if (c.tip>=0)
                palette[c.tip]=extremity*turn*raw[c.end].inverted()*raw[c.tip];
            // Fingers move with the wrist, keeping their own keyed pose
            if (!c.hand.isEmpty()) {
                const Mat handFrame=extremity*turn*raw[c.end].inverted();
                for (int i : c.hand) {
                    palette[i]=handFrame*raw[i];
                    show(i,palette[i]);
                }
            }
            show(c.end,extremity);
            show(c.twist,extremity*turn);
            solved[number]=Solved{base,upper,lower,extremity,raw[c.root],raw[c.target],c.roll>=0 ? raw[c.roll] : raw[c.target],blend};
            QPair<int,float> fold(0,0.f);
            if (!c.foldFixes.isEmpty()) fold=foldStep(c,foldAngle(c,upper,lower));
            const float t=fold.second;
            c.crease=c.foldCrease.isEmpty() ? 0.f : c.foldCrease[fold.first]*(1-t)+c.foldCrease[fold.first+1]*t;
            // Smoother bends also lose the correction that keeps the crease sharp
            const float smooth=propertyValue(smoothProperty);
            if (smoothProperty>=0) c.crease*=(1-smooth)*(smooth<0 ? 1-smooth : 1.f);
            const auto fixed=[&](const QVector<QVector<Mat>>& fixes, int k) { return fixes[fold.first][k]*(1-t)+fixes[fold.first+1][k]*t; };
            for (int k=0; k<c.spline.size(); ++k) {
                const int i=c.spline[k];
                Mat driver=limbDriver(c,i,upper,lower,extremity*turn);
                if (!c.foldFixes.isEmpty())
                    driver=driver*(c.smoothFixes.isEmpty() ? fixed(c.foldFixes,k)
                                                           : fixed(c.foldFixes,k)*(1-smooth)+fixed(c.smoothFixes,k)*smooth);
                palette[i]=driver*invBase*raw[i];
            }
        }
        if (!drivers.isEmpty() && head>=0) {
            // Remove the parent's motion before measuring a panel drag.
            auto offset=[&](int i,int parent) {
                return (raw[parent]*rest[i]).inverted().map(raw[i].map(pivot(i)));
            };
            const int panel=drivers["Face Panel"];
            QHash<int,bool> mappedBlink;
            for (const FacialMapping& mapping : facialMappings)
                if (mapping.source==drivers["Left Eye Blink"] || mapping.source==drivers["Right Eye Blink"])
                    mappedBlink[mapping.source]=true;
            for (QString side : {QString("Left "),QString("Right ")}) {
                int blinkSource=drivers[side+"Eye Blink"];
                if (sampled.contains(blinkSource) || mappedBlink.value(blinkSource)) continue;
                int eye=drivers[side+"Eye"], iris=drivers[side+"Iris"];
                float y=offset(blinkSource,panel).y();
                float amount=qBound(-1.f,y/3.2f,1.f);
                Mat lid;
                lid.translate(0,-.8f,0);
                lid.scale(1.f,1.f+(amount<0 ? .97f : 1.5f)*amount,1.f);
                lid.translate(0,.8f,0);
                Mat basis=raw[eye]*rest[eye];
                Mat blink=basis*lid*basis.inverted();
                palette[eye]=blink*raw[eye];
                palette[iris]=blink*raw[iris];
                show(eye,palette[eye]);
                show(iris,palette[iris]);
            }
            const int mouth=drivers["Mouth"];
            // Recorded mouth shapes replace the approximation of this control
            V drag=mouthGrid.morphControl<0 ? offset(drivers["Mouth Control"],panel) : V();
            float open=qBound(0.f,-drag.y()/4.8f,1.f);
            float lift=qBound(0.f,drag.y()/3.2f,1.f);
            float width=.475f*qBound(-6.4f,drag.x(),5.12f)+.4f*lift;
            Mat base=raw[mouth]*rest[mouth];
            Mat inv=base.inverted();
            auto shift=[&](int i,float x,float y) {
                Mat move;
                move.translate(x,y,0);
                palette[i]=base*move*inv*raw[i];
                show(i,palette[i]);
            };
            int top=drivers["Mouth Upper"], bottom=drivers["Mouth Lower"];
            for (const MouthSegment& segment : mouthSegments) {
                // Recorded with a flat mouth, so its rounding is still missing
                V input=offset(drivers["Mouth Control"],panel);
                V delta;
                for (int axis=0;axis<2;++axis) {
                    float lo=segment.sourceMin[axis], hi=segment.sourceMax[axis];
                    if (std::abs(hi-lo)<.00001f) continue;
                    float t=qBound(0.f,(input[axis]-lo)/(hi-lo),1.f);
                    delta[axis]=segment.targetMin[axis]+(segment.targetMax[axis]-segment.targetMin[axis])*t;
                }
                float amount=qBound(0.f,-offset(segment.round,panel).y()/1.6f,1.f);
                Mat basis=raw[segment.bone]*rest[segment.bone];
                Mat move;
                move.translate(delta.x()*amount,delta.y()*amount,0);
                palette[segment.bone]=basis*move*basis.inverted()*raw[segment.bone];
                show(segment.bone,palette[segment.bone]);
            }
            QHash<int,V> movements, sizes;
            auto mapped=[&](const FacialMapping& mapping) {
                int parent=mapping.parent>=0 ? mapping.parent : panel;
                float input=offset(mapping.source,parent)[mapping.inputAxis];
                if (mapping.inputType) {
                    // The control's own rotation and scale, relative to its rest
                    const Mat local=(raw[parent]*rest[mapping.source]).inverted()*raw[mapping.source]*rest[mapping.source];
                    const int a=mapping.inputAxis, b=(a+1)%3, c=(a+2)%3;
                    input=mapping.inputType==1 ? std::atan2(local(c,b),local(b,b))
                                               : local.column(a).toVector3D().length();
                }
                float t=(input-mapping.sourceMin)/(mapping.sourceMax-mapping.sourceMin);
                if (!mapping.extrapolate) t=qBound(0.f,t,1.f);
                float out=mapping.targetMin+(mapping.targetMax-mapping.targetMin)*t;
                if (mapping.blink>=0 && mapping.blinkParent>=0)
                    out*=1-qBound(0.f,-offset(mapping.blink,mapping.blinkParent).y()/3.2f,1.f);
                return out;
            };
            for (const FacialMapping& mapping : facialMappings) {
                if (!mapping.inputType && sampled.contains(mapping.source)) continue;
                V& move=movements[mapping.bone];
                if (mapping.scale) {
                    if (!sizes.contains(mapping.bone)) sizes[mapping.bone]=V(1,1,1);
                    sizes[mapping.bone][mapping.outputAxis]*=mapped(mapping);
                } else move[mapping.outputAxis]+=mapped(mapping);
            }
            for (auto it=movements.begin(); it!=movements.end(); ++it) {
                int i=it.key();
                Mat basis=raw[i]*rest[i], move;
                move.translate(it.value());
                if (sizes.contains(i)) move.scale(sizes[i]);
                palette[i]=basis*move*basis.inverted()*raw[i];
                show(i,palette[i]);
            }
            // Older profiles without exported Blender constraints still use
            // the original compact approximation for the four main mouth
            // controls. Current Ice Cube profiles map these bones directly.
            if (!movements.contains(top)) shift(top,0,.32f*open+.8f*lift);
            if (!movements.contains(bottom)) shift(bottom,0,-2.4f*open+.8f*lift);
            if (!movements.contains(drivers["Mouth Left"])) shift(drivers["Mouth Left"],width,-.88f*open+.48f*lift);
            if (!movements.contains(drivers["Mouth Right"])) shift(drivers["Mouth Right"],-width,-.88f*open+.48f*lift);
            auto localY=[&](int i){return inv.map(palette[i].map(pivot(i))).y();};
            float high=localY(top), low=localY(bottom);
            float gap=qMax(0.f,high-low);
            float upper=qBound(0.f,.56f*open-offset(drivers["Teeth Upper M"],head).y(),gap*.45f);
            float lower=qBound(0.f,.24f*open+offset(drivers["Teeth Lower M"],head).y(),gap*.45f);
            float tongue=qBound(0.f,.64f*open+offset(drivers["Tongue Bendy Tail"],mouth).y(),gap-upper-lower);
            auto band=[&](int i,int lip,float delta) {
                Mat move;
                move.translate(0,delta,0);
                palette[i]=base*move*inv*palette[lip];
            };
            if (mouthGrid.morphControl>=0) {
                // The grid already includes the automatic motion of the teeth
                // and tongue. Keep their independent manual controls additive.
                for (auto pair : {std::pair<const char*,const char*>("Teeth Upper","Teeth Upper M"),
                                  std::pair<const char*,const char*>("Teeth Lower","Teeth Lower M"),
                                  std::pair<const char*,const char*>("Tongue Bendy","Tongue Bendy Tail")}) {
                    const int source=drivers[pair.second], target=drivers[pair.first];
                    if (sampled.contains(source)) continue;
                    Mat adjust;
                    V own=offset(source,source==drivers["Tongue Bendy Tail"] ? mouth : head);
                    if (teethFollow>0 && source==drivers["Teeth Lower M"]) {
                        // What the mouth control does to both bones by itself
                        const float input=offset(drivers["Mouth Control"],panel).y();
                        auto automatic=[&](const QVector<QVector4D>& ranges) {
                            float y=0;
                            for (const auto& r : ranges) y+=r.z()+(r.w()-r.z())*qBound(0.f,(input-r.x())/(r.y()-r.x()),1.f);
                            return y;
                        };
                        const int lip=drivers["Mouth Lower"], other=drivers["Teeth Upper M"];
                        const float follow=teethFollow*automatic(lipMotion), ceiling=automatic(teethMotion);
                        const float wanted=own.y()+follow+teethFollow*offset(lip,mouth).y();
                        own.setY(qMin(wanted,ceiling+offset(other,head).y())-qMin(follow,ceiling));
                    }
                    adjust.translate(own);
                    Mat frame=raw[source]*rest[source];
                    palette[target]=frame*adjust*frame.inverted()*raw[target];
                }
            } else {
                band(drivers["Teeth Upper"],top,-upper);
                band(drivers["Teeth Lower"],bottom,lower);
                band(drivers["Tongue Bendy"],bottom,lower+tongue);
            }
        }

        if (head>=0) {
            // Wires sit on the recorded face like they do in Blender
            QHash<int,V> moved;
            mouthGrid.addHandles(moved);
            for (const auto& grid : qAsConst(expressions)) grid.addHandles(moved);
            const Mat inverse=moved.isEmpty() ? Mat() : (world*raw[head]).inverted();
            for (auto it=moved.begin(); it!=moved.end(); ++it) {
                Mat shift;
                shift.translate(it.value());
                const Mat place=display.contains(it.key()) ? display[it.key()] : world*raw[it.key()]*rest[it.key()];
                display[it.key()]=world*raw[head]*shift*inverse*place;
            }
        }
        for (Shape& shape : shapes)
            if (shape.property<0) shape.value=0;
        auto stretched=[&](bool ofHead, float scale) {
            for (Shape& shape : shapes)
                if (shape.property<0 && shape.head==ofHead) shape.value=qBound(-1.f,(scale-1)/2,1.f)*gained(shape.gains);
        };
        if (head>=0 && squish>=0) {
            Mat relative=raw[head].inverted()*raw[squish];
            V axis=pivot(squish)-pivot(head);
            if (axis.lengthSquared()>0.001f && changed(relative)) {
                float scale=qBound(0.1f,V::dotProduct(relative.map(pivot(squish))-pivot(head),axis)/axis.lengthSquared(),4.f);
                stretched(true,scale);
                Mat stretch;
                stretch.scale(1.f/std::sqrt(scale),scale,1.f/std::sqrt(scale));
                palette[head]=raw[head]*rest[head]*stretch*rest[head].inverted();
                Mat correction=palette[head]*raw[head].inverted();
                // Only the face itself changes its shape, the controls stay in place
                for (int i : face) palette[i]=correction*palette[i];
            }
        }
        if (torso>=0 && chest>=0 && head>=0) {
            V origin=pivot(torso), end=pivot(head);
            bendSpine(raw[torso],raw[chest],origin,end);
            if ((end-origin).length()>.0001f)
                stretched(false,((raw[torso].inverted()*raw[chest]).map(end)-origin).length()/(end-origin).length());
        }
        // The track of the rig already has the size it was imported with
        const auto sized=[&](float value) { return sizes[0]+(sizes[1]-sizes[0])*qBound(0.f,value,1.f); };
        const float size=sizeProperty>=0 ? sized(values[sizeProperty])/sized(properties[sizeProperty].initial) : 1.f;
        if (std::abs(size-1)>.00001f) {
            // The whole rig gets smaller around its origin, along with every handle
            Mat resized;
            resized.scale(size);
            for (int i=0; i<raw.size(); ++i) if (!display.contains(i)) show(i,raw[i]);
            const Mat around=world*resized*world.inverted();
            for (Mat& place : display) place=around*place;
            for (Mat& bone : palette) bone=resized*bone;
            for (Mat& section : spine) section=resized*section;
            for (int i=0; i<spine.size(); ++i) spineNormals[i]=spine[i].normalMatrix();
        }
    }
};
}

