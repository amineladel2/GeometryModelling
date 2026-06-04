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

    Vector3D normale(0.0, 0.0, 0.0);
    curr = f->halfedge;
    do {
        Point3D* p1 = curr->source->point;
        Point3D* p2 = curr->next->source->point;
        normale.dX += (p1->Y - p2->Y) * (p1->Z + p2->Z);
        normale.dY += (p1->Z - p2->Z) * (p1->X + p2->X);
        normale.dZ += (p1->X - p2->X) * (p1->Y + p2->Y);
        curr = curr->next;
    } while (curr != f->halfedge);
    normale.normalize();

    while (N > 3) {
        HalfEdge* oreille = NULL;

        curr = f->halfedge;
        int i;
        for (i = 0; i < N; i++) {
            HalfEdge* prev = curr->prev;
            HalfEdge* next = curr->next;
            Point3D* pPrev = prev->source->point;
            Point3D* pCurr = curr->source->point;
            Point3D* pNext = next->source->point;

            Vector3D v1(pCurr->X - pPrev->X, pCurr->Y - pPrev->Y, pCurr->Z - pPrev->Z);
            Vector3D v2(pNext->X - pCurr->X, pNext->Y - pCurr->Y, pNext->Z - pCurr->Z);
            Vector3D croix = v1.crossproduct(v2);

            if (croix * normale > 1e-5) {
                bool estOreille = true;
                HalfEdge* test = next->next;
                while (test != prev) {
                    Point3D* pTest = test->source->point;
                    Vector3D v0(pNext->X - pPrev->X, pNext->Y - pPrev->Y, pNext->Z - pPrev->Z);
                    Vector3D v1b(pCurr->X - pPrev->X, pCurr->Y - pPrev->Y, pCurr->Z - pPrev->Z);
                    Vector3D v2b(pTest->X - pPrev->X, pTest->Y - pPrev->Y, pTest->Z - pPrev->Z);

                    double dot00 = v0 * v0;
                    double dot01 = v0 * v1b;
                    double dot02 = v0 * v2b;
                    double dot11 = v1b * v1b;
                    double dot12 = v1b * v2b;
                    double denom = dot00 * dot11 - dot01 * dot01;

                    if (denom > 1e-8 || denom < -1e-8) {
                        double inv = 1.0 / denom;
                        double u = (dot11 * dot02 - dot01 * dot12) * inv;
                        double v = (dot00 * dot12 - dot01 * dot02) * inv;
                        if (u >= -1e-5 && v >= -1e-5 && u + v <= 1.0 + 1e-5) {
                            estOreille = false;
                            break;
                        }
                    }
                    test = test->next;
                }
                if (estOreille) {
                    oreille = prev;
                    break;
                }
            }
            curr = curr->next;
        }

        if (oreille == NULL) {
            curr = f->halfedge;
            for (i = 0; i < N; i++) {
                Point3D* pPrev = curr->prev->source->point;
                Point3D* pCurr = curr->source->point;
                Point3D* pNext = curr->next->source->point;
                Vector3D v1(pCurr->X - pPrev->X, pCurr->Y - pPrev->Y, pCurr->Z - pPrev->Z);
                Vector3D v2(pNext->X - pCurr->X, pNext->Y - pCurr->Y, pNext->Z - pCurr->Z);
                Vector3D croix = v1.crossproduct(v2);
                if (croix * normale > -1e-5) {
                    oreille = curr->prev;
                    break;
                }
                curr = curr->next;
            }
            if (oreille == NULL) oreille = f->halfedge;
        }

        HalfEdge* h0 = oreille;
        HalfEdge* h1 = h0->next;
        HalfEdge* h2 = h1->next;
        HalfEdge* hPrev = h0->prev;
        Vertex* v0 = h0->source;
        Vertex* v2 = h2->source;

        HalfEdge* hNew = new HalfEdge();
        HalfEdge* hNewTwin = new HalfEdge();
        hNew->source = v2;
        hNewTwin->source = v0;
        hNew->twin = hNewTwin;
        hNewTwin->twin = hNew;
        hNew->index = (int)halfedges.size(); halfedges.push_back(hNew);
        hNewTwin->index = (int)halfedges.size(); halfedges.push_back(hNewTwin);

        Face* tri = new Face();
        tri->index = (int)faces.size();
        faces.push_back(tri);
        tri->halfedge = h0;

        h1->next = hNew; hNew->prev = h1;
        hNew->next = h0; h0->prev = hNew;
        h0->face = tri;
        h1->face = tri;
        hNew->face = tri;

        f->halfedge = hNewTwin;
        hPrev->next = hNewTwin; hNewTwin->prev = hPrev;
        hNewTwin->next = h2; h2->prev = hNewTwin;
        hNewTwin->face = f;

        N--;
    }

    return true;
}

