#pragma once
#include <cmath>
//该.h文件旨在完成一些二维向量和一些工作函数以及运算符重载
struct Vector2 {
	float x = 0.0f;
	float y = 0.0f;
	Vector2() = default;
	Vector2(float X, float Y) : x(X), y(Y){}

	Vector2 operator+(const Vector2& o) const { return{ x + o.x, y + o.y }; }
	Vector2 operator-(const Vector2& o) const { return{x - o.x, y - o.y };}
	Vector2 operator* (float s) const {return { x * s, y * s };}
	Vector2 operator/ (float s) const { return { x / s, y / s }; }
	Vector2& operator+=(const Vector2& o) { 
	x += o.x;y += o.y;
	return *this;
	}
	Vector2& operator-=(const Vector2& o) {
		x -= o.x; y -= o.y;
		return *this;
	}
	Vector2& operator*=(float s) {
		x *= s; y *= s;
		return *this;
	}
	bool operator==(const Vector2& o) {return { x == o.x && y == o.y };}
	bool operator!=(const Vector2& o) { return !(*this == o); }

	float length() const { return std::sqrt( x * x + y * y ); }			//算长度
	float lengthSqr() const { return x * x + y * y; }					//算长度的平方
	Vector2 Normalize() const {
		float len = length();
		if (len == 0) return{ 0, 0 };
		return{ x / len, y / len };
	}																	//单位向量
	float Dot(const Vector2& o) const { return x * o.x + y * o.y; }		//点乘积
	float Cross(const Vector2& o) const { return x * o.y - y * o.x; }   //叉乘积
	static float Distance(const Vector2& a, const Vector2& b) {
		return(a - b).length();
	}																	//距离

	static Vector2 Zero() { return { 0, 0 }; }
	static Vector2 One() { return { 1, 1 }; }
	static Vector2 Up() { return { 0, -1 }; }
	static Vector2 Down() { return { 0, 1 }; }
	static Vector2 Left() { return { -1, 0 }; }
	static Vector2 Right() { return { 1, 0 }; }							//各种单位向量
};