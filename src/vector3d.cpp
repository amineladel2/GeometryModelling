#include "vector3d.h"
#include "point3d.h"
#include <cmath>

Vector3D::Vector3D()
{
    dX = 0.0;
    dY = 0.0;
    dZ = 0.0;
}

Vector3D::Vector3D(double dx, double dy, double dz)
{
    dX = dx;
    dY = dy;
    dZ = dz;
}

double Vector3D::operator*(Vector3D v)
{
    return dX * v.dX + dY * v.dY + dZ * v.dZ;
}

Vector3D Vector3D::operator+(Vector3D v)
{
    return Vector3D(dX + v.dX, dY + v.dY, dZ + v.dZ);
}

Vector3D Vector3D::operator+=(Vector3D v)
{
    dX = dX + v.dX;
    dY = dY + v.dY;
    dZ = dZ + v.dZ;
    return *this;
}

Vector3D Vector3D::operator-()
{
    return Vector3D(-dX, -dY, -dZ);
}

Vector3D Vector3D::operator-(Vector3D v)
{
    return Vector3D(dX - v.dX, dY - v.dY, dZ - v.dZ);
}

Vector3D Vector3D::operator*(double s)
{
    return Vector3D(dX * s, dY * s, dZ * s);
}

Vector3D Vector3D::operator/(double s)
{
    return Vector3D(dX / s, dY / s, dZ / s);
}

Vector3D Vector3D::crossproduct(Vector3D v)
{
    double cx = dY * v.dZ - dZ * v.dY;
    double cy = dZ * v.dX - dX * v.dZ;
    double cz = dX * v.dY - dY * v.dX;
    return Vector3D(cx, cy, cz);
}

void Vector3D::setNormal(Point3D* p1, Point3D* p2, Point3D* p3)
{
    Vector3D v1(p2->X - p1->X, p2->Y - p1->Y, p2->Z - p1->Z);
    Vector3D v2(p3->X - p2->X, p3->Y - p2->Y, p3->Z - p2->Z);
    Vector3D n = v1.crossproduct(v2);
    dX = n.dX;
    dY = n.dY;
    dZ = n.dZ;
    normalize();
}

double Vector3D::length()
{
    return sqrt(dX * dX + dY * dY + dZ * dZ);
}

void Vector3D::normalize()
{
    double l = length();
    if (l > 0.0) {
        dX = dX / l;
        dY = dY / l;
        dZ = dZ / l;
    }
}

void Vector3D::rotate(Vector3D axe, double angle)
{
    double cosA = cos(angle);
    double dot = (*this) * axe;
    Vector3D cross = crossproduct(axe);

    dX = dX * cosA + axe.dX * dot * (1.0 - cosA) - cross.dX * sin(angle);
    dY = dY * cosA + axe.dY * dot * (1.0 - cosA) - cross.dY * sin(angle);
    dZ = dZ * cosA + axe.dZ * dot * (1.0 - cosA) - cross.dZ * sin(angle);
}
