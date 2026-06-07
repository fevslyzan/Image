#include "glut.h"
#include "Matrix.h"

Matrix matrix;

void init() {
    matrix.readMatrixFromBMPFile("lena1_1.bmp");

    glClearColor(0, 0, 0, 0);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    int width = matrix.getWidth();
    int height = matrix.getHeight();

    // Настройка проекции для 4 изображений в ряд
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, width * 4, 0, height);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Изображение 1: Оригинал
    glRasterPos2i(0, 0);
    glDrawPixels(width, height, GL_RGB, GL_UNSIGNED_BYTE, matrix.getImageBuffer());

    // Изображение 2: Бинарное (чёрно-белое)
    glRasterPos2i(width, 0);
    glDrawPixels(width, height, GL_RGB, GL_UNSIGNED_BYTE, matrix.getBinaryBuffer());

    // Изображение 3: Эрозия (если хоть один сосед — чёрный)
    glRasterPos2i(width * 2, 0);
    glDrawPixels(width, height, GL_RGB, GL_UNSIGNED_BYTE, matrix.getErosionBuffer());

    // Изображение 4: Границы (пиксели, у которых есть сосед с другим значением)
    glRasterPos2i(width * 3, 0);
    glDrawPixels(width, height, GL_RGB, GL_UNSIGNED_BYTE, matrix.getBoundaryBuffer());

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glutSwapBuffers();
}

//void keyboard(unsigned char key, int x, int y) {
//    if (key == 27) exit(0);  // ESC - выход
//}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1200, 400);
    glutCreateWindow("Lab7");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    //glutKeyboardFunc(keyboard);

    glutMainLoop();
    return 0;
}