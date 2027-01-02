#pragma once

#include "BlenderControls.hpp"
#include "BlenderExtrude.hpp"
#include "BlenderMesh.hpp"
#include <QByteArray>
#include <QDataStream>
#include <QJsonDocument>
#include <QMap>
#include <QtEndian>
#include <cstring>

namespace CppProject
{
// Deforms the mesh of an exported rig. Corners that deform alike share one
// vertex, and a pose only rebuilds the materials it actually changes. MIR1 and
// MIR2 data hold weighted corners, MIR3 data a whole rig for BlenderGraph
struct BlenderSkin
{
    using Mat = BlenderControls::Mat;
    using V = BlenderControls::V;
    struct Vertex { V position, normal; float u, v; };
    struct Group {
        int material=0;
        QVector<Vertex> vertices;   // Output of the last rebuild
        QVector<quint32> indices;   // Visible triangles of those vertices

        struct Point { V position; int first, count, shape, shapes, anchor; };
        struct Node { V normal; float u, v; int point, morph, morphs, plane; };
        struct Triangle { quint32 node[3]; int lash, pixel, part; };
        QVector<Point> points;
        QVector<Node> nodes;
        QVector<Triangle> triangles;
        QVector<int> bones, grids, shapes, limbs; // Everything that can move this material
        QVector<float> state;       // Values of the above at the last rebuild
        QVector<int> parts;         // Parts of the rig with conditions of their own, -1 is always there
        QVector<bool> present;      // Which of those the triangles were chosen for
        QVector<int> order, spots;  // Nodes and points of the visible triangles
        bool teeth=false, tongue=false, eyes=false, lashes=false, head=false, torso=false;
        int lash=-1;
        bool hat=false;             // Flat pixels make room for those that bend away
        int version=-1;             // Extruded pixels that the triangles were chosen for
        int layer=-1;               // Layer of extruded skin pixels instead of a mesh
        bool guide=false;           // Copy of that layer above the head, to work with
        QVector<Vertex> resting;    // Extruded pixels before the head moves them
        QVector<float> boxes;       // Body settings that those were made for
        struct Piece { int mesh; QVector<int> nodes; QVector<quint32> indices; };
        QVector<Piece> pieces;      // Parts of a MIR3 rig that use this material
    };
    BlenderControls controls;
    BlenderGraph graph;
    BlenderMesh shape;
    bool evaluated=false;           // Whether the rig is a MIR3 one
    QVector<Mat> bind;
    QVector<Group> groups;
    QSet<int> skinGroups, teethGroups, tongueGroups, eyeWhiteGroups, blushGroups;
    BlenderExtrude extrude;
    bool valid=false;

    static constexpr int maxBytes=256*1024*1024;

    // Rig data is stored compressed inside projects. Earlier projects hold it as is
    static QString pack(const QByteArray& bytes)
    {
        return QString::fromLatin1(("MIZ1"+qCompress(bytes,9)).toBase64());
    }

    static QByteArray unpack(const QString& text)
    {
        const auto bytes=QByteArray::fromBase64(text.toLatin1());
        if (!bytes.startsWith("MIZ1")) return bytes;
        if (bytes.size()<8 || qFromBigEndian<quint32>(bytes.constData()+4)>quint32(maxBytes)) return {};
        return qUncompress(reinterpret_cast<const uchar*>(bytes.constData())+4,bytes.size()-4);
    }

    // Number of bones and properties in valid mesh data, or 0
    static int check(const QByteArray& bytes, const QByteArray& metadata=QByteArray())
    {
        BlenderSkin skin;
        if (bytes.startsWith("MIR3")) return skin.load(bytes,metadata) ? skin.bind.size() : 0;
        if (!skin.read(bytes)) return 0;
        const auto profile=QJsonDocument::fromJson(metadata).object()["controls"].toObject();
        const int inner=profile["inner"].toInt();
        if (inner<0 || inner>=skin.bind.size()) return 0;
        return skin.bind.size()-inner+profile["properties"].toArray().size();
    }

