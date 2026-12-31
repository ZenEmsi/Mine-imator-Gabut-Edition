#include "ShaderPackAdapter.hpp"
#include "AppHandler.hpp"
#include "Asset/Shader.hpp"
#include "Asset/Surface.hpp"
#include "Render/GraphicsApiHandler.hpp"

#define ZIP_STATIC
#include <zip.h>
#include <random>
#include <QDirIterator>

namespace CppProject
{
	static QString NormalizePackEntry(const QString& rawName)
	{
		QString path = rawName;
		path.replace('\\', '/');
		if (path.startsWith('/') || QRegularExpression("^[A-Za-z]:").match(path).hasMatch())
			return {};
		QStringList parts;
		for (const QString& part : path.split('/', Qt::SkipEmptyParts))
		{
			if (part == ".")
				continue;
			if (part == "..")
				return {};
			parts.append(part);
		}
		return parts.join('/');
	}

	static BoolType IsShaderPackTextEntry(const QString& name)
	{
		const QString lowerName = name.toLower();
		for (const QString& extension : { QString(".vsh"), QString(".fsh"), QString(".gsh"), QString(".csh"),
			QString(".tcs"), QString(".tes"), QString(".glsl"), QString(".properties"), QString(".json"), QString(".txt") })
			if (lowerName.endsWith(extension))
				return true;
		return false;
	}

	QString ShaderPackAdapter::ResolveEntry(const QString& name) const
	{
		return NormalizePackEntry(name);
	}

	QString ShaderPackAdapter::FindShaderRoot(const QStringList& names) const
	{
		for (const QString& name : names)
		{
			const QStringList parts = name.split('/', Qt::SkipEmptyParts);
			for (int i = 0; i < parts.size(); i++)
			{
				if (parts[i].compare("shaders", Qt::CaseInsensitive) == 0 && i + 1 < parts.size())
					return parts.mid(0, i + 1).join('/') + '/';
			}
		}
		return {};
	}

	QString ShaderPackAdapter::ReadEntry(const QString& name) const
	{
		return entries.value(name);
	}

	QString ShaderPackAdapter::ExpandIncludes(const QString& source, QStringList stack, int depth) const
	{
		if (depth > 48)
			return {};

		QString result;
		const QRegularExpression includeExpression("^\\s*(?:#include|#moj_import)\\s+\"([^\"]+)\"\\s*$");
		for (const QString& line : source.split('\n'))
		{
			const auto match = includeExpression.match(line);
			if (!match.hasMatch())
			{
				result += line;
				result += QLatin1Char('\n');
				continue;
			}

			const QString includePath = match.captured(1);
			QString entryName;
			if (includePath.startsWith('/'))
				entryName = shaderRoot + ResolveEntry(includePath.mid(1));
			else
				entryName = ResolveEntry(stack.last().section('/', 0, -2) + '/' + includePath);
			if (entryName.isEmpty())
				return {};
			if (stack.contains(entryName))
				return {};

			QString included = ReadEntry(entryName);
			if (included.isEmpty())
				return {};
			if (entryName.endsWith("/lib/pipelineSettings.glsl") || entryName.endsWith("/lib/common.glsl"))
			{
				for (auto it = profileOptions.cbegin(); it != profileOptions.cend(); ++it)
				{
					const QString option = QRegularExpression::escape(it.key());
					const QRegularExpression defineExpression("(?m)^(\\s*)#define\\s+" + option + "(?:\\s+([^\\s/]+))?(.*)$");
					const QString value = it.value().toLower();
					if (value == "false" || value == "off" || (it.key() == "VIGNETTE_R" && value == "0"))
						included.replace(defineExpression, "\\1// #define " + it.key() + "\\3");
					else if (value == "true" || value == "on")
						included.replace(defineExpression, "\\1#define " + it.key() + "\\3");
					else
						included.replace(defineExpression, "\\1#define " + it.key() + " " + it.value() + "\\3");
					if (it.key() == "shadowDistance")
					{
						const QRegularExpression constantExpression("(?m)^(\\s*const\\s+float\\s+shadowDistance\\s*=\\s*)[^;]+;");
						included.replace(constantExpression, "\\1" + it.value() + ";");
					}
				}
			}
			stack.append(entryName);
			const QString expanded = ExpandIncludes(included, stack, depth + 1);
			if (expanded.isEmpty())
				return {};
			result += expanded;
			result += QLatin1Char('\n');
		}
		return result;
	}

