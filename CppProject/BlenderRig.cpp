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
#include "BlenderSkin.hpp"
#include "BlenderWire.hpp"
#include "IceEyePalette.hpp"
#include "Asset/Sprite.hpp"
#include "Generated/Scripts.hpp"
#include "AppHandler.hpp"
#include "Render/PrimitiveRenderer.hpp"
#include "Render/VertexBufferRenderer.hpp"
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
struct Skin {
    BlenderSkin mesh;
    QJsonObject iceOriginal, iceDraft;
    Matrix world;
    QVector<Matrix> pose;
    QMap<int,IntType> buffers;
    struct EyeCache { IntType source=-1, sprite=0; IceEyePalette palette; };
    QMap<int,EyeCache> eyeTextures;
    bool dirty = true, stale = true; // Pose changed, buffers not updated since
    QSet<int> rebuilt;               // Groups waiting for their buffer
    QHash<int,QPair<Matrix,Matrix>> frames; // Original and moved frames of the handles
};
std::map<IntType,Skin> skins;
std::map<IntType,QHash<int,BlenderWire>> wires; // Controls by rig and bone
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
            expected=BlenderSkin::check(bytes,t["rig_metadata"].toString().toUtf8());
            if (!expected) return false;
            next=0;
            names.clear();
            t["rig_skin"]=BlenderSkin::pack(bytes);
            t["rig_metadata"]=BlenderSkin::pack(t["rig_metadata"].toString().toUtf8());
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
        if ((item["type"].toString() != "texture" && item["type"].toString() != "skin") ||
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

// The native panel and import dialog share the same choices, keys and limits.
struct IceOption {
    int section;
    QString label, key;
    QStringList choices;
    double low, high;
};
static const QVector<IceOption>& iceOptions()
{
    static const QVector<IceOption> options=[] {
        QVector<IceOption> items;
        int section=-1;
        auto title=[&](QString label) {
            items.append(IceOption{++section,label,{},{},0,0});
        };
        auto choice=[&](QString label, QString key, QStringList values) {
            items.append(IceOption{section,label,key,values,0,double(values.size()-1)});
        };
        auto amount=[&](QString label, QString key, double high=1., double low=0.) {
            items.append(IceOption{section,label,key,{},low,high});
        };
        const QStringList toggle{"Off","On"};
        title("Body");
        choice("Arm type","arm_type",{"Wide / Steve (4x4)","Slim / Alex (4x3)","Thin (3x3)"});
        choice("Left fingers","left_fingers",toggle);
        choice("Right fingers","right_fingers",toggle);
        amount("Hip size","hip",2.0);
        amount("Breast size","breast_size",1.5);
        amount("Breast angle","breast_angle",1.5);
        amount("Upper body width","upper_body_width");
        amount("Lower body width","lower_body_width");
        amount("Bend smoothness","bend_smoothness",1.0,-0.1);
        amount("Body bend shape","body_bend_shape");
        choice("Body squish","body_squish",toggle);
        choice("Minecraft scale","minecraft_accurate_scaling",toggle);
        title("Head");
        choice("Head squish","head_squish",toggle);
        amount("Head taper","head_taper");
        amount("Head bulge","head_bulge");
        amount("Blush","blush_strength");
        title("Eyes");
        choice("Eyelashes","eyelashes",{"None","Standard","Andromeda","Bushy"});
        choice("Lower eyelashes","eyelashes_lower",{"None","Standard","Bushy"});
        amount("Eye bulge","eye_bulge");
        amount("Eye depth","eye_depth");
        amount("Blink position","blink_position",0.5);
        amount("Eyebrow height","eyebrow_height",1.0,-1.0);
        amount("Eyebrow taper","eyebrow_taper",1.0,-1.0);
        amount("Fluid face strength","fluid_face_strength");
        title("Mouth");
        choice("Tongue","tongue",toggle);
        choice("Round jaw","round_jaw",toggle);
        amount("Jaw strength","jaw_strength");
        amount("Jaw shape","jaw_shape");
        amount("Mouth depth","mouth_depth",1.0,-0.65);
        amount("Inner mouth depth","inner_mouth_depth");
        amount("Mouth bevel","bevel_mouth_strength");
        amount("Teeth curve","teeth_curve");
        choice("O mouth shape","o_mouth_shape",toggle);
        choice("Cartoon mouth","cartoon_mouth",toggle);
        choice("Lipstick","lipstick",toggle);
        amount("Lipstick thickness","lipstick_thickness",2.0);
        title("Emotions");
        choice("Eye shape","emotion_eye_shape",{"Normal","Dizzy","X","Happy","Dollar","Star","Heart"});
        choice("Anger","emotion_anger",toggle);
        choice("Eyebags","emotion_eyebags",toggle);
        amount("Left tear","left_tear");
        amount("Right tear","right_tear");
        for (QString side : {"L","R"}) {
            const QString name=side=="L" ? "Left " : "Right ";
            choice(name+"eye shocked","emotion_eye_shocked_"+side,toggle);
            choice(name+"eye lines","emotion_eye_line_"+side,toggle);
            choice(name+"eye points","emotion_eye_point_"+side,toggle);
            choice(name+"eyebrow shocked","emotion_eyebrow_shocked_"+side,toggle);
            choice(name+"eyebrow lines","emotion_eyebrow_line_"+side,toggle);
            choice(name+"upper eyebrow lines","emotion_eyebrow_line_U_"+side,toggle);
            choice(name+"eyebrow points","emotion_eyebrow_point_"+side,toggle);
        }
        return items;
    }();
    return options;
}

StringType blender_ice_label(IntType index, IntType item)
{
    if (index<0 || index>=iceOptions().size()) return "";
    const auto& opt=iceOptions()[int(index)];
    if (item<0) return opt.label;
    if (opt.key=="arm_type") return opt.choices.value(int(item)).section(' ',0,0);
    return opt.choices.value(int(item));
}

RealType blender_ice_option(IntType id, IntType index, IntType what)
{
    if (index<0 || index>=iceOptions().size()) return -1;
    const auto& opt=iceOptions()[int(index)];
    if (what==0) return opt.section;
    if (what==1) return opt.key.isEmpty() ? -1 : opt.choices.size();
    if (what==2) return opt.low;
    if (what==3) return opt.high;
    auto it=skins.find(id);
    if (it==skins.end()) return -1;
    // Existing animation channels take precedence over import-time settings.
    if (what==6) {
        const auto& mesh=it->second.mesh;
        if (mesh.evaluated || opt.key.isEmpty()) return -1;
        const auto& controls=mesh.controls;
        if (opt.key=="eyelashes" && controls.lashChoice.control>=0 && !controls.lashes.isEmpty()) return -2;
        for (int i=0; i<controls.properties.size(); ++i)
            if (controls.properties[i].key==opt.key) return mesh.bind.size()+i;
        return -1;
    }
    const auto& draft=it->second.iceDraft;
    if (what==4) return draft.contains(opt.key);
    return draft[opt.key].toDouble(opt.low);
}

void blender_ice_edit(IntType id, IntType index, RealType value, BoolType add)
{
    auto it=skins.find(id);
    if (it==skins.end()) return;
    auto& draft=it->second.iceDraft;
    if (index==-1) { draft=it->second.iceOriginal; return; }
    if (index==-2) { draft=QJsonObject(); return; }
    if (index<0 || index>=iceOptions().size()) return;
    const auto& opt=iceOptions()[int(index)];
    if (opt.key.isEmpty()) return;
    const double v=double(value)+(add ? draft[opt.key].toDouble(opt.low) : 0.);
    draft[opt.key]=qBound(opt.low,v,opt.high);
}

StringType blender_ice_file()
{
    QSettings settings("Mine-imator","BlenderRig");
    return QFileDialog::getOpenFileName(nullptr,"Select the original Ice Cube rig",
        settings.value("lastBlend").toString(),"Blender (*.blend)");
}

static StringType importBlender(StringType filename, StringType snapshot, IntType iceOwner, bool inPlace)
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
    (new QVBoxLayout(panelBox))->setContentsMargins(0,0,0,0);
    auto* panelArea=new QScrollArea;
    panelArea->setWidgetResizable(true);
    panelArea->setMinimumSize(340,380);
    panelArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* panelRows=new QWidget;
    auto* panelLayout=new QVBoxLayout(panelRows);
    panelArea->setWidget(panelRows);
    panelBox->layout()->addWidget(panelArea);
    layout.addWidget(panelBox);
    auto title = [&](QString text) {
        auto* label=new QLabel("<b>"+text+"</b>");
        panelLayout->addWidget(label);
    };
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
        return box;
    };
    // Body shape amounts; the lowest position keeps the value saved in the .blend
    QVector<QPair<QString,QDoubleSpinBox*>> amounts;
    auto amount = [&](QString label, QString key, double maximum=1.0, double minimum=0.0) {
        auto* row=new QHBoxLayout;
        auto* box=new QDoubleSpinBox;
        box->setRange(minimum-0.05,maximum);
        box->setSingleStep(0.05);
        box->setSpecialValueText("From file");
        box->setValue(box->minimum());
        row->addWidget(new QLabel(label));
        row->addWidget(box);
        panelLayout->addLayout(row);
        amounts.append(qMakePair(key,box));
    };
    for (const auto& opt : iceOptions()) {
        if (opt.key.isEmpty()) title(opt.label);
        else if (opt.choices.isEmpty()) amount(opt.label,opt.key,opt.high,opt.low);
        else {
            auto* box=choice(opt.label,opt.key,opt.choices);
            if (opt.key=="tongue") {
                box->setCurrentIndex(2);
                box->setToolTip("On imports the tongue mesh. From file follows the Blender visibility setting.");
            }
        }
    }
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    layout.addWidget(&buttons);
    QObject::connect(&buttons,&QDialogButtonBox::accepted,&options,&QDialog::accept);
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&options,&QDialog::reject);
    if (!iceOwner && !options.exec()) { staging.reset(); return ""; }
    settings.setValue("lastBlend",filename.QStr());
    QStringList flags;
    for (auto box : {&meshes,&materials,&textures,&hierarchy,&transforms})
        flags << (box->isChecked() && box->isEnabled() ? "1" : "0");
    QStringList channels;
    QJsonObject settingsPanel;
    for (const auto& item : qAsConst(panel))
        if (item.second->isEnabled() && item.second->currentIndex()>0)
            settingsPanel[item.first]=item.second->currentIndex()-1;
    for (const auto& item : qAsConst(amounts))
        if (item.second->isEnabled() && item.second->value()>item.second->minimum()+0.01)
            settingsPanel[item.first]=item.second->value();
    if (iceOwner) {
        auto current=skins.find(iceOwner);
        if (current==skins.end()) return fail("Select an Ice Cube rig first.");
        settingsPanel=current->second.iceDraft;
        const auto& controls=current->second.mesh.controls;
        for (int i=0;i<controls.properties.size();++i) {
            const auto& p=controls.properties[i];
            if (p.key.isEmpty()) continue;
            channels.append(p.key);
            // Apply preserves the reference pose. A separate variant starts at this frame.
            settingsPanel[p.key]=inPlace ? p.initial : controls.values[i];
        }
        if (!controls.lashes.isEmpty() && controls.lashChoice.control>=0)
            settingsPanel["eyelashes"]=inPlace ? controls.lashDefault : controls.shownLash();
    }
    QString script=dir.filePath("extract.py");
    if (!QFile::copy(":/BlenderRig.py",script) || !QFile::copy(":/BlenderGraph.py",dir.filePath("BlenderGraph.py")) ||
        !QFile::copy(":/BlenderMaterial.py",dir.filePath("BlenderMaterial.py")) ||
        !QFile::copy(":/BlenderMesh.py",dir.filePath("BlenderMesh.py"))) return fail("Cannot unpack Blender processor.");
    QProcess process;
    QProgressDialog progress("Reading Blender armaturesâ€¦","Cancel",0,0);
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setMinimumDuration(0);
    QObject::connect(&process,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
        &progress,&QDialog::accept);
    QObject::connect(&process,&QProcess::errorOccurred,&progress,&QDialog::reject);
    QStringList panelKeys;
    for (const auto& opt : iceOptions()) if (!opt.key.isEmpty()) panelKeys.append(opt.key);
    process.start(exe,QStringList{"--background","--factory-startup","--disable-autoexec",
        QFileInfo(filename.QStr()).absoluteFilePath(),"--python-exit-code","1","--python",script,
        "--",dir.path(),flags.join(","),
        QString::fromUtf8(QJsonDocument(settingsPanel).toJson(QJsonDocument::Compact)),panelKeys.join(","),inPlace ? channels.join(",") : QString("*")});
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
    if (iceOwner) {
        int matches=0, roots=0;
        for (auto item : doc["timelines"].toArray()) {
            auto t=item.toObject();
            if (t["rig_index"].toInt()!=-1) continue;
            ++roots;
            auto meta=QJsonDocument::fromJson(BlenderSkin::unpack(t["rig_metadata"].toString())).object();
            if (!meta["ice_settings"].toObject().isEmpty()) ++matches;
        }
        if (roots!=1 || matches!=1) return fail("Choose a .blend containing one Ice Cube rig.");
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

StringType blender_import(StringType filename, StringType snapshot, IntType iceOwner)
{
    return importBlender(filename,snapshot,iceOwner,false);
}

void blender_cleanup() { staging.reset(); }

// A mesh replacement must keep every existing animation track, bind pose and
// material slot meaningful. A different skeleton needs a new rig instead.
static bool iceCompatible(const QJsonObject& before, const QJsonObject& after)
{
    if (before["bones"]!=after["bones"] || before["bones"].toArray().isEmpty()) return false;
    const auto a=before["controls"].toObject(), b=after["controls"].toObject();
    if (a["parents"]!=b["parents"] || a["chains"].toArray().size()!=b["chains"].toArray().size()) return false;
    const auto x=a["properties"].toArray(), y=b["properties"].toArray();
    if (x.size()!=y.size()) return false;
    for (int i=0;i<x.size();++i) {
        const auto old=x.at(i).toObject(), next=y.at(i).toObject();
        if (old["name"]!=next["name"] || old["key"]!=next["key"]) return false;
        // A keyed body channel overrides its imported default.
        if (old.contains("key") && std::abs(old["initial"].toDouble()-next["initial"].toDouble())>.00001)
            return false;
    }
    auto materials=[](const QJsonObject& doc) {
        QMap<int,QString> names;
        for (auto entry : doc["meshes"].toArray()) {
            const auto mesh=entry.toObject();
            for (auto slot : mesh["materials"].toArray()) {
                const auto m=slot.toObject();
                names.insert(m["group"].toInt(),mesh["name"].toString()+"/"+m["name"].toString());
            }
        }
        return names;
    };
    return materials(before)==materials(after);
}

static QString iceResult[2];
BoolType blender_ice_apply(IntType id, StringType filename, StringType metadata)
{
    iceResult[0].clear();
    iceResult[1].clear();
    auto path=importBlender(filename,"",id,true);
    if (path.IsEmpty()) return false;
    const auto doc=QJsonDocument::fromJson(readFile(path.QStr())).object();
    blender_cleanup();
    const auto before=QJsonDocument::fromJson(BlenderSkin::unpack(metadata.QStr())).object();
    for (auto item : doc["timelines"].toArray()) {
        const auto track=item.toObject();
        if (track["rig_index"].toInt()!=-1) continue;
        const auto meta=track["rig_metadata"].toString();
        const auto after=QJsonDocument::fromJson(BlenderSkin::unpack(meta)).object();
        if (!iceCompatible(before,after)) break;
        iceResult[0]=track["rig_skin"].toString();
        iceResult[1]=meta;
        return !iceResult[0].isEmpty();
    }
    QMessageBox::information(nullptr,"Ice Cube settings",
        "The new rig has different bones, materials or body defaults. Your rig is unchanged. "
        "Use New rig to import it separately, or edit [Key] values directly in Settings.");
    return false;
}

StringType blender_ice_result(BoolType metadata)
{
    QString result;
    result.swap(iceResult[metadata ? 1 : 0]);
    return result;
}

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
    wires.erase(id);
    auto it=skins.find(id);
    if (it==skins.end()) return;
    for (auto buffer : it->second.buffers) vertex_delete_buffer(buffer);
    for (const auto& eye : qAsConst(it->second.eyeTextures))
        if (eye.sprite) sprite_delete(eye.sprite);
    skins.erase(it);
}

