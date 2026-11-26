/*
compile: g++ main.cpp -o motor -lglut -lGLU -lGL
./motor*
*/

#include <GL/freeglut.h>
#include <GL/glu.h>
#include "lang.h"

int lastTime = 0;

void dibujar() {

    glClearColor(bgR, bgG, bgB, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60, 800.0 / 600.0, 0.1, 100);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glRotatef(-camPitch, 1, 0, 0);
    glRotatef(-camYaw,   0, 1, 0);
    glTranslatef(-camX, -camY, -camZ);

    drawScene();
    drawTexts();
    glutSwapBuffers();

}

void update() {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastTime) / 1000.0f;
    lastTime = now;

    updateGame(dt);
    glutPostRedisplay();
}

void keyDown(unsigned char key, int x, int y) {
    if (key == 27) glutLeaveMainLoop();
    keyPressed(key);

    if (key == 9) {
        mouseLookOn = !mouseLookOn;
        glutSetCursor(mouseLookOn ? GLUT_CURSOR_NONE : GLUT_CURSOR_INHERIT);
    }
}

void keyUp(unsigned char key, int x, int y) {
    keyReleased(key);
}

void mouseMove(int x, int y) {
    if (!mouseLookOn) return;
    int cx = glutGet(GLUT_WINDOW_WIDTH) / 2;
    int cy = glutGet(GLUT_WINDOW_HEIGHT) / 2;
    int dx = x - cx, dy = y - cy;
    if (dx == 0 && dy == 0) return;

    lookAround(dx, dy);
    glutWarpPointer(cx, cy);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Engine");

    glEnable(GL_DEPTH_TEST);
    loadGame(argc > 1 ? argv[1] : "game.o3d");

    glutDisplayFunc(dibujar);
    glutIdleFunc(update);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutPassiveMotionFunc(mouseMove);
    glutMotionFunc(mouseMove);

    if (mouseLookOn) {
        glutSetCursor(GLUT_CURSOR_NONE);
        glutWarpPointer(glutGet(GLUT_WINDOW_WIDTH) / 2, glutGet(GLUT_WINDOW_HEIGHT) / 2);
    }

    glutIgnoreKeyRepeat(1);
    lastTime = glutGet(GLUT_ELAPSED_TIME);
    glutMainLoop();
}
