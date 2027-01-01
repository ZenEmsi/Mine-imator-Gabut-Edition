#pragma once

#include "BlenderGraph.hpp"
#include <QDataStream>
#include <QtEndian>

// Deforms the meshes of any exported Blender rig in the order of their modifiers.
// BlenderMesh.py writes the description, the steps and the arrays they refer to
namespace CppProject
{
struct BlenderMesh
{
    using V3 = BlenderMath::V3;
    using M4 = BlenderMath::M4;
    using Number = BlenderGraph::Number;
    struct F3 { float x=0, y=0, z=0; };
    struct Skin { QVector<int> offsets, bones; QVector<float> weights; };
    struct Key { Number value, mute; double low=0, high=1; QVector<int> vertices; QVector<F3> offsets; };
    struct Step {
        enum Type { Armature, Lattice, Blend, Attach } type=Armature;
        Skin skin;              // For blends these are vertices and their weights
        QVector<float> mask;
        QVector<int> corners;
        QVector<F3> places;
        bool volume=false;
        int lattice=-1;
        double strength=1;
    };
    struct Part { int material=0; QVector<quint32> indices; };
    struct Mesh {
        int object=-1, points=0; // Number of points that the steps end with
        Number hide;
        bool turned=false;      // The bones reach the final points directly
        QVector<Key> keys;
        QVector<F3> base, normals, flat; // flat are normals of the surface at rest
        QVector<Step> steps;
        QVector<int> nodes, shading, projected;
        QVector<float> uvs, limits; // Smallest and largest projected coordinates
        QVector<Part> parts;
        int shades=0, projector=-1, projectAfter=0;
        double u[4]={}, v[4]={};
        QVector<int> bones, bendies, lattices; // What it depends on
        // Result of the last change
        bool hidden=false, ready=false, flipped=false;
        QVector<F3> outPositions, outNormals;
        QVector<float> outUvs, state;
    };
    struct Lattice {
        int object=-1, size[3]={1,1,1}, basis[3]={};
        V3 low, high;
        bool outside=false;
        QVector<Key> keys;
        QVector<F3> points;
        QVector<float> mask;
        Skin skin;
        QVector<V3> moved;      // Offsets from the undeformed grid
    };
    QVector<Mesh> meshes;
    QVector<Lattice> lattices;

    // --------------------------------------------------------------- files

    struct Arrays {
        QVector<QVector<float>> floats;
        QVector<QVector<int>> integers;
        bool read(QDataStream& in)
        {
            quint32 count=0;
            in >> count;
            if (in.status()!=QDataStream::Ok || count>1000000) return false;
            for (quint32 i=0; i<count; ++i) {
                quint32 kind=0, size=0;
                in >> kind >> size;
                if (in.status()!=QDataStream::Ok || kind>1 || size>quint32(in.device()->bytesAvailable()/4)) return false;
                QVector<quint32> raw(size);
                if (in.readRawData(reinterpret_cast<char*>(raw.data()),int(size*4))!=int(size*4)) return false;
                QVector<float> f;
                QVector<int> n;
                if (kind) { n.resize(size); for (quint32 k=0; k<size; ++k) n[k]=int(qFromLittleEndian(raw[k])); }
                else {
                    f.resize(size);
                    for (quint32 k=0; k<size; ++k) {
                        const quint32 v=qFromLittleEndian(raw[k]);
                        std::memcpy(&f[k],&v,4);
                        if (!std::isfinite(f[k])) return false;
                    }
                }
                floats.append(f);
                integers.append(n);
            }
            return true;
        }
        QVector<float> real(const QJsonValue& v) const { return floats.value(v.toInt(-1)); }
        QVector<int> whole(const QJsonValue& v) const { return integers.value(v.toInt(-1)); }
        QVector<F3> points(const QJsonValue& v) const
        {
            const auto f=real(v);
            QVector<F3> out(f.size()/3);
            for (int i=0; i<out.size(); ++i) out[i]={f[3*i],f[3*i+1],f[3*i+2]};
            return out;
        }
    };