	BoolType ShaderPackAdapter::Load(const QString& archivePath, const QString& profile, const QString& customSettings, const QString& world)
	{
		deleteAndReset(finalProgram);
		packLoaded = false;
		finalCompileAttempted = false;
		applyLogged = false;
		if (finalVao && IS_OPENGL)
		{
			GFX->glDeleteVertexArrays(1, &finalVao);
			finalVao = 0;
		}
		if (noiseTex && IS_OPENGL)
		{
			GFX->glDeleteTextures(1, &noiseTex);
			noiseTex = 0;
		}
	#if OS_WINDOWS
		if (d3dVertexShader) { d3dVertexShader->Release(); d3dVertexShader = nullptr; }
		if (d3dPixelShader) { d3dPixelShader->Release(); d3dPixelShader = nullptr; }
		if (d3dParams) { d3dParams->Release(); d3dParams = nullptr; }
		if (d3dSampler) { d3dSampler->Release(); d3dSampler = nullptr; }
	#endif
		this->archivePath = QFileInfo(archivePath).absoluteFilePath();
		runtimeTimer.start();
		renderFrameCounter = 0;
		shaderRoot.clear();
		worldRoot.clear();
		passes.clear();
		profiles.clear();
		programStages.clear();
		entries.clear();
		profileOptions.clear();
		error.clear();

		QStringList entryNames;
		qsizetype totalBytes = 0;
		auto addEntry = [&](const QString& rawName, const QByteArray& bytes)
		{
			const QString name = NormalizePackEntry(rawName);
			if (name.isEmpty() || !IsShaderPackTextEntry(name) || bytes.size() > 16 * 1024 * 1024 ||
				totalBytes + bytes.size() > 64 * 1024 * 1024)
				return;
			totalBytes += bytes.size();
			entryNames.append(name);
			entries.insert(name, QString::fromUtf8(bytes));
		};

		const QFileInfo inputInfo(this->archivePath);
		if (inputInfo.isDir())
		{
			const QString canonicalRoot = QDir(this->archivePath).canonicalPath();
			if (canonicalRoot.isEmpty())
			{
				error = "Could not open shaderpack directory";
				return false;
			}
			QDirIterator it(canonicalRoot, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
			while (it.hasNext())
			{
				const QString filePath = it.next();
				const QFileInfo fileInfo(filePath);
				const QString canonicalPath = fileInfo.canonicalFilePath();
				if (canonicalPath.isEmpty() || !canonicalPath.startsWith(canonicalRoot + QDir::separator()))
					continue;
				const QString relativeName = QDir(canonicalRoot).relativeFilePath(canonicalPath).replace('\\', '/');
				if (!IsShaderPackTextEntry(relativeName) || fileInfo.size() > 16 * 1024 * 1024 ||
					totalBytes + fileInfo.size() > 64 * 1024 * 1024)
					continue;
				QFile file(canonicalPath);
				if (file.open(QFile::ReadOnly))
					addEntry(relativeName, file.read(16 * 1024 * 1024 + 1));
			}
		}
		else
		{
			int zipError = 0;
			const QByteArray archiveName = QFile::encodeName(this->archivePath);
			struct zip* archive = zip_open(archiveName.constData(), ZIP_RDONLY, &zipError);
			if (!archive)
			{
				error = "Could not open shaderpack ZIP or directory";
				return false;
			}
			const zip_int64_t entryCount = zip_get_num_entries(archive, 0);
			for (zip_int64_t i = 0; i < entryCount; i++)
			{
				const char* rawName = zip_get_name(archive, i, 0);
				if (!rawName)
					continue;
				const QString name = NormalizePackEntry(QString::fromUtf8(rawName));
				if (name.isEmpty() || !IsShaderPackTextEntry(name))
					continue;
				struct zip_file* entry = zip_fopen_index(archive, i, 0);
				if (!entry)
					continue;
				QByteArray bytes;
				char buffer[16384];
				zip_int64_t count = 0;
				while ((count = zip_fread(entry, buffer, sizeof(buffer))) > 0)
				{
					if (bytes.size() + count > 16 * 1024 * 1024 || totalBytes + bytes.size() + count > 64 * 1024 * 1024)
					{
						bytes.clear();
						break;
					}
					bytes.append(buffer, (qsizetype)count);
				}
				zip_fclose(entry);
				if (count == 0)
					addEntry(name, bytes);
			}
			zip_close(archive);
		}
		entryNames.removeDuplicates();
		shaderRoot = FindShaderRoot(entryNames);
		worldRoot = shaderRoot + world + "/";
		bool hasWorldProgram = false;
		for (const QString& name : entryNames)
			if (name.startsWith(worldRoot) && name.size() > worldRoot.size())
			{
				hasWorldProgram = true;
				break;
			}
		if (shaderRoot.isEmpty())
		{
			error = "No shaders directory was found in the selected shaderpack";
			return false;
		}
		if (!hasWorldProgram)
		{
			error = "No shader programs were found for " + world;
			return false;
		}

		const QString properties = ReadEntry(shaderRoot + "shaders.properties");
		const QRegularExpression profileExpression("(?m)^\\s*profile\\.([A-Za-z0-9_-]+)\\s*=\\s*([^\\r\\n]*)");
		auto profileIt = profileExpression.globalMatch(properties);
		QHash<QString, QString> profileDefinitions;
		while (profileIt.hasNext())
		{
			const auto match = profileIt.next();
			profiles.append(match.captured(1));
			profileDefinitions.insert(match.captured(1), match.captured(2).trimmed());
		}
		selectedProfile = profile;
		if (selectedProfile.isEmpty())
			selectedProfile = profiles.contains("POTATO") ? "POTATO" : profiles.value(0, "Custom");
		this->customSettings = customSettings;
		QHash<QString, QString> customOptions;
		for (const QString& line : customSettings.split('\n'))
		{
			const QString setting = line.trimmed();
			if (setting.isEmpty() || setting.startsWith('#') || setting.startsWith("//"))
				continue;
			const qsizetype separator = std::max(setting.indexOf('='), setting.indexOf(':'));
			if (separator <= 0)
				continue;
			QString option = setting.left(separator).trimmed();
			if (option.startsWith("option.", Qt::CaseInsensitive))
				option.remove(0, 7);
			if (option.compare("profile", Qt::CaseInsensitive) == 0)
				option = "profile";
			customOptions.insert(option, setting.mid(separator + 1).trimmed());
		}
		QString baseProfile = selectedProfile;
		if (baseProfile == "Custom" && customOptions.contains("profile"))
			baseProfile = customOptions.value("profile");

		QSet<QString> profileStack;
		std::function<void(const QString&)> applyProfile = [&](const QString& name)
		{
			if (!profileDefinitions.contains(name) || profileStack.contains(name))
				return;
			profileStack.insert(name);
			const QStringList tokens = profileDefinitions.value(name).split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
			for (const QString& token : tokens)
			{
				if (token.startsWith("profile."))
				{
					applyProfile(token.mid(8));
					continue;
				}
				if (token.startsWith("!program."))
					continue;
				QString option = token;
				QString value = "true";
				if (option.startsWith('!'))
				{
					option.remove(0, 1);
					value = "false";
				}
				const qsizetype separator = std::max(option.indexOf('='), option.indexOf(':'));
				if (separator >= 0)
				{
					value = option.mid(separator + 1);
					option = option.left(separator);
				}
				profileOptions.insert(option, value);
			}
		};
		applyProfile(baseProfile);
		for (auto it = customOptions.cbegin(); it != customOptions.cend(); ++it)
			if (it.key() != "profile")
				profileOptions.insert(it.key(), it.value());

		const QStringList stageExtensions = { "vsh", "fsh", "gsh", "csh", "tcs", "tes" };
		for (const QString& name : entryNames)
		{
			if (!name.startsWith(worldRoot))
				continue;
			const QString relative = name.mid(worldRoot.size());
			const qsizetype dot = relative.lastIndexOf('.');
			if (dot <= 0)
				continue;
			const QString stage = relative.mid(dot + 1).toLower();
			if (!stageExtensions.contains(stage))
				continue;
			const QString program = relative.left(dot);
			if (!programStages.contains(program))
				passes.append(program);
			programStages[program].append(stage);
		}
		passes.sort();

		const QString finalSource = Source("final", "fsh");
		auto optionValue = [&](const QString& name, int fallback)
		{
			const QRegularExpression expression("(?m)^\\s*#define\\s+" + QRegularExpression::escape(name) + "\\s+(-?\\d+)");
			const auto match = expression.match(finalSource);
			return match.hasMatch() ? match.captured(1).toInt() : fallback;
		};
		chromaAberration = optionValue("CHROMA_ABERRATION", 0);
		imageSharpening = optionValue("IMAGE_SHARPENING", 0);
		vignette = QRegularExpression("(?m)^\\s*#define\\s+VIGNETTE_R(?:\\s|$)").match(finalSource).hasMatch();
		packLoaded = true;
		return true;
	}

	BoolType ShaderPackAdapter::CompileFinal()
	{
		finalCompileAttempted = true;
		if (Source("final", "fsh").isEmpty())
		{
			error = "This shaderpack has no final.fsh screen pass; world and composite programs are catalogued but not executed yet";
			return false;
		}
#if OS_WINDOWS
		if (IS_D3D11)
		{
			error = "GLSL shaderpacks require OpenGL. Restart Mine-imator with --gfx OpenGL on Windows. Only the final screen pass is supported.";
			return false;
		}
#endif
		if (!IS_OPENGL)
		{
			error = "Shaderpack GLSL execution currently requires the OpenGL backend";
			return false;
		}
		const QString finalSource = Source("final", "fsh");
		int glslVersion = 330;
		const QRegularExpression versionExpression("(?m)^\\s*#version\\s+(\\d+)(?:\\s+(core|compatibility))?");
		const auto versionMatch = versionExpression.match(finalSource);
		if (versionMatch.hasMatch())
		{
			const int requestedVersion = versionMatch.captured(1).toInt();
			if (requestedVersion > 430)
			{
				error = "Shaderpack requests GLSL " + versionMatch.captured(1) + ", but Mine-imator's OpenGL backend provides GLSL 4.30";
				return false;
			}
			if (requestedVersion >= 330)
				glslVersion = requestedVersion;
		}
		const QString versionDirective = "#version " + QString::number(glslVersion) + " core\n";
		const qsizetype functionsStart = finalSource.lastIndexOf("//Common Functions//");
		const qsizetype includesStart = finalSource.lastIndexOf("//Includes//");
		const qsizetype programStart = finalSource.lastIndexOf("//Program//");
		const qsizetype mainStart = finalSource.indexOf("void main()", programStart);
		const qsizetype bodyStart = finalSource.indexOf('{', mainStart);
		if (finalSource.isEmpty())
		{
			error = "Shaderpack final.fsh is empty or could not be read";
			return false;
		}

		const bool complementarySections = functionsStart >= 0 && includesStart > functionsStart &&
			programStart >= 0 && mainStart >= 0 && bodyStart >= 0;
		qsizetype bodyEnd = 0;
		if (complementarySections)
		{
			int braces = 1;
			bodyEnd = bodyStart + 1;
			for (; bodyEnd < finalSource.size() && braces; bodyEnd++)
			{
				const QChar token = finalSource[(int)bodyEnd];
				if (token == '{') braces++;
				else if (token == '}') braces--;
			}
			if (braces != 0)
			{
				error = "Could not parse the shaderpack final pass body";
				return false;
			}
		}

		QString defines;
		auto defineValue = [&](const QString& name, const QString& fallback = QString())
		{
			const QRegularExpression expression("(?m)^\\s*#define\\s+" + QRegularExpression::escape(name) + "(?:\\s+([^\\s/]+))?");
			const auto match = expression.match(finalSource);
			return match.hasMatch() ? (match.captured(1).isEmpty() ? QString("1") : match.captured(1)) : fallback;
		};
		for (const QString& name : { QString("CHROMA_ABERRATION"), QString("IMAGE_SHARPENING"), QString("WATER_REFRACTION_INTENSITY") })
			defines += "#define " + name + " " + defineValue(name, name == "WATER_REFRACTION_INTENSITY" ? "2.0" : "0") + "\n";
		if (defineValue("VIGNETTE_R").toInt() != 0)
			defines += "#define VIGNETTE_R\n";
		if (defineValue("UNDERWATER_DISTORTION").toInt() != 0)
			defines += "#define UNDERWATER_DISTORTION\n";
		defines += "#define WORLD_SPACE_REFLECTIONS_INTERNAL -1\n#define WORLD_SPACE_PLAYER_REF -1\n";

		QString fragmentSource;
		if (complementarySections)
		{
			fragmentSource = versionDirective + QStringLiteral(
				"#define texture2D texture\n"
				"#define texture2DLod textureLod\n"
				"#define FRAGMENT_SHADER\n#define OVERWORLD\n#define FINAL\n") + defines +
				"noperspective in vec2 texCoord;\n"
				"layout(location=0) out vec4 packColor;\n"
				"uniform sampler2D colortex3;\n"
				"uniform sampler2D noisetex;\n"
				"uniform float viewWidth;\n uniform float viewHeight;\n uniform float frameTimeCounter;\n"
				"uniform int isEyeInWater;\n"
				"vec2 view = vec2(viewWidth, viewHeight);\n"
				"float GetLuminance(vec3 color) { return dot(color, vec3(0.299, 0.587, 0.114)); }\n" +
				finalSource.mid(functionsStart + QString("//Common Functions//").size(), includesStart - (functionsStart + QString("//Common Functions//").size())) +
				"\nvoid main() {\n" + finalSource.mid(bodyStart + 1, bodyEnd - bodyStart - 2).replace("gl_FragData[0]", "packColor") + "\n}\n";
		}
		else
		{
			QString source = finalSource;
			source.remove(QRegularExpression("(?m)^\\s*#version[^\\r\\n]*"));
			QString extensionDirectives;
			const QRegularExpression extensionExpression("(?m)^\\s*#extension[^\\r\\n]*");
			auto extensionIt = extensionExpression.globalMatch(source);
			while (extensionIt.hasNext())
				extensionDirectives += extensionIt.next().captured(0) + "\n";
			source.remove(extensionExpression);
			source.replace(QRegularExpression("\\bvarying\\b"), "in");
			source.replace(QRegularExpression("\\btexture2D\\b"), "texture");
			source.replace(QRegularExpression("\\btexture2DLod\\b"), "textureLod");
			source.replace(QRegularExpression("\\bgl_FragColor\\b"), "packColor");
			source.replace(QRegularExpression("\\bgl_FragData\\s*\\[\\s*0\\s*\\]"), "packColor");
			QString declarations = "layout(location=0) out vec4 packColor;\n";
			auto addUniformIfMissing = [&](const QString& declaration, const QString& name)
			{
				const QRegularExpression uniformExpression("\\buniform\\s+[^;]+\\b" + QRegularExpression::escape(name) + "\\b");
				if (!uniformExpression.match(source).hasMatch())
					declarations += declaration + "\n";
			};
			for (int i = 0; i < 16; i++)
				addUniformIfMissing("uniform sampler2D colortex" + QString::number(i) + ";", "colortex" + QString::number(i));
			for (int i = 0; i < 3; i++)
				addUniformIfMissing("uniform sampler2D depthtex" + QString::number(i) + ";", "depthtex" + QString::number(i));
			for (const QString& declaration : {
				QString("uniform sampler2D noisetex;"), QString("uniform sampler2D shadowtex0;"),
				QString("uniform sampler2D shadowtex1;"), QString("uniform sampler2D shadowcolor0;"),
				QString("uniform float viewWidth;"), QString("uniform float viewHeight;"),
				QString("uniform vec2 view;"), QString("uniform float aspectRatio;"),
				QString("uniform float frameTimeCounter;"), QString("uniform int frameCounter;"),
				QString("uniform int worldTime;"), QString("uniform float rainStrength;"),
				QString("uniform float wetness;"), QString("uniform int isEyeInWater;"),
				QString("uniform vec3 cameraPosition;"), QString("uniform vec3 sunPosition;"),
				QString("uniform vec3 shadowLightPosition;"), QString("uniform mat4 gbufferProjection;"),
				QString("uniform mat4 gbufferProjectionInverse;"), QString("uniform mat4 gbufferModelView;"),
				QString("uniform mat4 gbufferModelViewInverse;"), QString("uniform mat4 shadowProjection;"),
				QString("uniform mat4 shadowModelView;") })
			{
				const qsizetype split = declaration.lastIndexOf(' ');
				addUniformIfMissing(declaration, declaration.mid(split + 1).chopped(1));
			}
			fragmentSource = versionDirective + extensionDirectives + "#define FRAGMENT_SHADER\n#define OVERWORLD\n#define FINAL\n#define texture2D texture\n" + defines + declarations + source;
		}

		const QString vertexSource = versionDirective + QStringLiteral(
			"noperspective out vec2 texCoord;\n"
			"out vec2 texcoord;\n"
			"void main() {\n"
			"  vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);\n"
			"  texCoord = p; texcoord = p;\n"
			"  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
			"}\n");

		finalProgram = new QOpenGLShaderProgram;
		if (!finalProgram->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexSource) ||
			!finalProgram->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentSource) ||
			!finalProgram->link())
		{
			error = "Could not compile the shaderpack final pass: " + finalProgram->log();
			deleteAndReset(finalProgram);
			return false;
		}

