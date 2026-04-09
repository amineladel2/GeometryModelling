#ifndef VECTOR3D_H
#define VECTOR3D_H

class Point3D;

// Vecteur 3D pour normales et calculs geometriques
class Vector3D
{
public:
    double dX, dY, dZ;

    Vector3D();
    Vector3D(double dx, double dy, double dz);

    double operator*(Vector3D v);          // produit scalaire
    Vector3D operator+(Vector3D v);
    Vector3D operator+=(Vector3D v);
    Vector3D operator-(Vector3D v);
    Vector3D operator-();
    Vector3D operator*(double s);
    Vector3D operator/(double s);

    Vector3D crossproduct(Vector3D v);
    void setNormal(Point3D* p1, Point3D* p2, Point3D* p3);

    double length();
    void normalize();
    void rotate(Vector3D axe, double angle);
};

#endif