void Mesh::buildRevolutionSurface(vector<Point3D> profile, int steps)
{
    clear();
    int n = (int)profile.size();
    double pi = 3.14159265358979;
    int i, j, k;

    for (i = 0; i < steps; i++) {
        double angle = 2.0 * pi * i / steps;
        for (j = 0; j < n; j++) {
            Vertex* v = new Vertex();
            double rx = profile[j].X * cos(angle);
            double ry = profile[j].Y;
            double rz = profile[j].X * sin(angle);
            v->point = new Point3D(rx, ry, rz);
            v->index = (int)vertices.size();
            vertices.push_back(v);
        }
    }

    vector<HalfEdge*> tabHe(steps * (n - 1) * 4, (HalfEdge*)NULL);

    for (i = 0; i < steps; i++) {
        for (j = 0; j < n - 1; j++) {
            int fi = i * (n - 1) + j;
            Face* f = new Face();
            f->index = (int)faces.size();
            faces.push_back(f);

            int sommets[4];
            sommets[0] = i * n + j;
            sommets[1] = i * n + j + 1;
            sommets[2] = ((i + 1) % steps) * n + j + 1;
            sommets[3] = ((i + 1) % steps) * n + j;

            for (k = 0; k < 4; k++) {
                HalfEdge* h = new HalfEdge();
                h->source = vertices[sommets[k]];
                h->face = f;
                h->index = (int)halfedges.size();
                halfedges.push_back(h);
                tabHe[fi * 4 + k] = h;
                if (vertices[sommets[k]]->originof == NULL)
                    vertices[sommets[k]]->originof = h;
            }

            f->halfedge = tabHe[fi * 4];
            for (k = 0; k < 4; k++) {
                tabHe[fi * 4 + k]->next = tabHe[fi * 4 + (k + 1) % 4];
                tabHe[fi * 4 + k]->prev = tabHe[fi * 4 + (k + 3) % 4];
            }
        }
    }

    for (i = 0; i < steps; i++) {
        for (j = 0; j < n - 1; j++) {
            int fi = i * (n - 1) + j;
            int fp = ((i - 1 + steps) % steps) * (n - 1) + j;
            tabHe[fi * 4]->twin = tabHe[fp * 4 + 2];
            tabHe[fp * 4 + 2]->twin = tabHe[fi * 4];
            if (j < n - 2) {
                int fa = i * (n - 1) + j + 1;
                tabHe[fi * 4 + 1]->twin = tabHe[fa * 4 + 3];
                tabHe[fa * 4 + 3]->twin = tabHe[fi * 4 + 1];
            }
        }
    }

    normalize();
}