		GFX->glGenVertexArrays(1, &finalVao);
		GFX->glGenTextures(1, &noiseTex);
		QVector<uchar> noiseData(128 * 128 * 3);
		std::mt19937 noiseGenerator(0xC01A);
		std::uniform_int_distribution<int> noiseRange(0, 255);
		for (uchar& value : noiseData)
			value = (uchar)noiseRange(noiseGenerator);
		GFX->glBindTexture(GL_TEXTURE_2D, noiseTex);
		GFX->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 128, 128, 0, GL_RGB, GL_UNSIGNED_BYTE, noiseData.constData());
		GFX->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		GFX->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		GFX->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		GFX->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		GFX->glBindTexture(GL_TEXTURE_2D, 0);
		return true;
	}

#if OS_WINDOWS
	BoolType ShaderPackAdapter::CompileFinalD3D11()
	{
		const QByteArray vertexSource = QByteArrayLiteral(
			"struct VOut { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };\n"
			"VOut main(uint id : SV_VertexID) {\n"
			"  float2 uv = float2((id << 1) & 2, id & 2);\n"
			"  VOut o; o.position = float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.0, 1.0); o.uv = uv; return o;\n"
			"}\n");
		const QByteArray pixelSource = QByteArrayLiteral(
			"Texture2D colortex3 : register(t0);\n"
			"SamplerState packSampler : register(s0);\n"
			"cbuffer PackParams : register(b0) { float2 viewSize; float chromaAberration; float imageSharpening; float vignetteEnabled; float3 pad; };\n"
			"struct PIn { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };\n"
			"float luminance(float3 c) { return dot(c, float3(0.299, 0.587, 0.114)); }\n"
			"float hashNoise(float2 p) { return frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453); }\n"
			"float4 main(PIn input) : SV_TARGET {\n"
			"  float2 uv = input.uv; float2 texel = 1.0 / viewSize;\n"
			"  float3 color = colortex3.Sample(packSampler, uv).rgb;\n"
			"  if (chromaAberration > 0.0) { float2 scale = float2(1.0, viewSize.y / viewSize.x); float2 offset = (uv - 0.5) * (2.0 / viewSize) * scale * chromaAberration; color.rb = float2(colortex3.Sample(packSampler, uv + offset).r, colortex3.Sample(packSampler, uv - offset).b); }\n"
			"  if (imageSharpening > 0.0) { float amount = 0.00625 * imageSharpening; color *= 1.0 + 0.025 * imageSharpening; color -= colortex3.Sample(packSampler, uv + float2(texel.x, 0)).rgb * amount; color -= colortex3.Sample(packSampler, uv + float2(0, texel.y)).rgb * amount; color -= colortex3.Sample(packSampler, uv - float2(texel.x, 0)).rgb * amount; color -= colortex3.Sample(packSampler, uv - float2(0, texel.y)).rgb * amount; }\n"
			"  if (vignetteEnabled > 0.5) { float2 d = uv - 0.5; color *= 1.0 - dot(d, d) * (1.0 - luminance(color)); }\n"
			"  float dither = hashNoise(floor(uv * viewSize)); color += (dither - 0.25) / 128.0;\n"
			"  return float4(color, 1.0);\n"
			"}\n");

		auto compile = [&](const QByteArray& source, const char* target, ID3DBlob** bytecode)
		{
			ID3DBlob* diagnostics = nullptr;
			const HRESULT result = D3DCompile(source.constData(), (SIZE_T)source.size(), "Shaderpack final pass", nullptr, nullptr,
				"main", target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, bytecode, &diagnostics);
			if (FAILED(result))
			{
				error = diagnostics ? QString::fromLocal8Bit((const char*)diagnostics->GetBufferPointer(), (int)diagnostics->GetBufferSize()) : "D3D shader compilation failed";
				if (diagnostics) diagnostics->Release();
				return false;
			}
			if (diagnostics) diagnostics->Release();
			return true;
		};

		ID3DBlob* vsBytecode = nullptr;
		ID3DBlob* psBytecode = nullptr;
		if (!compile(vertexSource, "vs_4_0", &vsBytecode) || !compile(pixelSource, "ps_4_0", &psBytecode))
		{
			if (vsBytecode) vsBytecode->Release();
			if (psBytecode) psBytecode->Release();
			return false;
		}

		HRESULT result = D3DDevice->CreateVertexShader(vsBytecode->GetBufferPointer(), vsBytecode->GetBufferSize(), nullptr, &d3dVertexShader);
		vsBytecode->Release();
		if (FAILED(result))
		{
			psBytecode->Release();
			error = "Could not create the shaderpack D3D vertex shader";
			return false;
		}
		result = D3DDevice->CreatePixelShader(psBytecode->GetBufferPointer(), psBytecode->GetBufferSize(), nullptr, &d3dPixelShader);
		psBytecode->Release();
		if (FAILED(result))
		{
			error = "Could not create the shaderpack D3D pixel shader";
			return false;
		}

		D3D11_BUFFER_DESC paramsDesc = {};
		paramsDesc.ByteWidth = 32;
		paramsDesc.Usage = D3D11_USAGE_DEFAULT;
		paramsDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		result = D3DDevice->CreateBuffer(&paramsDesc, nullptr, &d3dParams);
		if (FAILED(result))
		{
			error = "Could not create shaderpack D3D parameters";
			return false;
		}

		D3D11_SAMPLER_DESC samplerDesc = {};
		samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
		samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
		samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
		samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
		samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
		result = D3DDevice->CreateSamplerState(&samplerDesc, &d3dSampler);
		if (FAILED(result))
		{
			error = "Could not create shaderpack D3D sampler";
			return false;
		}
		return true;
	}