    bool load(const QJsonArray& list, const QJsonArray& cages, const Arrays& arrays, const BlenderGraph& graph)
    {
        meshes.clear();
        lattices.clear();
        bool good=true;
        auto inside=[](const QVector<int>& values, int size) {
            for (int v : values) if (v<0 || v>=size) return false;
            return true;
        };
        auto skinned=[&](const Skin& s, int count, int size) {
            if (s.offsets.size()!=count+1 || s.bones.size()!=s.weights.size() || !inside(s.bones,size) || s.offsets.first()!=0) return false;
            for (int i=0; i<count; ++i) if (s.offsets[i]>s.offsets[i+1]) return false;
            return s.offsets.last()==s.bones.size();
        };
        auto readNumber=[&](const QJsonValue& v) {
            const Number n=BlenderGraph::number(v);
            if (n.driver>=graph.drivers.size()) good=false;
            return n;
        };
        auto readKeys=[&](const QJsonValue& value, int count) {
            QVector<Key> keys;
            for (auto entry : value.toArray()) {
                const auto o=entry.toObject();
                Key k{readNumber(o["value"]),readNumber(o["mute"]),o["low"].toDouble(),o["high"].toDouble(1),arrays.whole(o["vertices"]),arrays.points(o["offsets"])};
                if (k.vertices.size()!=k.offsets.size() || !inside(k.vertices,count)) good=false;
                keys.append(k);
            }
            return keys;
        };
        auto isObject=[&](int i) { return i>=0 && i<graph.objects.size(); };
        for (auto value : cages) {
            const auto o=value.toObject();
            Lattice l;
            l.object=o["object"].toInt(-1);
            l.points=arrays.points(o["points"]);
            l.keys=readKeys(o["keys"],l.points.size());
            l.outside=o["outside"].toBool();
            l.mask=arrays.real(o["mask"]);
            for (int i=0; i<3; ++i) {
                l.size[i]=qBound(1,o["size"].toArray()[i].toInt(1),64);
                l.basis[i]=o["basis"].toArray()[i].toInt();
                l.low[i]=o["low"].toArray()[i].toDouble();
                l.high[i]=o["high"].toArray()[i].toDouble();
            }
            const int count=l.size[0]*l.size[1]*l.size[2];
            if (!isObject(l.object) || l.points.size()!=count || (!l.mask.isEmpty() && l.mask.size()!=count)) return false;
            const auto skin=o["skin"].toArray();
            if (skin.size()==3) {
                l.skin={arrays.whole(skin[0]),arrays.whole(skin[1]),arrays.real(skin[2])};
                if (!skinned(l.skin,count,graph.bones.size())) return false;
            }
            lattices.append(l);
        }
        for (auto value : list) {
            const auto o=value.toObject();
            Mesh m;
            m.object=o["object"].toInt(-1);
            m.hide=readNumber(o["hide"]);
            m.turned=true;
            m.base=arrays.points(o["base"]);
            m.keys=readKeys(o["keys"],m.base.size());
            if (!isObject(m.object)) return false;
            int count=m.base.size();
            QSet<int> usedBones, usedLattices;
            for (auto entry : o["steps"].toArray()) {
                const auto s=entry.toObject();
                const QString type=s["type"].toString();
                Step step;
                step.type=type=="armature" ? Step::Armature : type=="lattice" ? Step::Lattice : type=="blend" ? Step::Blend : Step::Attach;
                step.mask=arrays.real(s["mask"]);
                step.strength=s["strength"].toDouble(1);
                if (!step.mask.isEmpty() && step.mask.size()!=count) return false;
                if (step.type==Step::Armature) {
                    step.volume=s["volume"].toBool();
                    step.skin={arrays.whole(s["offsets"]),arrays.whole(s["bones"]),arrays.real(s["weights"])};
                    if (!skinned(step.skin,count,graph.bones.size())) return false;
                    for (int b : qAsConst(step.skin.bones)) usedBones.insert(b);
                } else if (step.type==Step::Lattice) {
                    step.lattice=s["lattice"].toInt(-1);
                    if (step.lattice<0 || step.lattice>=lattices.size()) return false;
                    usedLattices.insert(step.lattice);
                } else if (step.type==Step::Blend) {
                    step.skin={arrays.whole(s["offsets"]),arrays.whole(s["vertices"]),arrays.real(s["weights"])};
                    const int next=step.skin.offsets.size()-1;
                    if (next<0 || !skinned(step.skin,next,count)) return false;
                    count=next;
                } else {
                    step.corners=arrays.whole(s["corners"]);
                    step.places=arrays.points(s["places"]);
                    if (step.corners.size()!=3*step.places.size() || !inside(step.corners,count)) return false;
                    count=step.places.size();
                }
                m.turned=m.turned && step.type<Step::Blend;
                m.steps.append(step);
            }
            m.points=count;
            m.nodes=arrays.whole(o["nodes"]);
            m.shading=arrays.whole(o["shading"]);
            m.normals=arrays.points(o["normals"]);
            m.uvs=arrays.real(o["uvs"]);
            if (!inside(m.nodes,count) || m.shading.size()!=m.nodes.size() || m.normals.size()!=m.nodes.size() || m.uvs.size()!=2*m.nodes.size()) return false;
            for (int s : qAsConst(m.shading)) {
                if (s<0 || s>=m.nodes.size()) return false;
                m.shades=std::max(m.shades,s+1);
            }
            const auto projection=o["projection"].toObject();
            if (!projection.isEmpty()) {
                m.projector=projection["object"].toInt(-1);
                m.projectAfter=projection["step"].toInt();
                m.projected=arrays.whole(projection["nodes"]);
                m.limits=arrays.real(projection["limits"]);
                if (m.limits.size()!=4*m.projected.size()) return false;
                for (int i=0; i<4; ++i) { m.u[i]=projection["u"].toArray()[i].toDouble(); m.v[i]=projection["v"].toArray()[i].toDouble(); }
                if (!isObject(m.projector) || !inside(m.projected,m.nodes.size()) || m.projectAfter>m.steps.size()) return false;
                for (int i=m.projectAfter; i<m.steps.size(); ++i) if (m.steps[i].type>=Step::Blend) m.projector=-1;
            }
            for (auto part : o["parts"].toArray()) {
                const auto indices=arrays.whole(part.toArray()[1]);
                if (!inside(indices,m.nodes.size()) || indices.size()%3) return false;
                Part p;
                p.material=part.toArray()[0].toInt();
                for (int i : indices) p.indices.append(quint32(i));
                m.parts.append(p);
            }
            for (int l : qAsConst(usedLattices)) for (int b : qAsConst(lattices[l].skin.bones)) usedBones.insert(b);
            for (int b : qAsConst(usedBones)) {
                m.bones.append(b);
                if (graph.bones[b].bendy>=0) m.bendies.append(graph.bones[b].bendy);
            }
            for (int l : qAsConst(usedLattices)) m.lattices.append(l);
            QVector<V3> rest(m.base.size());
            for (int i=0; i<rest.size(); ++i) rest[i]=wide(m.base[i]);
            for (const Step& step : qAsConst(m.steps)) if (step.type>=Step::Blend) rest=rebuilt(step,rest,1);
            const auto flat=surface(m,rest);
            m.flat.resize(flat.size());
            for (int i=0; i<flat.size(); ++i) m.flat[i]=thin(flat[i]);
            meshes.append(m);
        }
        return good;
    }

