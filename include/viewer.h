#pragma once

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <GL/glew.h>
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/freeglut.h>
#endif
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "mesh.h"
#include "point3d.h"
#include "vector3d.h"

#ifdef __APPLE__
#define glGenVertexArrays glGenVertexArraysAPPLE
#define glBindVertexArray glBindVertexArrayAPPLE
#define glDeleteVertexArrays glDeleteVertexArraysAPPLE
#endif

using namespace std;

// Variables globales du viewer (style cours debutant)
Mesh* mesh;
Point3D* pickedpoint;
HalfEdge* closest_edge;
Vertex* closest_vertex;
Face* closest_face;

GLuint shaderprogram;
int Glut_w = 600, Glut_h = 400;

Point3D camera_eye(0, 0, 2);
Vector3D camera_up(0, 1, 0);
Vector3D camera_forward(0, 0, -1);

float fovy = 45.0f;
float zNear = 0.1f;
float zFar = 6000;

int frame = 0, timebase = 0;
float fps = 0;
int button_pressed = 0;
int GLUTmouse[2] = { 0, 0 };

#define NUM_BUFFERS 10
vector<GLuint> buffers(NUM_BUFFERS, 0);
vector<GLuint> vaos(NUM_BUFFERS, 0);
unsigned int num_triangles;

enum {
    BUFFER_VERTICES = 0, BUFFER_NORMALS_PERFACE, BUFFER_NORMALS_PERVERTEX,
    BUFFER_VERTICESFORNORMALDRAWING, BUFFER_INDICES_EDGES, BUFFER_INDICES_VERTICES
};
enum {
    VAO_TRIANGLES_NORMSPERVERTEX = 0, VAO_TRIANGLES_NORMSPERFACE,
    VAO_EDGES, VAO_VERTICES, VAO_NORMALS
};

bool smooth = false;
bool drawmesh = true;
bool drawwireframe = false;
bool drawmeshvertices = false;
bool drawsilhouette = false;
bool drawnormals = false;

void menu(int item);
void display();

