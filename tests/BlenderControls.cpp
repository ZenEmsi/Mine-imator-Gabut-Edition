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
                     {"spline",QJsonArray{8,9,10}}};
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
    std::puts("PASS rest, IK reach, end position, pole reversal, FK and face stretch");
    return 0;
}
