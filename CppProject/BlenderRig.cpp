#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QImage>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QDataStream>
#include <QDoubleSpinBox>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <memory>
#include "BlenderControls.hpp"
#include "Generated/Scripts.hpp"
#include "BlenderPose.hpp"
#include <QMatrix4x4>
#include <QMap>
#include <QSet>
#include <QFileDialog>
#include <QMessageBox>
#include <QProgressDialog>
#include <cmath>
#include <map>

namespace CppProject
{
namespace {
struct Corner {
    QVector3D position, normal;
    float u, v;
    int material, first, count;
};
struct Skin {
    BlenderControls controls;
    QMatrix4x4 world;
    QVector<QMatrix4x4> bind, pose, palette;
    QVector<QMatrix3x3> normals;
    QVector<Corner> corners;
    QVector<QPair<int,float>> weights;
    QMap<int,IntType> buffers;
    QMap<int,QVector<int>> materialCorners;
    QSet<int> teethGroups, tongueGroups;
    BlenderControls::MouthBounds teethBounds;
    QSet<int> skinGroups;
    bool dirty = true;

    bool load(const QByteArray& bytes)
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
        pose.resize(count);
        palette.resize(count);
        normals.resize(count);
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
            materialCorners[int(material)].append(int(corners.size()));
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
};
std::map<IntType,Skin> skins;
std::unique_ptr<QTemporaryDir> staging;

QMatrix4x4 toQt(MatrixType m)
{
    QMatrix4x4 out;
    for (int j=0; j<16; ++j) out.data()[j]=m.matrix.m[j];
    return out;
}

bool restMatrix(QString text, Matrix& m)
{
    auto values = QJsonDocument::fromJson(text.toUtf8()).array();
    if (values.size()!=16) return false;
    for (int j=0; j<16; ++j) {
        if (!values[j].isDouble()) return false;
        m.m[j]=values[j].toDouble();
        if (!std::isfinite(m.m[j])) return false;
    }
    return m.GetDeterminant()!=0;
}

QByteArray readFile(QString path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size()>256*1024*1024) return {};
    return file.readAll();
}

bool assemble(QDir dir, QJsonObject& doc)
{
    doc=QJsonDocument::fromJson(readFile(dir.filePath("rig.json"))).object();
    if (doc["rig_version"].toInt()!=1 || doc["format"].toInt()!=38) return false;
    auto tracks=doc["timelines"].toArray();
    QSet<QString> names;
    int group=0, expected=0, next=0;
    for (int i=0; i<tracks.size(); ++i) {
        auto t=tracks.at(i).toObject();
        Matrix rest;
        QString id=t["id"].toString(), parent=t["parent"].toString();
        if (id.isEmpty() || names.contains(id) || !restMatrix(t["rig_rest"].toString(),rest)) return false;
        int index=t["rig_index"].toInt(-2);
        if (index==-1) {
            if (parent!="root" || next!=expected) return false;
            auto bytes=readFile(dir.filePath(QString::number(group++)+".bin"));
            Skin check;
            if (!check.load(bytes)) return false;
            expected=check.bind.size();
            next=0;
            names.clear();
            t["rig_skin"]=QString::fromLatin1(bytes.toBase64());
            t["rig_metadata"]=QString::fromLatin1(t["rig_metadata"].toString().toUtf8().toBase64());
            tracks[i]=t;
        } else if (!names.contains(parent) || index!=next++ || next>expected) return false;
        names.insert(id);
    }
    doc["timelines"]=tracks;
    return group && next==expected;
}
}

// Preserve packed textures with the undo snapshot and restore them before res_load
static bool stageTextures(QJsonObject& doc, const QDir& dir, bool restoring)
{
    auto images = doc["rig_images"].toObject();
    for (const auto resource : doc["resources"].toArray()) {
        auto item = resource.toObject();
        QString name = item["filename"].toString();
        if (item["type"].toString() != "texture" ||
            !QRegularExpression("^rig_[A-F0-9]{16}\\.png$").match(name).hasMatch())
            return false;
        auto path = dir.filePath(name);
        if (restoring) {
            QByteArray png = QByteArray::fromBase64(images[name].toString().toLatin1());
            QFile file(path);
            if (png.isEmpty() || !file.open(QIODevice::NewOnly | QIODevice::WriteOnly) ||
                file.write(png) != png.size() || !file.flush()) return false;
        } else {
            auto png = readFile(path);
            if (png.isEmpty()) return false;
            images[name] = QString::fromLatin1(png.toBase64());
        }
    }
    doc["rig_images"] = images;
    return true;
}