    // ---------------------------------------------------------- evaluation

    // Returns the meshes that look different from the last time
    QVector<int> update(const BlenderGraph& graph)
    {
        deltas.resize(graph.bones.size());
        for (int i=0; i<deltas.size(); ++i) deltas[i]=graph.pose[i]*graph.bones[i].restInverse;
        for (Lattice& l : lattices) bend(l,graph);
        QVector<int> changed, moved;
        for (int i=0; i<meshes.size(); ++i) {
            Mesh& m=meshes[i];
            const bool hidden=graph.get(m.hide)>=.5;
            const bool same=m.ready && m.hidden==hidden && (hidden || !differs(m,graph));
            if (same) continue;
            if (!hidden && (m.hidden || !m.ready)) differs(m,graph);
            m.hidden=hidden;
            m.ready=true;
            changed.append(i);
            if (!hidden) moved.append(i);
        }
        Mesh* all=meshes.data();
        #pragma omp parallel for schedule(dynamic)
        for (int i=0; i<moved.size(); ++i) deform(all[moved.at(i)],graph);
        return changed;
    }

    static double amount(const Key& k, const BlenderGraph& graph)
    {
        return graph.get(k.mute)>=.5 ? 0 : qBound(k.low,graph.get(k.value),k.high);
    }

private:
    QVector<M4> deltas;
    QVector<float> fresh;