MatrixType blender_control_matrix(IntType id, IntType index, MatrixType fallback)
{
    auto it=skins.find(id);
    if (it==skins.end()) return fallback;
    const auto& display=it->second.mesh.controls.display;
    auto control=display.constFind(int(index));
    if (control==display.constEnd()) return fallback;
    Matrix result;
    for (int i=0; i<16; ++i) result.m[i]=control.value().constData()[i];
    return result;
}

// Draw the lines of a rig control with the current colour in one batch, or only
// measure how far a place on the screen is from them, at most 12 pixels. wire
// has six numbers per line and has to stay the same for a bone
RealType blender_wire(IntType id, IntType index, VarType wire, MatrixType fallback, MatrixType projection,
    RealType width, RealType height, BoolType picking, RealType x, RealType y)
{
    constexpr double reach=12;
    const ArrType& numbers=wire.Arr();
    BlenderWire& shape=wires[id][int(index)];
    if (shape.size!=numbers.Size()) {
        QVector<double> values;
        values.reserve(int(numbers.Size()));
        for (IntType i=0; i<numbers.Size(); ++i) values.append(numbers.RealValue(i));
        shape.load(values);
    }
    const Matrix m=blender_control_matrix(id,index,fallback).matrix*projection.matrix;
    if (picking) return shape.distance(m.m,width,height,x,y,reach);
    auto& out=*PR;
    bool begun=false;
    PrimitiveVertex corner({0,0},{0,0});
    shape.quads(m.m,width,height,[&](const QPointF* corners) {
        if (!begun) {
            out.Begin(pr_trianglelist);
            corner.SetColor(out.color);
            corner.Apply(QTransform(),float(out.depth),out.uvRect);
            begun=true;
        }
        const auto first=uint32_t(out.vertices.Size());
        for (int i=0; i<4; ++i) {
            corner.x=float(corners[i].x());
            corner.y=float(corners[i].y());
            out.vertices.Append(corner);
        }
        for (uint32_t i : {0,1,2,2,1,3}) out.indices.Append(first+i);
    });
    return reach;
}