static void replaceMissingTextures(const QJsonObject& doc, const QDir& dir)
{
    auto issues=doc["texture_issues"].toArray();
    if (issues.isEmpty()) return;
    struct Row { QJsonObject issue; QLabel* status=nullptr; QPushButton* button=nullptr; bool replaced=false; };
    QVector<Row> rows;
    QDialog dialog;
    dialog.setWindowTitle("Missing Blender textures");
    auto* layout=new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel("Choose a replacement for each missing image, or find matching names in a folder."));
    auto* scroll=new QScrollArea(&dialog);
    auto* list=new QWidget(scroll);
    auto* listLayout=new QVBoxLayout(list);
    for (const auto value : issues) {
        Row state;
        state.issue=value.toObject();
        QString source=state.issue["source"].toString();
        QString name=QFileInfo(source).fileName();
        if (name.isEmpty()) name=state.issue["material"].toString()+".png";
        auto* row=new QHBoxLayout;
        row->addWidget(new QLabel("Missing "+name));
        row->addStretch();
        auto* replace=new QPushButton("REPLACE");
        row->addWidget(replace);
        state.button=replace;
        state.status=new QLabel("Waiting");
        row->addWidget(state.status);
        listLayout->addLayout(row);
        rows.append(state);
    }
    listLayout->addStretch();
    scroll->setWidget(list);
    scroll->setWidgetResizable(true);
    layout->addWidget(scroll,1);

    auto replaceWith=[&](int index,const QString& selected) {
        if (index<0 || index>=rows.size() || selected.isEmpty()) return false;
        QString filename=rows[index].issue["filename"].toString();
        if (!QRegularExpression("^rig_[A-F0-9]{16}\\.png$").match(filename).hasMatch()) return false;
        QImage image(selected);
        if (image.isNull() || !image.save(dir.filePath(filename),"PNG")) {
            rows[index].status->setText("Invalid image");
            return false;
        }
        rows[index].replaced=true;
        rows[index].status->setText("Replaced");
        return true;
    };
    auto chooseOne=[&](int index) {
        if (index<0 || index>=rows.size() || rows[index].replaced) return false;
        QString source=rows[index].issue["source"].toString();
        QFileInfo sourceInfo(source);
        QString start=sourceInfo.dir().exists() ? sourceInfo.absolutePath() : QString();
        QString title="Replace missing texture â€” "+sourceInfo.fileName();
        QString selected=QFileDialog::getOpenFileName(&dialog,title,start,
            "Images (*.png *.jpg *.jpeg *.bmp *.tga *.webp);;All files (*.*)");
        return replaceWith(index,selected);
    };
    for (int index=0;index<rows.size();++index)
        QObject::connect(rows[index].button,&QPushButton::clicked,&dialog,[&,index]() { chooseOne(index); });

    auto* buttons=new QHBoxLayout;
    auto* next=new QPushButton("Next");
    auto* replaceAll=new QPushButton("Replace All");
    auto* done=new QPushButton("Continue");
    buttons->addWidget(next);
    buttons->addWidget(replaceAll);
    buttons->addStretch();
    buttons->addWidget(done);
    layout->addLayout(buttons);
    auto nextIndex=std::make_shared<int>(0);
    QObject::connect(next,&QPushButton::clicked,&dialog,[&,nextIndex]() {
        for (int checked=0;checked<rows.size();++checked) {
            int index=(*nextIndex+checked)%rows.size();
            if (rows[index].replaced) continue;
            if (chooseOne(index)) *nextIndex=(index+1)%rows.size();
            break;
        }
    });
    QObject::connect(replaceAll,&QPushButton::clicked,&dialog,[&]() {
        QString folder=QFileDialog::getExistingDirectory(&dialog,"Find replacements by filename");
        if (folder.isEmpty()) return;
        QHash<QString,QString> files;
        QDirIterator iterator(folder,QDir::Files,QDirIterator::Subdirectories);
        while (iterator.hasNext()) {
            QString path=iterator.next();
            QString key=QFileInfo(path).fileName().toLower();
            if (!files.contains(key)) files.insert(key,path);
        }
        for (int index=0;index<rows.size();++index) {
            if (rows[index].replaced) continue;
            QString name=QFileInfo(rows[index].issue["source"].toString()).fileName().toLower();
            QString selected=files.value(name);
            if (selected.isEmpty()) rows[index].status->setText("No matching filename");
            else replaceWith(index,selected);
        }
    });
    QObject::connect(done,&QPushButton::clicked,&dialog,&QDialog::accept);
    dialog.resize(620,qMin(520,150+rows.size()*36));
    dialog.exec();

    QStringList unresolved;
    for (const auto& row : rows)
        if (!row.replaced)
            unresolved.append(QFileInfo(row.issue["source"].toString()).fileName());
    if (!unresolved.isEmpty())
        QMessageBox::warning(nullptr,"Blender texture replacements",
            "These textures still use their fallback material color:\n"+unresolved.join("\n"));
}

