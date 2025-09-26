#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <vector>
#include <gl/glew.h>
#include <gl/freeglut.h>
#include <gl/freeglut_ext.h>

void make_vertexShaders();
void make_fragmentShaders();
GLuint make_shaderProgram();
GLvoid drawScene();
GLvoid Reshape(int w, int h);
GLvoid InitBuffer();
GLvoid Keyboard(unsigned char key, int x, int y);
GLvoid Mouse(int button, int state, int x, int y);
GLvoid UpdateBuffer(); // 동적 버퍼 업데이트 함수

//--- 필요한 변수 선언
GLint width, height;
GLuint shaderProgramID;
GLuint vertexShader;
GLuint fragmentShader;
GLuint vaoID; // VAO 추가

// 동적 점 데이터 저장
std::vector<GLfloat> points;
std::vector<GLfloat> colors;


const GLfloat triShape[3][3] = {
    {-0.5f, -0.5f, 0.0f},
    {0.5f, -0.5f, 0.0f},
    {0.0f, 0.5f, 0.0f}
}; // 삼각형의 세 버텍스 좌표
const GLfloat triColor[3][3] = {
    {1.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 1.0f}
}; // 삼각형의 세 버텍스 색상

GLuint vao, vbo[2];


void WNDW_CRDN_TO_OPNG_CRDN(int x, int y, float& ox, float& oy)
{
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);
    ox = (float)x / (float)w * 2.0f - 1.0f;
    oy = 1.0f - (float)y / (float)h * 2.0f;
}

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
    width = 800;
    height = 600;
    //--- 윈도우생성하기
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(100, 100);
    glutInitWindowSize(width, height);
    glutCreateWindow("Example1");
    //--- GLEW 초기화하기
    glewExperimental = GL_TRUE;
    glewInit();

    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "GLEW 초기화 실패: " << glewGetErrorString(err) << std::endl;
        return -1;
    }
	make_shaderProgram();
    InitBuffer();

	glutDisplayFunc(drawScene);
	glutMouseFunc(Mouse);
	glutReshapeFunc(Reshape);

    // 키보드 콜백함수 등록
	glutKeyboardFunc(Keyboard);
    glutMainLoop();
    return 0;
}

GLchar *vertexSource,*fragmentSource; // 소스코드 저장 변수



void make_vertexShaders()
{
	vertexSource = filetobuf("vertex.glsl");
	// --- 버텍스세이더읽어저장하기
	vertexShader = glCreateShader(GL_VERTEX_SHADER);
    //--- 세이더 코드를 세이더 객체에 넣기
	glShaderSource(vertexShader, 1, (const GLchar**)&vertexSource, NULL);

	// --- 세이더 컴파일하기
	glCompileShader(vertexShader);

	//--- 컴파일오류확인하기
	GLint result;
	GLchar errorLog[512];
	glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &result);    
    if(!result)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, errorLog);
        std::cerr << "ERROR: vertex_shader 컴파일 실패\n" << errorLog << std::endl;
        exit(-1);
    }
	


}

void make_fragmentShaders()
{
    fragmentSource = filetobuf("fragment.glsl");
    
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
    glCompileShader(fragmentShader);
  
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
	make_vertexShaders();
	make_fragmentShaders();
    
	shaderProgramID = glCreateProgram();

	glAttachShader(shaderProgramID, vertexShader);
	glAttachShader(shaderProgramID, fragmentShader);
	glLinkProgram(shaderProgramID);

	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	glUseProgram(shaderProgramID);
	return shaderProgramID;
}

GLvoid drawScene()
{
    //--- 콜백 함수: 그리기콜백함수
    GLfloat rColor = 0.0f, gColor = 0.0f, bColor = 1.0f;
    glClearColor(rColor, gColor, bColor, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT || GL_DEPTH_BUFFER_BIT);
    glUseProgram(shaderProgramID);
    // 사용할 VAO 불러오기
    glBindVertexArray(vao);
    if (points.size() >= 9) {
		int triangleCount = points.size() / 9; // 삼각형 개수 계산
        for(int i = 0; i < triangleCount; i++) {
            glDrawArrays(GL_TRIANGLES, i * 3, 3); // 각 삼각형을 그리기
		}
    }
  

	glutSwapBuffers(); // 더블버퍼링이므로 버퍼스왑
}


//--- 다시그리기콜백함수

GLvoid Reshape(int w, int h)
{
    glViewport(0, 0, w, h);
}




GLvoid InitBuffer()
{
	glGenVertexArrays(1, &vao); // VAO 생성
	glBindVertexArray(vao); // VAO 바인딩
	glGenBuffers(2, vbo); // VBO 2개 생성
	


}
GLvoid UpdateBuffer()
{
	if (points.empty()) return; // 점 데이터가 없으면 종료

	glBindVertexArray(vao); // VAO 바인딩

    // 첫번째 VBO에 버텍스 좌표 데이터 넣기
	glBindBuffer(GL_ARRAY_BUFFER, vbo[0]);
	glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(GLfloat), points.data(), GL_DYNAMIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (GLvoid*)0);
    glEnableVertexAttribArray(0);
	// 두번째 VBO에 버텍스 색상 데이터 넣기
	glBindBuffer(GL_ARRAY_BUFFER, vbo[1]);
	glBufferData(GL_ARRAY_BUFFER, colors.size() * sizeof(GLfloat), colors.data(), GL_DYNAMIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (GLvoid*)0);
	glEnableVertexAttribArray(1);
}

GLvoid Keyboard(unsigned char key, int x, int y)
{
    switch (key) {
    case 27: // ESC키
        glutLeaveMainLoop(); // 메인루프 탈출
        break;
    }
}

GLvoid Mouse(int button, int state, int x, int y)
{
	float ox, oy;
	WNDW_CRDN_TO_OPNG_CRDN(x, y, ox, oy);
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        std::cout << "마우스 좌표: (" << ox << ", " << oy << ")" << std::endl;

		float size = 0.05f; // 삼각형 크기


        // 삼각형의 세 점 좌표 (클릭 위치 기준)
        // 위쪽 점
        points.push_back(ox);           // x
        points.push_back(oy + size);    // y  
        points.push_back(0.0f);         // z

        // 왼쪽 아래 점
        points.push_back(ox - size);    // x
        points.push_back(oy - size);    // y
        points.push_back(0.0f);         // z

        // 오른쪽 아래 점  
        points.push_back(ox + size);    // x
        points.push_back(oy - size);    // y
        points.push_back(0.0f);         // z

        // 각 점의 색상 추가 (빨강, 초록, 파랑)
        colors.push_back(1.0f); colors.push_back(0.0f); colors.push_back(0.0f); // 빨강
        colors.push_back(0.0f); colors.push_back(1.0f); colors.push_back(0.0f); // 초록  
        colors.push_back(0.0f); colors.push_back(0.0f); colors.push_back(1.0f); // 파랑

        // 버퍼 업데이트
        UpdateBuffer();

        // 화면 다시 그리기
        glutPostRedisplay();

    }
}