    bool load(const QByteArray& bytes, const QByteArray& metadata)
    {
        *this=BlenderSkin();
        if (bytes.startsWith("MIR3")) return loadGraph(bytes,metadata);
        if (!read(bytes)) return false;
        const auto doc=QJsonDocument::fromJson(metadata).object();
        const auto profile=doc["controls"].toObject();
        controls.load(profile,bind);
        findParts(doc["meshes"].toArray(),profile);
        liftDecals();
        loadAnchors(profile["anchors"].toObject());
        findPixels(doc["meshes"].toArray());
        build();
        buildPixels();
        // Only the shared vertices are needed from here on
        corners=QVector<Corner>();
        anchorCorners.clear();
        controls.uvCorners.clear();
        for (auto& shape : controls.shapes) {
            shape.corners.clear();
            shape.offsets.clear();
        }
        controls.mouthGrid.morphCorners.clear();
        for (auto& grid : controls.expressions) grid.morphCorners.clear();
        valid=!groups.isEmpty();
        return valid;
    }

    // Bones that the editor has a track for
    int tracked() const { return bind.size()-controls.inner; }

    // Poses are relative to the rig. Returns the indices of the rebuilt groups
    QVector<int> update(const QVector<Mat>& pose, const Mat& world)
    {
        palette.resize(bind.size());
        for (int i=0; i<bind.size(); ++i) {
            // Bones without a track stay where their parent carries them
            const int parent=i<tracked() ? -1 : controls.parents[i];
            palette[i]=i<tracked() ? pose[i]*bind[i] : parent>=0 ? palette[parent] : Mat();
        }
        controls.evaluate(palette,world);
        controls.followHead(palette);
        QVector<int> rebuilt;
        for (int i=0; i<groups.size(); ++i)
            if (moved(groups[i])) rebuilt.append(i);
        if (rebuilt.isEmpty()) return rebuilt;
        normals.resize(palette.size());
        for (int i=0; i<palette.size(); ++i) normals[i]=palette[i].normalMatrix();
        for (int i : rebuilt) deform(groups[i]);
        return rebuilt;
    }

    int pixelMaterial() const { return pixelGroups[0]; }

    // Extruded skin pixels as stored in projects. Returns whether they are new
    bool setPixels(const QString& text)
    {
        if (text==pixelText) return false;
        pixelText=text;
        extruded=BlenderExtrude::parse(text);
        hatLoose=extrude.sheets(1,extruded).loose;
        ++pixelVersion;
        return !extrude.pixels.isEmpty();
    }

    // --------------------------------------------- rigs with their own controls

    // Evaluate the rig for the matrices of the editor, which are relative to
    // the rig and do not know of any constraint
    void evaluate(const QVector<BlenderMath::M4>& pose, const BlenderMath::M4& world)
    {
        constexpr double unit=1./16;
        QVector<BlenderMath::M4> placed(graph.bones.size());
        for (int i=0; i<placed.size(); ++i) placed[i]=pose[i].moved(pose[i].at()*unit);
        for (int i=0; i<placed.size(); ++i) {
            const int parent=graph.bones[i].parent;
            graph.basis[i]=graph.keyed(i,placed[i],parent>=0 ? placed[parent] : BlenderMath::M4());
        }
        graph.evaluate();
        for (int i=0; i<placed.size(); ++i) {
            // A control may be drawn at another bone
            const int other=shapes.value(i,i);
            BlenderMath::M4 m=graph.pose[other];
            if (other!=i) m=m*graph.bones[other].restInverse*graph.bones[i].rest;
            m=world*m.moved(m.at()*16);
            Mat& out=controls.display[i];
            for (int k=0; k<16; ++k) out.data()[k]=float(m.m[k]);
        }
    }

    // Returns the indices of the rebuilt groups
    QVector<int> deform()
    {
        QSet<int> changed;
        for (int i : shape.update(graph)) changed.insert(i);
        QVector<int> rebuilt;
        for (int i=0; i<groups.size(); ++i) {
            Group& group=groups[i];
            bool touched=false;
            for (const auto& piece : qAsConst(group.pieces)) touched=touched || changed.contains(piece.mesh);
            if (!touched) continue;
            group.vertices.clear();
            group.indices.clear();
            for (const auto& piece : qAsConst(group.pieces)) {
                const auto& mesh=shape.meshes[piece.mesh];
                if (mesh.hidden) continue;
                const quint32 first=quint32(group.vertices.size());
                for (int node : piece.nodes) {
                    const auto& p=mesh.outPositions[node];
                    const auto& n=mesh.outNormals[node];
                    group.vertices.append(Vertex{V(p.x,p.y,p.z)*16,V(n.x,n.y,n.z),mesh.outUvs[2*node],mesh.outUvs[2*node+1]});
                }
                for (int k=0; k+2<piece.indices.size(); k+=3)
                    for (int c : {0,mesh.flipped ? 2 : 1,mesh.flipped ? 1 : 2}) group.indices.append(first+piece.indices[k+c]);
            }
            rebuilt.append(i);
        }
        return rebuilt;
    }

