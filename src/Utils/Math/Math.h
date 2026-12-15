#pragma once

#ifndef MATHCPP_H
#define MATHCPP_H

#include "FeatherTypes.h"
#include <string>



class Vec3
{
public:
	Vec3();
	Vec3(Vector3 v);
	Vec3(float x, float y, float z);
	~Vec3();
public:
	float X;
	float Y;
	float Z;

	float Length();//长度
	Vec3 Negate();//反向
	Vec3 Normalize();//单位化
	Vec3 Project(const Vec3& vec);//在该向量上的投影
	Vec3 Reject(const Vec3& vec);//矢量抑制
	Vec3 Transform(Matrix mat);//矩阵变换
	Vec3 RotateByQuaternion(Quaternion q);//按四元数旋转
	Vec3 RotateByAxisAngle(Vec3 axis, float angle);//按向量轴旋转
	Vec3 CrossProduct(Vec3 vec);//叉乘
	Vec3 Reflect(Vec3 normal);//计算法线的反射矢量
	Vec3 Invert();//取倒

	static Vec3 Zero();//0向量
	static Vec3 One();//1向量
	static std::string toString(const Vec3& v);//文本格式化
	static Vec3 Lerp(const Vec3& v1, const Vec3& v2,float amount);//线性插值
	static float Distance(const Vec3& v1, const Vec3& v2);//计算距离
	static float Angle(const Vec3& v1, const Vec3& v2);//计算角度
	static Vec3 Refract(Vec3 v, Vec3 n, float r);//计算反射 v入射向量 n 平面法向量
	Vector3 toVector3();//转到原生raylib标准向量结构
	Vector2 toVector2();//转到原生raylib标准向量结构

	//运算符重载
	Vec3 operator+(const Vec3& vec);
	Vec3 operator-(const Vec3& vec);
	Vec3 operator*(const float& v);
	Vec3 operator*(const Vec3& vec);//点乘
	Vec3 operator/(const Vec3& vec);
	Vec3 operator/(const float& v);

	Vec3 operator+=(const Vec3& vec);
	Vec3 operator-=(const Vec3& vec);
	Vec3 operator*=(const float& v);
	Vec3 operator/=(const float& v);

	Vec3 operator=(const Vec3& vec);
private:

};

class Vec2 : public Vec3
{
public:
	Vec2();
	~Vec2();
private:

};

#endif // !MATHCPP_H