#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Constraints/DistanceConstraint.h>
#include <Jolt/Physics/Constraints/PointConstraint.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/NarrowPhaseQuery.h>
#include <memory>
#include <vector>
#include <algorithm>

namespace {
using namespace JPH;
struct Layers final : BroadPhaseLayerInterface, ObjectVsBroadPhaseLayerFilter, ObjectLayerPairFilter {
    uint GetNumBroadPhaseLayers() const override { return 1; }
    BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer) const override { return BroadPhaseLayer(0); }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char *GetBroadPhaseLayerName(BroadPhaseLayer) const override { return "Scene"; }
#endif
    bool ShouldCollide(ObjectLayer, BroadPhaseLayer) const override { return true; }
    bool ShouldCollide(ObjectLayer a, ObjectLayer b) const override { return a+b != 0 && !(a==2 && b==2); }
};
struct Runtime {
    Runtime() { RegisterDefaultAllocator(); Factory::sInstance = new Factory; RegisterTypes(); }
    ~Runtime() { UnregisterTypes(); delete Factory::sInstance; Factory::sInstance = nullptr; }
};
struct Scene {
    Layers layers;
    TempAllocatorMalloc allocator;
    JobSystemSingleThreaded jobs{cMaxPhysicsJobs};
    PhysicsSystem world;
    std::vector<Body*> bodies{nullptr};
    Quat swing=Quat::sIdentity();
    Vec3 normal=Vec3::sAxisZ();
    Vec3 size{0.5f,0.5f,0.5f};
    Quat rotation = Quat::sIdentity();
    float mass=1, friction=.5f, bounce=.2f, damping=.1f;
    Scene() { world.Init(8192,0,32768,16384,layers,layers,layers); }
};
}

// Editor units are 1/16 metre. Handles are transient, one-based and local to a replay.
namespace CppProject {
double gabut_jolt(double op,double a,double b,double c,double d,double e,double f,double g,double h) {
    using namespace JPH;
    static Runtime runtime;
    static std::unique_ptr<Scene> state;
    if (op==0) {
        state.reset();
        if (b) {
            state=std::make_unique<Scene>();
            state->world.SetGravity(Vec3(0,0,float(-a)));
        }
        return 0;
    }
    if (!state) return 0;
    Scene &s=*state;
    auto &bi=s.world.GetBodyInterface();
    auto pos=[](double x,double y,double z){return Vec3(float(x/16),float(y/16),float(z/16));};
    auto body=[&](double n)->Body*{return n>=1 && n<s.bodies.size()?s.bodies[size_t(n)]:nullptr;};
    Body *p=body(a);
    switch (int(op)) {
    case 1: // half extents and material
        s.size=Vec3::sMax(pos(a,b,c),Vec3::sReplicate(.005f));
        s.mass=float(std::max(.001,d)); s.friction=float(e); s.bounce=float(f); s.damping=float(g);
        break;
    case 2: { // orthonormal local axes
        Vec3 x=pos(a,b,c).NormalizedOr(Vec3::sAxisX());
        Vec3 z=x.Cross(pos(d,e,f)).NormalizedOr(Vec3::sAxisZ());
        s.rotation=Mat44(Vec4(x,0),Vec4(z.Cross(x),0),Vec4(z,0),Vec4(0,0,0,1)).GetQuaternion().Normalized();
        break;
    }
    case 3: {
        RefConst<Shape> shape;
        if (e==1) shape=new SphereShape(s.size.GetX());
        else if (e==2) shape=new CapsuleShape(std::max(.001f,s.size.GetY()-s.size.GetX()),s.size.GetX());
        else shape=new BoxShape(s.size,0);
        auto motion=d==0?EMotionType::Static:d==1?EMotionType::Dynamic:EMotionType::Kinematic;
        BodyCreationSettings settings(shape.GetPtr(),pos(a,b,c),s.rotation,motion,d==0?0:f?2:1);
        settings.mOverrideMassProperties=EOverrideMassProperties::CalculateInertia;
        settings.mMassPropertiesOverride.mMass=s.mass;
        settings.mRestitution=s.bounce; settings.mFriction=s.friction;
        settings.mLinearDamping=settings.mAngularDamping=s.damping;
        Body *added=bi.CreateBody(settings);
        if (!added) return 0;
        bi.AddBody(added->GetID(),d==0?EActivation::DontActivate:EActivation::Activate);
        s.bodies.push_back(added);
        return double(s.bodies.size()-1);
    }
    case 4: return s.world.Update(float(a),int(b),&s.allocator,&s.jobs)==EPhysicsUpdateError::None;
    case 5: if (p) {
        if (b<3) return p->GetPosition()[int(b)]*16;
        return Mat44::sRotation(p->GetRotation()).GetColumn3((int(b)-3)/3)[(int(b)-3)%3];
    } break;
    case 6: if (p && p->IsKinematic()) bi.MoveKinematic(p->GetID(),pos(b,c,d),s.rotation,float(e)); break;
    case 7: if (p && body(b) && p!=body(b) && (p->IsDynamic()||body(b)->IsDynamic())) {
        Body &q=*body(b);
        if (c) {
            PointConstraintSettings joint;
            joint.mPoint1=joint.mPoint2=pos(d,e,f);
            s.world.AddConstraint(joint.Create(*p,q));
        } else {
            DistanceConstraintSettings link;
            link.mPoint1=p->GetPosition(); link.mPoint2=q.GetPosition();
            s.world.AddConstraint(link.Create(*p,q));
        }
        return 1;
    } break;
    case 8: if (p && p->IsDynamic()) {
        Vec3 accel=pos(b,c,d)*float(e)-p->GetLinearVelocity()*float(f)+pos(g,h,0);
        bi.AddForce(p->GetID(),accel/p->GetMotionProperties()->GetInverseMass());
    } break;
    case 11: if (p) { // Model-part spring: the simulated point steers rotation only.
        Vec3 down = s.rotation * (-Vec3::sAxisZ());
        Vec3 delta = p->GetPosition() - pos(b,c,d);
        // Bound the swing even on teleport, deep penetration or near-zero length.
        Vec3 side = delta - down * delta.Dot(down);
        float length = std::max(.005f,float(e/16));
        Vec3 aim = down + side / std::max(length,side.Length());
        s.swing = (Quat::sFromTo(down,aim.Normalized()) * s.rotation).Normalized();
        return 1;
    } break;
    case 12: return Mat44::sRotation(s.swing).GetColumn3(int(a)/3)[int(a)%3];
    case 9: { // Sweep particle motion against the current collision scene.
        Vec3 origin=pos(a,b,c), delta=pos(d,e,f)-origin;
        if (delta.IsNearZero()) return 0;
        RRayCast ray(origin,delta);
        RayCastResult hit;
        if (!s.world.GetNarrowPhaseQuery().CastRay(ray,hit) || hit.mFraction<=0) return 0;
        auto *target=s.world.GetBodyLockInterfaceNoLock().TryGetBody(hit.mBodyID);
        if (!target) return 0;
        s.normal=target->GetWorldSpaceSurfaceNormal(hit.mSubShapeID2,ray.GetPointOnRay(hit.mFraction));
        return hit.mFraction;
    }
    case 10: return s.normal[int(a)];
    }
    return 0;
}
}