    // Keyed value of a property. Returns whether it is a new one
    bool setProperty(int index, double value)
    {
        if (!evaluated) return controls.setProperty(index-tracked(),value);
        const int i=index-graph.bones.size();
        if (i<0 || i>=graph.properties.size() || graph.propertyValues[i]==value) return false;
        graph.propertyValues[i]=value;
        return true;
    }

private:
    QHash<int,int> shapes;

    bool loadGraph(const QByteArray& bytes, const QByteArray& metadata)
    {
        QDataStream in(bytes);
        in.setByteOrder(QDataStream::LittleEndian);
        quint32 magic=0, count=0;
        in >> magic >> count;
        const auto doc=QJsonDocument::fromJson(metadata).object();
        BlenderMesh::Arrays arrays;
        if (!arrays.read(in) || !in.atEnd() || !graph.load(doc["graph"].toObject())) return false;
        if (count!=quint32(graph.bones.size()+graph.properties.size())) return false;
        if (!shape.load(doc["parts"].toArray(),doc["lattices"].toArray(),arrays,graph)) return false;
        const auto displayed=doc["shapes"].toObject();
        for (auto it=displayed.begin(); it!=displayed.end(); ++it) {
            const int other=it.value().toInt(-1), bone=it.key().toInt();
            if (other>=0 && other<graph.bones.size()) shapes.insert(bone,other);
        }
        bind.fill(Mat(),int(count));
        QMap<int,int> order;
        for (const auto& mesh : qAsConst(shape.meshes))
            for (const auto& part : mesh.parts) order.insert(part.material,0);
        for (auto it=order.begin(); it!=order.end(); ++it) {
            it.value()=groups.size();
            Group group;
            group.material=it.key();
            groups.append(group);
        }
        for (int i=0; i<shape.meshes.size(); ++i)
            for (const auto& part : qAsConst(shape.meshes[i].parts)) {
                Group::Piece piece{i,{},{}};
                QHash<quint32,quint32> seen;
                for (quint32 node : part.indices) {
                    auto it=seen.constFind(node);
                    if (it==seen.constEnd()) {
                        it=seen.insert(node,quint32(piece.nodes.size()));
                        piece.nodes.append(int(node));
                    }
                    piece.indices.append(it.value());
                }
                groups[order.value(part.material)].pieces.append(piece);
            }
        evaluated=valid=true;
        return true;
    }

    struct Corner {
        V position, normal;
        float u, v;
        int material, first, count;
    };
    struct Morph { int grid, slot; };
    struct Change { int shape; V offset; };
    // Where the bones hold a point that a lattice moves, relative to the point
    struct Anchor { int limb; V rest; QVector<QPair<V,V>> places; };
    QVector<Anchor> anchors;
    QHash<int,int> anchorCorners;
    struct Blend { V position; float normal[9]; };
    QVector<Corner> corners;
    QVector<QPair<int,float>> weights;
    QVector<Morph> morphs;
    QVector<Change> changes;
    QVector<Mat> palette;
    QVector<QMatrix3x3> normals;
    QVector<Blend> blends;
    QSet<int> decalGroups;
    QVector<float> state;
    BlenderControls::MouthBounds teethBounds;
    QString pixelText;
    BlenderExtrude::State extruded;
    QVector<bool> hatLoose; // Hat pixels that bend away from the head
    QHash<int,int> hatTriangles; // Pixels that the triangles of the hat show
    int pixelVersion=0;
    int pixelGroups[2]={-1,-1}; // Materials of both layers
    QHash<int,QVector<Change>> pixelChanges; // What moves the corners of the hat

    const BlenderControls::MorphGrid& grid(int i) const
    {
        return i ? controls.expressions[i-1] : controls.mouthGrid;
    }

