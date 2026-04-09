#ifndef VERTEX_H
#define VERTEX_H

#include "point3d.h"

class HalfEdge;
class Vector3D;

class Vertex
{
public:
    Point3D* point;
    HalfEdge* originof;
    Vector3D* normal;
    int index;

    Vertex();
    ~Vertex();

    void computeNormal();
};

#endif
