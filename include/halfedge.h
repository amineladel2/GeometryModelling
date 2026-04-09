#ifndef HALFEDGE_H
#define HALFEDGE_H

class Vertex;
class Face;

// Demi-arete : structure de donnees du cours
class HalfEdge
{
public:
    Vertex* source;
    Face* face;
    HalfEdge* next;
    HalfEdge* prev;
    HalfEdge* twin;
    int index;

    HalfEdge();
    ~HalfEdge();
};

#endif
