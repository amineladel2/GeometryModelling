#include "point3d.h"
#include "vector3d.h"
#include <cmath>

Point3D::Point3D()
{
    X = 0.0;
    Y = 0.0;
    Z = 0.0;
}

Point3D::Point3D(double x, double y, double z)
{
    X = x;
    Y = y;
    Z = z;
}

Point3D Point3D::operator+(Vector3D v)
{
    return Point3D(X + v.dX, Y + v.dY, Z + v.dZ);
}

Point3D Point3D::operator+(Point3D p)
{
    return Point3D(X + p.X, Y + p.Y, Z + p.Z);
}

Point3D& Point3D::operator+=(Vector3D v)
{
    X = X + v.dX;
    Y = Y + v.dY;
    Z = Z + v.dZ;
    return *this;
}

Point3D& Point3D::operator+=(Point3D p)
{
    X = X + p.X;
    Y = Y + p.Y;
    Z = Z + p.Z;
    return *this;
}

Point3D Point3D::operator*(double d)
{
    return Point3D(X * d, Y * d, Z * d);
}

Point3D Point3D::operator/(double d)
{
    return Point3D(X / d, Y / d, Z / d);
}

Point3D& Point3D::operator*=(double d)
{
    X = X * d;
    Y = Y * d;
    Z = Z * d;
    return *this;
}

Point3D& Point3D::operator/=(double d)
{
    if (d != 0.0) {
        X = X / d;
        Y = Y / d;
        Z = Z / d;
    }
    return *this;
}

Vector3D Point3D::operator-(Point3D p)
{
    return Vector3D(X - p.X, Y - p.Y, Z - p.Z);
}

double Point3D::dist(Point3D p)
{
    double dx = p.X - X;
    double dy = p.Y - Y;
    double dz = p.Z - Z;
    return sqrt(dx * dx + dy * dy + dz * dz);
}

double Point3D::dist(Point3D* p1, Point3D* p2)
{
    Vector3D v1 = *p2 - *p1;
    Vector3D v2 = *this - *p1;
    Vector3D v3 = *this - *p2;

    double dot = v1 * v2;
    if (dot < 0.0) return v2.length();

    dot = v1 * v1;
    if (dot <= v2 * v2) return v2.length();

    return v3.length();
}

void Point3D::rotate(Vector3D& axe, double angle)
{
    Vector3D tmp(X, Y, Z);
    tmp.rotate(axe, angle);
    X = tmp.dX;
    Y = tmp.dY;
    Z = tmp.dZ;
}
