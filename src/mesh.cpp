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

bool Mesh::readFile(string filename)
{
    ifstream fichier(filename.c_str());
    if (!fichier.is_open()) {
        cout << "Unable to open file!\n";
        return false;
    }

    name = filename;
    string ligne, mot, token;
    vector<int> indicesFace;
    map<pair<int, int>, HalfEdge*> mapTwins;

    while (getline(fichier, ligne)) {
        stringstream ss(ligne);
        ss >> mot;

        if (mot == "v") {
            float x, y, z;
            ss >> x >> y >> z;
            Vertex* v = new Vertex();
            v->point = new Point3D(x, y, z);
            v->index = (int)vertices.size();
            vertices.push_back(v);
        }
        else if (mot == "f") {
            indicesFace.clear();
            while (ss >> token) {
                int idx = atoi(token.substr(0, token.find("/")).c_str()) - 1;
                indicesFace.push_back(idx);
            }

            if (indicesFace.size() < 3) continue;

            Face* f = new Face();
            f->index = (int)faces.size();
            faces.push_back(f);

            int nb = (int)indicesFace.size();
            HalfEdge** tab = new HalfEdge*[nb];

            int i;
            for (i = 0; i < nb; i++) {
                tab[i] = new HalfEdge();
                tab[i]->source = vertices[indicesFace[i]];
                tab[i]->face = f;
                tab[i]->index = (int)halfedges.size();
                halfedges.push_back(tab[i]);

                if (vertices[indicesFace[i]]->originof == NULL) {
                    vertices[indicesFace[i]]->originof = tab[i];
                }
            }

            f->halfedge = tab[0];

            for (i = 0; i < nb; i++) {
                tab[i]->next = tab[(i + 1) % nb];
                tab[i]->prev = tab[(i + nb - 1) % nb];

                int v1 = indicesFace[i];
                int v2 = indicesFace[(i + 1) % nb];
                mapTwins[make_pair(v1, v2)] = tab[i];

                map<pair<int, int>, HalfEdge*>::iterator it;
                it = mapTwins.find(make_pair(v2, v1));
                if (it != mapTwins.end()) {
                    tab[i]->twin = it->second;
                    it->second->twin = tab[i];
                }
            }
            delete[] tab;
        }
    }

    checkMesh();
    normalize();
    return true;
}

void Mesh::computeNormals()
{
    unsigned int i;
    for (i = 0; i < faces.size(); i++) {
        if (faces[i] != NULL) faces[i]->computeNormal();
    }
    for (i = 0; i < vertices.size(); i++) {
        if (vertices[i] != NULL) vertices[i]->computeNormal();
    }
}

void Mesh::normalize()
{
    if (vertices.size() < 1) return;

    int iMinX = 0, iMaxX = 0, iMinY = 0, iMaxY = 0, iMinZ = 0, iMaxZ = 0;
    unsigned int i;
    for (i = 0; i < vertices.size(); i++) {
        if (vertices[i]->point->X < vertices[iMinX]->point->X) iMinX = (int)i;
        if (vertices[i]->point->X > vertices[iMaxX]->point->X) iMaxX = (int)i;
        if (vertices[i]->point->Y < vertices[iMinY]->point->Y) iMinY = (int)i;
        if (vertices[i]->point->Y > vertices[iMaxY]->point->Y) iMaxY = (int)i;
        if (vertices[i]->point->Z < vertices[iMinZ]->point->Z) iMinZ = (int)i;
        if (vertices[i]->point->Z > vertices[iMaxZ]->point->Z) iMaxZ = (int)i;
    }

    double xmin = vertices[iMinX]->point->X;
    double xmax = vertices[iMaxX]->point->X;
    double ymin = vertices[iMinY]->point->Y;
    double ymax = vertices[iMaxY]->point->Y;
    double zmin = vertices[iMinZ]->point->Z;
    double zmax = vertices[iMaxZ]->point->Z;

    double scale = xmax - xmin;
    if (ymax - ymin > scale) scale = ymax - ymin;
    if (zmax - zmin > scale) scale = zmax - zmin;

    double cx = (xmax + xmin) / 2.0;
    double cy = (ymax + ymin) / 2.0;
    double cz = (zmax + zmin) / 2.0;

    for (i = 0; i < vertices.size(); i++) {
        vertices[i]->point->X = (vertices[i]->point->X - cx) / scale;
        vertices[i]->point->Y = (vertices[i]->point->Y - cy) / scale;
        vertices[i]->point->Z = (vertices[i]->point->Z - cz) / scale;
    }
}
void Mesh::triangulate()
{
    int nbFaces = (int)faces.size();
    int i;
    for (i = 0; i < nbFaces; i++) {
        if (faces[i] != NULL) triangulate(faces[i]);
    }
}

bool Mesh::triangulate(Face* f)
{
    if (f == NULL || f->halfedge == NULL) return false;

    int N = 0;
    HalfEdge* curr = f->halfedge;
    do {
        N++;
        curr = curr->next;
    } while (curr != f->halfedge && curr != NULL);

    if (N <= 3) return false;

    // Triangulation par eventail (faces convexes)
    Point3D somme(0, 0, 0);
    curr = f->halfedge;
    int i;
    for (i = 0; i < N; i++) {
        somme.X += curr->source->point->X;
        somme.Y += curr->source->point->Y;
        somme.Z += curr->source->point->Z;
        curr = curr->next;
    }
    somme.X /= N; somme.Y /= N; somme.Z /= N;

    Vertex* centre = new Vertex();
    centre->point = new Point3D(somme.X, somme.Y, somme.Z);
    centre->index = (int)vertices.size();
    vertices.push_back(centre);

    vector<HalfEdge*> bord;
    curr = f->halfedge;
    for (i = 0; i < N; i++) {
        bord.push_back(curr);
        curr = curr->next;
    }

    vector<HalfEdge*> versCentre(N);
    vector<HalfEdge*> depuisCentre(N);
    for (i = 0; i < N; i++) {
        versCentre[i] = new HalfEdge();
        depuisCentre[i] = new HalfEdge();
        versCentre[i]->source = bord[(i + 1) % N]->source;
        depuisCentre[i]->source = centre;
        versCentre[i]->index = (int)halfedges.size(); halfedges.push_back(versCentre[i]);
        depuisCentre[i]->index = (int)halfedges.size(); halfedges.push_back(depuisCentre[i]);
        versCentre[i]->twin = depuisCentre[i];
        depuisCentre[i]->twin = versCentre[i];
    }
    centre->originof = depuisCentre[0];

    for (i = 0; i < N; i++) {
        HalfEdge* he = bord[i];
        HalfEdge* vin = versCentre[i];
        HalfEdge* vout = depuisCentre[i];
        he->next = vin; vin->prev = he;
        vin->next = vout; vout->prev = vin;
        vout->next = he; he->prev = vout;

        Face* tri = (i == 0) ? f : new Face();
        if (i > 0) {
            tri->index = (int)faces.size();
            faces.push_back(tri);
        }
        tri->halfedge = he;
        he->face = tri;
        vin->face = tri;
        vout->face = tri;
    }

    return true;
}