    bool differs(Mesh& m, const BlenderGraph& graph)
    {
        fresh.clear();
        auto add=[&](const M4& x) { for (int i=0; i<15; ++i) if (i%4!=3) fresh.append(float(x.m[i])); };
        add(graph.worldInverse*graph.objectWorld[m.object]);
        if (m.projector>=0) add(graph.worldInverse*graph.objectWorld[m.projector]);
        for (const Key& k : qAsConst(m.keys)) fresh.append(float(amount(k,graph)));
        for (int b : qAsConst(m.bones)) add(deltas[b]);
        for (int b : qAsConst(m.bendies)) for (const M4& s : graph.sections[b]) add(s);
        for (int l : qAsConst(m.lattices)) {
            add(graph.worldInverse*graph.objectWorld[lattices[l].object]);
            for (const V3& p : qAsConst(lattices[l].moved)) { fresh.append(float(p.x)); fresh.append(float(p.y)); fresh.append(float(p.z)); }
        }
        bool same=fresh.size()==m.state.size();
        for (int i=0; same && i<fresh.size(); ++i) same=std::abs(fresh[i]-m.state[i])<=.000002f;
        if (!same) m.state=fresh;
        return !same;
    }

    static V3 wide(const F3& f) { return {f.x,f.y,f.z}; }

    // Move a point with its bones. Points without weights stay where they are
    V3 skinned(const Skin& skin, int i, const V3& p, bool volume, const BlenderGraph& graph, M4* matrix=nullptr) const
    {
        M4 sum;
        for (double& v : sum.m) v=0;
        double total=0;
        DualQuat dual;
        auto add=[&](int bone, const M4& m, double weight) {
            if (volume) dual.add(m,bone<0 ? M4() : graph.bones[bone].rest,weight);
            else for (int k=0; k<16; ++k) sum.m[k]+=m.m[k]*weight;
        };
        for (int j=skin.offsets[i]; j<skin.offsets[i+1]; ++j) {
            const int b=skin.bones[j];
            const double weight=skin.weights[j];
            const auto& bone=graph.bones[b];
            if (bone.bendy>=0) {
                const auto& sections=graph.sections[bone.bendy];
                const int segments=sections.size()-1;
                const double at=qBound(0.,bone.restInverse.map(p).y/bone.length,1.)*segments;
                const int k=qBound(0,int(std::floor(at)),segments-1);
                const double part=qBound(0.,at-k,1.);
                add(b,sections[k],weight*(1-part));
                add(b,sections[k+1],weight*part);
            } else add(b,deltas[b],weight);
            total+=weight;
        }
        if (total<=.0001) { if (matrix) *matrix=M4(); return p; }
        if (volume) return dual.map(p,total,matrix);
        for (double& v : sum.m) v/=total;
        if (matrix) *matrix=sum;
        return sum.map(p);
    }