BoolType blender_begin(IntType id, StringType data, StringType metadata)
{
    auto it=skins.find(id);
    if (it==skins.end()) {
        it=skins.emplace(id,Skin()).first;
        Skin& skin=it->second;
        const auto meta=BlenderSkin::unpack(metadata.QStr());
        if (skin.mesh.load(BlenderSkin::unpack(data.QStr()),meta)) {
            skin.pose.fill(Matrix::Identity(),skin.mesh.bind.size());
            if (meta.contains("\"ice_settings\"")) {
                const auto values=QJsonDocument::fromJson(meta).object()["ice_settings"].toObject();
                for (const auto& opt : iceOptions()) {
                    const auto value=values[opt.key];
                    if (!opt.key.isEmpty() && value.isDouble())
                        skin.iceOriginal[opt.key]=qBound(opt.low,value.toDouble(),opt.high);
                }
                skin.iceDraft=skin.iceOriginal;
            }
        }
    }
    return it->second.mesh.valid;
}

BoolType blender_skin_material(IntType id, IntType material)
{
    const auto& mesh=skins.at(id).mesh;
    return !mesh.tongueGroups.contains(int(material)) && !mesh.teethGroups.contains(int(material))
        && (mesh.skinGroups.isEmpty() || mesh.skinGroups.contains(int(material)));
}