// --- Preparation des buffers OpenGL ---
void makeBuffers(Mesh* m)
{
    vector<GLfloat> verts;
    vector<GLfloat> norms_per_face;
    vector<GLfloat> norms;
    vector<GLfloat> verts_and_normals;

    num_triangles = 0;
    unsigned int index = 0;

    unsigned int i;
    for (i = 0; i < m->faces.size(); i++) {
        HalfEdge* e = m->faces[i]->halfedge->next;
        do {
            verts.push_back((GLfloat)m->faces[i]->halfedge->source->point->X);
            verts.push_back((GLfloat)m->faces[i]->halfedge->source->point->Y);
            verts.push_back((GLfloat)m->faces[i]->halfedge->source->point->Z);
            m->faces[i]->halfedge->source->index = index;
            index++;

            verts.push_back((GLfloat)e->source->point->X);
            verts.push_back((GLfloat)e->source->point->Y);
            verts.push_back((GLfloat)e->source->point->Z);
            e->source->index = index;
            index++;

            verts.push_back((GLfloat)e->next->source->point->X);
            verts.push_back((GLfloat)e->next->source->point->Y);
            verts.push_back((GLfloat)e->next->source->point->Z);
            e->next->source->index = index;
            index++;

            norms_per_face.push_back((GLfloat)m->faces[i]->normal->dX);
            norms_per_face.push_back((GLfloat)m->faces[i]->normal->dY);
            norms_per_face.push_back((GLfloat)m->faces[i]->normal->dZ);
            norms_per_face.push_back((GLfloat)m->faces[i]->normal->dX);
            norms_per_face.push_back((GLfloat)m->faces[i]->normal->dY);
            norms_per_face.push_back((GLfloat)m->faces[i]->normal->dZ);
            norms_per_face.push_back((GLfloat)m->faces[i]->normal->dX);
            norms_per_face.push_back((GLfloat)m->faces[i]->normal->dY);
            norms_per_face.push_back((GLfloat)m->faces[i]->normal->dZ);

            norms.push_back((GLfloat)m->faces[i]->halfedge->source->normal->dX);
            norms.push_back((GLfloat)m->faces[i]->halfedge->source->normal->dY);
            norms.push_back((GLfloat)m->faces[i]->halfedge->source->normal->dZ);
            norms.push_back((GLfloat)e->source->normal->dX);
            norms.push_back((GLfloat)e->source->normal->dY);
            norms.push_back((GLfloat)e->source->normal->dZ);
            norms.push_back((GLfloat)e->next->source->normal->dX);
            norms.push_back((GLfloat)e->next->source->normal->dY);
            norms.push_back((GLfloat)e->next->source->normal->dZ);

            num_triangles++;
            e = e->next;
        } while (e->next != m->faces[i]->halfedge);
    }

    for (i = 0; i < m->vertices.size(); i++) {
        verts_and_normals.push_back((GLfloat)m->vertices[i]->point->X);
        verts_and_normals.push_back((GLfloat)m->vertices[i]->point->Y);
        verts_and_normals.push_back((GLfloat)m->vertices[i]->point->Z);
        verts_and_normals.push_back((GLfloat)(m->vertices[i]->point->X + m->vertices[i]->normal->dX / 20.0f));
        verts_and_normals.push_back((GLfloat)(m->vertices[i]->point->Y + m->vertices[i]->normal->dY / 20.0f));
        verts_and_normals.push_back((GLfloat)(m->vertices[i]->point->Z + m->vertices[i]->normal->dZ / 20.0f));
    }

    vector<GLuint> indices_edges;
    for (i = 0; i < m->halfedges.size(); i++) {
        if (m->halfedges[i] == NULL || m->halfedges[i]->next->next == NULL) continue;
        indices_edges.push_back(m->halfedges[i]->source->index);
        indices_edges.push_back(m->halfedges[i]->next->source->index);
    }

    vector<GLuint> indices_vertices;
    for (i = 0; i < m->vertices.size(); i++)
        indices_vertices.push_back(m->vertices[i]->index);

    glDeleteBuffers(NUM_BUFFERS, &buffers[0]);
    glDeleteVertexArrays(NUM_BUFFERS, &vaos[0]);
    buffers.assign(buffers.size(), 0);
    vaos.assign(vaos.size(), 0);
    glGenBuffers(NUM_BUFFERS, &buffers[0]);

    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_VERTICES]);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(GLfloat), &verts[0], GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_NORMALS_PERVERTEX]);
    glBufferData(GL_ARRAY_BUFFER, norms.size() * sizeof(GLfloat), &norms[0], GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_NORMALS_PERFACE]);
    glBufferData(GL_ARRAY_BUFFER, norms_per_face.size() * sizeof(GLfloat), &norms_per_face[0], GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_VERTICESFORNORMALDRAWING]);
    glBufferData(GL_ARRAY_BUFFER, verts_and_normals.size() * sizeof(GLfloat), &verts_and_normals[0], GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[BUFFER_INDICES_EDGES]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_edges.size() * sizeof(GLuint), &indices_edges[0], GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[BUFFER_INDICES_VERTICES]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_vertices.size() * sizeof(GLuint), &indices_vertices[0], GL_STATIC_DRAW);

    glGenVertexArrays(NUM_BUFFERS, &vaos[0]);

    glBindVertexArray(vaos[VAO_TRIANGLES_NORMSPERVERTEX]);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_VERTICES]);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_NORMALS_PERVERTEX]);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    glBindVertexArray(vaos[VAO_TRIANGLES_NORMSPERFACE]);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_VERTICES]);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_NORMALS_PERFACE]);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    glBindVertexArray(vaos[VAO_EDGES]);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_VERTICES]);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_NORMALS_PERVERTEX]);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[BUFFER_INDICES_EDGES]);
    glBindVertexArray(0);

    glBindVertexArray(vaos[VAO_VERTICES]);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_VERTICES]);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_NORMALS_PERVERTEX]);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[BUFFER_INDICES_VERTICES]);
    glBindVertexArray(0);

    glBindVertexArray(vaos[VAO_NORMALS]);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[BUFFER_VERTICESFORNORMALDRAWING]);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void draw_text(GLfloat x, GLfloat y, GLfloat z, string text, vector<GLfloat> color)
{
    glUseProgram(0);
    glColor3f(color[0], color[1], color[2]);
    glPushAttrib(GL_TRANSFORM_BIT | GL_VIEWPORT_BIT);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDepthRange(z, z);
    glViewport((int)x - 1, (int)y - 1, 2, 2);
    GLfloat fx = x - (int)x, fy = y - (int)y;
    glRasterPos4f(fx, fy, 0.0, 1.0);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glPopAttrib();
#ifdef __APPLE__
    for (int i = 0; i < (int)text.length(); i++)
        glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, text[i]);
#else
    glutBitmapString(GLUT_BITMAP_TIMES_ROMAN_24, (const unsigned char*)text.c_str());
#endif
    glUseProgram(shaderprogram);
}

