#pragma once
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>

inline void dibujarCubo(float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    // frente
    glNormal3f(0, 0, 1);
    glTexCoord2f(0,0); glVertex3f(-0.5f, -0.5f,  0.5f);
    glTexCoord2f(1,0); glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(1,1); glVertex3f( 0.5f,  0.5f,  0.5f);
    glTexCoord2f(0,1); glVertex3f(-0.5f,  0.5f,  0.5f);
    // atrás
    glNormal3f(0, 0, -1);
    glTexCoord2f(0,0); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(0,1); glVertex3f(-0.5f,  0.5f, -0.5f);
    glTexCoord2f(1,1); glVertex3f( 0.5f,  0.5f, -0.5f);
    glTexCoord2f(1,0); glVertex3f( 0.5f, -0.5f, -0.5f);
    // arriba
    glNormal3f(0, 1, 0);
    glTexCoord2f(0,0); glVertex3f(-0.5f,  0.5f, -0.5f);
    glTexCoord2f(0,1); glVertex3f(-0.5f,  0.5f,  0.5f);
    glTexCoord2f(1,1); glVertex3f( 0.5f,  0.5f,  0.5f);
    glTexCoord2f(1,0); glVertex3f( 0.5f,  0.5f, -0.5f);
    // abajo
    glNormal3f(0, -1, 0);
    glTexCoord2f(0,0); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1,0); glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(1,1); glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(0,1); glVertex3f(-0.5f, -0.5f,  0.5f);
    // derecha
    glNormal3f(1, 0, 0);
    glTexCoord2f(0,0); glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(0,1); glVertex3f( 0.5f,  0.5f, -0.5f);
    glTexCoord2f(1,1); glVertex3f( 0.5f,  0.5f,  0.5f);
    glTexCoord2f(1,0); glVertex3f( 0.5f, -0.5f,  0.5f);
    // izquierda
    glNormal3f(-1, 0, 0);
    glTexCoord2f(0,0); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1,0); glVertex3f(-0.5f, -0.5f,  0.5f);
    glTexCoord2f(1,1); glVertex3f(-0.5f,  0.5f,  0.5f);
    glTexCoord2f(0,1); glVertex3f(-0.5f,  0.5f, -0.5f);
    glEnd();
}

// Esfera
inline void dibujarEsfera(float radio, float r, float g, float b) {
    glColor3f(r, g, b);
    GLUquadric* q = gluNewQuadric();
    gluQuadricTexture(q, GL_TRUE);
    gluSphere(q, radio, 24, 24);
    gluDeleteQuadric(q);
}

// Cono con GLU
inline void dibujarCono(float radio, float alto, float r, float g, float b) {
    glColor3f(r, g, b);
    GLUquadric* q = gluNewQuadric();
    gluQuadricTexture(q, GL_TRUE);
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    glTranslatef(0, 0, -alto / 2);
    gluCylinder(q, radio, 0, alto, 24, 1);
    gluDeleteQuadric(q);
    glPopMatrix();
}

inline void dibujarPlano(float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glTexCoord2f(0,0); glVertex3f(-0.5f, 0, -0.5f);
    glTexCoord2f(0,1); glVertex3f(-0.5f, 0,  0.5f);
    glTexCoord2f(1,1); glVertex3f( 0.5f, 0,  0.5f);
    glTexCoord2f(1,0); glVertex3f( 0.5f, 0, -0.5f);
    glEnd();
}

inline void dibujarPiramide(float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_TRIANGLES);
    glNormal3f(0, 0.5f, 1);
    glTexCoord2f(0,0);    glVertex3f(-0.5f, -0.5f,  0.5f);
    glTexCoord2f(1,0);    glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(0.5f,1); glVertex3f(0, 0.5f, 0);

    glNormal3f(1, 0.5f, 0);
    glTexCoord2f(0,0);    glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(1,0);    glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(0.5f,1); glVertex3f(0, 0.5f, 0);

    glNormal3f(0, 0.5f, -1);
    glTexCoord2f(0,0);    glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(1,0);    glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(0.5f,1); glVertex3f(0, 0.5f, 0);

    glNormal3f(-1, 0.5f, 0);
    glTexCoord2f(0,0);    glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1,0);    glVertex3f(-0.5f, -0.5f,  0.5f);
    glTexCoord2f(0.5f,1); glVertex3f(0, 0.5f, 0);
    glEnd();

    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0);
    glTexCoord2f(0,0); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1,0); glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(1,1); glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(0,1); glVertex3f(-0.5f, -0.5f,  0.5f);
    glEnd();
}

// Cilindro
inline void dibujarCilindro(float radio, float alto, float r, float g, float b) {
    glColor3f(r, g, b);
    GLUquadric* q = gluNewQuadric();
    gluQuadricTexture(q, GL_TRUE);
    glPushMatrix();
    glRotatef(-90, 1, 0, 0);
    glTranslatef(0, 0, -alto / 2);
    gluCylinder(q, radio, radio, alto, 24, 1);
    gluDisk(q, 0, radio, 24, 1);
    glTranslatef(0, 0, alto);
    gluDisk(q, 0, radio, 24, 1);
    glPopMatrix();
    gluDeleteQuadric(q);
}