    bool read(const QByteArray& bytes)
    {
        const bool separateMaterials=bytes.startsWith("MIR2");
        if (!separateMaterials && !bytes.startsWith("MIR1")) return false;
        QDataStream in(bytes);
        in.setByteOrder(QDataStream::LittleEndian);
        in.setFloatingPointPrecision(QDataStream::SinglePrecision);
        quint32 magic=0, count=0;
        in >> magic >> count;
        if (bytes.size()<8 || !count || count > unsigned((bytes.size()-8)/64)) return false;
        bind.resize(count);
        for (auto& m : bind) {
            float* data = m.data();
            for (int j=0; j<16; ++j) {
                in >> data[j];
                if (!std::isfinite(data[j])) return false;
            }
            if (!m.determinant()) return false;
        }
        while (!in.atEnd()) {
            float a[8] = {};
            for (float& f : a) {
                in >> f;
                if (!std::isfinite(f)) return false;
            }
            quint32 material = 0, n = 0;
            if (separateMaterials) in >> material;
            in >> n;
            if (n>count || in.status()!=QDataStream::Ok) return false;
            corners.append(Corner{{a[0],a[1],a[2]}, {a[3],a[4],a[5]}, a[6],a[7],int(material),weights.size(),int(n)});
            float total = 0;
            for (quint32 j=0; j<n; ++j) {
                quint32 i=0;
                float w=0;
                in >> i >> w;
                if (in.status()!=QDataStream::Ok || i>=count || !(w>0 && w<=1)) return false;
                weights.append(qMakePair(int(i),w));
                total += w;
            }
            if (n && std::abs(total-1)>0.001) return false;
        }
        return in.status()==QDataStream::Ok && corners.size()%3==0;
    }

    void findParts(const QJsonArray& meshes, const QJsonObject& profile)
    {
        // Ice Cube stores its skin and facial materials separately. A
        // timeline texture override should only replace the skin groups
        if (!profile["drivers"].toObject().contains("Face Panel")) return;
        for (auto value : meshes) {
            const auto mesh=value.toObject();
            const QString name=mesh["name"].toString();
            for (auto slot : mesh["materials"].toArray()) {
                const auto material=slot.toObject();
                const int group=material["group"].toInt(-1);
                if (group<=0) continue;
                if (name=="Teeth") teethGroups.insert(group);
                if (name=="Tongue") tongueGroups.insert(group);
                if (name=="Eyewhites") eyeWhiteGroups.insert(group);
                if (material["name"].toString().section('.',0,0)=="Skin") skinGroups.insert(group);
                const QString kind=material["name"].toString().section('.',0,0);
                if (kind.endsWith("Eyelash") || kind=="Skin Features") decalGroups.insert(group);
            }
        }
        const auto box=profile["teeth_box"].toArray();
        if (box.size()==2 && box[0].toArray().size()==3 && box[1].toArray().size()==3)
            for (auto row : box) {
                const auto a=row.toArray();
                teethBounds.include(V(a[0].toDouble(),a[1].toDouble(),a[2].toDouble()));
            }
        // Use the unposed dental envelope for earlier exports
        if (!teethBounds.valid)
            for (const Corner& c : qAsConst(corners))
                if (teethGroups.contains(c.material)) teethBounds.include(c.position);
    }

    // Lashes and emotion lines lie on the face itself and would flicker through
    // it, so they are drawn a little in front of where Ice Cube has them
    void liftDecals()
    {
        for (Corner& c : corners)
            if (decalGroups.contains(c.material)) c.position.setY(c.position.y()-.04f);
    }

    void loadAnchors(const QJsonObject& data)
    {
        const auto limbs=data["limbs"].toArray(), rests=data["rests"].toArray(), places=data["places"].toArray();
        const auto owners=data["corners"].toArray(), slots_=data["slots"].toArray();
        if (limbs.size()!=places.size() || rests.size()!=places.size() || owners.size()!=slots_.size()) return;
        for (int i=0; i<places.size(); ++i) {
            const auto row=places[i].toArray();
            const int limb=limbs[i].toInt(-1);
            Anchor anchor{limb<controls.limbs.size() ? limb : -1,BlenderControls::vector3(rests[i]),{}};
            for (int k=0; k+5<row.size(); k+=6) {
                auto at=[&](int j) { return V(row[j].toDouble(),row[j+1].toDouble(),row[j+2].toDouble()); };
                anchor.places.append(qMakePair(at(k),at(k+3)));
            }
            anchors.append(anchor);
        }
        for (int i=0; i<owners.size(); ++i) {
            const int corner=owners[i].toInt(-1), slot=slots_[i].toInt(-1);
            if (corner<0 || corner>=corners.size() || slot<0 || slot>=anchors.size()) continue;
            if (anchors[slot].places.size()==corners[corner].count) anchorCorners.insert(corner,slot);
        }
    }

