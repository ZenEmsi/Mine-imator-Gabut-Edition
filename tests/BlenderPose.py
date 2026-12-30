"""Run Blender in background with --python-exit-code 1 -P tests/BlenderPose.py.
Run from a VS developer prompt or put c++ on PATH. No Qt install is needed.
"""
import bpy, json, math, os, runpy, subprocess, sys, tempfile
from pathlib import Path
from mathutils import Matrix, Vector
from struct import unpack_from

src = Path(__file__).resolve().parents[1]/"CppProject"
api = runpy.run_path(str(src/"BlenderRig.py"))
convert, flat = api["convert"], api["flat"]


def build(folder):
    # Compile the actual Matrix methods and matrix_build without the GUI,
    # generated object classes, graphics backend or Qt dependencies.
    header = (src/"Render/Matrix.hpp").read_text().split('include "Common.hpp"')[1]
    cpp = (src/"Render/Matrix.cpp").read_text()
    def section(start, end):
        return cpp[cpp.index(start):cpp.index(end, cpp.index(start))]
    impl = ''.join(section(a,b) for a,b in [
        ('Matrix::Matrix(RealType','Matrix::Matrix(const ArrType'),
        ('Matrix::Matrix(const Matrix','Matrix& Matrix::operator=(const ArrType'),
        ('Matrix Matrix::operator*','VecType Matrix::operator*'),
        ('void Matrix::SetToIdentity','VecType Matrix::GetScale'),
        ('Matrix Matrix::Identity','Matrix Matrix::Perspective'),
        ('Matrix Matrix::Translation(RealType','Matrix Matrix::Translation(const VecType'),
        ('Matrix Matrix::Rotation(VecType','Matrix Matrix::Rotation(const VecType'),
        ('Matrix Matrix::Scale(RealType','Matrix Matrix::Scale(const VecType')])
    cpp = (src/"Gml/RenderFunc.cpp").read_text()
    impl += section('MatrixType matrix_build(', 'MatrixType matrix_get(')
    code = """
#include <iostream>
#include <iomanip>
#include <cstring>
#include <cmath>
#include <limits>
#include <vector>
using RealType=double;
using BoolType=bool;
using IntType=int;
#define DEGTORAD 0.017453292519943295
""" + header + """
namespace CppProject {
struct VecType { double x,y,z; };
using MatrixType=Matrix;
""" + impl + """
}
#include "BlenderPose.hpp"
using namespace CppProject;
int main() {
    std::cout << std::setprecision(16);
    std::vector<Matrix> pose;
    int parent,flags;
    while (std::cin>>parent>>flags) {
        Matrix bind,rest;
        for (auto &v:bind.m) std::cin>>v;
        for (auto &v:rest.m) std::cin>>v;
        double x,y,z,a,b,c,s,t,u;
        std::cin>>x>>y>>z>>a>>b>>c>>s>>t>>u;
        if (parent<0) pose.clear();
        Matrix p=parent<0?Matrix::Identity():pose.at(parent);
        Matrix arm=parent<0?Matrix::Identity():pose.front();
        auto local=BlenderPose::basis(matrix_build(x,y,z,a,b,c,1,1,1),matrix_build(0,0,0,0,0,0,s,t,u),flags);
        auto frame=BlenderPose::frame(p,bind,arm,rest,flags,false);
        auto loc=BlenderPose::frame(p,bind,arm,rest,flags,true);
        pose.push_back(BlenderPose::apply(local,frame,loc,flags));
        if (flags&BlenderPose::Aligned)
            pose.back()=BlenderPose::alignedScale(p,arm)*pose.back();
        for (auto v:pose.back().m) std::cout<<v<<' ';
        std::cout<<std::endl;
    }
}
"""
    (folder/"pose.cpp").write_text(code)
    args = (["cl","/nologo","/EHsc","/std:c++17","/I"+str(src),"pose.cpp"] if os.name=="nt"
            else ["c++","-std=c++17","-I"+str(src),"pose.cpp","-o","pose"])
    subprocess.run(args, cwd=folder, check=True)
    return folder/("pose.exe" if os.name=="nt" else "pose")