static void collapseEdge(Mesh* mesh, HalfEdge* h)
{
    if (h == NULL || h->twin == NULL) return;
    HalfEdge* hTwin = h->twin;
    if (h->face == NULL || hTwin->face == NULL) return;

    Vertex* vGarder = h->source;
    Vertex* vSuppr = hTwin->source;

    HalfEdge* hA = h->next;
    HalfEdge* hB = h->prev;
    HalfEdge* hC = hTwin->next;
    HalfEdge* hD = hTwin->prev;
    if (hA == NULL || hB == NULL || hC == NULL || hD == NULL) return;

    Vertex* va = hB->source;
    Vertex* vb = hD->source;
    if (hA->twin == hB || hC->twin == hD) return;
    if (va == vb) return;

    Face* f1 = h->face;
    Face* f2 = hTwin->face;

    vGarder->point->X = (vGarder->point->X + vSuppr->point->X) * 0.5;
    vGarder->point->Y = (vGarder->point->Y + vSuppr->point->Y) * 0.5;
    vGarder->point->Z = (vGarder->point->Z + vSuppr->point->Z) * 0.5;

    HalfEdge* hAt = hA->twin;
    HalfEdge* hBt = hB->twin;
    HalfEdge* hCt = hC->twin;
    HalfEdge* hDt = hD->twin;

    if (hAt != NULL) hAt->twin = hBt;
    if (hBt != NULL) hBt->twin = hAt;
    if (hCt != NULL) hCt->twin = hDt;
    if (hDt != NULL) hDt->twin = hCt;

    unsigned int i;
    for (i = 0; i < mesh->halfedges.size(); i++) {
        if (mesh->halfedges[i] != NULL && mesh->halfedges[i]->source == vSuppr)
            mesh->halfedges[i]->source = vGarder;
    }

    // Corriger originof si besoin
    Vertex* sommets[3];
    sommets[0] = vGarder;
    sommets[1] = va;
    sommets[2] = vb;
    int s;
    for (s = 0; s < 3; s++) {
        Vertex* v = sommets[s];
        if (v == NULL) continue;
        if (v->originof != h && v->originof != hTwin && v->originof != hA &&
            v->originof != hB && v->originof != hC && v->originof != hD) continue;
        v->originof = NULL;
        for (i = 0; i < mesh->halfedges.size(); i++) {
            HalfEdge* he = mesh->halfedges[i];
            if (he == NULL) continue;
            if (he == h || he == hTwin || he == hA || he == hB || he == hC || he == hD) continue;
            if (he->source == v) {
                v->originof = he;
                break;
            }
        }
    }

    HalfEdge* aSuppr[6];
    aSuppr[0] = h; aSuppr[1] = hTwin; aSuppr[2] = hA;
    aSuppr[3] = hB; aSuppr[4] = hC; aSuppr[5] = hD;
    for (i = 0; i < 6; i++) {
        for (unsigned int j = 0; j < mesh->halfedges.size(); j++) {
            if (mesh->halfedges[j] == aSuppr[i]) {
                delete mesh->halfedges[j];
                mesh->halfedges[j] = NULL;
            }
        }
    }
    for (i = 0; i < mesh->faces.size(); i++) {
        if (mesh->faces[i] == f1 || mesh->faces[i] == f2) {
            delete mesh->faces[i];
            mesh->faces[i] = NULL;
        }
    }
    for (i = 0; i < mesh->vertices.size(); i++) {
        if (mesh->vertices[i] == vSuppr) {
            delete mesh->vertices[i];
            mesh->vertices[i] = NULL;
        }
    }
}

static void compactMesh(Mesh* mesh)
{
    vector<HalfEdge*> newHe;
    vector<Face*> newFa;
    vector<Vertex*> newVe;
    unsigned int i;

    for (i = 0; i < mesh->halfedges.size(); i++)
        if (mesh->halfedges[i] != NULL) newHe.push_back(mesh->halfedges[i]);
    for (i = 0; i < mesh->faces.size(); i++)
        if (mesh->faces[i] != NULL) newFa.push_back(mesh->faces[i]);
    for (i = 0; i < mesh->vertices.size(); i++)
        if (mesh->vertices[i] != NULL) newVe.push_back(mesh->vertices[i]);

    mesh->halfedges = newHe;
    mesh->faces = newFa;
    mesh->vertices = newVe;

    for (i = 0; i < mesh->vertices.size(); i++) mesh->vertices[i]->index = (int)i;
    for (i = 0; i < mesh->halfedges.size(); i++) mesh->halfedges[i]->index = (int)i;
    for (i = 0; i < mesh->faces.size(); i++) mesh->faces[i]->index = (int)i;
}