    // Ice Cube keeps a copy of the head and the hat above the head, with a
    // square for every pixel of the skin that can be extruded
    void findPixels(const QJsonArray& meshes)
    {
        if (controls.head<0) return;
        QVector<BlenderExtrude::Corner> found[3];
        int start=0, groupsFound[2]={-1,-1};
        for (auto value : meshes) {
            const auto mesh=value.toObject();
            const int end=start+mesh["triangles"].toInt()*3;
            const int kind=QStringList({"Head Extrude","Hat Layer Extrude","Hat Layer"}).indexOf(mesh["name"].toString());
            for (int i=start; kind>=0 && i<qMin(end,corners.size()); ++i)
                found[kind].append({corners[i].position,corners[i].normal,corners[i].u,corners[i].v,i});
            if (kind>=0 && kind<2) groupsFound[kind]=mesh["materials"].toArray()[0].toObject()["group"].toInt(-1);
            start=end;
        }
        extrude.load(found[0],found[1],found[2]);
        for (int layer=0; layer<2 && !extrude.pixels.isEmpty(); ++layer) pixelGroups[layer]=groupsFound[layer];
        for (int number=BlenderExtrude::layerSize; number<extrude.pixels.size(); ++number)
            for (int corner : extrude.pixels[number].triangles) hatTriangles.insert(corner,number);
        for (const auto& pixel : qAsConst(extrude.pixels))
            for (int corner : pixel.source) {
                if (corner<0 || pixelChanges.contains(corner)) continue;
                QVector<Change> list;
                for (int k=0; k<controls.shapes.size(); ++k) {
                    const auto& shape=controls.shapes[k];
                    const auto slot=shape.corners.constFind(corner);
                    if (slot!=shape.corners.constEnd()) list.append(Change{k,shape.offsets[slot.value()]});
                }
                pixelChanges.insert(corner,list);
            }
    }

    // The copies become a group of their own, only shown while working
    void buildPixels()
    {
        for (int layer=0; layer<2 && !extrude.pixels.isEmpty(); ++layer)
            for (int i=0, count=groups.size(); i<count; ++i) {
                if (groups[i].material!=pixelGroups[layer]) continue;
                Group group;
                group.material=groups[i].material;
                group.layer=layer;
                group.head=true;
                group.bones.append(controls.head);
                for (int k=0; k<controls.shapes.size(); ++k) group.shapes.append(k);
                groups[i]=group;
                group.material=-1-group.material;
                group.guide=true;
                groups.append(group);
            }
    }

    bool bentAway(int pixel) const
    {
        return !hatLoose.isEmpty() && hatLoose[pixel%BlenderExtrude::layerSize];
    }

    void deformPixels(Group& group)
    {
        // Only the head moves most of the time, the boxes on it stay the same
        QVector<float> shapes{float(pixelVersion)};
        for (const auto& shape : qAsConst(controls.shapes)) shapes.append(shape.value);
        if (group.boxes!=shapes) {
            group.boxes=shapes;
            group.resting.clear();
            group.indices.clear();
            extrude.build(group.layer,extruded,group.guide,[&](int corner) {
                V move;
                const auto changed=pixelChanges.constFind(corner);
                if (changed!=pixelChanges.constEnd())
                    for (const Change& change : changed.value()) move+=change.offset*controls.shapes[change.shape].value;
                return move;
            },[&](const V& position, const V& facing, const QVector2D& uv) {
                group.indices.append(quint32(group.resting.size()));
                group.resting.append(Vertex{position,facing,uv.x(),uv.y()});
            });
        }
        group.vertices=group.resting;
        const Mat& head=palette[controls.head];
        const QMatrix3x3 normal=normals[controls.head];
        const float* n=normal.constData();
        for (Vertex& vertex : group.vertices) {
            const V facing=vertex.normal;
            vertex.position=head.map(vertex.position);
            vertex.normal=V(n[0]*facing.x()+n[3]*facing.y()+n[6]*facing.z(),n[1]*facing.x()+n[4]*facing.y()+n[7]*facing.z(),
                            n[2]*facing.x()+n[5]*facing.y()+n[8]*facing.z()).normalized();
        }
    }

