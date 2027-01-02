#pragma once
#include <QImage>
#include <array>

namespace CppProject {
// A baked Ice Cube eye atlas contains the iris, dark pupil and bright glints.
// Preserve the original alpha and the difference between light and shaded rows.
struct IceEyePalette {
    std::array<int,5> colors{}, amounts{}; // Left, right, pupil, white, glint
    bool operator==(const IceEyePalette& p) const { return colors==p.colors && amounts==p.amounts; }
    bool active(bool white) const {
        return white ? amounts[3]!=0 : amounts[0] || amounts[1] || amounts[2] || amounts[4];
    }

    QImage paint(const QImage& original, bool white) const {
        const QImage src=original.convertToFormat(QImage::Format_ARGB32);
        const int w=src.width(), h=src.height();
        QImage out(w,white ? h : 2*h,QImage::Format_ARGB32);
        if (out.isNull() || src.isNull()) return {};
        for (int y=0;y<h;++y) {
            auto row=reinterpret_cast<const QRgb*>(src.constScanLine(y));
            for (int side=0;side<(white ? 1 : 2);++side) {
                auto dst=reinterpret_cast<QRgb*>(out.scanLine(y+side*h));
                for (int x=0;x<w;++x) {
                    const auto pixel=row[x];
                    const int r=qRed(pixel), g=qGreen(pixel), b=qBlue(pixel);
                    const int high=qMax(r,qMax(g,b)), low=qMin(r,qMin(g,b));
                    const int slot=white ? 3 : high<=32 ? 2 : low>=195 && high-low<35 ? 4 : side;
                    const int mix=amounts[slot], color=colors[slot];
                    if (!mix || !qAlpha(pixel)) { dst[x]=pixel; continue; }
                    const int shade=white ? high : 255;
                    auto blend=[&](int from,int shift) {
                        const int target=(((color>>shift)&255)*shade+127)/255;
                        return (from*(255-mix)+target*mix+127)/255;
                    };
                    dst[x]=qRgba(blend(r,0),blend(g,8),blend(b,16),qAlpha(pixel));
                }
            }
        }
        return out;
    }
};
}