void blender_pose(IntType id, IntType index, MatrixType matrix, IntType mode)
{
    auto& skin=skins.at(id);
    if (index<0 || index>=skin.pose.size()) return;
    auto& modes=skin.mesh.controls.modes;
    if (mode>=0 && modes.value(int(index),0)!=mode) {
        modes[int(index)]=int(mode);
        skin.dirty=true;
    }
    if (skin.pose[index]!=matrix.matrix) {
        skin.pose[index]=matrix.matrix;
        skin.dirty=true;
    }
}

void blender_value(IntType id, IntType index, RealType value)
{
    auto& skin=skins.at(id);
    if (skin.mesh.setProperty(int(index),value)) skin.dirty=true;
}

// Extruded skin pixels of an Ice Cube head, in the text that projects store
void blender_extrude(IntType id, StringType pixels)
{
    auto it=skins.find(id);
    if (it!=skins.end() && it->second.mesh.setPixels(pixels.QStr())) it->second.dirty=true;
}

// Material that the extruded pixels of a rig are drawn with, or -1
IntType blender_extrude_material(IntType id)
{
    auto it=skins.find(id);
    return it==skins.end() ? IntType(-1) : IntType(it->second.mesh.pixelMaterial());
}

// Depth of a pixel in skin pixels (0), 0 when it is flat, or its part (1)
RealType blender_extrude_get(StringType pixels, IntType pixel, IntType what)
{
    const auto& state=BlenderExtrude::known(pixels.QStr());
    return what ? state.parts.value(int(pixel),0) : state.depth(int(pixel));
}

