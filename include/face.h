#ifndef FACE_H
#define FACE_H

class HalfEdge;
class Vector3D;

class Face
{
public:
    HalfEdge* halfedge;
    Vector3D* normal;
    int index;

    Face();
    ~Face();

    void computeNormal();
};

#endif
