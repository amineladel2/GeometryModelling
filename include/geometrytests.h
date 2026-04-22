#ifndef GEOMETRY_TESTS_H
#define GEOMETRY_TESTS_H

class Mesh;

// Tests automatiques demandes dans le cours (half-edge, triangulation, normales)
void testHalfEdges(Mesh* mesh);
void testTriangulation(Mesh* mesh);
void testNormals(Mesh* mesh);
void runAllTests(Mesh* mesh);

#endif
