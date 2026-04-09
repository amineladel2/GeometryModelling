#ifndef POINT3D_H
#define POINT3D_H

class Vector3D;

// Point 3D simple (cours de modelisation geometrique)
class Point3D
{
public:
    double X, Y, Z;

    Point3D();
    Point3D(double x, double y, double z);

    double dist(Point3D p);
    double dist(Point3D* p1, Point3D* p2);

    Point3D operator+(Vector3D v);
    Point3D operator+(Point3D p);
    Point3D& operator+=(Vector3D v);
    Point3D& operator+=(Point3D p);
    Point3D operator*(double d);
    Point3D operator/(double d);
    Point3D& operator*=(double d);
    Point3D& operator/=(double d);

    Vector3D operator-(Point3D p);
    void rotate(Vector3D& axe, double angle);
};

#endif
