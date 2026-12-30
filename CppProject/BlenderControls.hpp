#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QVector>
#include <cmath>

namespace CppProject
{
struct BlenderControls
{
    using Mat = QMatrix4x4;
    using V = QVector3D;
    struct Limb {
        int upper, lower, target, pole, end, twist, base, root, roll, tip, lockTarget;
        float poleAngle, ik, stretch, lock;
        QVector<int> spline;
        QVector<int> parentBones;
        QVector<Mat> parentOffsets;
        int parentDefault=0;
    };
    struct MouthSegment {
        int bone, round;
        V sourceMin, sourceMax, targetMin, targetMax;
    };
    struct FacialMapping {
        int bone, source, parent, inputAxis, outputAxis;
        float sourceMin, sourceMax, targetMin, targetMax;
        bool extrapolate;
    };
    QVector<Limb> limbs;
    QVector<MouthSegment> mouthSegments;
    QVector<FacialMapping> facialMappings;
    QVector<int> face;
    QHash<QString,int> drivers;
    QVector<Mat> rest;
    QHash<int,Mat> display;
    QHash<int,int> modes;
    QHash<int,float> blends;
    QHash<int,int> parents;
    QHash<int,float> locks;
    QHash<int,float> stretches;
    int head=-1, squish=-1, chest=-1, torso=-1;

    void load(const QJsonObject& profile, const QVector<Mat>& bind)
    {
        auto index = [&](QJsonValue value) {
            int i=value.toInt(-1);
            return i>=0 && i<bind.size() ? i : -1;
        };
        for (auto value : profile["chains"].toArray()) {
            auto c=value.toObject();
            Limb limb{index(c["upper"]),index(c["lower"]),index(c["target"]),index(c["pole"]),
                      index(c["end"]),index(c["twist"]),index(c["base"]),index(c["root"]),
                      index(c["roll"]),index(c["tip"]),index(c["lock_target"]),float(c["pole_angle"].toDouble()),
                      float(c["ik"].toDouble()),float(c["stretch"].toDouble()),float(c["lock"].toDouble()),{}};
            if (limb.upper<0 || limb.lower<0 || limb.target<0 || limb.pole<0 ||
                limb.end<0 || limb.twist<0 || limb.base<0 || limb.root<0) continue;
            for (auto item : c["spline"].toArray())
                if (index(item)>=0) limb.spline.append(index(item));
            for (auto item : c["parent_spaces"].toArray()) {
                auto space=item.toObject();
                int parent=space["bone"].toInt(-1);
                limb.parentBones.append(parent>=0 && parent<bind.size() ? parent : -1);
                Mat offset;
                auto values=space["inverse"].toArray();
                if (values.size()==16)
                    for (int i=0;i<16;++i) offset.data()[i]=float(values[i].toDouble(i%5==0 ? 1.0 : 0.0));
                limb.parentOffsets.append(offset);
            }
            limb.parentDefault=c["parent_default"].toInt(0);
            if (!limb.parentBones.isEmpty())
                limb.parentDefault=qBound(0,limb.parentDefault,limb.parentBones.size()-1);
            limbs.append(limb);
        }
        if (limbs.isEmpty()) return;
        for (const auto& m : bind) rest.append(m.inverted());
        head=index(profile["head"]);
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
                std::abs(sourceMax-sourceMin)>0.00001f)
                facialMappings.append({bone,source,parent,inputAxis,outputAxis,sourceMin*16.f,sourceMax*16.f,
                    float(item["target_min"].toDouble())*16.f,float(item["target_max"].toDouble())*16.f,
                    item["extrapolate"].toBool()});
        }
        for (const char* key : {"Face Panel","Left Eye","Left Iris","Right Eye","Right Iris",
                "Left Eye Blink","Right Eye Blink","Mouth Control","Mouth","Mouth Upper",
                "Mouth Lower","Mouth Left","Mouth Right","Teeth Upper","Teeth Lower",
                "Teeth Upper M","Teeth Lower M","Tongue Bendy","Tongue Bendy Tail"})
            if (!drivers.contains(key)) { drivers.clear(); break; }
        squish=index(profile["squish"]);
        chest=index(profile["chest"]);
        torso=index(profile["torso"]);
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

