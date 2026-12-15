#include "Math.h"
#include "raymath.h"

Vec3::Vec3()
{
	X = 0;
	Y = 0;
	Z = 0;
}

Vec3::Vec3(Vector3 v)
{
	X = v.x;
	Y = v.y;
	Z = v.z;
}

Vec3::Vec3(float x, float y, float z)
{
	X = x;
	Y = y;
	Z = z;
}

Vec3::~Vec3()
{
}

float Vec3::Length()
{
	return Vector3Length(this->toVector3());
}

Vec3 Vec3::Negate()
{
	return Vec3(-X,-Y,-Z);
}

Vec3 Vec3::Normalize()
{
	Vec3 result = *this;

	float length = sqrtf(this->X * this->X + this->Y * this->Y + this->Z * this->Z);
	if (length != 0.0f)
	{
		float ilength = 1.0f / length;

		result.X *= ilength;
		result.X *= ilength;
		result.X *= ilength;
	}

	return result;
}

Vec3 Vec3::Project(const Vec3& vec)
{
	float v1dv2 = (this->X * vec.X + this->Y * vec.Y + this->Z * vec.Z);
	float v2dv2 = (vec.X * vec.X + vec.Y * vec.Y + vec.Z * vec.Z);

	float mag = v1dv2 / v2dv2;

	return Vec3(vec.X * mag, vec.Y * mag,vec.Z * mag);
}

Vec3 Vec3::Reject(const Vec3& vec)
{
	float thisdvec = (this->X * vec.X + this->Y * vec.Y + this->Z * vec.Z);
	float vecdvec = (vec.X * vec.X + vec.Y * vec.Y + vec.Z * vec.Z);

	float mag = thisdvec / vecdvec;


	return Vec3(this->X - (vec.X * mag), this->Y - (vec.Y * mag), this->Z - (vec.Z * mag));
}

Vec3 Vec3::Transform(Matrix mat)
{
	float x = this->X;
	float y = this->Y;
	float z = this->Z;
	Vec3 nv;
	nv.X = mat.m0 * x + mat.m4 * y + mat.m8 * z + mat.m12;
	nv.Y = mat.m1 * x + mat.m5 * y + mat.m9 * z + mat.m13;
	nv.Z = mat.m2 * x + mat.m6 * y + mat.m10 * z + mat.m14;
	return nv;
}

Vec3 Vec3::RotateByQuaternion(Quaternion q)
{
	Vec3 result;

	result.X = this->X * (q.x * q.x + q.w * q.w - q.y * q.y - q.z * q.z) + this->Y * (2 * q.x * q.y - 2 * q.w * q.z) + this->Z * (2 * q.x * q.z + 2 * q.w * q.y);
	result.Y = this->X * (2 * q.w * q.z + 2 * q.x * q.y) + this->Y * (q.w * q.w - q.x * q.x + q.y * q.y - q.z * q.z) + this->Z * (-2 * q.w * q.x + 2 * q.y * q.z);
	result.Z = this->X * (-2 * q.w * q.y + 2 * q.x * q.z) + this->Y * (2 * q.w * q.x + 2 * q.y * q.z) + this->Z * (q.w * q.w - q.x * q.x - q.y * q.y + q.z * q.z);

	return result;
}

Vec3 Vec3::RotateByAxisAngle(Vec3 axis, float angle)
{
	// 罗德里格斯旋转公式（Rodrigues' rotation formula）
	axis = axis.Normalize();
	float VxK = (this->X * axis.X + this->Y * axis.Y + this->Z * axis.Z);
	Vec3 KXV = axis.CrossProduct(*this);
	float Vrot_x = cos(angle) * this->X + (1 - cos(angle)) * VxK * axis.X + sin(angle) * KXV.X;
	float Vrot_y = cos(angle) * this->Y + (1 - cos(angle)) * VxK * axis.Y + sin(angle) * KXV.Y;
	float Vrot_z = cos(angle) * this->Z + (1 - cos(angle)) * VxK * axis.Z + sin(angle) * KXV.Z;

	return Vec3(Vrot_x, Vrot_y, Vrot_z);
}

Vec3 Vec3::Zero()
{
	return Vec3(0.f,0.f,0.f);
}

Vec3 Vec3::One()
{
	return Vec3(1.f,1.f,1.f);
}

Vec3 Vec3::CrossProduct(Vec3 vec)
{
	return Vec3(Vector3CrossProduct(this->toVector3(), vec.toVector3()));
}

Vec3 Vec3::Reflect(Vec3 normal)
{
	Vec3 result;

	// I is the original vector
	// N is the normal of the incident plane
	// R = I - (2*N*(DotProduct[I, N]))

	float dotProduct = (this->X * normal.X + this->Y * normal.Y + this->Z * normal.Z);

	result.X = this->X - (2.0f * normal.X) * dotProduct;
	result.Y = this->Y - (2.0f * normal.Y) * dotProduct;
	result.Z = this->Z - (2.0f * normal.Z) * dotProduct;

	return result;
}

