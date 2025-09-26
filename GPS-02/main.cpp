#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <vector>
#include <gl/glew.h>
#include <gl/freeglut.h>
#include <gl/freeglut_ext.h>
#include "shapeinfo.h"

using namespace std;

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


ShapeInfo shape[10]; // 최대 10개의 도형 정보 저장
int shapeCount = 0; // 현재 저장된 도형 개수
ShapeType currentShapeType = POINT1; // 현재 선택된 도형 타입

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
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(shaderProgramID);
    // 사용할 VAO 불러오기
    glBindVertexArray(vao);

    // 각 도형을 순서대로 그리기

	int vertexOffset = 0; // 버텍스 오프셋 초기화
    for (int i = 0; i < shapeCount; ++i)
    {
        switch (shape[i].type)
        {
        case ShapeType::POINT1:
			glPointSize(shape[i].size);
            glDrawArrays(GL_POINTS, vertexOffset, shape[i].vertices.size());
			break;
        case ShapeType::LINE:
            glLineWidth(shape[i].size);
			glDrawArrays(GL_LINES, vertexOffset, shape[i].vertices.size());
			break;
		case ShapeType::TRIANGLE:
			glDrawArrays(GL_TRIANGLES, vertexOffset, shape[i].vertices.size());
			break;
		case ShapeType::RECTANGLE:
			glDrawArrays(GL_TRIANGLES, vertexOffset, shape[i].vertices.size());
			break;
        }
        vertexOffset += shape[i].vertices.size();
    }

  //  if (points.size() >= 9) {
		//int triangleCount = points.size() / 9; // 삼각형 개수 계산
  //      for(int i = 0; i < triangleCount; i++) {
  //          glDrawArrays(GL_TRIANGLES, i * 3, 3); // 각 삼각형을 그리기
		//}
  //  }
  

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
	
	vector<GLfloat> allVertices;
    vector<GLfloat> allColors;

    for (int i = 0; i < shapeCount; ++i) {
        for (const auto& vertex : shape[i].vertices) {
            allVertices.push_back(vertex.x);
			allVertices.push_back(vertex.y);
            allVertices.push_back(vertex.z);

            // 선택된 도형은 노란색으로 강조
            if (shape[i].selected) {
                allColors.push_back(1.0f); // R
                allColors.push_back(1.0f); // G
                allColors.push_back(0.5f); // B (노란색)
            }
            else {
                allColors.push_back(vertex.r);
                allColors.push_back(vertex.g);
                allColors.push_back(vertex.b);
            }

        }
    }
    
    if (allVertices.empty()) return; // 점 데이터가 없으면 종료

	glBindVertexArray(vao); // VAO 바인딩

    // 첫번째 VBO에 버텍스 좌표 데이터 넣기
	glBindBuffer(GL_ARRAY_BUFFER, vbo[0]);
	glBufferData(GL_ARRAY_BUFFER, allVertices.size() * sizeof(GLfloat), allVertices.data(), GL_DYNAMIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (GLvoid*)0);
    glEnableVertexAttribArray(0);
	// 두번째 VBO에 버텍스 색상 데이터 넣기
	glBindBuffer(GL_ARRAY_BUFFER, vbo[1]);
	glBufferData(GL_ARRAY_BUFFER, allColors.size() * sizeof(GLfloat), allColors.data(), GL_DYNAMIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (GLvoid*)0);
	glEnableVertexAttribArray(1);
}

