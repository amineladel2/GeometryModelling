#include "geometrytests.h"
#include <cstddef>
#include "mesh.h"
#include "halfedge.h"
#include "face.h"
#include "vertex.h"
#include "vector3d.h"
#include <iostream>
#include <cmath>

using namespace std;

void testHalfEdges(Mesh* mesh)
{
    cout << "--- Running Half-Edge Test ---\n";
    bool ok = true;

    for (unsigned int i = 0; i < mesh->halfedges.size(); i++) {
        HalfEdge* h = mesh->halfedges[i];
        if (h == NULL) continue;

        if (h->twin != NULL && h->twin->twin != h) {
            cout << "Error: Twin relationship broken for halfedge " << i << "\n";
            ok = false;
        }
        if (h->next != NULL && h->next->prev != h) {
            cout << "Error: Next/Prev relationship broken for next of halfedge " << i << "\n";
            ok = false;
        }
        if (h->prev != NULL && h->prev->next != h) {
            cout << "Error: Prev/Next relationship broken for prev of halfedge " << i << "\n";
            ok = false;
        }
        if (h->source == NULL) {
            cout << "Error: Source vertex is missing for halfedge " << i << "\n";
            ok = false;
        }
    }

    if (ok) cout << "Half-Edge Test: PASSED! (All pointers are consistent)\n";
    else cout << "Half-Edge Test: FAILED!\n";
}

void testTriangulation(Mesh* mesh)
{
    cout << "--- Running Triangulation Test ---\n";
    mesh->triangulate();

    bool ok = true;
    for (unsigned int i = 0; i < mesh->faces.size(); i++) {
        Face* f = mesh->faces[i];
        if (f == NULL) continue;

        int nbAretes = 0;
        HalfEdge* h = f->halfedge;
        if (h != NULL) {
            HalfEdge* cur = h;
            do {
                nbAretes++;
                cur = cur->next;
                if (nbAretes > 1000) { ok = false; break; }
            } while (cur != h && cur != NULL);
        }

        if (nbAretes != 3) {
            cout << "Error: Face " << i << " is not a triangle! (has " << nbAretes << " edges)\n";
            ok = false;
        }
    }

    if (ok) cout << "Triangulation Test: PASSED! (All faces are triangles)\n";
    else cout << "Triangulation Test: FAILED!\n";
}

void testNormals(Mesh* mesh)
{
    cout << "--- Running Normals Test ---\n";
    mesh->computeNormals();

    bool ok = true;
    unsigned int i;
    for (i = 0; i < mesh->faces.size(); i++) {
        Face* f = mesh->faces[i];
        if (f == NULL || f->normal == NULL) continue;
        double len = f->normal->length();
        if (fabs(len - 1.0) > 1e-4 && len > 1e-6) {
            cout << "Error: Normal for face " << i << " is not normalized! Length: " << len << "\n";
            ok = false;
        }
    }
    for (i = 0; i < mesh->vertices.size(); i++) {
        Vertex* v = mesh->vertices[i];
        if (v == NULL || v->normal == NULL) continue;
        double len = v->normal->length();
        if (fabs(len - 1.0) > 1e-4 && len > 1e-6) {
            cout << "Error: Normal for vertex " << i << " is not normalized! Length: " << len << "\n";
            ok = false;
        }
    }

    if (ok) cout << "Normals Test: PASSED! (Face and vertex normals are valid)\n";
    else cout << "Normals Test: FAILED!\n";
}

void runAllTests(Mesh* mesh)
{
    cout << "\n======================================\n";
    cout << "        RUNNING GEOMETRY TESTS        \n";
    cout << "======================================\n";
    testHalfEdges(mesh);
    testTriangulation(mesh);
    testNormals(mesh);
    cout << "======================================\n\n";
}
