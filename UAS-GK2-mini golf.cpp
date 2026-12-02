#include <glut.h>
#include <cmath>
#include <iostream>

#define M_PI 3.14159265358979323846

// ==========================================
// VARIABEL GLOBAL & STATE
// ==========================================

// Posisi & Status Bola
float ballX = 0.0f, ballZ = 2.0f;
float ballVx = 0.0f, ballVz = 0.0f;
float ballRadius = 0.15f;
bool isMoving = false;

// Sudut Bidik (Aim) & Kekuatan Pukul
float aimAngle = 0.0f;
float power = 0.25f;          // Kecepatan awal pukulan (sedikit dinaikkan agar pantulan terlihat jelas)
float bounceDamping = 0.8f;   // Koefisien kelentingan pantulan (80% energi terjaga saat memantul)

// VARIABEL ANIMASI TONGKAT PUTTER
int swingState = 0;      // 0: Diam, 1: Tarik ke belakang, 2: Ayun memukul, 3: Follow-through
float swingAngle = 0.0f; // Sudut ayunan tongkat (derajat)

// Variabel Bentuk & Ukuran Lapangan (Skalasi Interaktif)
int fieldShapeMode = 0;  // 0: Persegi Panjang, 1: Kotak Lebar, 2: Lorong Panjang
float fieldScale = 1.0f;

float baseFieldWidth = 3.0f;
float baseFieldLength = 6.0f;
float wallThickness = 0.2f;
float wallHeight = 0.4f;

// Posisi Lubang
float holeX = 0.0f, holeZ = -2.0f;
float holeRadius = 0.25f;

// Posisi Kamera (Orbit System)
float camAngle = 0.0f;
float camRadius = 8.0f;
float camHeight = 6.0f;

// ==========================================
// HELPER: DIMENSI AKTIF LAPANGAN
// ==========================================
float getCurrentWidth() {
    float shapeMultX = 1.0f;
    if (fieldShapeMode == 1) shapeMultX = 1.6f;
    if (fieldShapeMode == 2) shapeMultX = 0.7f;
    return baseFieldWidth * shapeMultX * fieldScale;
}

float getCurrentLength() {
    float shapeMultZ = 1.0f;
    if (fieldShapeMode == 1) shapeMultZ = 0.8f;
    if (fieldShapeMode == 2) shapeMultZ = 1.3f;
    return baseFieldLength * shapeMultZ * fieldScale;
}

// ==========================================
// INISIALISASI OPENGL
// ==========================================
void init() {
    glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);

    GLfloat lightPos[] = { 0.0f, 10.0f, 0.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
}