def fixture(index, mode):
    bpy.ops.object.armature_add(enter_editmode=True)
    rig = bpy.context.object
    rig.location = (index*.35,-.8,.7)
    rig.rotation_euler = (.2,-.3,.16*index)
    rig.scale = (1.3,.73,1.12)
    bones = rig.data.edit_bones
    for i,delta in enumerate([(0,.6,1),(.2,-.35,.54),(-.56,.7,.2),(.45,.13,-.23)]):
        b = bones.new(str(i)) if i else bones[0]
        if i:
            b.parent = bones[i-1]
            b.head = b.parent.tail
            b.use_connect = i==1
            if i==2:
                b.head += Vector((.14,-.12,.06))
        b.tail = b.head + Vector(delta)
        b.roll = [.71,-.4,1.1,-.86][i]
    bpy.ops.object.mode_set(mode="OBJECT")
    special = rig.data.bones[2]
    if mode=="NO_ROT": special.use_inherit_rotation=False
    elif mode=="PARENT_LOC": special.use_local_location=False
    else: special.inherit_scale=mode
    mesh=bpy.data.meshes.new("probe")
    mesh.from_pydata([(.12,.23,.37),(-.4,.1,.5),(.61,.17,.42)],[],[(0,1,2)])
    obj=bpy.data.objects.new("probe",mesh)
    bpy.context.scene.collection.objects.link(obj)
    obj.matrix_world=rig.matrix_world
    obj.modifiers.new("skin","ARMATURE").object=rig
    for i,b in enumerate(rig.data.bones):
        g=obj.vertex_groups.new(name=b.name)
        g.add([0,1,2],(i+1)/10,"REPLACE")
    return rig,obj


