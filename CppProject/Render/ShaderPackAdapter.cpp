#include "ShaderPackAdapter.hpp"
#include "AppHandler.hpp"
#include "Asset/Shader.hpp"
#include "Asset/Surface.hpp"
#include "Render/GraphicsApiHandler.hpp"

#define ZIP_STATIC
#include <zip.h>
#include <random>

namespace CppProject
{
	QString ShaderPackAdapter::ResolveEntry(const QString& name) const
	{
		QString path = QDir::cleanPath(name);
		while (path.startsWith("../"))
			path.remove(0, 3);
		return path;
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
		const QRegularExpression includeExpression("^\\s*#include\\s+\"/([^\"]+)\"\\s*$");
		for (const QString& line : source.split('\n'))
		{
			const auto match = includeExpression.match(line);
			if (!match.hasMatch())
			{
				result += line;
				result += QLatin1Char('\n');
				continue;
			}

			const QString relativePath = ResolveEntry(match.captured(1));
			const QString entryName = shaderRoot + '/' + relativePath;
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
		this->archivePath = QFileInfo(archivePath).absoluteFilePath();
		shaderRoot.clear();
		worldRoot.clear();
		passes.clear();
		profiles.clear();
		entries.clear();
		profileOptions.clear();
		error.clear();

		int zipError = 0;
		const QByteArray archiveName = QFile::encodeName(this->archivePath);
		struct zip* archive = zip_open(archiveName.constData(), ZIP_RDONLY, &zipError);
		if (!archive)
		{
			error = "Could not open shaderpack ZIP";
			return false;
		}

		const zip_int64_t entryCount = zip_get_num_entries(archive, 0);
		QStringList roots;
		qsizetype totalBytes = 0;
		for (zip_int64_t i = 0; i < entryCount; i++)
		{
			const char* rawName = zip_get_name(archive, i, 0);
			if (!rawName)
				continue;
			const QString name = QString::fromUtf8(rawName);
			const qsizetype marker = name.indexOf("shaders/");
			if (marker >= 0 && !roots.contains(name.left(marker + 7)))
				roots.append(name.left(marker + 7));

			const QString lowerName = name.toLower();
			if (!lowerName.endsWith(".fsh") && !lowerName.endsWith(".vsh") &&
				!lowerName.endsWith(".glsl") && !lowerName.endsWith(".properties"))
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
			{
				totalBytes += bytes.size();
				entries.insert(name, QString::fromUtf8(bytes));
			}
		}
		zip_close(archive);

		for (const QString& root : roots)
		{
			const QString candidate = root + world + "/final.fsh";
			if (!ReadEntry(candidate).isEmpty())
			{
				shaderRoot = root;
				worldRoot = root + world + "/";
				break;
			}
		}
		if (shaderRoot.isEmpty())
		{
			error = "No Iris/OptiFine shader world with final.fsh was found";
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

		int passCount = 0;
		for (const QString& family : { QString("deferred"), QString("composite") })
		{
			for (int i = 0; i <= 99; i++)
			{
				const QString name = i == 0 ? family : family + QString::number(i);
				if (!ReadEntry(worldRoot + name + ".fsh").isEmpty())
				{
					passes.append(name);
					passCount++;
				}
			}
		}
		passes.append("final");
		if (!passCount)
			error = "Shaderpack contains final pass but no composite passes";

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
		if (!IS_OPENGL)
		{
			error = "Shaderpack adapter currently requires OpenGL";
			return false;
		}
		const QString finalSource = Source("final", "fsh");
		const qsizetype functionsStart = finalSource.lastIndexOf("//Common Functions//");
		const qsizetype includesStart = finalSource.lastIndexOf("//Includes//");
		const qsizetype programStart = finalSource.lastIndexOf("//Program//");
		const qsizetype mainStart = finalSource.indexOf("void main()", programStart);
		const qsizetype bodyStart = finalSource.indexOf('{', mainStart);
		if (finalSource.isEmpty() || functionsStart < 0 || includesStart <= functionsStart || programStart < 0 || mainStart < 0 || bodyStart < 0)
		{
			error = "Could not find the shaderpack final pass body";
			return false;
		}

		int braces = 1;
		qsizetype bodyEnd = bodyStart + 1;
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

		QString fragmentSource = QStringLiteral(
			"#version 330 core\n"
			"#define texture2D texture\n"
			"#define texture2DLod textureLod\n"
			"#define FRAGMENT_SHADER\n#define OVERWORLD\n#define FINAL\n") + defines +
			"noperspective in vec2 texCoord;\n"
			"layout(location=0) out vec4 packColor;\n"
			"uniform sampler2D colortex3;\n"
			"uniform sampler2D noisetex;\n"
			"uniform float viewWidth;\nuniform float viewHeight;\nuniform float frameTimeCounter;\n"
			"uniform int isEyeInWater;\n"
			"vec2 view = vec2(viewWidth, viewHeight);\n"
			"float GetLuminance(vec3 color) { return dot(color, vec3(0.299, 0.587, 0.114)); }\n" +
			finalSource.mid(functionsStart + QString("//Common Functions//").size(), includesStart - (functionsStart + QString("//Common Functions//").size())) +
			"\nvoid main() {\n" + finalSource.mid(bodyStart + 1, bodyEnd - bodyStart - 2).replace("gl_FragData[0]", "packColor") + "\n}\n";

		const QString vertexSource = QStringLiteral(
			"#version 330 core\n"
			"noperspective out vec2 texCoord;\n"
			"void main() {\n"
			"  vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);\n"
			"  texCoord = p;\n"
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

	IntType ShaderPackAdapter::Apply(const QString& archivePath, const QString& profile, const QString& customSettings, IntType sourceSurface)
	{
		if (!IS_OPENGL)
		{
			static bool warnedApi = false;
			if (!warnedApi)
			{
				WARNING("Shaderpack final effects require OpenGL; restart with --gfx OpenGL");
				warnedApi = true;
			}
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
		else if (!packLoaded || (finalCompileAttempted && !finalProgram))
			return -1;
		else if (!finalProgram && !CompileFinal())
		{
			WARNING("Shaderpack compile failed: " + error);
			return -1;
		}

		Surface* source = FindSurface(sourceSurface);
		if (!source || !source->frameBuffer || !source->size.isValid())
			return -1;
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
		finalProgram->setUniformValue("frameTimeCounter", 0.0f);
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
		if (shaderRoot.isEmpty() || (stage != "fsh" && stage != "vsh"))
			return {};
		const QString entryName = worldRoot + pass + "." + stage;
		const QString source = ReadEntry(entryName);
		if (source.isEmpty())
			return {};
		return ExpandIncludes(source, { entryName }, 0);
	}
}