// ==========================================
// FUNGSI RENDER TONGKAT PUTTER (HIERARCHICAL)
// ==========================================
void drawPutter() {
    if (isMoving && swingState == 0) return;

    float shaftLength = 1.6f;

    glPushMatrix();
    glTranslatef(ballX, 0.0f, ballZ);
    glRotatef(aimAngle, 0.0f, 1.0f, 0.0f);
    glTranslatef(0.22f, 0.0f, 0.0f);
    glTranslatef(0.0f, shaftLength, 0.0f);
    glRotatef(swingAngle, 1.0f, 0.0f, 0.0f);

    // Gagang Tongkat (Silinder)
    glPushMatrix();
    glColor3f(0.75f, 0.75f, 0.8f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* shaft = gluNewQuadric();
    gluCylinder(shaft, 0.025f, 0.025f, shaftLength - 0.05f, 16, 1);
    gluDeleteQuadric(shaft);
    glPopMatrix();

    // Grip Atas (Silinder Hitam)
    glPushMatrix();
    glColor3f(0.1f, 0.1f, 0.1f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadric* grip = gluNewQuadric();
    gluCylinder(grip, 0.035f, 0.035f, 0.35f, 16, 1);
    gluDeleteQuadric(grip);
    glPopMatrix();

    // Kepala Pemukul / Putter Head (Balok / Skalasi)
    glPushMatrix();
    glTranslatef(-0.18f, -(shaftLength - 0.08f), -ballRadius - 0.06f);
    glScalef(0.38f, 0.12f, 0.10f);
    glColor3f(0.2f, 0.2f, 0.25f);
    glutSolidCube(1.0f);
    glPopMatrix();

    glPopMatrix();
}

// ==========================================
// LOGIKA FISIKA, PANTULAN & ANIMASI TIMER
// ==========================================
void updatePhysics(int value) {
    float curW = getCurrentWidth();
    float curL = getCurrentLength();
    holeZ = -(curL / 2.0f) + 1.0f;

    // 1. UPDATE ANIMASI AYUNAN TONGKAT
    if (swingState == 1) {
        swingAngle -= 2.5f;
        if (swingAngle <= -35.0f) swingState = 2;
    }
    else if (swingState == 2) {
        swingAngle += 7.0f;
        if (swingAngle >= 0.0f) {
            float rad = aimAngle * M_PI / 180.0f;
            ballVx = -std::sin(rad) * power;
            ballVz = -std::cos(rad) * power;
            isMoving = true;
            swingState = 3;
        }
    }
    else if (swingState == 3) {
        swingAngle += 3.0f;
        if (swingAngle >= 25.0f) {
            swingAngle = 0.0f;
            swingState = 0;
        }
    }

    // 2. UPDATE PERGERAKAN & PANTULAN BOLA
    if (isMoving) {
        // Translasi Posisi Bola
        ballX += ballVx;
        ballZ += ballVz;

        // Perlambatan / Friksi Rumput
        ballVx *= 0.98f;
        ballVz *= 0.98f;

        // Batas Berhenti Bola
        if (std::abs(ballVx) < 0.001f && std::abs(ballVz) < 0.001f) {
            ballVx = 0.0f;
            ballVz = 0.0f;
            isMoving = false;
        }

        // --- LOGIKA PANTULAN DINDING (WALL BOUNCE) ---
        float maxX = (curW / 2.0f) - (wallThickness / 2.0f) - ballRadius;
        float maxZ = (curL / 2.0f) - (wallThickness / 2.0f) - ballRadius;

        // Pantulan Dinding Kanan & Kiri (Membalikkan Vektor X)
        if (ballX > maxX) {
            ballX = maxX;
            ballVx = -ballVx * bounceDamping;
        }
        else if (ballX < -maxX) {
            ballX = -maxX;
            ballVx = -ballVx * bounceDamping;
        }

        // Pantulan Dinding Belakang & Depan (Membalikkan Vektor Z)
        if (ballZ > maxZ) {
            ballZ = maxZ;
            ballVz = -ballVz * bounceDamping;
        }
        else if (ballZ < -maxZ) {
            ballZ = -maxZ;
            ballVz = -ballVz * bounceDamping;
        }

        // --- DETEKSI BOLA MASUK LUBANG ---
        float distToHole = std::sqrt(std::pow(ballX - holeX, 2) + std::pow(ballZ - holeZ, 2));
        if (distToHole < (holeRadius - ballRadius / 2.0f)) {
            std::cout << "GOAL!! Bola Masuk Lubang!" << std::endl;
            ballX = 0.0f;
            ballZ = (curL / 2.0f) - 1.0f;
            ballVx = 0.0f;
            ballVz = 0.0f;
            isMoving = false;
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, updatePhysics, 0);
}

// ==========================================
// RENDER TAMPILAN (DISPLAY)
// ==========================================
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float camX = camRadius * std::sin(camAngle * M_PI / 180.0f);
    float camZ = camRadius * std::cos(camAngle * M_PI / 180.0f);
    gluLookAt(camX, camHeight, camZ, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);

    float curW = getCurrentWidth();
    float curL = getCurrentLength();

    // 1. RENDER LAPANGAN
    glColor3f(0.1f, 0.7f, 0.2f);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-curW / 2.0f, 0.0f, -curL / 2.0f);
    glVertex3f(curW / 2.0f, 0.0f, -curL / 2.0f);
    glVertex3f(curW / 2.0f, 0.0f, curL / 2.0f);
    glVertex3f(-curW / 2.0f, 0.0f, curL / 2.0f);
    glEnd();

    // 2. RENDER DINDING (Skalasi Dinamis)
    glColor3f(0.5f, 0.25f, 0.05f);
    glPushMatrix();
    glTranslatef(0.0f, wallHeight / 2.0f, -curL / 2.0f);
    glScalef(curW + wallThickness, wallHeight, wallThickness);
    glutSolidCube(1.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, wallHeight / 2.0f, curL / 2.0f);
    glScalef(curW + wallThickness, wallHeight, wallThickness);
    glutSolidCube(1.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-curW / 2.0f, wallHeight / 2.0f, 0.0f);
    glScalef(wallThickness, wallHeight, curL);
    glutSolidCube(1.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(curW / 2.0f, wallHeight / 2.0f, 0.0f);
    glScalef(wallThickness, wallHeight, curL);
    glutSolidCube(1.0f);
    glPopMatrix();

    // 3. RENDER LUBANG & TIANG BENDERA
    glPushMatrix();
    glTranslatef(holeX, 0.01f, holeZ);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glColor3f(0.0f, 0.0f, 0.0f);
    GLUquadric* holeQuad = gluNewQuadric();
    gluDisk(holeQuad, 0, holeRadius, 32, 1);
    gluDeleteQuadric(holeQuad);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(holeX, 0.75f, holeZ);
    glScalef(0.05f, 1.5f, 0.05f);
    glColor3f(0.8f, 0.8f, 0.8f);
    glutSolidCube(1.0f);
    glPopMatrix();

    // 4. RENDER BOLA
    glPushMatrix();
    glTranslatef(ballX, ballRadius, ballZ);
    glColor3f(1.0f, 1.0f, 1.0f);
    glutSolidSphere(ballRadius, 20, 20);
    glPopMatrix();

    // 5. RENDER TONGKAT PUTTER BERANIMASI
    drawPutter();

    // 6. INDIKATOR GARIS BIDIKAN
    if (!isMoving && swingState == 0) {
        float rad = aimAngle * M_PI / 180.0f;
        float dirX = -std::sin(rad);
        float dirZ = -std::cos(rad);

        glDisable(GL_LIGHTING);
        glColor3f(1.0f, 0.0f, 0.0f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex3f(ballX, 0.05f, ballZ);
        glVertex3f(ballX + dirX * 1.0f, 0.05f, ballZ + dirZ * 1.0f);
        glEnd();
        glEnable(GL_LIGHTING);
    }

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    float aspect = (float)w / (float)h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, aspect, 0.1f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
}

// ==========================================
// KONTROL KEYBOARD
// ==========================================
void keyboard(unsigned char key, int x, int y) {
    switch (key) {
    case ' ': // Mulai animasi pukulan tongkat
        if (!isMoving && swingState == 0) {
            swingState = 1;
        }
        break;

        // Ubah Bentuk & Ukuran Lapangan
    case 'm': case 'M':
        fieldShapeMode = (fieldShapeMode + 1) % 3;
        ballX = 0.0f;
        ballZ = (getCurrentLength() / 2.0f) - 1.0f;
        ballVx = 0; ballVz = 0; isMoving = false; swingState = 0; swingAngle = 0.0f;
        break;

    case 'g': case 'G':
        if (fieldScale < 1.8f) fieldScale += 0.1f;
        ballX = 0.0f;
        ballZ = (getCurrentLength() / 2.0f) - 1.0f;
        break;

    case 'h': case 'H':
        if (fieldScale > 0.6f) fieldScale -= 0.1f;
        ballX = 0.0f;
        ballZ = (getCurrentLength() / 2.0f) - 1.0f;
        break;

        // Kontrol Kamera WASD
    case 'a': case 'A': camAngle -= 5.0f; break;
    case 'd': case 'D': camAngle += 5.0f; break;
    case 'w': case 'W': camHeight += 0.5f; break;
    case 's': case 'S': camHeight -= 0.5f; break;
    }
}

void specialKeys(int key, int x, int y) {
    if (!isMoving && swingState == 0) {
        switch (key) {
        case GLUT_KEY_LEFT:  aimAngle += 3.0f; break;
        case GLUT_KEY_RIGHT: aimAngle -= 3.0f; break;
        }
    }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Mini Golf 3D - Complete with Wall Bounce");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(0, updatePhysics, 0);

    glutMainLoop();
    return 0;
}