StringType blender_snapshot()
{
    return QString::fromLatin1(readFile(staging->filePath("import.miobject")));
}

StringType blender_import(StringType filename, StringType snapshot)
{
    staging.reset(new QTemporaryDir);
    auto fail=[](QString reason)->StringType {
        staging.reset();
        QMessageBox::warning(nullptr,"Blender Rig",reason);
        return "";
    };
    if (!staging->isValid()) return fail("Cannot create temporary directory.");
    QDir dir(staging->path());
    if (!snapshot.IsEmpty()) {
        QFile saved(dir.filePath("import.miobject"));
        auto bytes=snapshot.QStr().toLatin1();
        auto doc=QJsonDocument::fromJson(bytes).object();
        if (!stageTextures(doc,dir,true)) return fail("Cannot restore Blender textures.");
        if (!saved.open(QIODevice::WriteOnly) || saved.write(bytes)!=bytes.size() || !saved.flush())
            return fail("Cannot restore Blender import.");
        return saved.fileName();
    }
    QSettings settings("Mine-imator","BlenderRig");
    QString exe=qEnvironmentVariable("BLENDER_EXECUTABLE",settings.value("path").toString());
    if (exe.isEmpty()) exe=QStandardPaths::findExecutable("blender");
    if (!QFileInfo(exe).isExecutable()) {
        exe=QFileDialog::getOpenFileName(nullptr,"Blender not found. Select Blender executable");
        if (exe.isEmpty()) { staging.reset(); return ""; }
        settings.setValue("path",exe);
    }
    QDialog options;
    options.setWindowTitle("Import Blender Rig (.blend)");
    QVBoxLayout layout(&options);
    QCheckBox meshes("Import associated meshes");
    QCheckBox materials("Keep material references");
    QCheckBox textures("Import diffuse textures");
    QCheckBox hierarchy("Preserve bone hierarchy");
    QCheckBox transforms("Preserve armature world transforms");
    for (auto box : {&meshes,&materials,&textures,&hierarchy,&transforms}) {
        box->setChecked(true);
        layout.addWidget(box);
    }
    auto enable = [&]() {
        materials.setEnabled(meshes.isChecked());
        textures.setEnabled(meshes.isChecked() && materials.isChecked());
    };
    QObject::connect(&meshes,&QCheckBox::toggled,&options,enable);
    QObject::connect(&materials,&QCheckBox::toggled,&options,enable);
    // Ice Cube panel settings change which geometry gets exported, so they are
    // chosen here. "From file" keeps the value saved in the .blend
    auto* panelBox=new QGroupBox("Ice Cube settings");
    auto* panelLayout=new QVBoxLayout(panelBox);
    layout.addWidget(panelBox);
    QObject::connect(&meshes,&QCheckBox::toggled,panelBox,&QWidget::setEnabled);
    QVector<QPair<QString,QComboBox*>> panel;
    auto choice = [&](QString label, QString key, QStringList names) {
        auto* row=new QHBoxLayout;
        auto* box=new QComboBox;
        box->addItem("From file");
        box->addItems(names);
        row->addWidget(new QLabel(label));
        row->addWidget(box);
        panelLayout->addLayout(row);
        panel.append(qMakePair(key,box));
    };
    choice("Eyelashes","eyelashes",{"None","Standard","Andromeda","Bushy"});
    choice("Tongue","tongue",{"Off","On"});
    choice("Round jaw","round_jaw",{"Off","On"});
    choice("Left fingers","left_fingers",{"Off","On"});
    choice("Right fingers","right_fingers",{"Off","On"});
    choice("Arm type","arm_type",{"Wide / Steve (4x4)","Slim / Alex (4x3)","Thin (3x3)"});
    // Body shape amounts; the lowest position keeps the value saved in the .blend
    QVector<QPair<QString,QDoubleSpinBox*>> amounts;
    auto amount = [&](QString label, QString key, double maximum) {
        auto* row=new QHBoxLayout;
        auto* box=new QDoubleSpinBox;
        box->setRange(-0.05,maximum);
        box->setSingleStep(0.05);
        box->setSpecialValueText("From file");
        box->setValue(box->minimum());
        row->addWidget(new QLabel(label));
        row->addWidget(box);
        panelLayout->addLayout(row);
        amounts.append(qMakePair(key,box));
    };
    amount("Hip size","hip",2.0);
    amount("Breast size","breast_size",1.5);
    amount("Breast angle","breast_angle",1.5);
    amount("Upper body width","upper_body_width",1.0);
    amount("Lower body width","lower_body_width",1.0);
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    layout.addWidget(&buttons);
    QObject::connect(&buttons,&QDialogButtonBox::accepted,&options,&QDialog::accept);
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&options,&QDialog::reject);
    if (!options.exec()) { staging.reset(); return ""; }
    QStringList flags;
    for (auto box : {&meshes,&materials,&textures,&hierarchy,&transforms})
        flags << (box->isChecked() && box->isEnabled() ? "1" : "0");
    QJsonObject settingsPanel;
    for (const auto& item : qAsConst(panel))
        if (item.second->isEnabled() && item.second->currentIndex()>0)
            settingsPanel[item.first]=item.second->currentIndex()-1;
    for (const auto& item : qAsConst(amounts))
        if (item.second->isEnabled() && item.second->value()>=0)
            settingsPanel[item.first]=item.second->value();
    QString script=dir.filePath("extract.py");
    if (!QFile::copy(":/BlenderRig.py",script)) return fail("Cannot unpack Blender processor.");
    QProcess process;
    QProgressDialog progress("Reading Blender armaturesâ€¦","Cancel",0,0);
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setMinimumDuration(0);
    QObject::connect(&process,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
        &progress,&QDialog::accept);
    QObject::connect(&process,&QProcess::errorOccurred,&progress,&QDialog::reject);
    process.start(exe,QStringList{"--background","--factory-startup","--disable-autoexec",
        QFileInfo(filename.QStr()).absoluteFilePath(),"--python-exit-code","1","--python",script,
        "--",dir.path(),flags.join(","),
        QString::fromUtf8(QJsonDocument(settingsPanel).toJson(QJsonDocument::Compact))});
    if (!progress.exec()) {
        bool cancelled=progress.wasCanceled();
        process.kill();
        process.waitForFinished();
        if (cancelled) { staging.reset(); return ""; }
        return fail(process.errorString());
    }
    QJsonObject doc;
    if (process.exitCode()!=0 || !assemble(dir,doc)) {
        QString error=QString::fromUtf8(readFile(dir.filePath("error.txt")));
        if (error.isEmpty()) error="Invalid rig package or Blender failure.\n"+QString::fromUtf8(process.readAllStandardError().right(800));
        return fail(error);
    }
    replaceMissingTextures(doc,dir);
    if (!stageTextures(doc,dir,false)) return fail("Invalid Blender texture package.");
    QStringList warnings;
    for (auto warning : doc["warnings"].toArray()) warnings<<warning.toString();
    if (!warnings.isEmpty()) QMessageBox::information(nullptr,"Blender Rig",warnings.join("\n"));
    QFile file(dir.filePath("import.miobject"));
    // The native project parser reads bytes and expects escaped Unicode
    auto json=QString::fromUtf8(QJsonDocument(doc).toJson(QJsonDocument::Compact));
    QByteArray bytes;
    bytes.reserve(json.size());
    for (QChar c : json) {
        if (c.unicode()<128) bytes.append(c.toLatin1());
        else bytes.append(QString("\\u%1").arg(c.unicode(),4,16,QChar('0')).toLatin1());
    }
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes)!=bytes.size() || !file.flush())
        return fail("Cannot write rig package.");
    return file.fileName();
}

