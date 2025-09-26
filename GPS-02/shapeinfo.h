#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <vector>
#include <gl/glew.h>
#include <gl/freeglut.h>
#include <gl/freeglut_ext.h>
using namespace std;


// 도형 타입 열거형
enum ShapeType {
	POINT1,
	LINE,
	TRIANGLE,
	RECTANGLE
};

struct Vertex {
	GLfloat x, y, z; // 3D 좌표
	GLfloat r, g, b; // 색상

};


class ShapeInfo {
public:
	ShapeType type; // 도형 타입
	vector<Vertex> vertices; // 버텍스 데이터
	GLfloat size; // 도형 크기 (예: 점 크기, 선 굵기)
	bool selected;

public:
	ShapeInfo()
		: type(),
		  size(1.0f),
		selected(false)

	{

	}
	~ShapeInfo()
	{
	}
};