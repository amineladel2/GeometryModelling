#include <GL/glew.h>
#include <sstream>
#include <limits>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "mesh.h"
#include "geometrytests.h"
#include "viewer.h"

using namespace std;

// IDs du menu (numeros simples pour debutant)
enum {
    MENU_SHADING = 1, MENU_MESH, MENU_WIREFRAME, MENU_VERTICES, MENU_NORMALS, MENU_SILHOUETTE,
    MENU_CATMULL, MENU_INFLATE, MENU_SIMPLIFY,
    MENU_EDGE, MENU_FACE, MENU_VERTEX, MENU_CLEAR,
    MENU_TRIANGULATE, MENU_REVOLUTION, MENU_EXIT
};

void clearSelection()
{
    closest_edge = NULL;
    closest_vertex = NULL;
    closest_face = NULL;
    pickedpoint = NULL;
}

void menu(int item)
{
    switch (item) {
    case MENU_TRIANGULATE:
        mesh->triangulate();
        mesh->computeNormals();
        makeBuffers(mesh);
        break;

    case MENU_SHADING:
        smooth = !smooth;
        break;

    case MENU_MESH:
        drawmesh = !drawmesh;
        break;

    case MENU_VERTICES:
        drawmeshvertices = !drawmeshvertices;
        break;

    case MENU_WIREFRAME:
        drawwireframe = !drawwireframe;
        break;

    case MENU_NORMALS:
        drawnormals = !drawnormals;
        break;

    case MENU_SILHOUETTE:
        drawsilhouette = !drawsilhouette;
        break;

    case MENU_CLEAR:
        clearSelection();
        break;

    case MENU_EDGE:
        if (pickedpoint == NULL) break;
        closest_edge = mesh->halfedges[0];
        {
            double minDist = numeric_limits<double>::max();
            unsigned int i;
            for (i = 0; i < mesh->halfedges.size(); i++) {
                HalfEdge* e = mesh->halfedges[i];
                if (e->twin == NULL) continue;
                double d = pickedpoint->dist(e->source->point, e->twin->source->point);
                if (d < minDist) { minDist = d; closest_edge = e; }
            }
        }
        break;

    case MENU_VERTEX:
        if (pickedpoint == NULL) break;
        closest_vertex = mesh->vertices[0];
        {
            double minDist = numeric_limits<double>::max();
            unsigned int i;
            for (i = 0; i < mesh->vertices.size(); i++) {
                double d = pickedpoint->dist(*(mesh->vertices[i]->point));
                if (d < minDist) { minDist = d; closest_vertex = mesh->vertices[i]; }
            }
        }
        break;

    case MENU_INFLATE:
    {
        unsigned int i;
        for (i = 0; i < mesh->vertices.size(); i++)
            *(mesh->vertices[i]->point) = *(mesh->vertices[i]->point) + *(mesh->vertices[i]->normal) * 0.01;
        makeBuffers(mesh);
        break;
    }

    case MENU_CATMULL:
        mesh->subdivisionCatmullClark();
        clearSelection();
        mesh->computeNormals();
        makeBuffers(mesh);
        break;

    case MENU_SIMPLIFY:
        mesh->simplify();
        makeBuffers(mesh);
        break;

    case MENU_REVOLUTION:
    {
        vector<Point3D> profil;
        profil.push_back(Point3D(0.2, 0.0, 0));
        profil.push_back(Point3D(0.4, 0.2, 0));
        profil.push_back(Point3D(0.55, 0.45, 0));
        profil.push_back(Point3D(0.6, 0.75, 0));
        profil.push_back(Point3D(0.45, 1.05, 0));
        profil.push_back(Point3D(0.5, 1.3, 0));
        profil.push_back(Point3D(0.7, 1.6, 0));
        profil.push_back(Point3D(0.4, 2.0, 0));
        mesh->buildRevolutionSurface(profil, 24);
        mesh->computeNormals();
        makeBuffers(mesh);
        break;
    }

    case MENU_EXIT:
        mesh->clear();
        glDeleteBuffers(10, &buffers[0]);
        glDeleteVertexArrays(10, &vaos[0]);
        exit(0);
        break;
    }
    glutPostRedisplay();
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glViewport(0, 0, Glut_w, Glut_h);

    glm::mat4 proj = glm::perspective(glm::radians(fovy), (float)Glut_w / (float)Glut_h, zNear, zFar);
    glUniformMatrix4fv(glGetUniformLocation(shaderprogram, "myprojection_matrix"), 1, GL_FALSE, &proj[0][0]);

    glm::mat4 view = glm::lookAt(
        glm::vec3(camera_eye.X, camera_eye.Y, camera_eye.Z),
        glm::vec3(camera_eye.X + camera_forward.dX, camera_eye.Y + camera_forward.dY, camera_eye.Z + camera_forward.dZ),
        glm::vec3(camera_up.dX, camera_up.dY, camera_up.dZ));
    glUniformMatrix4fv(glGetUniformLocation(shaderprogram, "myview_matrix"), 1, GL_FALSE, &view[0][0]);

    glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(view)));
    glUniformMatrix3fv(glGetUniformLocation(shaderprogram, "mynormal_matrix"), 1, GL_FALSE, &normalMat[0][0]);

    vector<GLfloat> color(4);

    // Dessin du maillage
    if ((drawmesh && vaos[VAO_TRIANGLES_NORMSPERVERTEX]) || drawsilhouette) {
        glLineWidth(1.0);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(2.0f, 2.0f);
        if (drawsilhouette && !drawmesh)
            glUniform1i(glGetUniformLocation(shaderprogram, "type"), 1);
        if (drawmesh)
            color[0] = 0.4f, color[1] = 0.8f, color[2] = 0.4f, color[3] = 1.0f;
        else
            color[0] = 1.0f, color[1] = 1.0f, color[2] = 1.0f, color[3] = 1.0f;
        glUniform4fv(glGetUniformLocation(shaderprogram, "kd"), 1, &color[0]);

        if (smooth) {
            glBindVertexArray(vaos[VAO_TRIANGLES_NORMSPERVERTEX]);
            glDrawArrays(GL_TRIANGLES, 0, num_triangles * 3);
        } else {
            glBindVertexArray(vaos[VAO_TRIANGLES_NORMSPERFACE]);
            glDrawArrays(GL_TRIANGLES, 0, num_triangles * 3);
        }
        glBindVertexArray(0);
        glUniform1i(glGetUniformLocation(shaderprogram, "type"), 0);
        glDisable(GL_POLYGON_OFFSET_FILL);
    }

    if (drawmeshvertices && vaos[VAO_VERTICES]) {
        glPointSize(4.0);
        color[0] = 0.0f; color[1] = 0.0f; color[2] = 0.0f; color[3] = 1.0f;
        glUniform4fv(glGetUniformLocation(shaderprogram, "kd"), 1, &color[0]);
        glBindVertexArray(vaos[VAO_VERTICES]);
        glDrawElements(GL_POINTS, mesh->vertices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    if (drawwireframe && vaos[VAO_EDGES]) {
        glLineWidth(2.0);
        color[0] = 0.0f; color[1] = 0.0f; color[2] = 0.0f; color[3] = 1.0f;
        glUniform4fv(glGetUniformLocation(shaderprogram, "kd"), 1, &color[0]);
        glBindVertexArray(vaos[VAO_EDGES]);
        glDrawElements(GL_LINES, mesh->halfedges.size() * 2, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    // Silhouette (devoir obligatoire)
    if (drawsilhouette) {
        glLineWidth(4.0);
        color[0] = 1.0f; color[1] = 0.0f; color[2] = 0.0f; color[3] = 1.0f;
        glUniform4fv(glGetUniformLocation(shaderprogram, "kd"), 1, &color[0]);

        vector<GLuint> silEdges;
        unsigned int i;
        for (i = 0; i < mesh->halfedges.size(); i++) {
            HalfEdge* e = mesh->halfedges[i];
            if (e->twin == NULL) continue;
            Vertex* v1 = e->source;
            Vertex* v2 = e->twin->source;

            Vector3D viewDir(camera_eye.X - v1->point->X,
                             camera_eye.Y - v1->point->Y,
                             camera_eye.Z - v1->point->Z);
            double d1 = (*(e->face->normal)) * viewDir;
            double d2 = (*(e->twin->face->normal)) * viewDir;

            if (d1 * d2 <= 0.0) {
                silEdges.push_back(v1->index);
                silEdges.push_back(v2->index);
            }
        }

        GLuint buf;
        glGenBuffers(1, &buf);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buf);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, silEdges.size() * sizeof(GLuint), &silEdges[0], GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_VERTICES]);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_NORMALS_PERVERTEX]);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1);
        glDrawElements(GL_LINES, silEdges.size(), GL_UNSIGNED_INT, 0);
        glDeleteBuffers(1, &buf);
    }

    if (drawnormals && vaos[VAO_NORMALS]) {
        glLineWidth(1.0);
        color[0] = 0.2f; color[1] = 0.2f; color[2] = 0.2f; color[3] = 1.0f;
        glUniform4fv(glGetUniformLocation(shaderprogram, "kd"), 1, &color[0]);
        glBindVertexArray(vaos[VAO_NORMALS]);
        glDrawArrays(GL_LINES, 0, mesh->vertices.size() * 2);
        glBindVertexArray(0);
    }

    // Affichage des stats
    color[0] = 0.0f; color[1] = 0.0f; color[2] = 0.0f;
    draw_text(0.0f, 1.0f, 0, "Vertices:    " + to_string((long long)mesh->vertices.size()), color);
    draw_text(0.0f, 22.0f, 0, "Halfedges: " + to_string((long long)mesh->halfedges.size()), color);
    draw_text(0.0f, 41.0f, 0, "Faces:       " + to_string((long long)mesh->faces.size()), color);
    color[0] = 0.9f;
    draw_text(Glut_w - 150.0f, Glut_h - 20.0f, 0, "FPS:       " + to_string((long long)fps), color);

    glFlush();
}

void initMesh()
{
    clearSelection();
    cout << "Reading mesh from file...\n";
    mesh = new Mesh();
    if (mesh->readFile("cgear.obj")) {
        runAllTests(mesh);
        makeBuffers(mesh);
    }
}

int main(int argc, char* argv[])
{
    initInterface(argc, argv);
    initMesh();
    glutMainLoop();
    return 0;
}