void Mesh::simplify()
{
    triangulate();

    int cible = (int)vertices.size() / 2;
    if (cible < 1) cible = 1;

    int iter;
    for (iter = 0; iter < cible; iter++) {
        HalfEdge* meilleure = NULL;
        double longueurMin = numeric_limits<double>::max();

        unsigned int i;
        for (i = 0; i < halfedges.size(); i++) {
            HalfEdge* he = halfedges[i];
            if (he == NULL || he->twin == NULL) continue;
            if (he->face == NULL || he->twin->face == NULL) continue;
            if (he > he->twin) continue;

            double dx = he->source->point->X - he->twin->source->point->X;
            double dy = he->source->point->Y - he->twin->source->point->Y;
            double dz = he->source->point->Z - he->twin->source->point->Z;
            double len2 = dx * dx + dy * dy + dz * dz;

            if (len2 < longueurMin) {
                longueurMin = len2;
                meilleure = he;
            }
        }

        if (meilleure == NULL) break;
        collapseEdge(this, meilleure);
    }

    compactMesh(this);
    computeNormals();
}

void Mesh::subdivisionCatmullClark()
{
    if (faces.empty()) return;

    map<Face*, Point3D> pointsFace;
    map<Vertex*, set<Vertex*> > voisins;
    map<Vertex*, vector<Face*> > facesParSommet;
    map<pair<Vertex*, Vertex*>, int> nbFacesParArete;

    unsigned int i;
    for (i = 0; i < faces.size(); i++) {
        Face* f = faces[i];
        if (f == NULL || f->halfedge == NULL) continue;

        Point3D somme(0, 0, 0);
        int compte = 0;
        HalfEdge* h = f->halfedge;
        do {
            somme.X += h->source->point->X;
            somme.Y += h->source->point->Y;
            somme.Z += h->source->point->Z;
            compte++;
            h = h->next;
        } while (h != f->halfedge && h != NULL);

        if (compte > 0) {
            somme.X /= compte;
            somme.Y /= compte;
            somme.Z /= compte;
        }
        pointsFace[f] = somme;
    }

    for (i = 0; i < halfedges.size(); i++) {
        HalfEdge* h = halfedges[i];
        if (h == NULL || h->source == NULL || h->next == NULL || h->next->source == NULL) continue;
        Vertex* v = h->source;
        Vertex* w = h->next->source;
        voisins[v].insert(w);
        voisins[w].insert(v);
        if (h->face != NULL) {
            facesParSommet[v].push_back(h->face);
            nbFacesParArete[makeEdgeKey(v, w)]++;
        }
    }

    map<pair<Vertex*, Vertex*>, Point3D> pointsArete;
    for (i = 0; i < halfedges.size(); i++) {
        HalfEdge* h = halfedges[i];
        if (h == NULL || h->source == NULL || h->next == NULL) continue;
        Vertex* v = h->source;
        Vertex* w = h->next->source;
        pair<Vertex*, Vertex*> cle = makeEdgeKey(v, w);
        if (pointsArete.count(cle) > 0) continue;

        bool bord = (nbFacesParArete[cle] < 2);
        Point3D pt(0, 0, 0);

        if (!bord && h->twin != NULL && h->face != NULL && h->twin->face != NULL) {
            Point3D& f1 = pointsFace[h->face];
            Point3D& f2 = pointsFace[h->twin->face];
            pt.X = (v->point->X + w->point->X + f1.X + f2.X) / 4.0;
            pt.Y = (v->point->Y + w->point->Y + f1.Y + f2.Y) / 4.0;
            pt.Z = (v->point->Z + w->point->Z + f1.Z + f2.Z) / 4.0;
        } else {
            pt.X = (v->point->X + w->point->X) / 2.0;
            pt.Y = (v->point->Y + w->point->Y) / 2.0;
            pt.Z = (v->point->Z + w->point->Z) / 2.0;
        }
        pointsArete[cle] = pt;
    }

    map<Vertex*, Point3D> pointsSommet;
    map<Vertex*, set<Vertex*> >::iterator itV;
    for (itV = voisins.begin(); itV != voisins.end(); ++itV) {
        Vertex* v = itV->first;
        set<Vertex*>& nb = itV->second;
        int n = (int)nb.size();
        if (n == 0) {
            pointsSommet[v] = *v->point;
            continue;
        }

        vector<Vertex*> voisinsBord;
        set<Vertex*>::iterator itN;
        for (itN = nb.begin(); itN != nb.end(); ++itN) {
            if (nbFacesParArete[makeEdgeKey(v, *itN)] < 2)
                voisinsBord.push_back(*itN);
        }

        if (!voisinsBord.empty()) {
            Point3D np(6.0 * v->point->X, 6.0 * v->point->Y, 6.0 * v->point->Z);
            int b;
            for (b = 0; b < (int)voisinsBord.size(); b++) {
                np.X += voisinsBord[b]->point->X;
                np.Y += voisinsBord[b]->point->Y;
                np.Z += voisinsBord[b]->point->Z;
            }
            double denom = 6.0 + (double)voisinsBord.size();
            np.X /= denom; np.Y /= denom; np.Z /= denom;
            pointsSommet[v] = np;
        } else {
            Point3D F(0, 0, 0);
            vector<Face*>& fs = facesParSommet[v];
            int f;
            for (f = 0; f < (int)fs.size(); f++) {
                F.X += pointsFace[fs[f]].X;
                F.Y += pointsFace[fs[f]].Y;
                F.Z += pointsFace[fs[f]].Z;
            }
            int nf = (int)fs.size();
            if (nf > 0) { F.X /= nf; F.Y /= nf; F.Z /= nf; }

            Point3D R(0, 0, 0);
            for (itN = nb.begin(); itN != nb.end(); ++itN) {
                R.X += (v->point->X + (*itN)->point->X) / 2.0;
                R.Y += (v->point->Y + (*itN)->point->Y) / 2.0;
                R.Z += (v->point->Z + (*itN)->point->Z) / 2.0;
            }
            R.X /= n; R.Y /= n; R.Z /= n;

            Point3D P = *v->point;
            Point3D np(0, 0, 0);
            np.X = (F.X + 2.0 * R.X + (n - 3.0) * P.X) / n;
            np.Y = (F.Y + 2.0 * R.Y + (n - 3.0) * P.Y) / n;
            np.Z = (F.Z + 2.0 * R.Z + (n - 3.0) * P.Z) / n;
            pointsSommet[v] = np;
        }
    }

    vector<Vertex*> newVerts;
    vector<HalfEdge*> newHedges;
    vector<Face*> newFaces;

    map<Vertex*, Vertex*> mapV;
    map<Face*, Vertex*> mapF;
    map<pair<Vertex*, Vertex*>, Vertex*> mapE;
    map<pair<Vertex*, Vertex*>, HalfEdge*> mapTwin;

    map<Vertex*, Point3D>::iterator itP;
    for (itP = pointsSommet.begin(); itP != pointsSommet.end(); ++itP) {
        Vertex* nv = new Vertex();
        nv->point = new Point3D(itP->second.X, itP->second.Y, itP->second.Z);
        nv->index = (int)newVerts.size();
        newVerts.push_back(nv);
        mapV[itP->first] = nv;
    }
    for (i = 0; i < vertices.size(); i++) {
        if (vertices[i] != NULL && mapV.count(vertices[i]) == 0) {
            Vertex* nv = new Vertex();
            nv->point = new Point3D(vertices[i]->point->X, vertices[i]->point->Y, vertices[i]->point->Z);
            nv->index = (int)newVerts.size();
            newVerts.push_back(nv);
            mapV[vertices[i]] = nv;
        }
    }
    map<Face*, Point3D>::iterator itF;
    for (itF = pointsFace.begin(); itF != pointsFace.end(); ++itF) {
        Vertex* nv = new Vertex();
        nv->point = new Point3D(itF->second.X, itF->second.Y, itF->second.Z);
        nv->index = (int)newVerts.size();
        newVerts.push_back(nv);
        mapF[itF->first] = nv;
    }
    map<pair<Vertex*, Vertex*>, Point3D>::iterator itE;
    for (itE = pointsArete.begin(); itE != pointsArete.end(); ++itE) {
        Vertex* nv = new Vertex();
        nv->point = new Point3D(itE->second.X, itE->second.Y, itE->second.Z);
        nv->index = (int)newVerts.size();
        newVerts.push_back(nv);
        mapE[itE->first] = nv;
    }

    for (i = 0; i < faces.size(); i++) {
        Face* f = faces[i];
        if (f == NULL || f->halfedge == NULL) continue;
        HalfEdge* h = f->halfedge;
        do {
            Vertex* v = h->source;
            Vertex* w = h->next->source;
            Vertex* u = h->prev->source;

            Vertex* vs[4];
            vs[0] = mapV[v];
            vs[1] = mapE[makeEdgeKey(v, w)];
            vs[2] = mapF[f];
            vs[3] = mapE[makeEdgeKey(u, v)];

            int k = 4;
            Face* nf = new Face();
            nf->index = (int)newFaces.size();
            newFaces.push_back(nf);

            HalfEdge* hs[4];
            int a;
            for (a = 0; a < k; a++) {
                hs[a] = new HalfEdge();
                hs[a]->source = vs[a];
                hs[a]->face = nf;
                hs[a]->index = (int)newHedges.size();
                newHedges.push_back(hs[a]);
                if (vs[a]->originof == NULL) vs[a]->originof = hs[a];
            }
            nf->halfedge = hs[0];
            for (a = 0; a < k; a++) {
                hs[a]->next = hs[(a + 1) % k];
                hs[a]->prev = hs[(a + k - 1) % k];
                mapTwin[make_pair(vs[a], vs[(a + 1) % k])] = hs[a];
                map<pair<Vertex*, Vertex*>, HalfEdge*>::iterator itT;
                itT = mapTwin.find(make_pair(vs[(a + 1) % k], vs[a]));
                if (itT != mapTwin.end()) {
                    hs[a]->twin = itT->second;
                    itT->second->twin = hs[a];
                }
            }
            h = h->next;
        } while (h != f->halfedge && h != NULL);
    }

    clear();
    vertices = newVerts;
    halfedges = newHedges;
    faces = newFaces;
    computeNormals();
}