bool PickedPoint(int x, int y)
{
    if (x < 0 || Glut_w <= x || y < 0 || Glut_h <= y) return false;

    const int SELECT_BUFFER_SIZE = 1024;
    GLuint select_buffer[SELECT_BUFFER_SIZE];
    GLint hits;
    glSelectBuffer(SELECT_BUFFER_SIZE, select_buffer);
    glRenderMode(GL_SELECT);
    glInitNames(); glPushName(0);

    GLint viewport[4];
    glViewport(0, 0, Glut_w, Glut_h);
    glGetIntegerv(GL_VIEWPORT, viewport);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPickMatrix((GLdouble)x, (GLdouble)y, 1, 1, viewport);
    gluPerspective(fovy, Glut_w / (float)Glut_h, zNear, zFar);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(camera_eye.X, camera_eye.Y, camera_eye.Z,
              camera_eye.X + camera_forward.dX, camera_eye.Y + camera_forward.dY, camera_eye.Z + camera_forward.dZ,
              camera_up.dX, camera_up.dY, camera_up.dZ);

    glLoadName(0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    int faceNum = 0;
    unsigned int i;
    for (i = 0; i < mesh->faces.size(); i++) {
        glLoadName(++faceNum);
        glBegin(GL_POLYGON);
        HalfEdge* e = mesh->faces[i]->halfedge;
        Vertex* v = e->source;
        glVertex3f((float)v->point->X, (float)v->point->Y, (float)v->point->Z);
        e = e->next; v = e->source;
        glVertex3f((float)v->point->X, (float)v->point->Y, (float)v->point->Z);
        e = e->next; v = e->source;
        glVertex3f((float)v->point->X, (float)v->point->Y, (float)v->point->Z);
        glEnd();
    }
    glFlush();
    hits = glRenderMode(GL_RENDER);

    int hit = 0;
    GLuint hit_z = 0xFFFFFFFF;
    GLuint* bufp = select_buffer;
    int h;
    for (h = 0; h < hits; h++) {
        GLuint numnames = *bufp++;
        GLuint z1 = *bufp++;
        GLuint z2 = *bufp++;
        while (numnames--) {
            if (z1 < hit_z) { hit = (int)*bufp; hit_z = z1 / 2 + z2 / 2; }
            bufp++;
        }
    }

    if (hit > 0) {
        closest_face = mesh->faces[hit - 1];
        if (pickedpoint != NULL) {
            GLdouble p[3];
            GLdouble mv[16], pr[16];
            GLint vp[16];
            glGetDoublev(GL_MODELVIEW_MATRIX, mv);
            glGetDoublev(GL_PROJECTION_MATRIX, pr);
            glGetIntegerv(GL_VIEWPORT, vp);
            double z = (double)hit_z / (double)0xFFFFFFFF;
            gluUnProject(x, y, z, mv, pr, vp, &p[0], &p[1], &p[2]);
            pickedpoint->X = p[0]; pickedpoint->Y = p[1]; pickedpoint->Z = p[2];
        }
        return true;
    }
    return false;
}

void mouse(int button, int state, int x, int y)
{
    button_pressed = (state == GLUT_DOWN) ? 1 : 0;
    GLUTmouse[0] = x;
    GLUTmouse[1] = Glut_h - y;

    if (state == GLUT_DOWN && button == GLUT_LEFT_BUTTON) {
        if (glutGetModifiers() == GLUT_ACTIVE_CTRL) {
            glUseProgram(0);
            pickedpoint = new Point3D();
            if (!PickedPoint(x, Glut_h - y)) { delete pickedpoint; pickedpoint = NULL; }
            glUseProgram(shaderprogram);
            menu(12); // MENU_VERTEX
        }
    }
    glutPostRedisplay();
}

void mousedrag(int x, int y)
{
    y = Glut_h - y;
    int dx = x - GLUTmouse[0];
    int dy = y - GLUTmouse[1];
    GLUTmouse[0] = x;
    GLUTmouse[1] = y;

    if (glutGetModifiers() == GLUT_ACTIVE_SHIFT) return;
    if ((dx == 0 && dy == 0) || !button_pressed) return;

    double vx = (double)dx / (double)Glut_w;
    double vy = (double)dy / (double)Glut_h;
    double theta = 4.0 * (fabs(vx) + fabs(vy));

    Vector3D camera_right = camera_forward.crossproduct(camera_up);
    camera_right.normalize();
    Vector3D moveDir = -camera_right * vx + -camera_up * vy;
    Vector3D rotAxis = moveDir.crossproduct(camera_forward);
    rotAxis.normalize();

    camera_forward.rotate(rotAxis, theta);
    camera_up.rotate(rotAxis, theta);
    camera_eye.rotate(rotAxis, theta);
    camera_up.normalize();
    camera_forward.normalize();
    glutPostRedisplay();
}

#ifndef __APPLE__
void mouseWheel(int button, int dir, int x, int y)
{
    if (dir > 0) camera_eye = camera_eye + camera_forward * 0.02;
    else camera_eye = camera_eye + -camera_forward * 0.02;
    glutPostRedisplay();
}
#endif

void keyboard2(int key, int x, int y)
{
    switch (key) {
    case GLUT_KEY_UP:   camera_eye = camera_eye + camera_forward * 0.01; break;
    case GLUT_KEY_DOWN: camera_eye = camera_eye + -camera_forward * 0.01; break;
    case GLUT_KEY_LEFT:
        camera_up.normalize();
        camera_forward.rotate(camera_up, 0.01);
        camera_forward.normalize();
        break;
    case GLUT_KEY_RIGHT:
        camera_up.normalize();
        camera_forward.rotate(camera_up, -0.01);
        camera_forward.normalize();
        break;
    }
    glutPostRedisplay();
}

void timerFunc(int lastTime)
{
    frame++;
    int time = glutGet(GLUT_ELAPSED_TIME);
    int diff = time - timebase;
    if (diff > 200) {
        fps = frame * 1000.0f / diff;
        timebase = time;
        frame = 0;
    }
    glutPostRedisplay();
    glutTimerFunc((1000 + lastTime - time) / 60, timerFunc, time);
}

void reshape(int width, int height)
{
    Glut_w = width;
    Glut_h = height;
    glutPostRedisplay();
}

void keyboard(unsigned char key, int x, int y)
{
    if (key == 27) {
        mesh->clear();
        glDeleteBuffers(10, &buffers[0]);
        glDeleteVertexArrays(10, &vaos[0]);
        exit(0);
    }
    glutPostRedisplay();
}

string textFileRead(const char* filename)
{
    string ret = "", str;
    ifstream in(filename);
    if (!in.is_open()) { cerr << "Unable to Open File " << filename << "\n"; throw 2; }
    getline(in, str);
    while (in) { ret += str + "\n"; getline(in, str); }
    return ret;
}

void shadererrors(GLint shader)
{
    GLint length; GLchar* log;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    log = new GLchar[length + 1];
    glGetShaderInfoLog(shader, length, &length, log);
    cout << "Compile Error, Log Below\n" << log << "\n";
    delete[] log;
}

void programerrors(GLint program)
{
    GLint length; GLchar* log;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    log = new GLchar[length + 1];
    glGetProgramInfoLog(program, length, &length, log);
    cout << "Compile Error, Log Below\n" << log << "\n";
    delete[] log;
}

GLuint initshaders(GLenum type, const char* filename)
{
    GLuint shader = glCreateShader(type);
    GLint compiled;
    string str = textFileRead(filename);
    GLchar* cstr = new GLchar[str.size() + 1];
    const GLchar* cstr2 = cstr;
    strncpy(cstr, str.c_str(), str.size() + 1);
    glShaderSource(shader, 1, &cstr2, NULL);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) { shadererrors(shader); throw 3; }
    delete[] cstr;
    return shader;
}

