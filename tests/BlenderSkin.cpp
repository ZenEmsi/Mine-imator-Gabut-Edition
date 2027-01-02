// Poses an exported rig like the editor does. BlenderSkin.py defines the matrix
// code of the engine in Matrix.inc and compares the result with Blender
#include <QFile>
#include <QJsonDocument>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include "Matrix.inc"
#include "BlenderPose.hpp"
#include "BlenderSkin.hpp"
using namespace CppProject;

static QByteArray read(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

static Matrix matrix(const QJsonValue& text)
{
    Matrix m;
    const auto values=QJsonDocument::fromJson(text.toString().toUtf8()).array();
    for (int i=0; i<16 && i<values.size(); ++i) m.m[i]=values[i].toDouble();
    return m;
}

struct Track { int parent=-1, flags=0; Matrix bind, arm, pose; bool property=false; };

// Usage: folder poses output. A pose holds nine channels for every track
int main(int, char** argv)
{
    const QString folder=QString::fromLocal8Bit(argv[1]);
    const auto doc=QJsonDocument::fromJson(read(folder+"/rig.json")).object();
    QVector<Track> tracks;
    QHash<QString,int> names;
    QByteArray metadata;
    for (auto value : doc["timelines"].toArray()) {
        const auto t=value.toObject();
        if (t["rig_index"].toInt()==-1 && !tracks.isEmpty()) break;
        Track track;
        track.parent=names.value(t["parent"].toString(),-1);
        track.flags=t["rig_flags"].toInt();
        track.bind=matrix(t["rig_rest"]);
        track.arm=t["rig_arm_rest"].isString() ? matrix(t["rig_arm_rest"]) : Matrix::Identity();
        track.property=t["rig_mode_role"].toInt()==4;
        if (tracks.isEmpty()) metadata=t["rig_metadata"].toString().toUtf8();
        names.insert(t["id"].toString(),tracks.size());
        tracks.append(track);
    }
    const QByteArray bytes=read(folder+"/0.bin");
    BlenderSkin skin;
    if (BlenderSkin::unpack(BlenderSkin::pack(bytes))!=bytes || BlenderSkin::check(bytes,metadata)!=tracks.size()-1 ||
        !skin.load(bytes,metadata) || !skin.evaluated) {
        std::puts("The exported rig is not valid");
        return 1;
    }
    QFile poses(argv[2]), output(argv[3]);
    poses.open(QIODevice::ReadOnly);
    output.open(QIODevice::WriteOnly);
    auto write=[&](const void* data, int size) { output.write(static_cast<const char*>(data),size); };
    QVector<double> channels(tracks.size()*9);
    const int size=channels.size()*8;
    double time=0;
    int count=0;
    while (poses.read(reinterpret_cast<char*>(channels.data()),size)==size) {
        for (int i=0; i<tracks.size(); ++i) {
            Track& t=tracks[i];
            const double* c=channels.constData()+9*i;
            if (t.property) {
                skin.setProperty(i-1,c[0]);
                continue;
            }
            const Matrix outer=t.parent>=0 ? tracks[t.parent].pose : Matrix::Identity(), world=tracks[0].pose;
            Matrix parent=t.bind*outer, place=parent;
            if (t.flags>=2) {
                place=BlenderPose::frame(outer,t.bind,world,t.arm,t.flags,true);
                parent=BlenderPose::frame(outer,t.bind,world,t.arm,t.flags,false);
            }
            const Matrix local=BlenderPose::basis(matrix_build(c[0],c[1],c[2],c[3],c[4],c[5],1,1,1),
                matrix_build(0,0,0,0,0,0,c[6],c[7],c[8]),t.flags);
            t.pose=t.flags>=2 ? BlenderPose::apply(local,parent,place,t.flags) : local*parent;
            if (t.flags&128) t.pose=BlenderPose::alignedScale(outer,world)*t.pose;
        }
        const Matrix inverse=tracks[0].pose.GetInversed();
        auto convert=[](const Matrix& m) {
            BlenderMath::M4 out;
            for (int i=0; i<16; ++i) out.m[i]=m.m[i];
            return out;
        };
        QVector<BlenderMath::M4> pose;
        for (int i=1; i<tracks.size(); ++i) pose.append(convert(tracks[i].pose*inverse));
        const auto start=std::chrono::steady_clock::now();
        skin.evaluate(pose,convert(tracks[0].pose));
        skin.deform();
        time+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        ++count;
        const int groups=skin.groups.size(), bones=skin.graph.bones.size();
        write(&groups,4);
        for (const auto& group : qAsConst(skin.groups)) {
            const int header[3]={group.material,group.vertices.size(),group.indices.size()};
            write(header,sizeof(header));
            for (const auto& v : group.vertices) write(&v,sizeof(v));
            write(group.indices.constData(),group.indices.size()*4);
        }
        write(&bones,4);
        for (int i=0; i<bones; ++i) {
            write(skin.controls.display[i].constData(),64);
            const int shown=skin.graph.shown(i);
            write(&shown,4);
        }
    }
    std::printf("%d poses, %.2f ms each\n",count,time/std::max(1,count));
}