    // Merge equal corners and note what each material depends on
    void build()
    {
        const int gridCount=controls.expressions.size()+1;
        QMap<int,int> order;
        for (const Corner& c : qAsConst(corners)) order.insert(c.material,0);
        for (auto it=order.begin(); it!=order.end(); ++it) {
            it.value()=groups.size();
            Group group;
            group.material=it.key();
            group.teeth=teethGroups.contains(it.key()) && controls.head>=0;
            group.tongue=tongueGroups.contains(it.key());
            group.eyes=controls.eyeCount>1 && controls.eyeGroups.contains(it.key());
            group.head=group.teeth || (group.tongue && controls.head>=0);
            groups.append(group);
        }
        struct Lookup { QHash<QByteArray,int> points, nodes; QSet<int> bones, grids, shapes, limbs; };
        for (const auto& part : qAsConst(controls.parts))
            for (const auto& rule : part.rules)
                if (rule.property==controls.blushProperty && part.start>=0 && part.start<corners.size()) blushGroups.insert(corners[part.start].material);
        QVector<Lookup> lookup(groups.size());
        QVector<int> owners(corners.size(),-1);
        for (int i=0; i<controls.parts.size(); ++i)
            for (int corner=qMax(0,controls.parts[i].start); corner<qMin(controls.parts[i].end,owners.size()); ++corner) owners[corner]=i;
        auto put=[](QByteArray& key, const void* data, int size) {
            key.append(static_cast<const char*>(data),size);
        };
        for (int i=0; i+2<corners.size(); i+=3) {
            const int owner=order.value(corners[i].material);
            Group& group=groups[owner];
            Lookup& seen=lookup[owner];
            Group::Triangle triangle{{0,0,0},controls.lashStyle(i),hatTriangles.value(i,-1),owners[i]};
            if (!group.parts.contains(owners[i])) group.parts.append(owners[i]);
            for (int k=0; k<3; ++k) {
                const Corner& c=corners[i+k];
                QByteArray key;
                put(key,&c.position,sizeof(V));
                for (int j=c.first; j<c.first+c.count; ++j) {
                    put(key,&weights[j].first,sizeof(int));
                    put(key,&weights[j].second,sizeof(float));
                    if (weights[j].first==controls.torso) group.torso=true;
                    seen.bones.insert(weights[j].first);
                }
                const int anchor=anchorCorners.value(i+k,-1);
                if (anchor>=0) {
                    const Anchor& held=anchors[anchor];
                    put(key,&held.rest,sizeof(V));
                    for (const auto& place : held.places) put(key,&place,sizeof(place));
                    if (held.limb>=0) seen.limbs.insert(held.limb);
                }
                const int firstChange=changes.size();
                for (int j=0; j<controls.shapes.size(); ++j) {
                    const auto& shape=controls.shapes[j];
                    const auto slot=shape.corners.constFind(i+k);
                    if (slot==shape.corners.constEnd()) continue;
                    changes.append(Change{j,shape.offsets[slot.value()]});
                    put(key,&changes.last(),sizeof(Change));
                    seen.shapes.insert(j);
                }
                auto point=seen.points.constFind(key);
                if (point==seen.points.constEnd()) {
                    point=seen.points.insert(key,group.points.size());
                    group.points.append(Group::Point{c.position,c.first,c.count,firstChange,changes.size()-firstChange,anchor});
                } else changes.resize(firstChange);
                int plane=-1;
                if (!group.tongue && controls.head>=0) plane=controls.uvCorners.value(i+k,-1);
                const int firstMorph=morphs.size();
                for (int g=0; g<gridCount; ++g) {
                    const auto& shape=grid(g);
                    if (shape.morphControl<0) continue;
                    const auto slot=shape.morphCorners.constFind(i+k);
                    if (slot==shape.morphCorners.constEnd()) continue;
                    morphs.append(Morph{g,slot.value()});
                    seen.grids.insert(g);
                }
                const int count=morphs.size()-firstMorph;
                key.clear();
                put(key,&point.value(),sizeof(int));
                put(key,&c.normal,sizeof(V));
                put(key,&c.u,sizeof(float));
                put(key,&c.v,sizeof(float));
                put(key,&plane,sizeof(int));
                if (count) put(key,morphs.constData()+firstMorph,count*int(sizeof(Morph)));
                auto node=seen.nodes.constFind(key);
                if (node==seen.nodes.constEnd()) {
                    node=seen.nodes.insert(key,group.nodes.size());
                    group.nodes.append(Group::Node{c.normal,c.u,c.v,point.value(),firstMorph,count,plane});
                    if (plane>=0) group.head=true;
                } else morphs.resize(firstMorph);
                triangle.node[k]=quint32(node.value());
            }
            if (triangle.lash>=0) group.lashes=true;
            if (triangle.pixel>=0) group.hat=true;
            // A triangle without an area never shows up
            if (triangle.node[0]!=triangle.node[1] && triangle.node[1]!=triangle.node[2] && triangle.node[0]!=triangle.node[2])
                group.triangles.append(triangle);
        }
        for (int i=0; i<groups.size(); ++i) {
            Group& group=groups[i];
            for (int bone : qAsConst(lookup[i].bones)) group.bones.append(bone);
            for (int shape : qAsConst(lookup[i].shapes)) group.shapes.append(shape);
            for (int limb : qAsConst(lookup[i].limbs)) group.limbs.append(limb);
            for (int g : qAsConst(lookup[i].grids)) {
                group.grids.append(g);
                if (!group.bones.contains(grid(g).morphHead)) group.bones.append(grid(g).morphHead);
            }
            if (group.head && !group.bones.contains(controls.head)) group.bones.append(controls.head);
            group.vertices.resize(group.nodes.size());
        }
    }