def check(folder,exe):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    modes=["FULL","NONE","AVERAGE","NONE_LEGACY","PARENT_LOC","NO_ROT","FIX_SHEAR","ALIGNED"]
    rigs=[fixture(j,m) for j,m in enumerate(modes)]
    bpy.context.view_layer.update()
    api["export"](folder)
    tracks=json.loads((folder/"rig.json").read_text("utf8"))["timelines"]
    rows, expected=[],[]
    for j,(rig,obj) in enumerate(rigs):
        root=next(t for t in tracks if t["name"]==rig.name and t["rig_index"]==-1)
        bones=list(rig.data.bones)
        ts=tracks[tracks.index(root)+1:tracks.index(root)+5]
        raw=(folder/f"{j}.bin").read_bytes()
        assert unpack_from("<4sI",raw)==(b"MIR1",4)
        def matrix(v):return Matrix([v[k:k+4] for k in range(0,16,4)]).transposed()
        binds=[matrix(unpack_from("<16f",raw,8+i*64)) for i in range(4)]
        corners=[]
        ptr=8+4*64
        for _ in range(3):
            *data,n=unpack_from("<8fI",raw,ptr)
            ptr+=36
            weights=[unpack_from("<If",raw,ptr+i*8) for i in range(n)]
            ptr+=8*n
            corners.append((Vector(data[:3]),weights))
        rig.data.pose_position="POSE"
        for case in range(64):
            rows.append([-1,0,*json.loads(root["rig_rest"]),*flat(Matrix.Identity(4)),0,0,0,0,0,0,1,1,1])
            for i,pb in enumerate(rig.pose.bones):
                t=ts[i]
                assert t["parent"]==(ts[i-1]["id"] if i else root["id"])
                # MI positive rotations use the transpose of YXZ, i.e.
                # Blender YXZ Euler order with negated channel signs.
                active=(case in (1,3) and i==0 or case==4 and i==2 or 5<=case<22)
                f=math.sin(case*.57+i) if active else 0
                angles=(.43*f,-.72*f,.32*f)
                shift=(.04*f,.12*f,-.08*f) if i!=1 else (0,0,0)
                if case==2 and i==2: shift=(.13,-.24,.17)
                if case==1: shift=(0,0,0)
                scale=(1.32,.71,1.15) if case in (6,8,12,18) and i==1 else (1,1,1)
                if case in (10,12) and i==0: scale=(.66,1.3,1.24)
                if 22<=case<62 and i==2:
                    # Increment, then undo the same edits. Case 63 resets.
                    count=min(case-21,61-case)
                    angles=(.017*count,-.012*count,.024*count)
                    shift=(.006*count,.002*count,-.01*count)
                if case==62 and i==1:
                    # A connected bone must keep the joint when a stale
                    # position key is present in the editor.
                    shift=(.5,-.25,.125)
                pb.rotation_mode="YXZ"
                pb.rotation_euler=angles
                pb.location=(0,0,0) if i==1 else shift
                pb.scale=scale
                rows.append([i,t.get("rig_flags",0),*json.loads(t["rig_rest"]),
                    *json.loads(t.get("rig_arm_rest",t["rig_rest"])),
                    *(x*16 for x in shift),*(-math.degrees(x) for x in angles),*scale])
            bpy.context.view_layer.update()
            deps=bpy.context.evaluated_depsgraph_get()
            posed=rig.evaluated_get(deps)
            mesh=obj.evaluated_get(deps)
            reference=[(convert(posed.matrix_world@b.matrix),posed.matrix_world@b.head,posed.matrix_world@b.tail,b.bone.length) for b in posed.pose.bones]
            expected.append((modes[j],case,reference,binds,corners,[mesh.matrix_world@v.co for v in mesh.data.vertices]))
    if "--" in sys.argv:
        path=Path(sys.argv[sys.argv.index("--")+1])
        records=[]
        for k,(mode,case,refs,binds,corners,verts) in enumerate(expected):
            records.append(dict(mode=mode,case=case,inputs=rows[k*5:k*5+5],
                bones=[dict(matrix=flat(m),head=list(h),tail=list(t),length=l) for m,h,t,l in refs],
                vertices=[list(v) for v in verts]))
        path.write_text(json.dumps(records,allow_nan=False))
    results=subprocess.run([str(exe)],input="".join(" ".join(map(str,r))+"\n" for r in rows),
        text=True,capture_output=True,check=True).stdout.splitlines()
    assert len(results)==len(rows)
    errors={m:[0.]*5 for m in modes}
    for j,(mode,case,refs,binds,corners,verts) in enumerate(expected):
        pose=[matrix(list(map(float,line.split()))) for line in results[j*5+1:j*5+5]]
        def record(k,v):
            assert math.isfinite(v)
            errors[mode][k]=max(errors[mode][k],v)
        for m,(ref,head,tail,length) in zip(pose,refs):
            record(0,max(abs(a-b) for a,b in zip(flat(m),flat(ref))))
            record(1,(m.translation/16-head).length)
            record(2,((m@Vector((0,length*16,0)))/16-tail).length)
            for k in range(3):
                record(3,(m.col[k].xyz.normalized()-ref.col[k].xyz.normalized()).length)
        for (v,weights),target in zip(corners,verts):
            actual=sum(((pose[i]@binds[i]@v)*w for i,w in weights),Vector())/16
            record(4,(actual-target).length)
    print("max errors: matrix (px), head, tail, normalized axes, skin (Blender units)")
    for mode,e in errors.items():print(mode,*("%.6g"%x for x in e))
    assert all(max(e)<.0002 for e in errors.values())
    print("PASS",len(expected),"poses",len(expected)*4,"bone matrices")


with tempfile.TemporaryDirectory() as tmp:
    folder=Path(tmp)
    check(folder,build(folder))
