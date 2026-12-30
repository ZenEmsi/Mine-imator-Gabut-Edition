#include "../CppProject/BlenderControls.hpp"
#include <cstdio>

int main()
{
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
                     {"spline",QJsonArray{8,9,10}},
                     {"parent_spaces",QJsonArray{QJsonObject{{"bone",7}},QJsonObject{{"bone",9}}}},
                     {"parent_default",0}};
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
    pose.fill(Mat());
    pose[2].translate(8,0,0);
    rig.evaluate(pose,Mat());
    if ((pose[9].map(V(2,0,0))-V(2,0,0)).length()>.0001f) return 6;
    auto stretching=limb;
    stretching.insert("stretch",1.0);
    Rig stretchRig;
    stretchRig.load(QJsonObject{{"chains",QJsonArray{stretching}}},bind);
    pose.fill(Mat());
    pose[2].translate(8,0,0);
    stretchRig.evaluate(pose,Mat());
    if ((pose[11].map(V(2,0,0))-V(10,0,0)).length()>.001f) return 20;
    stretching.insert("stretch",.5);
    Rig partialStretchRig;
    partialStretchRig.load(QJsonObject{{"chains",QJsonArray{stretching}}},bind);
    pose.fill(Mat());
    pose[2].translate(8,0,0);
    partialStretchRig.evaluate(pose,Mat());
    if ((pose[11].map(V(2,0,0))-V(6,0,0)).length()>.001f) return 25;
    Rig animatedStretchRig;
    auto animatedStretch=limb;
    animatedStretch.insert("stretch",1.0);
    animatedStretchRig.load(QJsonObject{{"chains",QJsonArray{animatedStretch}}},bind);
    animatedStretchRig.stretches[2]=.5f;
    pose.fill(Mat());
    pose[2].translate(8,0,0);
    animatedStretchRig.evaluate(pose,Mat());
    if ((pose[11].map(V(2,0,0))-V(6,0,0)).length()>.001f) return 30;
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
    rig.modes[2]=3;
    rig.blends[2]=.5f;
    pose.fill(Mat());
    pose[2].translate(-1,0,0);
    rig.evaluate(pose,Mat());
    if ((pose[11].map(V(2,0,0))-V(1.5f,0,0)).length()>.001f) return 24;
    Rig parentSpaceRig;
    parentSpaceRig.load(QJsonObject{{"chains",QJsonArray{limb}}},bind);
    parentSpaceRig.modes[2]=2;
    parentSpaceRig.parents[2]=1;
    pose.fill(Mat());
    pose[2].translate(-1,0,0);
    pose[9].translate(0,2,0);
    parentSpaceRig.evaluate(pose,Mat());
    if (pose[11].map(V(2,0,0)).y()<1.7f) return 26;
    auto parentOffsetLimb=limb;
    QJsonArray identity{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,-2,0,1};
    parentOffsetLimb.insert("parent_spaces",QJsonArray{
        QJsonObject{{"bone",7},{"inverse",QJsonArray{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}}},
        QJsonObject{{"bone",9},{"inverse",identity}}});
    Rig parentOffsetRig;
    parentOffsetRig.load(QJsonObject{{"chains",QJsonArray{parentOffsetLimb}}},bind);
    parentOffsetRig.modes[2]=2;
    parentOffsetRig.parents[2]=1;
    pose.fill(Mat());
    pose[2].translate(-1,0,0);
    pose[9].translate(0,2,0);
    parentOffsetRig.evaluate(pose,Mat());
    if (std::abs(parentOffsetRig.display.value(2).column(3).y())>.001f) return 28;
    auto lockedLimb=limb;
    lockedLimb.insert("lock_target",10);
    lockedLimb.insert("lock",.5);
    Rig lockRig;
    lockRig.load(QJsonObject{{"chains",QJsonArray{lockedLimb}}},bind);
    lockRig.modes[2]=2;
    pose.fill(Mat());
    pose[2].translate(-1,0,0);
    pose[10].rotate(90,0,0,1);
    lockRig.evaluate(pose,Mat());
    if (std::abs(pose[11].mapVector(V(1,0,0)).y()-.7071067f)>.01f) return 27;
    Rig temporalRig;
    temporalRig.load(QJsonObject{{"chains",QJsonArray{limb}}},bind);
    QVector<Mat> poseA(12), poseB(12);
    poseA[2].translate(-1,0,0);
    poseB[2].translate(0,-1,0);
    temporalRig.modes[2]=2;
    auto sequenceA=poseA;
    temporalRig.evaluate(sequenceA,Mat());
    auto resultA=sequenceA;
    temporalRig.modes[2]=1;
    temporalRig.evaluate(poseB,Mat());
    temporalRig.modes[2]=2;
    temporalRig.evaluate(poseA,Mat());
    for (int i=0;i<poseA.size();++i)
        for (int j=0;j<16;++j)
            if (std::abs(poseA[i].constData()[j]-resultA[i].constData()[j])>1e-6f) return 29;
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
    auto mirroredPole=limb;
    mirroredPole.insert("pole_angle",3.14159265);
    Rig mirrored;
    mirrored.load(QJsonObject{{"chains",QJsonArray{mirroredPole}}},bind);
    pose.fill(Mat());
    pose[2].translate(-1,0,0);
    mirrored.evaluate(pose,Mat());
    if (pose[8].map(V(1,0,0)).y()>-.86f) return 21;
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
            "Teeth Upper M","Teeth Lower M","Tongue Bendy","Tongue Bendy Tail",
            "Round Mouth Left","Left Mouth Upper 1","Left Eye Upper",
            "Eyelid Upper Control","Eyelid Lower Control"})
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
    QJsonObject mouthSegment{{"bone",controls.value("Left Mouth Upper 1")},
        {"round",controls.value("Round Mouth Left")},
        {"source_min",QJsonArray{-0.4,-0.3}}, {"source_max",QJsonArray{0,0}},
        {"target_min",QJsonArray{-0.06,0.0255}}, {"target_max",QJsonArray{0,0}}};
    QJsonObject eyelidMapping{{"bone",controls.value("Left Eye Upper")},
        {"source",controls.value("Left Eye Blink")}, {"parent",controls.value("Face Panel")},
        {"input_axis",1}, {"output_axis",1}, {"source_min",0}, {"source_max",0.2},
        {"target_min",0}, {"target_max",0.15}, {"extrapolate",false}};
    Rig segmentPanel;
    segmentPanel.load(QJsonObject{{"chains",QJsonArray{limb}}, {"head",6},
        {"drivers",controls}, {"mouth_segments",QJsonArray{mouthSegment}},
        {"facial_mappings",QJsonArray{eyelidMapping}}},bind);
    pose.fill(parent,next);
    bone("Round Mouth Left").translate(0,-1.6f,0);
    bone("Mouth Control").translate(-3.2f,-2.4f,0);
    bone("Left Eye Blink").translate(0,1.6f,0);
    segmentPanel.evaluate(pose,Mat());
    int segmentIndex=controls.value("Left Mouth Upper 1").toInt();
    V segmentPivot=segmentPanel.rest[segmentIndex].column(3).toVector3D();
    float segmentY=(pose[controls.value("Mouth").toInt()]*segmentPanel.rest[controls.value("Mouth").toInt()])
        .inverted().map(pose[segmentIndex].map(segmentPivot)).y();
    if (std::abs(segmentY-.204f)>.001f) return 22;
    int eyelidIndex=controls.value("Left Eye Upper").toInt();
    if (std::abs(parent.inverted().map(pose[eyelidIndex].map(V())).y()-1.2f)>.001f) return 23;
    std::puts("PASS limb IK/FK, pole angle, stretch, blink mapping and mouth segments under rotation");
    return 0;
}