static void collapseEdge(Mesh* mesh, HalfEdge* h)
{
    if (h == NULL || h->twin == NULL) return;
    HalfEdge* hTwin = h->twin;
    if (h->face == NULL || hTwin->face == NULL) return;

    Vertex* vGarder = h->source;
    Vertex* vSuppr = hTwin->source;

    HalfEdge* hA = h->next;
    HalfEdge* hB = h->prev;
    HalfEdge* hC = hTwin->next;
    HalfEdge* hD = hTwin->prev;
    if (hA == NULL || hB == NULL || hC == NULL || hD == NULL) return;

    Vertex* va = hB->source;
    Vertex* vb = hD->source;
    if (hA->twin == hB || hC->twin == hD) return;
    if (va == vb) return;

    Face* f1 = h->face;
    Face* f2 = hTwin->face;

    vGarder->point->X = (vGarder->point->X + vSuppr->point->X) * 0.5;
    vGarder->point->Y = (vGarder->point->Y + vSuppr->point->Y) * 0.5;
    vGarder->point->Z = (vGarder->point->Z + vSuppr->point->Z) * 0.5;

    HalfEdge* hAt = hA->twin;
    HalfEdge* hBt = hB->twin;
    HalfEdge* hCt = hC->twin;
    HalfEdge* hDt = hD->twin;

    if (hAt != NULL) hAt->twin = hBt;
    if (hBt != NULL) hBt->twin = hAt;
    if (hCt != NULL) hCt->twin = hDt;
    if (hDt != NULL) hDt->twin = hCt;

    unsigned int i;
    for (i = 0; i < mesh->halfedges.size(); i++) {
        if (mesh->halfedges[i] != NULL && mesh->halfedges[i]->source == vSuppr)
            mesh->halfedges[i]->source = vGarder;
    }

    // Corriger originof si besoin
    Vertex* sommets[3];
    sommets[0] = vGarder;
    sommets[1] = va;
    sommets[2] = vb;
    int s;
    for (s = 0; s < 3; s++) {
        Vertex* v = sommets[s];
        if (v == NULL) continue;
        if (v->originof != h && v->originof != hTwin && v->originof != hA &&
            v->originof != hB && v->originof != hC && v->originof != hD) continue;
        v->originof = NULL;
        for (i = 0; i < mesh->halfedges.size(); i++) {
            HalfEdge* he = mesh->halfedges[i];
            if (he == NULL) continue;
            if (he == h || he == hTwin || he == hA || he == hB || he == hC || he == hD) continue;
            if (he->source == v) {
                v->originof = he;
                break;
            }
        }
    }

    HalfEdge* aSuppr[6];
    aSuppr[0] = h; aSuppr[1] = hTwin; aSuppr[2] = hA;
    aSuppr[3] = hB; aSuppr[4] = hC; aSuppr[5] = hD;
    for (i = 0; i < 6; i++) {
        for (unsigned int j = 0; j < mesh->halfedges.size(); j++) {
            if (mesh->halfedges[j] == aSuppr[i]) {
                delete mesh->halfedges[j];
                mesh->halfedges[j] = NULL;
            }
        }
    }
    for (i = 0; i < mesh->faces.size(); i++) {
        if (mesh->faces[i] == f1 || mesh->faces[i] == f2) {
            delete mesh->faces[i];
            mesh->faces[i] = NULL;
        }
    }
    for (i = 0; i < mesh->vertices.size(); i++) {
        if (mesh->vertices[i] == vSuppr) {
            delete mesh->vertices[i];
            mesh->vertices[i] = NULL;
        }
    }
}

