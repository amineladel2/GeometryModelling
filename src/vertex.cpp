#include "vertex.h"
#include <cstddef>
#include "halfedge.h"
#include "face.h"
#include "vector3d.h"

Vertex::Vertex()
{
    point = NULL;
    originof = NULL;
    normal = new Vector3D(1.0, 1.0, 1.0);
    index = 0;
}

Vertex::~Vertex()
{
    if (normal != NULL) {
        delete normal;
        normal = NULL;
    }
}

void Vertex::computeNormal()
{
    if (originof == NULL) return;

    Vector3D somme(0.0, 0.0, 0.0);
    HalfEdge* he = originof;

    do {
        if (he->face != NULL && he->face->normal != NULL) {
            somme.dX = somme.dX + he->face->normal->dX;
            somme.dY = somme.dY + he->face->normal->dY;
            somme.dZ = somme.dZ + he->face->normal->dZ;
        }

        if (he->twin == NULL) break;
        he = he->twin->next;

    } while (he != originof && he != NULL);

    somme.normalize();
    if (normal != NULL) {
        *normal = somme;
    }
}