#endif

	IntType ShaderPackAdapter::Apply(const QString& archivePath, const QString& profile, const QString& customSettings, IntType sourceSurface)
	{
		if (!IS_OPENGL
	#if OS_WINDOWS
			&& !IS_D3D11
	#endif
		)
		{
			WARNING("Shaderpack final effects require OpenGL or Direct3D 11");
			return -1;
		}

		const QString absolutePath = QFileInfo(archivePath).absoluteFilePath();
		if (absolutePath != this->archivePath || (!profile.isEmpty() && profile != selectedProfile) || customSettings != this->customSettings)
		{
			if (!Load(absolutePath, profile, customSettings) || !CompileFinal())
			{
				WARNING("Shaderpack load failed: " + error);
				return -1;
			}
		}
		else if (!packLoaded || (finalCompileAttempted &&
			((IS_OPENGL && !finalProgram)
		#if OS_WINDOWS
			|| (IS_D3D11 && (!d3dVertexShader || !d3dPixelShader || !d3dParams || !d3dSampler))
		#endif
			)))
			return -1;
		else if ((IS_OPENGL && !finalProgram
		#if OS_WINDOWS
			|| (IS_D3D11 && !d3dPixelShader)
		#endif
			) && !CompileFinal())
		{
			WARNING("Shaderpack compile failed: " + error);
			return -1;
		}

		Surface* source = FindSurface(sourceSurface);
		if (!source || !source->frameBuffer || !source->size.isValid())
			return -1;
		if (!applyLogged)
		{
			Printer::Line("Shaderpack final pass is active on " + (IS_D3D11 ? QString("Direct3D 11") : QString("OpenGL")) +
				"; profile=" + selectedProfile + ", sharpening=" + NumStr(imageSharpening) +
				", chromatic aberration=" + NumStr(chromaAberration) + ", vignette=" + (vignette ? "on" : "off") +
				", frame=" + NumStr(source->size.width()) + "x" + NumStr(source->size.height()));
			applyLogged = true;
		}
		if (!finalSurface)
			finalSurface = new Surface({}, surface_rgba8unorm, false);
		finalSurface->Resize(source->size);

		GFX->SubmitBatch();
		Shader* appShader = GFX->shader;
		Surface* appSurface = GFX->surface;
		appShader->EndUse();
		appSurface->EndUse();
		if (!finalSurface->BeginUse())
		{
			appSurface->BeginUse();
			appShader->BeginUse();
			return -1;
		}

#if OS_WINDOWS
		if (IS_D3D11)
		{
			const BoolType oldBlend = GFX->blend;
			const BoolType oldDepthTest = GFX->depthTest;
			const BoolType oldDepthMask = GFX->depthMask;
			const BoolType oldCulling = GFX->culling;
			const IntType oldColorWriteMask = GFX->colorWriteMask;
			GFX->ClipSuspend();
			GFX->SetBlending(false);
			GFX->SetDepthTest(false);
			GFX->SetDepthWrite(false);
			GFX->SetCulling(false);
			GFX->SetColorWrite(true, true, true, true);

			struct PackParams { float viewWidth, viewHeight, chromaAberration, imageSharpening, vignetteEnabled, pad[3]; };
			const PackParams params = {
				(float)source->size.width(), (float)source->size.height(),
				(float)chromaAberration, (float)imageSharpening, vignette ? 1.0f : 0.0f, { 0, 0, 0 }
			};
			D3DContext->UpdateSubresource(d3dParams, 0, nullptr, &params, 0, 0);
			D3DContext->IASetInputLayout(nullptr);
			D3DContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
			D3DContext->VSSetShader(d3dVertexShader, nullptr, 0);
			D3DContext->PSSetShader(d3dPixelShader, nullptr, 0);
			D3DContext->GSSetShader(nullptr, nullptr, 0);
			D3DContext->VSSetConstantBuffers(0, 1, &d3dParams);
			D3DContext->PSSetConstantBuffers(0, 1, &d3dParams);
			D3DContext->PSSetSamplers(0, 1, &d3dSampler);
			D3DContext->PSSetShaderResources(0, 1, &source->frameBuffer->d3dSRV);
			D3DContext->Draw(3, 0);

			ID3D11ShaderResourceView* nullView = nullptr;
			ID3D11Buffer* nullBuffer = nullptr;
			D3DContext->PSSetShaderResources(0, 1, &nullView);
			D3DContext->VSSetConstantBuffers(0, 1, &nullBuffer);
			D3DContext->PSSetConstantBuffers(0, 1, &nullBuffer);
			GFX->SetBlending(oldBlend);
			GFX->SetDepthTest(oldDepthTest);
			GFX->SetDepthWrite(oldDepthMask);
			GFX->SetCulling(oldCulling);
			GFX->SetColorWrite((oldColorWriteMask & 1) != 0, (oldColorWriteMask & 2) != 0,
				(oldColorWriteMask & 4) != 0, (oldColorWriteMask & 8) != 0);
			GFX->ClipResume();
			finalSurface->EndUse();
			appSurface->BeginUse();
			appShader->BeginUse();
			return finalSurface->id;
		}
#endif

		GLboolean blendEnabled = false, depthEnabled = false, scissorEnabled = false, cullEnabled = false;
		GLboolean colorMask[4] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
		GFX->glGetBooleanv(GL_BLEND, &blendEnabled);
		GFX->glGetBooleanv(GL_DEPTH_TEST, &depthEnabled);
		GFX->glGetBooleanv(GL_SCISSOR_TEST, &scissorEnabled);
		GFX->glGetBooleanv(GL_CULL_FACE, &cullEnabled);
		GFX->glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
		GFX->glDisable(GL_BLEND);
		GFX->glDisable(GL_DEPTH_TEST);
		GFX->glDisable(GL_SCISSOR_TEST);
		GFX->glDisable(GL_CULL_FACE);
		GFX->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		finalProgram->bind();
		finalProgram->setUniformValue("colortex3", 0);
		finalProgram->setUniformValue("noisetex", 1);
		finalProgram->setUniformValue("viewWidth", (float)source->size.width());
		finalProgram->setUniformValue("viewHeight", (float)source->size.height());
		finalProgram->setUniformValue("view", QVector2D((float)source->size.width(), (float)source->size.height()));
		finalProgram->setUniformValue("aspectRatio", (float)source->size.width() / std::max(1, source->size.height()));
		finalProgram->setUniformValue("frameTimeCounter", runtimeTimer.isValid() ? runtimeTimer.elapsed() / 1000.0f : 0.0f);
		finalProgram->setUniformValue("frameCounter", renderFrameCounter++);
		finalProgram->setUniformValue("isEyeInWater", 0);
		GFX->glActiveTexture(GL_TEXTURE0);
		GFX->glBindTexture(GL_TEXTURE_2D, source->frameBuffer->glColorTexId);
		GFX->glActiveTexture(GL_TEXTURE1);
		GFX->glBindTexture(GL_TEXTURE_2D, noiseTex);
		GFX->glBindVertexArray(finalVao);
		GFX->glDrawArrays(GL_TRIANGLES, 0, 3);
		GFX->glBindVertexArray(0);
		GFX->glActiveTexture(GL_TEXTURE1);
		GFX->glBindTexture(GL_TEXTURE_2D, 0);
		GFX->glActiveTexture(GL_TEXTURE0);
		GFX->glBindTexture(GL_TEXTURE_2D, 0);
		finalProgram->release();
		if (blendEnabled) GFX->glEnable(GL_BLEND);
		if (depthEnabled) GFX->glEnable(GL_DEPTH_TEST);
		if (scissorEnabled) GFX->glEnable(GL_SCISSOR_TEST);
		if (cullEnabled) GFX->glEnable(GL_CULL_FACE);
		GFX->glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
		finalSurface->EndUse();

		appSurface->BeginUse();
		appShader->BeginUse();
		return finalSurface->id;
	}

	QString ShaderPackAdapter::Source(const QString& pass, const QString& stage) const
	{
		if (shaderRoot.isEmpty() || !QStringList{ "fsh", "vsh", "gsh", "csh", "tcs", "tes", "glsl" }.contains(stage.toLower()))
			return {};
		const QString entryName = worldRoot + pass + "." + stage;
		const QString source = ReadEntry(entryName);
		if (source.isEmpty())
			return {};
		return ExpandIncludes(source, { entryName }, 0);
	}
}
