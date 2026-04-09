#include "face.h"
#include <cstddef>
#include "halfedge.h"
#include "vertex.h"
#include "vector3d.h"

Face::Face()
{
    halfedge = NULL;
    normal = new Vector3D(1.0, 1.0, 1.0);
    index = 0;
}

Face::~Face()
{
    if (normal != NULL) {
        delete normal;
        normal = NULL;
    }
}

void Face::computeNormal()
{
    if (halfedge == NULL) return;

    Vertex* p1 = halfedge->source;
    Vertex* p2 = halfedge->next->source;
    Vertex* p3 = halfedge->next->next->source;

    if (p1 != NULL && p2 != NULL && p3 != NULL &&
        p1->point != NULL && p2->point != NULL && p3->point != NULL) {
        normal->setNormal(p1->point, p2->point, p3->point);
    }
}