GLuint initprogram(GLuint vs, GLuint fs)
{
    GLuint program = glCreateProgram();
    GLint linked;
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked) glUseProgram(program);
    else { programerrors(program); throw 4; }
    return program;
}

void initInterface(int argc, char* argv[])
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGBA | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutCreateWindow("TP - Geometry Modelling");
    glewInit();
    glutReshapeWindow(Glut_w, Glut_h);
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(keyboard2);
    glutMotionFunc(mousedrag);
    glutMouseFunc(mouse);
#ifndef __APPLE__
    glutMouseWheelFunc(mouseWheel);
#endif
    glutTimerFunc(1000.0 / 60, timerFunc, 0);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearColor(1, 1, 1, 0);
    glEnable(GL_MULTISAMPLE);

    GLuint vs = initshaders(GL_VERTEX_SHADER, "shaders/Light.vert.glsl");
    GLuint fs = initshaders(GL_FRAGMENT_SHADER, "shaders/Light.frag.glsl");
    shaderprogram = initprogram(vs, fs);

    int sm1 = glutCreateMenu(menu);
    glutAddMenuEntry("Vertex-shading/face-shading", 1);
    glutAddMenuEntry("Mesh", 2);
    glutAddMenuEntry("Wireframe", 3);
    glutAddMenuEntry("Vertices", 4);
    glutAddMenuEntry("Normals", 5);
    glutAddMenuEntry("Silhouette", 6);

    int sm2 = glutCreateMenu(menu);
    glutAddMenuEntry("Catmull-Clark subdivision", 7);
    glutAddMenuEntry("Inflate", 8);
    glutAddMenuEntry("Simplification", 9);

    int sm3 = glutCreateMenu(menu);
    glutAddMenuEntry("Closest Edge", 10);
    glutAddMenuEntry("Closest Face", 11);
    glutAddMenuEntry("Closest Vertex", 12);
    glutAddMenuEntry("Clear", 13);

    int root = glutCreateMenu(menu);
    glutAddSubMenu("Draw", sm1);
    glutAddSubMenu("Mesh Operations", sm2);
    glutAddSubMenu("Select", sm3);
    glutAddMenuEntry("Triangulate", 14);
    glutAddMenuEntry("Revolution Surface", 15);
    glutAddMenuEntry("Exit", 16);
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}