    // Blended dual quaternions keep the volume of bending limbs (Kavan et al. 2007)
    struct DualQuat {
        BlenderMath::Quat turn{0,0,0,0}, move{0,0,0,0};
        M4 scale;
        double scaled=0;
        bool started=false;
        DualQuat() { for (double& v : scale.m) v=0; }
        void add(const M4& m, const M4& rest, double weight)
        {
            using namespace BlenderMath;
            M4 rigid=m, stretch;
            const M4 posed=m*rest;
            const V3 size=posed.size();
            if (std::abs(size.x-1)>1e-4 || std::abs(size.y-1)>1e-4 || std::abs(size.z-1)>1e-4 || straighten(m,1).det()<0) {
                // Take the scale out in the axes of the bone
                rigid=(straighten(posed,1).moved(posed.at()))*straighten(rest,1).moved(rest.at()).inverse();
                stretch=rigid.inverse()*m;
                for (int i=0; i<16; ++i) scale.m[i]+=stretch.m[i]*weight;
                scaled+=weight;
            }
            const Quat q=Quat::from(rigid.rotation());
            const V3 t=rigid.at();
            const Quat d=(Quat{0,t.x,t.y,t.z}*q)*.5;
            const double sign=started && q.dot(turn)<0 ? -weight : weight;
            started=true;
            turn=turn+q*sign;
            move=move+d*sign;
        }
        V3 map(V3 p, double total, M4* matrix) const
        {
            using namespace BlenderMath;
            M4 s;
            if (scaled>0) {
                s=scale;
                for (int i=0; i<4; ++i) s.m[5*i]+=total-scaled;
                for (double& v : s.m) v/=total;
            }
            const double length=std::sqrt(turn.dot(turn));
            if (length<=0) return p;
            const Quat q=turn*(1/length), d=move*(1/length);
            const Quat t=(d*Quat{q.w,-q.x,-q.y,-q.z})*2;
            const M4 m=q.matrix().moved({t.x,t.y,t.z})*s;
            if (matrix) *matrix=m;
            return m.map(p);
        }
    };

    // ------------------------------------------------------------ lattices

    void bend(Lattice& l, const BlenderGraph& graph) const
    {
        QVector<V3> points(l.points.size());
        for (int i=0; i<points.size(); ++i) points[i]=wide(l.points[i]);
        for (const Key& k : qAsConst(l.keys)) {
            const double value=amount(k,graph);
            if (value!=0) for (int i=0; i<k.vertices.size(); ++i) points[k.vertices[i]]=points[k.vertices[i]]+wide(k.offsets[i])*value;
        }
        if (!l.skin.offsets.isEmpty()) {
            const M4 place=graph.worldInverse*graph.objectWorld[l.object], back=place.inverse();
            for (int i=0; i<points.size(); ++i) points[i]=back.map(skinned(l.skin,i,place.map(points[i]),false,graph));
        }
        l.moved.resize(points.size());
        int i=0;
        for (int w=0; w<l.size[2]; ++w)
            for (int v=0; v<l.size[1]; ++v)
                for (int u=0; u<l.size[0]; ++u, ++i) {
                    const int at[3]={u,v,w};
                    V3 grid;
                    for (int a=0; a<3; ++a) grid[a]=l.low[a]+(l.size[a]>1 ? (l.high[a]-l.low[a])*at[a]/(l.size[a]-1) : 0);
                    l.moved[i]=points[i]-grid;
                    if (l.outside && u>0 && v>0 && w>0 && u<l.size[0]-1 && v<l.size[1]-1 && w<l.size[2]-1) l.moved[i]={};
                }
    }

    static void spread(double t, int basis, double* out)
    {
        const double t2=t*t, t3=t2*t;
        if (basis==0) { out[0]=out[3]=0; out[1]=1-t; out[2]=t; }
        else if (basis==2) {
            out[0]=(-t3+3*t2-3*t+1)/6;
            out[1]=(3*t3-6*t2+4)/6;
            out[2]=(-3*t3+3*t2+3*t+1)/6;
            out[3]=t3/6;
        } else {
            const double f=basis==1 ? .71 : .5;
            out[0]=-f*t3+2*f*t2-f*t;
            out[1]=(2-f)*t3+(f-3)*t2+1;
            out[2]=(f-2)*t3+(3-2*f)*t2+f*t;
            out[3]=f*t3-f*t2;
        }
    }