    // Whether the material would look different from its last rebuild. The
    // tolerance absorbs rounding while the whole rig travels through the world
    bool moved(Group& group)
    {
        state.clear();
        bool any=group.layer>=0;
        for (int part : qAsConst(group.parts)) {
            const bool present=part<0 || controls.met(controls.parts[part].rules);
            any=any || present;
            state.append(float(present));
        }
        // What is not there does not have to follow the pose
        if (!any) {
            if (state==group.state) return false;
            group.state=state;
            return true;
        }
        auto add=[&](const Mat& m) {
            const float* data=m.constData();
            for (int column=0; column<4; ++column)
                for (int row=0; row<3; ++row)
                    state.append(column<3 ? data[4*column+row] : data[12+row]*.02f);
        };
        for (int bone : qAsConst(group.bones)) add(palette[bone]);
        if (group.torso) for (const Mat& section : qAsConst(controls.spine)) add(section);
        for (int g : qAsConst(group.grids))
            for (const auto& shape : grid(g).morphActive) {
                state.append(float(g*1000+shape.first));
                state.append(shape.second);
                state.append(grid(g).shut[0]);
                state.append(grid(g).shut[1]);
            }
        for (int shape : qAsConst(group.shapes)) state.append(controls.shapes[shape].value);
        for (int limb : qAsConst(group.limbs)) state.append(controls.limbs[limb].crease);
        if (group.layer>=0 || group.hat) state.append(float(pixelVersion));
        if (group.eyes) state.append(float(controls.eyeChoice.value));
        if (group.lashes) state.append(float(controls.shownLash()));
        // Unweighted materials have no dependencies but still need a first upload
        if (state.isEmpty()) state.append(0.f);
        bool same=state.size()==group.state.size();
        for (int i=0; same && i<state.size(); ++i)
            same=std::abs(state[i]-group.state[i])<=.000001f;
        if (!same) group.state=state;
        return !same;
    }

    // Collect the triangles that are there right now, and only what they use
    void choose(Group& group)
    {
        QVector<int> nodes(group.nodes.size(),-1);
        QVector<bool> points(group.points.size(),false);
        group.indices.clear();
        group.order.clear();
        group.spots.clear();
        group.indices.reserve(group.triangles.size()*3);
        for (const auto& triangle : qAsConst(group.triangles)) {
            if ((triangle.lash>=0 && triangle.lash!=group.lash) || (triangle.pixel>=0 && bentAway(triangle.pixel))) continue;
            if (!group.present[group.parts.indexOf(triangle.part)]) continue;
            for (quint32 node : triangle.node) {
                if (nodes[int(node)]<0) {
                    nodes[int(node)]=group.order.size();
                    group.order.append(int(node));
                    const int point=group.nodes[int(node)].point;
                    if (!points[point]) group.spots.append(point);
                    points[point]=true;
                }
                group.indices.append(quint32(nodes[int(node)]));
            }
        }
        group.vertices.resize(group.order.size());
    }

