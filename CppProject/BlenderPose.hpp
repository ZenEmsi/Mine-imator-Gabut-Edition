#pragma once
#include <cmath>

// Matrix::operator* is written in application order (local * parent).
// All input matrices are column-major, with translations in editor pixels.
namespace CppProject {
namespace BlenderPose {
enum Flags { Connected=1, ParentLocation=2, NoRotation=4, NoScale=8, Average=16, Legacy=32, FixShear=64, Aligned=128 };

inline double dot(const double* a,const double* b) {
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}

inline Matrix axes(Matrix m,bool legacy=false) {
    // Blender uses the bone's Y direction as the primary axis.
    for (int axis : {1,0,2}) {
        auto v=m.m+4*axis;
        if (!legacy && axis!=1) {
            auto y=m.m+4;
            double projection=dot(v,y);
            for (int k=0;k<3;++k) v[k]-=projection*y[k];
        }
        double length=std::sqrt(dot(v,v));
        if (length>1.e-12)
            for (int k=0;k<3;++k) v[k]/=length;
    }
    if (!legacy) {
        // Divide the residual shear equally between the transverse axes.
        double d=dot(m.m,m.m+8);
        if (std::abs(d)<1.-1.e-12) {
            double sum=.5/std::sqrt(1+d), diff=.5/std::sqrt(1-d);
            for (int k=0;k<3;++k) {
                double a=(m.m[k]+m.m[8+k])*sum, b=(m.m[k]-m.m[8+k])*diff;
                m.m[k]=a+b;
                m.m[8+k]=a-b;
            }
        }
    }
    return m;
}

inline Matrix fixShear(const Matrix& pose) {
    Matrix ortho=axes(pose);
    double lengths[3];
    for (int i=0;i<3;++i) {
        auto v=pose.m+4*i;
        double y=i==1 ? 0. : dot(v,ortho.m+4);
        lengths[i]=std::sqrt(std::abs(dot(v,v)-y*y));
    }
    double volume=lengths[0]*lengths[1]*lengths[2];
    double correction=volume>1.e-12 ? std::sqrt(std::abs(pose.GetDeterminant())/volume) : 1.;
    for (int i=0;i<3;++i)
        for (int k=0;k<3;++k)
            ortho.m[4*i+k]*=lengths[i]*(i==1 ? 1. : correction);
    return ortho;
}

inline Matrix alignedScale(const Matrix& parent,const Matrix& world) {
    if (std::abs(world.GetDeterminant())<1.e-12) return Matrix::Identity();
    Matrix pose=fixShear(parent*world.GetInversed());
    double lengths[3];
    for (int i=0;i<3;++i)
        lengths[i]=std::sqrt(dot(pose.m+4*i,pose.m+4*i));
    return Matrix::Scale(lengths[0],lengths[1],lengths[2]);
}

inline Matrix frame(const Matrix& parent,const Matrix& bind,const Matrix& world,
                    const Matrix& armRest,int flags,bool location) {
    Matrix full=bind*parent;
    if (location && (flags&ParentLocation)) {
        Matrix pos=parent;
        for (int i=12;i<15;++i) pos.m[i]=full.m[i];
        return pos;
    }
    if (location || !(flags&(NoScale|Average|Legacy|NoRotation|FixShear|Aligned)) || std::abs(world.GetDeterminant())<1.e-12)
        return full;
    Matrix pose=parent*world.GetInversed();
    Matrix adjusted=bind*axes(pose,flags&Legacy);
    if (flags&NoRotation) {
        adjusted=armRest;
        if (!(flags&(NoScale|Average|Legacy|Aligned))) {
            adjusted=bind.GetInversed()*armRest;
            for (int i=0;i<3;++i) {
                auto axis=pose.m+4*i;
                double scale=std::sqrt(dot(axis,axis));
                for (int k=0;k<3;++k) adjusted.m[4*i+k]*=scale;
            }
            adjusted=bind*adjusted;
        }
    }
    if (flags&FixShear)
        adjusted=fixShear((flags&NoRotation) ? adjusted : bind*pose);
    if (flags&Average) {
        double factor=std::cbrt(std::abs(pose.GetDeterminant()));
        for (int i=0;i<12;++i) adjusted.m[i]*=factor;
    }
    adjusted=adjusted*world;
    for (int i=12;i<15;++i) adjusted.m[i]=full.m[i];
    return adjusted;
}

inline Matrix basis(Matrix translationRotation,const Matrix& scale,int flags) {
    if (flags&Connected)
        for (int i=12;i<15;++i) translationRotation.m[i]=0;
    return scale*translationRotation;
}

inline Matrix apply(const Matrix& local,const Matrix& parent,const Matrix& position,int flags) {
    Matrix result=local*parent;
    if (flags>=2) {
        Matrix translated=local*position;
        for (int i=12;i<15;++i) result.m[i]=translated.m[i];
    }
    return result;
}
}
}