static void compactMesh(Mesh* mesh)
{
    vector<HalfEdge*> newHe;
    vector<Face*> newFa;
    vector<Vertex*> newVe;
    unsigned int i;

    for (i = 0; i < mesh->halfedges.size(); i++)
        if (mesh->halfedges[i] != NULL) newHe.push_back(mesh->halfedges[i]);
    for (i = 0; i < mesh->faces.size(); i++)
        if (mesh->faces[i] != NULL) newFa.push_back(mesh->faces[i]);
    for (i = 0; i < mesh->vertices.size(); i++)
        if (mesh->vertices[i] != NULL) newVe.push_back(mesh->vertices[i]);

    mesh->halfedges = newHe;
    mesh->faces = newFa;
    mesh->vertices = newVe;

    for (i = 0; i < mesh->vertices.size(); i++) mesh->vertices[i]->index = (int)i;
    for (i = 0; i < mesh->halfedges.size(); i++) mesh->halfedges[i]->index = (int)i;
    for (i = 0; i < mesh->faces.size(); i++) mesh->faces[i]->index = (int)i;
}

// --- Simplification par collapse de la plus courte arete ---
void Mesh::simplify()
{
    triangulate();

    int cible = (int)vertices.size() / 2;
    if (cible < 1) cible = 1;

    int iter;
    for (iter = 0; iter < cible; iter++) {
        HalfEdge* meilleure = NULL;
        double longueurMin = numeric_limits<double>::max();

        unsigned int i;
        for (i = 0; i < halfedges.size(); i++) {
            HalfEdge* he = halfedges[i];
            if (he == NULL || he->twin == NULL) continue;
            if (he->face == NULL || he->twin->face == NULL) continue;
            if (he > he->twin) continue;

            double dx = he->source->point->X - he->twin->source->point->X;
            double dy = he->source->point->Y - he->twin->source->point->Y;
            double dz = he->source->point->Z - he->twin->source->point->Z;
            double len2 = dx * dx + dy * dy + dz * dz;

            if (len2 < longueurMin) {
                longueurMin = len2;
                meilleure = he;
            }
        }

        if (meilleure == NULL) break;
        collapseEdge(this, meilleure);
    }

    compactMesh(this);
    computeNormals();
}

// --- Triangulation ear-clipping (convexe et concave) ---