    static Mat blendTransform(const Mat& from,const Mat& to,float amount)
    {
        amount=qBound(0.f,amount,1.f);
        if (amount<=0.f) return from;
        if (amount>=1.f) return to;
        auto decompose=[](const Mat& matrix,V& translation,V& scale,QQuaternion& rotation) {
            translation=matrix.column(3).toVector3D();
            V axes[3]={matrix.column(0).toVector3D(),matrix.column(1).toVector3D(),matrix.column(2).toVector3D()};
            scale=V(axes[0].length(),axes[1].length(),axes[2].length());
            if (std::abs(scale.x())<1e-8f || std::abs(scale.y())<1e-8f || std::abs(scale.z())<1e-8f) {
                rotation=QQuaternion();
                return;
            }
            if (matrix.determinant()<0) scale.setX(-scale.x());
            QMatrix3x3 basis;
            for (int row=0;row<3;++row)
                for (int col=0;col<3;++col)
                    basis(row,col)=axes[col][row]/scale[col];
            rotation=QQuaternion::fromRotationMatrix(basis).normalized();
        };
        V p0,s0,p1,s1;
        QQuaternion r0,r1;
        decompose(from,p0,s0,r0);
        decompose(to,p1,s1,r1);
        V position=p0*(1.f-amount)+p1*amount;
        V scale=s0*(1.f-amount)+s1*amount;
        Mat result;
        result.translate(position);
        result.rotate(QQuaternion::slerp(r0,r1,amount).normalized());
        result.scale(scale);
        return result;
    }