GLvoid Keyboard(unsigned char key, int x, int y)
{
    switch (key) {
    case 'p':
    {
		currentShapeType = ShapeType::POINT1;
    }
    break;
    case 'l':
    {
		currentShapeType = ShapeType::LINE;
    }
    break;
    case 't':
    {
        currentShapeType = ShapeType::TRIANGLE;
    }
    break;
    case 'r':
    {
        currentShapeType = ShapeType::RECTANGLE;
	}
	break;
    case 'w':
        {
        for (int i = 0; i < shapeCount; ++i)
        {
            if (shape[i].selected)
            {
                for (int f = 0; f < shape[i].vertices.size(); f++)
                {
                    shape[i].vertices[f].y += 0.05f; // 선택된 도형 위로 이동
                }
               
            }
        }
	}
	break;
    case 's':
    {
        for (int i = 0; i < shapeCount; ++i)
        {
            if (shape[i].selected)
            {
                for (int f = 0; f < shape[i].vertices.size(); f++)
                {
                    shape[i].vertices[f].y -= 0.05f; // 선택된 도형 아래로 이동
                }

            }
        }
    }
    break;
    case 'a':
    {
        for (int i = 0; i < shapeCount; ++i)
        {
            if (shape[i].selected)
            {
                for (int f = 0; f < shape[i].vertices.size(); f++)
                {
                    shape[i].vertices[f].x -= 0.05f; // 선택된 도형 왼쪽으로 이동
                }
            }
        }
	}
    break;
    case 'd':
    {
        for (int i = 0; i < shapeCount; ++i)
        {
            if (shape[i].selected)
            {
                for (int f = 0; f < shape[i].vertices.size(); f++)
                {
                    shape[i].vertices[f].x += 0.05f; // 선택된 도형 오른쪽으로 이동
                }
            }
        }
	}
    break;
    case 'i':
    {
        for (int i = 0; i < shapeCount; ++i)
        {
            if (shape[i].selected)
            {
                for (int f = 0; f < shape[i].vertices.size(); f++)
                {
                    shape[i].vertices[f].x -= 0.05f; // 선택된 도형 오른쪽으로 이동
					shape[i].vertices[f].y += 0.05f; // 선택된 도형 위로 이동
                }
            }
		}
    }
    break;

    case 'j':
    {
        for (int i = 0; i < shapeCount; ++i)
        {
            if (shape[i].selected)
            {
                for (int f = 0; f < shape[i].vertices.size(); f++)
                {
                    shape[i].vertices[f].x += 0.05f;
                    shape[i].vertices[f].y += 0.05f;
                }
            }
        }
	}
    break;

    case 'k':
    {
        for (int i = 0; i < shapeCount; ++i)
        {
            if (shape[i].selected)
            {
                for (int f = 0; f < shape[i].vertices.size(); f++)
                {
                    shape[i].vertices[f].x -= 0.05f;
                    shape[i].vertices[f].y -= 0.05f;
                }
            }
        }
	}
    break;
    case ';':
    {
        for(int i = 0; i < shapeCount; ++i)
        {
            if (shape[i].selected)
            {
                for (int f = 0; f < shape[i].vertices.size(); f++)
                {
                    shape[i].vertices[f].x += 0.05f;
                    shape[i].vertices[f].y -= 0.05f;
                }
            }
		}
    }
    break;

    case 27: // ESC키
        glutLeaveMainLoop(); // 메인루프 탈출
        break;
    }
    // 버퍼 업데이트
    UpdateBuffer();

    // 화면 다시 그리기
    glutPostRedisplay();
}