void blender_cleanup() { staging.reset(); }

MatrixType blender_frame(MatrixType parent,MatrixType bind,MatrixType arm,MatrixType rest,IntType flags,BoolType location)
{
    return BlenderPose::frame(parent.matrix,bind.matrix,arm.matrix,rest.matrix,int(flags),location);
}

MatrixType blender_aligned(MatrixType parent,MatrixType arm)
{
    return BlenderPose::alignedScale(parent.matrix,arm.matrix);
}

MatrixType blender_axes(MatrixType matrix) { return BlenderPose::axes(matrix.matrix); }

MatrixType blender_basis(MatrixType rt,MatrixType scale,IntType flags)
{
    return BlenderPose::basis(rt.matrix,scale.matrix,int(flags));
}

MatrixType blender_apply(MatrixType local,MatrixType parent,MatrixType position,IntType flags)
{
    return BlenderPose::apply(local.matrix,parent.matrix,position.matrix,int(flags));
}

MatrixType blender_rest(StringType text)
{
    Matrix m;
    return restMatrix(text.QStr(),m) ? m : Matrix::Identity();
}

void blender_release(IntType id)
{
    auto it=skins.find(id);
    if (it==skins.end()) return;
    for (auto buffer : it->second.buffers) vertex_delete_buffer(buffer);
    skins.erase(it);
}

