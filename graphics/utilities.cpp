#include "utilities.h"
#include <QOpenGLContext>
#include <QOpenGLVersionFunctionsFactory>
#include <QOpenGLFunctions_3_3_Core>
#include <iostream>
#include <fstream>
#include <sstream>

GLuint CreateShader(GLenum eShaderType, const std::string &strShaderFile)
{
    QOpenGLFunctions_3_3_Core *f = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_3_Core>(QOpenGLContext::currentContext());
    if (!f) {
        throw std::runtime_error("Contesto OpenGL non valido");
    }

    GLuint shader = f->glCreateShader(eShaderType);
	const char *strFileData = strShaderFile.c_str();
    f->glShaderSource(shader, 1, &strFileData, NULL);

    f->glCompileShader(shader);

	GLint status;
    f->glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
	if (status == GL_FALSE)
	{
		GLint infoLogLength;
        f->glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLogLength);

		GLchar *strInfoLog = new GLchar[infoLogLength + 1];
        f->glGetShaderInfoLog(shader, infoLogLength, NULL, strInfoLog);

		const char *strShaderType = NULL;
		switch(eShaderType)
		{
			case GL_VERTEX_SHADER: strShaderType = "vertex"; break;
			case GL_GEOMETRY_SHADER: strShaderType = "geometry"; break;
			case GL_FRAGMENT_SHADER: strShaderType = "fragment"; break;
		}

		std::cerr<<"Compile failure in " << strShaderType << " shader:\n" << strInfoLog << std::endl;
		delete[] strInfoLog;
		throw ShaderCreationException();
	}

	return shader;
}

GLuint CreateProgram(const std::vector<GLuint> &shaderList){

    QOpenGLFunctions_3_3_Core *f = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_3_Core>(QOpenGLContext::currentContext());

    GLuint program = f->glCreateProgram();

	for(size_t iLoop = 0; iLoop < shaderList.size(); iLoop++)
        f->glAttachShader(program, shaderList[iLoop]);

    f->glLinkProgram(program);

	GLint status;
    f->glGetProgramiv (program, GL_LINK_STATUS, &status);
	if (status == GL_FALSE)
	{
		GLint infoLogLength;
        f->glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infoLogLength);

		GLchar *strInfoLog = new GLchar[infoLogLength + 1];
        f->glGetProgramInfoLog(program, infoLogLength, NULL, strInfoLog);
		std::cerr<<"Linker failure: " << strInfoLog << std::endl;
		delete[] strInfoLog;
	}

	for(size_t iLoop = 0; iLoop < shaderList.size(); iLoop++)
        f->glDetachShader(program, shaderList[iLoop]);

	if (status == GL_FALSE)
		throw ProgramCreationException();

	return program;
}

GLuint LoadShader(GLenum eShaderType, const std::string &FileName){
	std::ifstream shaderFile(FileName.c_str());
	if (!shaderFile) {
		std::cerr<<"File not found: "<<FileName<<std::endl;
		throw FileNotFoundException();
	}
	std::stringstream shaderData;
	shaderData << shaderFile.rdbuf();
	shaderFile.close();

	return CreateShader(eShaderType,shaderData.str());
}

