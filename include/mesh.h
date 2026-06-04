#ifndef MESH_H
#define MESH_H

#include "face.h"
#include "halfedge.h"
#include "vertex.h"
#include "point3d.h"
#include <vector>
#include <string>

class Mesh
{
public:
    std::vector<Vertex*> vertices;
    std::vector<HalfEdge*> halfedges;
    std::vector<Face*> faces;
    std::string name;

    Mesh();
    ~Mesh();

    void clear();
    void checkMesh();
    bool readFile(std::string filename);
    void normalize();
    void computeNormals();
    void triangulate();
    bool triangulate(Face* f);
    void buildRevolutionSurface(std::vector<Point3D> profile, int steps);
    void simplify();
    void subdivisionCatmullClark();
};

#endif