MatrixType blender_control_matrix(IntType id, IntType index, MatrixType fallback)
{
    auto it=skins.find(id);
    if (it==skins.end()) return fallback;
    const auto& display=it->second.controls.display;
    auto control=display.constFind(int(index));
    if (control==display.constEnd()) return fallback;
    Matrix result;
    for (int i=0; i<16; ++i) result.m[i]=control.value().constData()[i];
    return result;
}

BoolType blender_begin(IntType id, StringType data, StringType metadata)
{
    if (!skins.count(id)) {
        Skin& skin=skins[id];
        if (!skin.load(QByteArray::fromBase64(data.QStr().toLatin1()))) skin=Skin();
        else {
            auto doc=QJsonDocument::fromJson(QByteArray::fromBase64(metadata.QStr().toLatin1()));
            auto controls=doc.object()["controls"].toObject();
            skin.controls.load(controls,skin.bind);
            // Ice Cube stores its skin and facial materials separately. A
            // timeline texture override should only replace the skin groups.
            if (controls["drivers"].toObject().contains("Face Panel")) {
                for (auto mesh : doc.object()["meshes"].toArray()) {
                    for (auto slot : mesh.toObject()["materials"].toArray()) {
                        auto material=slot.toObject();
                        int group=material["group"].toInt(-1);
                        const QString meshName=mesh.toObject()["name"].toString();
                        if (group>0 && meshName=="Teeth") skin.teethGroups.insert(group);
                        if (group>0 && meshName=="Tongue") skin.tongueGroups.insert(group);
                        if (group>0 && material["name"].toString().section('.',0,0)=="Skin")
                            skin.skinGroups.insert(group);
                    }
                }
                const auto box=controls["teeth_box"].toArray();
                if (box.size()==2 && box[0].toArray().size()==3 && box[1].toArray().size()==3) {
                    for (auto row : box) {
                        const auto a=row.toArray();
                        skin.teethBounds.include(QVector3D(a[0].toDouble(),a[1].toDouble(),a[2].toDouble()));
                    }
                }
                // Use the unposed dental envelope for earlier exports
                if (!skin.teethBounds.valid)
                    for (int group : qAsConst(skin.teethGroups))
                        for (int index : skin.materialCorners.value(group))
                            skin.teethBounds.include(skin.corners.at(index).position);
            }
        }
    }
    return !skins[id].corners.isEmpty();
}

BoolType blender_skin_material(IntType id, IntType material)
{
    const auto& skin=skins.at(id);
    const auto& groups=skin.skinGroups;
    return !skin.tongueGroups.contains(int(material)) && !skin.teethGroups.contains(int(material))
        && (groups.isEmpty() || groups.contains(int(material)));
}

void blender_pose(IntType id, IntType index, MatrixType matrix, IntType mode)
{
    auto& skin=skins.at(id);
    if (index<0 || index>=skin.pose.size()) return;
    if (mode>=0 && skin.controls.modes.value(int(index),0)!=mode) {
        skin.controls.modes[int(index)]=int(mode);
        skin.dirty=true;
    }
    auto current=toQt(matrix);
    if (skin.pose[index]!=current) {
        skin.pose[index]=current;
        skin.dirty=true;
    }
}

void blender_stretch(IntType id, IntType index, IntType stretch)
{
    if (stretch<0) return;
    auto& skin=skins.at(id);
    if (index<0 || index>=skin.pose.size()) return;
    if (!skin.controls.stretchModes.contains(int(index)) ||
        skin.controls.stretchModes.value(int(index))!=(stretch!=0)) {
        skin.controls.stretchModes[int(index)]=stretch!=0;
        skin.dirty=true;
    }
}