    // Evaluate the Ice Cube spine as 32 B-Bone segments. Build the
    // cross-section frames once per pose, shared by both skin layers.
    QVector<Mat> spine;
    QVector<QMatrix3x3> spineNormals;
    V spineStart, spineAxis;
    float spineLength=0;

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
        for (int k=0;k<=32;++k) {
            float t=k/32.f, u=1.f-t;
            V center=origin*(u*u*(1+2*t))+finish*(t*t*(1+2*u))+
                     startTangent*(t*u*u)-endTangent*(u*t*t);
            V tangent=(finish-origin)*(6*t*u)+startTangent*(u*(1-3*t))+endTangent*(t*(3*t-2));
            Mat frame;
            frame.translate(center);
            auto q=QQuaternion::slerp(QQuaternion(),rotation,t);
            if (tangent.lengthSquared()>.000001f)
                frame.rotate(QQuaternion::rotationTo(q.rotatedVector(spineAxis),tangent.normalized()));
            frame.rotate(q);
            frame.translate(-(origin+(end-origin)*t));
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
        if (limbs.isEmpty()) return;
        display.clear();
        const auto raw=palette;
        auto pivot=[&](int i) { return rest[i].column(3).toVector3D(); };
        auto show=[&](int i,const Mat& m) { display[i]=world*m*rest[i]; };
        for (const Limb& c : limbs) {
            V start=pivot(c.upper), mid=pivot(c.lower), tip=pivot(c.end);
            V axis=tip-start;
            float a=(mid-start).length(), b=(tip-mid).length();
            if (a<0.001f || b<0.001f || axis.lengthSquared()<0.001f) continue;
            Mat base=raw[c.base], upper=raw[c.upper], lower=raw[c.lower];
            int space=parents.value(c.target,c.parentDefault);
            int parentIndex=c.parentBones.isEmpty() ? c.root :
                            (space>=0 && space<c.parentBones.size() ? c.parentBones[space] : -1);
            Mat parentDelta=parentIndex>=0 ? raw[parentIndex] : Mat();
            if (space>=0 && space<c.parentOffsets.size()) parentDelta=parentDelta*c.parentOffsets[space];
            Mat goal=parentDelta*raw[c.target];
            Mat pole=parentDelta*raw[c.pole];
            Mat foot;
            if (c.roll>=0) foot=raw[c.target].inverted()*raw[c.roll];
            bool fkEdited=changed(base.inverted()*upper) || changed(upper.inverted()*lower);
            bool ikEdited=changed(raw[c.target]) || changed(raw[c.pole]) || changed(foot);
            int mode=modes.value(c.target,0);
            float automatic=c.ik;
            if (ikEdited) automatic=1.f;
            else if (fkEdited) automatic=0.f;
            float ikWeight=mode==3 ? blends.value(c.target,c.ik) :
                           (mode==2 ? 1.f : (mode==1 ? 0.f : automatic));
            ikWeight=qBound(0.f,ikWeight,1.f);
            float stretchAmount=qBound(0.f,stretches.value(c.target,c.stretch),1.f);
            bool useIK=ikWeight>0.f;
            float lockWeight=qBound(0.f,locks.value(c.target,c.lock),1.f)*ikWeight;
            Mat endControl=raw[c.end];
            if (c.lockTarget>=0 && lockWeight>0.f) {
                endControl=blendTransform(endControl,raw[c.lockTarget],lockWeight);
                for (int row=0;row<3;++row) endControl(row,3)=raw[c.end](row,3);
            }
            Mat wrist=base.inverted()*endControl;
            Mat turn=raw[c.end].inverted()*raw[c.twist];
            show(c.target,goal);
            show(c.pole,pole);
            if (c.roll>=0) show(c.roll,goal*foot);
            Mat solvedLowerPose=lower;
            if (useIK) {
                Mat fkUpper=upper, fkLower=lower;
                // Solve the triangle in the shoulder/hip space, preserving parent scale
                Mat local=base.inverted()*goal*foot;
                V delta=local.map(tip)-start;
                float reach=qBound(std::abs(a-b)+0.00001f,delta.length(),a+b);
                V dir=delta.lengthSquared()<1e-9f ? axis.normalized() : delta.normalized();
                V side=base.inverted().map(pole.map(pivot(c.pole)))-start;
                side-=dir*V::dotProduct(dir,side);
                if (side.lengthSquared()<1e-8f) {
                    side=V::crossProduct(dir,V(0,0,1));
                    if (side.lengthSquared()<1e-8f) side=V::crossProduct(dir,V(1,0,0));
                }
                if (std::abs(c.poleAngle)>0.00001f)
                    side=QQuaternion::fromAxisAndAngle(dir.normalized(),c.poleAngle*57.2957795f).rotatedVector(side);
                float along=(a*a-b*b+reach*reach)/(2*reach);
                float height=std::sqrt(qMax(0.f,a*a-along*along));
                if (reach>=a+b-0.00001f) height=0;
                V joint=start+dir*along+side.normalized()*height;
                // Blender's IK stretch extends both bones uniformly once the
                // goal passes their combined rest length. Keep each joint
                // transform anchored at its own rest pivot.
                float stretch=1.f;
                if (delta.length()>a+b && stretchAmount>0.f)
                    stretch=1.f+stretchAmount*(delta.length()/(a+b)-1.f);
                if (stretch>1.f) joint=start+dir*(a*stretch);
                V solvedEnd=start+dir*(stretch>1.f ? delta.length() : reach);
                // The leg IK pole is a child of the foot control. Matching
                // segment directions alone loses axial rotation when turning
                // a straight leg. Match the bend plane normal as well.
                auto orientSegment=[&](V origin,V from,V to) {
                    Mat swing=align(origin,from,to);
                    if (c.roll<0) return swing;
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
                Mat solvedUpper=base*segment(start,mid-start,joint-start);
                Mat shift;
                shift.translate(joint-mid);
                Mat solvedLower=base*shift*segment(mid,tip-mid,solvedEnd-joint);
                solvedLowerPose=solvedLower;
                upper=blendTransform(fkUpper,solvedUpper,ikWeight);
                lower=blendTransform(fkLower,solvedLower,ikWeight);
                show(c.upper,upper);
                show(c.lower,lower);
            }
            Mat extremity=lower*wrist;
            if (useIK) {
                Mat orient=goal*foot;
                Mat offset;
                offset.translate(solvedLowerPose.map(tip)-orient.map(tip));
                Mat ikExtremity=offset*orient*wrist;
                extremity=blendTransform(raw[c.lower]*wrist,ikExtremity,ikWeight);
            }
            // End cage samples are parented to the wrist/ankle, not the spline
            if (c.tip>=0)
                palette[c.tip]=extremity*turn*raw[c.end].inverted()*raw[c.tip];
            show(c.end,extremity);
            show(c.twist,extremity*turn);
            V forward=axis.normalized();
            Mat invBase=base.inverted();
            for (int i : c.spline) {
                // Retain the source cage weights and any keyed spline adjustments
                float along=V::dotProduct(pivot(i)-start,forward);
                Mat driver=along<a-0.001f ? upper : (along<a+b-0.001f ? lower : extremity*turn);
                if (c.spline.size()>=8) {
                    float step=axis.length()/float(c.spline.size());
                    float center=along+.5f*step;
                    float radius=qMin(2.5f*step,.48f*qMin(a,b));
                    if (std::abs(center-a)<radius)
                        driver=bendJoint(upper,lower,mid,forward,center-a,radius);
                    else if (std::abs(center-a-b)<radius)
                        driver=bendJoint(lower,extremity*turn,tip,forward,center-a-b,radius);
                }
                palette[i]=driver*invBase*raw[i];
            }
        }
        if (!drivers.isEmpty() && head>=0) {
            // Remove the parent's motion before measuring a panel drag.
            auto offset=[&](int i,int parent) {
                return (raw[parent]*rest[i]).inverted().map(raw[i].map(pivot(i)));
            };
            const int panel=drivers["Face Panel"];
            bool hasBlinkMapping=false;
            for (const FacialMapping& mapping : facialMappings)
                if (mapping.source==drivers["Left Eye Blink"] || mapping.source==drivers["Right Eye Blink"]) {
                    hasBlinkMapping=true;
                    break;
                }
            if (!hasBlinkMapping) {
                for (QString side : {QString("Left "),QString("Right ")}) {
                    int eye=drivers[side+"Eye"], iris=drivers[side+"Iris"];
                    float y=offset(drivers[side+"Eye Blink"],panel).y();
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
            }
            const int mouth=drivers["Mouth"];
            V drag=offset(drivers["Mouth Control"],panel);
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
            shift(top,0,.32f*open+.8f*lift);
            shift(bottom,0,-2.4f*open+.8f*lift);
            shift(drivers["Mouth Left"],width,-.88f*open+.48f*lift);
            shift(drivers["Mouth Right"],-width,-.88f*open+.48f*lift);
            for (const MouthSegment& segment : mouthSegments) {
                V input=drag;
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
            band(drivers["Teeth Upper"],top,-upper);
            band(drivers["Teeth Lower"],bottom,lower);
            band(drivers["Tongue Bendy"],bottom,lower+tongue);
            QHash<int,V> movements;
            for (const FacialMapping& mapping : facialMappings) {
                int parent=mapping.parent>=0 ? mapping.parent : panel;
                float input=offset(mapping.source,parent)[mapping.inputAxis];
                float t=(input-mapping.sourceMin)/(mapping.sourceMax-mapping.sourceMin);
                if (!mapping.extrapolate) t=qBound(0.f,t,1.f);
                V& move=movements[mapping.bone];
                move[mapping.outputAxis]+=mapping.targetMin+(mapping.targetMax-mapping.targetMin)*t;
            }
            for (auto it=movements.begin(); it!=movements.end(); ++it) {
                int i=it.key();
                Mat basis=raw[i]*rest[i], move;
                move.translate(it.value());
                palette[i]=basis*move*basis.inverted()*raw[i];
                show(i,palette[i]);
            }
        }

        if (head>=0 && squish>=0) {
            Mat relative=raw[head].inverted()*raw[squish];
            V axis=pivot(squish)-pivot(head);
            if (axis.lengthSquared()>0.001f && changed(relative)) {
                float scale=qBound(0.1f,V::dotProduct(relative.map(pivot(squish))-pivot(head),axis)/axis.lengthSquared(),4.f);
                Mat stretch;
                stretch.scale(1.f/std::sqrt(scale),scale,1.f/std::sqrt(scale));
                palette[head]=raw[head]*rest[head]*stretch*rest[head].inverted();
                Mat correction=palette[head]*raw[head].inverted();
                for (int i : face) {
                    palette[i]=correction*palette[i];
                    show(i,palette[i]);
                }
            }
        }
        if (torso>=0 && chest>=0 && head>=0) {
            V origin=pivot(torso), end=pivot(head);
            bendSpine(raw[torso],raw[chest],origin,end);
        }
    }
};
}