// Angle (0) and fixed edge (1) of a part, or whether it exists (2)
RealType blender_extrude_bend(StringType pixels, IntType part, IntType what)
{
    const auto& bends=BlenderExtrude::known(pixels.QStr()).bends;
    const auto bend=bends.value(int(part));
    return what==0 ? bend.angle : what==1 ? bend.from : bends.contains(int(part));
}

// Move a pixel to a part, 0 takes it out. Flat pixels get the given depth
StringType blender_extrude_assign(StringType pixels, IntType pixel, IntType part, RealType depth)
{
    return BlenderExtrude::assigned(pixels.QStr(),int(pixel),int(part),float(depth));
}

// Change what blender_extrude_bend returns. 2 dissolves the part
StringType blender_extrude_set_bend(StringType pixels, IntType part, IntType what, RealType value)
{
    return BlenderExtrude::bent(pixels.QStr(),int(part),int(what),float(value));
}

StringType blender_extrude_set(StringType pixels, IntType pixel, RealType depth)
{
    return BlenderExtrude::changed(pixels.QStr(),int(pixel),float(depth));
}

// Give everything that stands out on a layer the same depth, 0 removes it
StringType blender_extrude_all(StringType pixels, IntType layer, RealType depth)
{
    return BlenderExtrude::changedAll(pixels.QStr(),int(layer),float(depth));
}