IntType blender_buffer(IntType id, MatrixType root, IntType material)
{
    auto& skin=skins.at(id);
    auto world=toQt(root);
    if (!skin.dirty && skin.world==world) return skin.buffers.value(int(material),0);
    skin.world=world;
    auto inverse=world.inverted();
    for (int i=0; i<skin.pose.size(); ++i)
        skin.palette[i]=inverse*skin.pose[i]*skin.bind[i];
    skin.controls.evaluate(skin.palette,world);
    skin.controls.followHead(skin.palette);
    for (int i=0; i<skin.palette.size(); ++i)
        skin.normals[i]=skin.palette[i].normalMatrix();
    for (auto buffer : skin.buffers) vertex_delete_buffer(buffer);
    skin.buffers.clear();
    const auto headInverse=skin.controls.head>=0 ? skin.palette.at(skin.controls.head).inverted() : decltype(skin.world)();
    for (auto group=skin.materialCorners.cbegin(); group!=skin.materialCorners.cend(); ++group) {
    auto buffer=vertex_create_buffer();
    const bool teeth=skin.teethGroups.contains(group.key()) && skin.controls.head>=0;
    const bool tongue=skin.tongueGroups.contains(group.key());
    for (int index : group.value()) {
        const Corner& c=skin.corners.at(index);
        QVector3D p,n;
        if (!c.count) { p=c.position; n=c.normal; }
        for (int j=c.first; j<c.first+c.count; ++j) {
            auto w=skin.weights.at(j);
            if (w.first==skin.controls.torso && !skin.controls.spine.isEmpty()) {
                float row=skin.controls.spineRow(c.position);
                int lower=int(row);
                for (int k=lower;k<=qMin(lower+1,32);++k) {
                    float weight=w.second*(1.f-std::abs(row-k));
                    p+=skin.controls.spine.at(k).map(c.position)*weight;
                    const auto& normal=skin.controls.spineNormals.at(k);
                    for (int axis=0;axis<3;++axis)
                        for (int component=0;component<3;++component)
                            n[component]+=normal(component,axis)*c.normal[axis]*weight;
                }
                continue;
            }
            p+=skin.palette.at(w.first).map(c.position)*w.second;
            auto& normal=skin.normals.at(w.first);
            for (int k=0; k<3; ++k)
                for (int axis=0; axis<3; ++axis)
                    n[k]+=normal(k,axis)*c.normal[axis]*w.second;
        }
        QVector3D uv(c.u,c.v,0);

        auto deform=[&](const BlenderControls::MorphGrid& grid) {
            if (grid.morphControl<0 || !grid.morphCorners.contains(index)) return;
            p+=skin.palette.at(grid.morphHead).mapVector(grid.morphOffset(index));
            if (!tongue) uv+=grid.morphUv(index);
        };
        deform(skin.controls.mouthGrid);
        for (const auto& grid : qAsConst(skin.controls.expressions)) deform(grid);
        if (teeth)
            p=skin.palette.at(skin.controls.head).map(skin.teethBounds.clip(headInverse.map(p)));
        else if (tongue && skin.controls.head>=0 && skin.teethBounds.valid) {
            // Keep the tongue inside the jaw without limiting its forward motion
            p=skin.palette.at(skin.controls.head).map(skin.teethBounds.clipTongue(headInverse.map(p)));
        }
        // Keep the skin still while the face moves underneath it
        if (!tongue && skin.controls.head>=0 && skin.controls.uvCorners.contains(index))
            skin.controls.projectUv(index,headInverse.map(p),uv);
        uv.setX(skin.controls.styledU(c.material,uv.x()));
        // Lash styles not chosen collapse into empty triangles
        if (skin.controls.hiddenCorner(index)) p=QVector3D();
        n.normalize();
        vertex_position_3d(buffer,p.x(),p.y(),p.z());
        vertex_normal(buffer,n.x(),n.y(),n.z());
        vertex_texcoord(buffer,uv.x(),uv.y());
        vertex_float4(buffer,0,0,0,0);
    }
    vertex_end(buffer);
    skin.buffers[group.key()]=buffer;
    }
    skin.dirty=false;
    return skin.buffers.value(int(material),0);
}
}

