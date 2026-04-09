#include "halfedge.h"
#include <cstddef>

HalfEdge::HalfEdge()
{
    source = NULL;
    face = NULL;
    next = NULL;
    prev = NULL;
    twin = NULL;
    index = 0;
}

HalfEdge::~HalfEdge()
{
}