Vec3 Vec3::Invert()
{
	return Vec3(1/X,1/Y,1/Z);
}

std::string Vec3::toString(const Vec3& v)
{
	std::string rt= "(" + std::to_string(v.X) + "," 
		+ std::to_string(v.Y) + "," 
		+ std::to_string(v.Z) + ")";
	return rt;
}

Vec3 Vec3::Lerp(const Vec3& v1, const Vec3& v2, float amount)
{
	Vec3 result;

	result.X = v1.X + amount * (v2.X - v1.X);
	result.Y = v1.Y + amount * (v2.Y - v1.Y);
	result.Z = v1.Z + amount * (v2.Z - v1.Z);

	return result;
}

float Vec3::Distance(const Vec3& v1, const Vec3& v2)
{
	float result = 0.0f;

	float dx = v2.X - v1.X;
	float dy = v2.Y - v1.Y;
	float dz = v2.Z - v1.Z;
	result = dx * dx + dy * dy + dz * dz;

	return result;
}

float Vec3::Angle(const Vec3& v1, const Vec3& v2)
{
	float result = 0.0f;

	Vec3 cross = Vec3( v1.Y * v2.Z - v1.Z * v2.Y, v1.Z * v2.X - v1.X * v2.Z, v1.X * v2.Y - v1.Y * v2.X );
	float len = sqrtf(cross.X * cross.X + cross.Y * cross.Y + cross.Z * cross.Z);
	float dot = (v1.X * v2.X + v1.Y * v2.Y + v1.Z * v2.Z);
	result = atan2f(len, dot);

	return result;
}

Vec3 Vec3::Refract(Vec3 v, Vec3 n, float r)
{
	Vec3 result;

	float dot = v.X * n.X + v.Y * n.Y + v.Z * n.Z;
	float d = 1.0f - r * r * (1.0f - dot * dot);

	if (d >= 0.0f)
	{
		d = sqrtf(d);
		v.X = r * v.X - (r * dot + d) * n.X;
		v.Y = r * v.Y - (r * dot + d) * n.Y;
		v.Z = r * v.Z - (r * dot + d) * n.Z;

		result = v;
	}

	return result;
}

Vector3 Vec3::toVector3()
{
	float x = X;
	float y = Y;
	float z = Z;

	return Vector3{x,y,z};
}

Vector2 Vec3::toVector2()
{
	float x = X;
	float y = Y;

	return Vector2{ x,y };
}

Vec3 Vec3::operator+(const Vec3& vec)
{
	Vec3 nv;
	nv.X = this->X + vec.X;
	nv.Y = this->Y + vec.Y;
	nv.Z = this->Z + vec.Z;
	return nv;
}

Vec3 Vec3::operator-(const Vec3& vec)
{
	Vec3 nv;
	nv.X = this->X - vec.X;
	nv.Y = this->Y - vec.Y;
	nv.Z = this->Z - vec.Z;
	return nv;
}

Vec3 Vec3::operator*(const float& v)
{
	float nx = this->X * v;
	float ny = this->Y * v;
	float nz = this->Z * v;
	return Vec3(nx,ny,nz);
}

Vec3 Vec3::operator*(const Vec3& vec)
{
	float nx = this->X * vec.X;
	float ny = this->Y * vec.Y;
	float nz = this->Z * vec.Z;
	return Vec3(nx, ny, nz);
}

Vec3 Vec3::operator/(const Vec3& vec)
{
	float nx = this->X / vec.X;
	float ny = this->Y / vec.Y;
	float nz = this->Z / vec.Z;
	return Vec3(nx, ny, nz);
}

Vec3 Vec3::operator/(const float& v)
{
	float nx = this->X / v;
	float ny = this->Y / v;
	float nz = this->Z / v;
	return Vec3(nx, ny, nz);
}

Vec3 Vec3::operator+=(const Vec3& vec)
{
	this->X += vec.X;
	this->Y += vec.Y;
	this->Z += vec.Z;

	return *this;
}

Vec3 Vec3::operator-=(const Vec3& vec)
{
	this->X -= vec.X;
	this->Y -= vec.Y;
	this->Z -= vec.Z;

	return *this;
}

Vec3 Vec3::operator*=(const float& v)
{
	this->X *= v;
	this->Y *= v;
	this->Z *= v;

	return *this;
}

Vec3 Vec3::operator/=(const float& v)
{
	this->X /= v;
	this->Y /= v;
	this->Z /= v;

	return *this;
}

Vec3 Vec3::operator=(const Vec3& vec)
{
	this->X = vec.X;
	this->Y = vec.Y;
	this->Z = vec.Z;
	return *this;
}



Vec2::Vec2():Vec3()
{
}

Vec2::~Vec2()
{
}