BoolType blender_shown(IntType id, IntType index)
{
    auto it=skins.find(id);
    if (it==skins.end()) return true;
    return it->second.mesh.evaluated ? it->second.mesh.graph.shown(int(index)) : it->second.mesh.controls.shown(int(index));
}

// Bone of an Ice Cube limb by its IK target: upper (0), lower (1), hand or
// foot (2), target (3), pole (4) or foot roll (5). -1 when there is none
IntType blender_limb(IntType id, IntType target, IntType part)
{
    auto it=skins.find(id);
    return it==skins.end() ? IntType(-1) : IntType(it->second.mesh.controls.limbPart(int(target),int(part)));
}

// Position, rotation and scale that keep a part of a limb where it is when the
// limb changes between IK and FK, as the first three rows of a matrix
MatrixType blender_limb_pose(IntType id, IntType target, IntType part)
{
    Matrix result=Matrix::Identity();
    for (int k=0; k<16; ++k) result.m[k]=k>=8 && k<11 ? 1 : 0;
    auto it=skins.find(id);
    QMatrix4x4 m;
    if (it==skins.end() || !it->second.mesh.controls.limbPose(int(target),int(part),m)) return result;
    double size[3];
    for (int k=0; k<3; ++k) {
        size[k]=m.column(k).toVector3D().length();
        if (size[k]<1.e-6) return result;
    }
    auto at=[&](int row, int column) { return double(m(row,column))/size[column]; };
    const double degrees=-57.29577951308232;
    result.m[4]=std::asin(qBound(-1.,at(2,1),1.))*degrees;
    result.m[5]=std::atan2(-at(2,0),at(2,2))*degrees;
    result.m[6]=std::atan2(-at(0,1),at(1,1))*degrees;
    for (int k=0; k<3; ++k) {
        result.m[k]=m(k,3);
        result.m[8+k]=size[k];
    }
    return result;
}

void blender_stretch(IntType id, IntType index, IntType stretch)
{
    if (stretch<0) return;
    auto& skin=skins.at(id);
    if (index<0 || index>=skin.pose.size()) return;
    auto& modes=skin.mesh.controls.stretchModes;
    if (!modes.contains(int(index)) || modes.value(int(index))!=(stretch!=0)) {
        modes[int(index)]=stretch!=0;
        skin.dirty=true;
    }
}

