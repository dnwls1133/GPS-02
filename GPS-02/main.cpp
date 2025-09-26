#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <gl/glew.h>
#include <gl/freeglut.h>
#include <gl/freeglut_ext.h>

void make_vertexShaders();
void make_fragmentShaders();
GLuint make_shaderProgram();
GLvoid drawScene();
GLvoid Reshape(int w, int h);
//--- 필요한 변수 선언
GLint width, height;
GLuint shaderProgramID;
GLuint vertexShader;
GLuint fragmentShader;
GLuint vaoID; // VAO 추가


char* filetobuf(const char* file)
{
    FILE* fptr;
    long length;
    char* buf;
    fptr = fopen(file, "rb");
    if (!fptr)
        return NULL;
    fseek(fptr, 0, SEEK_END);
    length = ftell(fptr);
    buf = new char[length + 1];
    fseek(fptr, 0, SEEK_SET);
    fread(buf, length, 1, fptr);
    fclose(fptr);
    buf[length] = 0;
    return buf;
}

//--- 메인 함수
int main(int argc, char** argv)
{
    width = 500;
    height = 500;
    //--- 윈도우생성하기
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(100, 100);
    glutInitWindowSize(width, height);
    glutCreateWindow("Example1");
    //--- GLEW 초기화하기
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "GLEW 초기화 실패: " << glewGetErrorString(err) << std::endl;
        return -1;
    }
    //--- 세이더읽어와서세이더프로그램만들기: 사용자정의함수호출
    make_vertexShaders();
    //--- 버텍스세이더만들기
    make_fragmentShaders();
    //--- 프래그먼트세이더만들기
    shaderProgramID = make_shaderProgram();
    // VAO 생성 및 바인딩
    glGenVertexArrays(1, &vaoID);
    glBindVertexArray(vaoID);
    glutDisplayFunc(drawScene);
    glutReshapeFunc(Reshape);
    glutMainLoop();
    return 0;
}

void make_vertexShaders()
{
    char* vertexSource = filetobuf("vertex.glsl");
    if (!vertexSource) {
        std::cerr << "vertex.glsl 파일을 읽을 수 없습니다." << std::endl;
        exit(-1);
    }
    //--- 버텍스세이더읽어저장하고컴파일하기
    //--- filetobuf: 사용자정의 함수로 텍스트를읽어서문자열에저장하는함수
    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexSource, NULL);
    glCompileShader(vertexShader);
    delete[] vertexSource;
    GLint result;
    GLchar errorLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &result);
    if (!result)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, errorLog);
        std::cerr << "ERROR: vertex shader 컴파일 실패\n" << errorLog << std::endl;
        exit(-1);
    }
}

void make_fragmentShaders()
{
    char* fragmentSource = filetobuf("fragment.glsl");
    if (!fragmentSource) {
        std::cerr << "fragment.glsl 파일을 읽을 수 없습니다." << std::endl;
        exit(-1);
    }
    //--- 프래그먼트세이더읽어저장하고컴파일하기
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
    glCompileShader(fragmentShader);
    delete[] fragmentSource;
    GLint result;
    GLchar errorLog[512];
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &result);
    if (!result)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, errorLog);
        std::cerr << "ERROR: frag_shader 컴파일 실패\n" << errorLog << std::endl;
        exit(-1);
    }
}


GLuint make_shaderProgram()
{
    GLint result;
    GLchar errorLog[512];
    GLuint shaderID = glCreateProgram();
    glAttachShader(shaderID, vertexShader);
    glAttachShader(shaderID, fragmentShader);
    glLinkProgram(shaderID);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    glGetProgramiv(shaderID, GL_LINK_STATUS, &result);
    if (!result) {
        glGetProgramInfoLog(shaderID, 512, NULL, errorLog);
        std::cerr << "ERROR: shader program 연결 실패\n" << errorLog << std::endl;
        return 0;
    }
    glUseProgram(shaderID);
    return shaderID;
}

GLvoid drawScene()
{
    //--- 콜백 함수: 그리기콜백함수
    GLfloat rColor = 0.0f, gColor = 0.0f, bColor = 1.0f;
    glClearColor(rColor, gColor, bColor, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(shaderProgramID);
    glBindVertexArray(vaoID);
    glPointSize(5.0f);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glutSwapBuffers();
}
//--- 다시그리기콜백함수
GLvoid Reshape(int w, int h)
{
    glViewport(0, 0, w, h);
}