    void deform(Group& group)
    {
        if (group.layer>=0) {
            deformPixels(group);
            return;
        }
        const int lash=group.lashes ? controls.shownLash() : -1;
        QVector<bool> present;
        for (int part : qAsConst(group.parts)) present.append(part<0 || controls.met(controls.parts[part].rules));
        if (group.present!=present || group.lash!=lash || (group.hat && group.version!=pixelVersion)) {
            group.present=present;
            group.lash=lash;
            group.version=pixelVersion;
            choose(group);
        }
        if (group.indices.isEmpty()) return;
        // Blend the bones once for every distinct point
        blends.resize(group.points.size());
        const bool bend=group.torso && !controls.spine.isEmpty();
        for (int i : qAsConst(group.spots)) {
            const auto& point=group.points[i];
            V p=point.position;
            for (int j=point.shape; j<point.shape+point.shapes; ++j)
                p+=changes[j].offset*controls.shapes[changes[j].shape].value;
            float m[16]={}, n[9]={};
            const Anchor* held=point.anchor>=0 ? &anchors[point.anchor] : nullptr;
            const float crease=held && held->limb>=0 ? controls.limbs[held->limb].crease : 0.f;
            V drawn=held ? held->rest : V(), place;
            auto mix=[&](const Mat& bone, const QMatrix3x3& normal, float weight) {
                if (held) drawn+=bone.mapVector(place)*weight;
                const float* a=bone.constData();
                const float* b=normal.constData();
                for (int k=0; k<16; ++k) m[k]+=a[k]*weight;
                for (int k=0; k<9; ++k) n[k]+=b[k]*weight;
            };
            if (!point.count) mix(Mat(),QMatrix3x3(),1);
            for (int j=point.first; j<point.first+point.count; ++j) {
                const auto& weight=weights[j];
                if (held) place=held->places[j-point.first].first+held->places[j-point.first].second*crease;
                if (bend && weight.first==controls.torso) {
                    const float row=controls.spineRow(p+place);
                    const int lower=int(row);
                    for (int k=lower; k<=qMin(lower+1,32); ++k)
                        mix(controls.spine[k],controls.spineNormals[k],weight.second*(1.f-std::abs(row-k)));
                } else mix(palette[weight.first],normals[weight.first],weight.second);
            }
            blends[i].position=V(m[0]*p.x()+m[4]*p.y()+m[8]*p.z()+m[12],
                                 m[1]*p.x()+m[5]*p.y()+m[9]*p.z()+m[13],
                                 m[2]*p.x()+m[6]*p.y()+m[10]*p.z()+m[14])+drawn;
            std::memcpy(blends[i].normal,n,sizeof(n));
        }
        const Mat head=group.head ? palette[controls.head] : Mat();
        const Mat headInverse=group.head ? head.inverted() : Mat();
        for (int i=0; i<group.order.size(); ++i) {
            const auto& node=group.nodes[group.order[i]];
            const Blend& blend=blends[node.point];
            Vertex& out=group.vertices[i];
            V p=blend.position, uv(node.u,node.v,0);
            for (int j=node.morph; j<node.morph+node.morphs; ++j) {
                const Morph& morph=morphs[j];
                const auto& shape=grid(morph.grid);
                if (shape.morphActive.isEmpty()) continue;
                p+=palette[shape.morphHead].mapVector(shape.blendSlot(shape.morphShapes,morph.slot));
                if (!group.tongue) uv+=shape.blendSlot(shape.morphUvs,morph.slot);
            }
            if (group.teeth) p=head.map(teethBounds.clip(headInverse.map(p)));
            // Keep the tongue inside the jaw without limiting its forward motion
            else if (group.tongue && group.head && teethBounds.valid)
                p=head.map(teethBounds.clipTongue(headInverse.map(p)));
            // Keep the skin still while the face moves underneath it
            if (node.plane>=0) controls.projectPlane(node.plane,headInverse.map(p),uv);
            if (group.eyes) uv.setX(controls.styledU(group.material,uv.x()));
            const float* n=blend.normal;
            const V& normal=node.normal;
            out.position=p;
            out.normal=V(n[0]*normal.x()+n[3]*normal.y()+n[6]*normal.z(),
                         n[1]*normal.x()+n[4]*normal.y()+n[7]*normal.z(),
                         n[2]*normal.x()+n[5]*normal.y()+n[8]*normal.z()).normalized();
            out.u=uv.x();
            out.v=uv.y();
        }
    }
};
}