// Write a deformed material to its vertex buffer, which is kept between poses
// Shared by viewport and export. Never edit the project's texture resource.
IntType blender_eye_texture(IntType id, IntType material, IntType source, VarType channels, IntType first)
{
    auto it=skins.find(id);
    if (it==skins.end()) return source;
    auto& skin=it->second;
    const int slot=int(material);
    const bool white=skin.mesh.eyeWhiteGroups.contains(slot);
    if (!white && !skin.mesh.controls.eyeGroups.contains(slot)) return source;
    const ArrType& values=channels.Arr();
    if (first<0 || first+10>values.Size()) return source;
    IceEyePalette palette;
    for (int i=0;i<5;++i) {
        if (white!=(i==3)) continue;
        palette.colors[i]=int(values.RealValue(first+i));
        palette.amounts[i]=qBound(0,qRound(double(values.RealValue(first+i+5))*255),255);
    }
    auto& cache=skin.eyeTextures[slot];
    if (cache.source==source && cache.palette==palette) return cache.sprite ? cache.sprite : source;
    const bool wasStacked=cache.sprite!=0;
    if (cache.sprite) sprite_delete(cache.sprite);
    cache.sprite=0;
    cache.source=source;
    cache.palette=palette;
    if (palette.active(white)) {
        auto* sprite=FindSprite(source);
        if (sprite && !sprite->frames.isEmpty()) {
            QImage image=sprite->frames[0]->image;
            if (image.isNull() && sprite->frames[0]->pageLoc) {
                image=QImage(sprite->size,QImage::Format_ARGB32);
                for (int y=0;y<image.height();++y)
                    for (int x=0;x<image.width();++x) image.setPixelColor(x,y,sprite->GetPixel(0,QPoint(x,y)));
            }
            auto tinted=palette.paint(image,white);
            if (!tinted.isNull()) cache.sprite=(new Sprite(tinted,QPoint()))->id;
        }
    }
    if (!white && wasStacked!=(cache.sprite!=0)) {
        for (int i=0;i<skin.mesh.groups.size();++i)
            if (skin.mesh.groups[i].material==slot) skin.rebuilt.insert(i);
        skin.stale=true;
    }
    return cache.sprite ? cache.sprite : source;
}

static void upload(Skin& skin, const BlenderSkin::Group& group)
{
    IntType& id=skin.buffers[group.material];
    if (group.indices.isEmpty()) {
        if (id) vertex_delete_buffer(id);
        id=0;
        return;
    }
    VertexBuffer* buffer=id ? FindVertexBuffer(id) : nullptr;
    const bool created=!buffer;
    if (created) {
        buffer=new VertexBuffer;
        id=buffer->id;
    }
    // Draw what is still queued with the previous pose before overwriting it
    else if (App && VB) VB->Invalidate(id);
    buffer->numVertices=group.vertices.size();
    buffer->numIndices=group.indices.size();
    const bool stacked=group.eyes && skin.eyeTextures.value(group.material).sprite!=0;
    buffer->vertexData.Alloc(buffer->numVertices,false);
    buffer->indexData.Alloc(buffer->numIndices,false);
    for (int i=0; i<group.vertices.size(); ++i) {
        const auto& v=group.vertices[i];
        Vertex out;
        out.x=v.position.x();
        out.y=v.position.y();
        out.z=v.position.z();
        out.u=v.u;
        out.v=v.v;
        // Use rest coordinates so turning the head or crossing the gaze never swaps irises.
        if (stacked) {
            const bool left=group.points[group.nodes[i].point].position.x()>=0;
            out.v=(qBound(.001f,v.v,.999f)+(left ? 0.f : 1.f))*.5f;
        }
        out.SetNormal(v.normal.x(),v.normal.y(),v.normal.z());
        buffer->vertexData[i]=out;
    }
    memcpy(buffer->indexData.data,group.indices.constData(),buffer->indexData.SizeInBytes());
    if (created) buffer->Complete();
    else {
        buffer->UpdateTangents();
        buffer->UpdateBuffers();
    }
}

static Matrix turned(const Matrix& m)
{
    Matrix result=BlenderPose::axes(m);
    for (int i=12; i<15; ++i) result.m[i]=0;
    return result;
}

