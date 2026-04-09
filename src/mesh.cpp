#include "mesh.h"
#include "vector3d.h"
#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <set>
#include <cmath>
#include <limits>
#include <algorithm>

using namespace std;

Mesh::Mesh() {}
Mesh::~Mesh() {}

void Mesh::clear()
{
    unsigned int i;
    for (i = 0; i < vertices.size(); i++) {
        if (vertices[i] != NULL) delete vertices[i];
    }
    for (i = 0; i < halfedges.size(); i++) {
        if (halfedges[i] != NULL) delete halfedges[i];
    }
    for (i = 0; i < faces.size(); i++) {
        if (faces[i] != NULL) delete faces[i];
    }
    vertices.clear();
    halfedges.clear();
    faces.clear();
}

void Mesh::checkMesh()
{
    unsigned int i;
    bool ok = true;
    for (i = 0; i < halfedges.size(); i++) {
        if (halfedges[i] != NULL && halfedges[i]->twin == NULL) {
            ok = false;
            break;
        }
    }
    if (ok) cout << "Each edge has a twin!\n";
    else cout << "Error! Not all edges have their twins!\n";
}
