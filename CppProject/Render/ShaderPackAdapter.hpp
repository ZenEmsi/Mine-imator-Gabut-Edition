#pragma once
#include "Common.hpp"
#include <QOpenGLShaderProgram>
#include <QElapsedTimer>
#include <QVector2D>
#if OS_WINDOWS
#include <d3d11.h>
#endif

namespace CppProject { struct Surface; }

namespace CppProject
{
	// Reads Iris/OptiFine style shaderpack sources and resolves their GLSL includes.
	// Rendering and Minecraft uniform emulation are handled by the render adapter.
	struct ShaderPackAdapter
	{
		BoolType Load(const QString& archivePath, const QString& profile = "", const QString& customSettings = "", const QString& world = "world0");
		BoolType CompileFinal();
#if OS_WINDOWS
		BoolType CompileFinalD3D11();
#endif
		QString Source(const QString& pass, const QString& stage) const;
		QStringList Profiles() const { return profiles; }
		QStringList Programs() const { return passes; }
		QString ProfileOption(const QString& name) const { return profileOptions.value(name); }
		IntType Apply(const QString& archivePath, const QString& profile, const QString& customSettings, IntType sourceSurface);
		QString Error() const { return error; }
		QString ArchivePath() const { return archivePath; }
		BoolType IsLoaded() const { return packLoaded; }
		QStringList Passes() const { return passes; }

	private:
		QString ReadEntry(const QString& name) const;
		QString ExpandIncludes(const QString& source, QStringList stack, int depth) const;
		QString ResolveEntry(const QString& name) const;
		QString FindShaderRoot(const QStringList& names) const;

		QString archivePath, shaderRoot, worldRoot, error, selectedProfile, customSettings;
		QStringList passes, profiles;
		QHash<QString, QStringList> programStages;
		QHash<QString, QString> entries;
		QHash<QString, QString> profileOptions;
		QOpenGLShaderProgram* finalProgram = nullptr;
		Surface* finalSurface = nullptr;
		GLuint finalVao = 0, noiseTex = 0;
	#if OS_WINDOWS
		ID3D11VertexShader* d3dVertexShader = nullptr;
		ID3D11PixelShader* d3dPixelShader = nullptr;
		ID3D11Buffer* d3dParams = nullptr;
		ID3D11SamplerState* d3dSampler = nullptr;
	#endif
		int chromaAberration = 0, imageSharpening = 0;
		QElapsedTimer runtimeTimer;
		int renderFrameCounter = 0;
		bool vignette = false, packLoaded = false, finalCompileAttempted = false, applyLogged = false;

	};
}