// Matrix of a bone after constraints (0), or the frames that its position (1)
// and its rotation (2) are relative to. The last has no scale or position
MatrixType blender_bone(IntType id, IntType index, IntType kind, MatrixType fallback)
{
    auto it=skins.find(id);
    if (it==skins.end() || index<0) return fallback;
    if (!it->second.mesh.evaluated) {
        // Ice Cube controls are where their wires are drawn
        const auto& display=it->second.mesh.controls.display;
        auto control=display.constFind(int(index));
        if (control==display.constEnd() || index>=it->second.pose.size()) return fallback;
        const Matrix keyed=it->second.pose[index];
        Matrix shown;
        for (int i=0; i<16; ++i) shown.m[i]=control.value().constData()[i];
        if (!kind) return shown;
        if (std::abs(keyed.GetDeterminant())<1.e-12) return fallback;
        // Move the frame along with its control. Shapes such as a closed
        // eyelid squash the control, which must not change how it is dragged
        Matrix moved=keyed.GetInversed()*shown;
        double sizes[3];
        for (int i=0; i<3; ++i) sizes[i]=std::sqrt(BlenderPose::dot(moved.m+4*i,moved.m+4*i));
        if (std::abs(sizes[0]-sizes[1])>.01*sizes[0] || std::abs(sizes[0]-sizes[2])>.01*sizes[0]) moved=BlenderPose::axes(moved);
        // Tracks that were not placed again still have the moved frame
        auto& frame=it->second.frames[int(index)*2+int(kind)];
        if (fallback.matrix!=frame.second) frame.first=fallback.matrix;
        Matrix arm=frame.first;
        for (int i=0; i<3; ++i) arm.m[12+i]-=keyed.m[12+i];
        for (int i=12; i<15; ++i) moved.m[i]=0;
        Matrix result=arm*moved;
        for (int i=0; i<3; ++i) result.m[12+i]+=shown.m[12+i];
        if (kind==2) result=turned(result);
        frame.second=result;
        return result;
    }
    if (index>=it->second.mesh.graph.bones.size()) return fallback;
    const auto& graph=it->second.mesh.graph;
    BlenderMath::M4 m=graph.pose[index];
    if (kind) {
        const auto& bone=graph.bones[index];
        m=graph.frame(bone,bone.parent>=0 ? graph.pose[bone.parent] : BlenderMath::M4(),kind==1);
    }
    m=m.moved(m.at()*16);
    Matrix result;
    for (int i=0; i<16; ++i) result.m[i]=m.m[i];
    result=result*it->second.world;
    return kind==2 ? turned(result) : result;
}

// Smallest (0), largest (1) and default (2) value of a property, or its step (3)
RealType blender_property(IntType id, IntType index, IntType what)
{
    auto it=skins.find(id);
    if (it==skins.end()) return what==0 || what==2 ? 0 : 1;
    if (!it->second.mesh.evaluated) {
        const auto& controls=it->second.mesh.controls;
        const int i=int(index)-it->second.mesh.bind.size();
        if (i<0 || i>=controls.properties.size()) return what==0 || what==2 ? 0 : 1;
        const auto& property=controls.properties[i];
        return what==0 ? property.low : what==1 ? property.high : what==2 ? property.initial : property.step;
    }
    const auto& graph=it->second.mesh.graph;
    const auto property=graph.properties.value(int(index)-graph.bones.size());
    return what==0 ? property.low : what==1 ? property.high : what==2 ? property.initial : property.step;
}

BoolType blender_evaluate(IntType id, MatrixType root)
{
    auto& skin=skins.at(id);
    if (!skin.mesh.valid || (!skin.dirty && skin.world==root.matrix)) return false;
    // Take the rig's own motion out in double precision, so that moving
    // the rig as a whole leaves the relative pose and its buffers alone
    const Matrix inverse=root.matrix.GetDeterminant()!=0 ? root.matrix.GetInversed() : Matrix::Identity();
    auto convert=[](const Matrix& m) {
        BlenderMath::M4 out;
        for (int j=0; j<16; ++j) out.m[j]=m.m[j];
        return out;
    };
    if (skin.mesh.evaluated) {
        QVector<BlenderMath::M4> pose(skin.pose.size());
        for (int i=0; i<pose.size(); ++i) pose[i]=convert(skin.pose[i]*inverse);
        skin.mesh.evaluate(pose,convert(root.matrix));
    } else {
        QVector<QMatrix4x4> pose(skin.pose.size());
        for (int i=0; i<pose.size(); ++i) pose[i]=toQt(skin.pose[i]*inverse);
        for (int i : skin.mesh.update(pose,toQt(root))) skin.rebuilt.insert(i);
    }
    skin.world=root.matrix;
    skin.dirty=false;
    skin.stale=true;
    return true;
}

IntType blender_buffer(IntType id, MatrixType root, IntType material)
{
    auto& skin=skins.at(id);
    blender_evaluate(id,root);
    if (skin.stale) {
        if (skin.mesh.evaluated)
            for (int i : skin.mesh.deform()) skin.rebuilt.insert(i);
        for (int i : qAsConst(skin.rebuilt)) upload(skin,skin.mesh.groups[i]);
        skin.rebuilt.clear();
        skin.stale=false;
    }
    return skin.buffers.value(int(material),0);
}
}