    static V3 pulled(const Lattice& l, const V3& p)
    {
        double weights[3][4];
        int first[3];
        for (int a=0; a<3; ++a) {
            if (l.size[a]<2) { weights[a][0]=weights[a][2]=weights[a][3]=0; weights[a][1]=1; first[a]=0; continue; }
            const double at=(p[a]-l.low[a])*(l.size[a]-1)/(l.high[a]-l.low[a]);
            const double cell=std::floor(at);
            spread(at-cell,l.basis[a],weights[a]);
            first[a]=int(qBound(-1e6,cell,1e6));
        }
        V3 sum;
        for (int w=0; w<4; ++w) {
            if (weights[2][w]==0) continue;
            const int c=qBound(0,first[2]+w-1,l.size[2]-1);
            for (int v=0; v<4; ++v) {
                const double wv=weights[2][w]*weights[1][v];
                if (wv==0) continue;
                const int b=qBound(0,first[1]+v-1,l.size[1]-1);
                for (int u=0; u<4; ++u) {
                    const double weight=wv*weights[0][u];
                    if (weight==0) continue;
                    const int i=qBound(0,first[0]+u-1,l.size[0]-1)+l.size[0]*(b+l.size[1]*c);
                    sum=sum+l.moved[i]*(l.mask.isEmpty() ? weight : weight*l.mask[i]);
                }
            }
        }
        return sum;
    }

    // -------------------------------------------------------------- meshes

    void deform(Mesh& m, const BlenderGraph& graph)
    {
        const M4 place=graph.worldInverse*graph.objectWorld[m.object];
        m.flipped=place.det()<0;
        QVector<V3> points(m.base.size());
        for (int i=0; i<points.size(); ++i) points[i]=wide(m.base[i]);
        for (const Key& k : qAsConst(m.keys)) {
            const double value=amount(k,graph);
            if (value!=0) for (int i=0; i<k.vertices.size(); ++i) points[k.vertices[i]]=points[k.vertices[i]]+wide(k.offsets[i])*value;
        }
        for (V3& p : points) p=place.map(p);
        m.outUvs=m.uvs;
        QVector<M4> turns;
        for (int s=0; s<=m.steps.size(); ++s) {
            if (m.projector>=0 && s==m.projectAfter) project(m,points,graph);
            if (s==m.steps.size()) break;
            const Step& step=m.steps[s];
            switch (step.type) {
            case Step::Armature:
                if (m.turned && turns.isEmpty()) turns.resize(points.size());
                for (int i=0; i<points.size(); ++i) {
                    M4 turn;
                    const V3 p=skinned(step.skin,i,points[i],step.volume,graph,m.turned ? &turn : nullptr);
                    if (m.turned && (step.mask.isEmpty() || step.mask[i]>.5f)) turns[i]=turn*turns[i];
                    points[i]=step.mask.isEmpty() ? p : points[i]+(p-points[i])*step.mask[i];
                }
                break;
            case Step::Lattice: {
                const Lattice& l=lattices[step.lattice];
                const M4 cage=graph.worldInverse*graph.objectWorld[l.object], back=cage.inverse();
                for (int i=0; i<points.size(); ++i) {
                    const double strength=step.strength*(step.mask.isEmpty() ? 1 : step.mask[i]);
                    if (strength!=0) points[i]=points[i]+cage.turn(pulled(l,back.map(points[i])))*strength;
                }
                break;
            }
            default:
                points=rebuilt(step,points,size(place));
                break;
            }
        }
        m.outPositions.resize(m.nodes.size());
        m.outNormals.resize(m.nodes.size());
        for (int i=0; i<m.nodes.size(); ++i) m.outPositions[i]=thin(points[m.nodes[i]]);
        shade(m,points,turns,place);
    }

    static double size(const M4& m) { return std::cbrt(std::abs(m.det())); }
    static F3 thin(const V3& v) { return {float(v.x),float(v.y),float(v.z)}; }