GLvoid Mouse(int button, int state, int x, int y)
{
	float ox, oy;
	WNDW_CRDN_TO_OPNG_CRDN(x, y, ox, oy);
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        std::cout << "마우스 좌표: (" << ox << ", " << oy << ")" << std::endl;

        for (int i = 0; i < shapeCount; ++i)
        {
			shape[i].selected = false;
			shape[i].size = 5.0f; // 선택된 도형 크기 증가
        }

        for (int i = 0; i < shapeCount; ++i)
        {
            switch (shape[i].type)
            {
            case ShapeType::POINT1:
            {
                float px = shape[i].vertices[0].x;
                float py = shape[i].vertices[0].y;
                float threshold = 0.05f; // 선택 임계값
                if (abs(ox - px) < threshold && abs(oy - py) < threshold) {
                    shape[i].selected = true;
					shape[i].size = 10.0f; // 선택된 도형 크기 증가
                }
            }
            break;
            case ShapeType::LINE:
            {
                float x1 = shape[i].vertices[0].x;
                float y1 = shape[i].vertices[0].y;
                float x2 = shape[i].vertices[1].x;
                float y2 = shape[i].vertices[1].y;

                // 선분과 점 사이의 거리 계산
                float A = ox - x1;
                float B = oy - y1;
                float C = x2 - x1;
                float D = y2 - y1;
                float dot = A * C + B * D;
                float len_sq = C * C + D * D;
                float param = (len_sq != 0) ? (dot / len_sq) : -1.0f;

                float xx, yy;
                if (param < 0) {
                    xx = x1;
                    yy = y1;
                }
                else if (param > 1) {
                    xx = x2;
                    yy = y2;
                }
                else {
                    xx = x1 + param * C;
                    yy = y1 + param * D;
                }

                float dx = ox - xx;
                float dy = oy - yy;
                float distance = sqrt(dx * dx + dy * dy);
                float threshold = 0.05f; // 선택 임계값
                if (distance < threshold) {
                    shape[i].selected = true;
					shape[i].size = 10.0f; // 선택된 도형 크기 증가
                }
            }
            break;
            case ShapeType::TRIANGLE:
            {
				float centerX = shape[i].vertices[0].x;
                float centerY = shape[i].vertices[0].y - 0.05f;
                if (ox >= centerX - 0.05f && ox <= centerX + 0.05f &&
                    oy >= centerY - 0.05f && oy <= centerY + 0.05f) {
                    shape[i].selected = true;
					shape[i].size = 10.0f; // 선택된 도형 크기 증가
                }
            }
            break;
            case ShapeType::RECTANGLE:
            {
				float CenterX = shape[i].vertices[0].x + 0.05f;
                float CenterY = shape[i].vertices[0].y - 0.05f;
                if (ox >= CenterX - 0.05f && ox <= CenterX + 0.05f &&
                    oy >= CenterY - 0.05f && oy <= CenterY + 0.05f) {
                    shape[i].selected = true;
					shape[i].size = 10.0f; // 선택된 도형 크기 증가
				}
            }
            break;
            }
        }









        if (shapeCount >= 10) {
            std::cout << "더 이상 도형을 추가할 수 없습니다." << std::endl;
            
		}
        else
        {
            shape[shapeCount].type = currentShapeType;
            shape[shapeCount].size = 5.0f; // 기본 크기 설정


            switch (currentShapeType) {
            case ShapeType::POINT1:
            {
                Vertex v = { ox, oy, 0.0f, 1.0f, 1.0f, 0.0f }; // 빨간색 점
                shape[shapeCount].vertices.push_back(v);
            }
            break;
            case ShapeType::LINE:
            {
                Vertex vStart = { ox, oy, 0.0f, 0.0f, 1.0f, 0.0f }; // 녹색 시작점
                Vertex vEnd = { ox + 0.2f , oy + 0.2f, 0.0f, 0.0f, 1.0f, 0.0f }; // 녹색 끝점
                shape[shapeCount].vertices.push_back(vStart);
                shape[shapeCount].vertices.push_back(vEnd);
            }
            break;
            case ShapeType::TRIANGLE:
            {
                GLfloat size = 0.05f; // 삼각형 크기
                Vertex v1 = { ox , oy + size, 0.0f, 1.0f, 0.0f, 0.0f }; // 빨간색
                Vertex v2 = { ox - size, oy - size, 0.0f, 1.0f, 0.0f, 0.0f }; // 빨간색
                Vertex v3 = { ox + size, oy - size, 0.0f, 1.0f, 0.0f, 0.0f }; // 빨간색
                shape[shapeCount].vertices.push_back(v1);
                shape[shapeCount].vertices.push_back(v2);
                shape[shapeCount].vertices.push_back(v3);

            }

            break;
            case ShapeType::RECTANGLE:
            {
                GLfloat size = 0.05f; // 사각형 크기
                // 삼각형 두개 로 사각형 구성
                Vertex v1 = { ox - size, oy + size, 0.0f, 0.0f, 0.0f, 1.0f }; // 파란색
                Vertex v2 = { ox + size, oy + size, 0.0f, 0.0f, 0.0f, 1.0f }; // 파란색
                Vertex v3 = { ox + size, oy - size, 0.0f, 0.0f, 0.0f, 1.0f }; // 파란색


                Vertex v4 = { ox - size, oy - size, 0.0f, 0.0f, 0.0f, 1.0f }; // 파란색
                Vertex v5 = { ox - size, oy + size, 0.0f, 0.0f, 0.0f, 1.0f }; // 파란색
                Vertex v6 = { ox + size, oy - size, 0.0f, 0.0f, 0.0f, 1.0f }; // 파란색

                shape[shapeCount].vertices.push_back(v1);
                shape[shapeCount].vertices.push_back(v2);
                shape[shapeCount].vertices.push_back(v3);
                shape[shapeCount].vertices.push_back(v4);
                shape[shapeCount].vertices.push_back(v5);
                shape[shapeCount].vertices.push_back(v6);
            }
            break;
            }
            shapeCount++;
        }
		
        // 버퍼 업데이트
        UpdateBuffer();

        // 화면 다시 그리기
        glutPostRedisplay();

    }
}