    static void project(Mesh& m, const QVector<V3>& points, const BlenderGraph& graph)
    {
        const M4 view=(graph.worldInverse*graph.objectWorld[m.projector]).inverse();
        for (int i=0; i<m.projected.size(); ++i) {
            const int n=m.projected[i];
            const float* limit=m.limits.constData()+4*i;
            const V3 p=view.map(points[m.nodes[n]]);
            auto along=[&](const double* plane, int axis) {
                const float at=float(plane[0]*p.x+plane[1]*p.y+plane[2]*p.z+plane[3]);
                return std::min(std::max(at,limit[axis]),limit[axis+2]);
            };
            m.outUvs[2*n]=along(m.u,0);
            m.outUvs[2*n+1]=1-along(m.v,1);
        }
    }

    // Points made by modifiers after the deformation
    static QVector<V3> rebuilt(const Step& step, const QVector<V3>& points, double scale)
    {
        QVector<V3> next;
        if (step.type==Step::Blend) {
            next.resize(step.skin.offsets.size()-1);
            for (int i=0; i<next.size(); ++i)
                for (int j=step.skin.offsets[i]; j<step.skin.offsets[i+1]; ++j)
                    next[i]=next[i]+points[step.skin.bones[j]]*step.skin.weights[j];
            return next;
        }
        next.resize(step.places.size());
        for (int i=0; i<next.size(); ++i) {
            const V3 a=points[step.corners[3*i]], b=points[step.corners[3*i+1]]-a, c=points[step.corners[3*i+2]]-a;
            const V3 f=wide(step.places[i]);
            next[i]=a+b*f.x+c*f.y+b.cross(c).unit()*f.z*scale;
        }
        return next;
    }

    // Normals of the surface itself, weighted by the angles around every point
    static QVector<V3> surface(const Mesh& m, const QVector<V3>& points)
    {
        QVector<V3> sums(m.shades);
        for (const Part& part : qAsConst(m.parts))
            for (int t=0; t+2<part.indices.size(); t+=3) {
                const int n[3]={int(part.indices[t]),int(part.indices[t+1]),int(part.indices[t+2])};
                const V3 p[3]={points[m.nodes[n[0]]],points[m.nodes[n[1]]],points[m.nodes[n[2]]]};
                const V3 face=(p[1]-p[0]).cross(p[2]-p[0]).unit();
                for (int k=0; k<3; ++k) {
                    const V3 a=(p[(k+1)%3]-p[k]).unit(), b=(p[(k+2)%3]-p[k]).unit();
                    sums[m.shading[n[k]]]=sums[m.shading[n[k]]]+face*std::acos(qBound(-1.,a.dot(b),1.));
                }
            }
        for (V3& n : sums) n=n.unit();
        return sums;
    }

    // Normals follow the surface and keep what was edited by hand in Blender
    static void shade(Mesh& m, const QVector<V3>& points, const QVector<M4>& turns, const M4& place)
    {
        if (m.steps.isEmpty() && m.keys.isEmpty()) {
            const M4 back=place.moved({}).inverse();
            for (int i=0; i<m.nodes.size(); ++i) {
                const V3 n=wide(m.normals[i]);
                m.outNormals[i]=thin(V3{back.col(0).dot(n),back.col(1).dot(n),back.col(2).dot(n)}.unit());
            }
            return;
        }
        const auto now=surface(m,points);
        const double side=place.det()<0 ? -1 : 1;
        const M4 base=place.moved({}).inverse();
        for (int i=0; i<m.nodes.size(); ++i) {
            const M4 back=turns.isEmpty() ? base : (turns[m.nodes[i]]*place).moved({}).inverse();
            auto turned=[&](const F3& f) {
                const V3 n=wide(f);
                return V3{back.col(0).dot(n),back.col(1).dot(n),back.col(2).dot(n)}.unit();
            };
            const V3 n=turned(m.normals[i]), from=turned(m.flat[m.shading[i]]), to=now[m.shading[i]]*side;
            const double c=from.dot(to);
            if (from.length()<.5 || to.length()<.5) m.outNormals[i]=thin(n);
            else if (c<-.9999) m.outNormals[i]=thin(n*-1);
            else {
                // Shortest turn between both surface normals
                const V3 axis=from.cross(to);
                m.outNormals[i]=thin((n*c+axis.cross(n)+axis*(axis.dot(n)/(1+c))).unit());
            }
        }
    }
};
}
