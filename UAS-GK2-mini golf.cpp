#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#else
#include <glut.h>
#endif

#include <cmath>
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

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

float cloudOffsetX = 0.0f;
float cloudOffsetZ = 0.0f;
float cloudBreath = 1.0f;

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
    glClearColor(0.48f, 0.78f, 0.96f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);

    GLfloat lightPos[] = { 0.0f, 10.0f, 0.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
}

// ==========================================
// RENDER GUGUSAN AWAN DI BAWAH LAPANGAN
// ==========================================
void drawCloudCluster(float x, float y, float z, float size, float rotation) {
    GLfloat cloudEmission[] = { 0.45f, 0.45f, 0.45f, 1.0f };
    GLfloat noEmission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_EMISSION, cloudEmission);

    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(rotation, 0.0f, 1.0f, 0.0f);

    glColor4f(1.0f, 1.0f, 1.0f, 0.24f);
    glPushMatrix();
    glScalef(1.15f, 0.38f, 1.2f);
    glutSolidSphere(size, 16, 12);
    glPopMatrix();

    glColor4f(1.0f, 1.0f, 1.0f, 0.27f);
    glPushMatrix();
    glTranslatef(-size * 0.42f, size * 0.05f, -size * 0.12f);
    glScalef(0.78f, 0.42f, 0.76f);
    glutSolidSphere(size, 16, 12);
    glPopMatrix();

    glColor4f(1.0f, 1.0f, 1.0f, 0.29f);
    glPushMatrix();
    glTranslatef(size * 0.46f, size * 0.08f, size * 0.13f);
    glScalef(0.84f, 0.45f, 0.78f);
    glutSolidSphere(size, 16, 12);
    glPopMatrix();

    glColor4f(1.0f, 1.0f, 1.0f, 0.31f);
    glPushMatrix();
    glTranslatef(-size * 0.12f, size * 0.16f, size * 0.5f);
    glScalef(0.72f, 0.4f, 0.7f);
    glutSolidSphere(size, 16, 12);
    glPopMatrix();

    glColor4f(1.0f, 1.0f, 1.0f, 0.34f);
    glPushMatrix();
    glTranslatef(size * 0.16f, size * 0.12f, -size * 0.54f);
    glScalef(0.73f, 0.43f, 0.72f);
    glutSolidSphere(size, 16, 12);
    glPopMatrix();

    glColor4f(1.0f, 1.0f, 1.0f, 0.38f);
    glPushMatrix();
    glTranslatef(size * 0.18f, size * 0.25f, -size * 0.08f);
    glScalef(0.58f, 0.5f, 0.58f);
    glutSolidSphere(size, 16, 12);
    glPopMatrix();

    glPopMatrix();
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
}

void drawCloudScenery(float fieldWidth, float fieldLength) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    GLfloat previousSpecular[4];
    glGetMaterialfv(GL_FRONT, GL_SPECULAR, previousSpecular);
    GLfloat noSpec[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    GLfloat noEmission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, noSpec);

    float halfWidth = fieldWidth * 0.5f;
    float halfLength = fieldLength * 0.5f;
    const float wallEdgeX = halfWidth + wallThickness * 0.5f;
    const float wallEdgeZ = halfLength + wallThickness * 0.5f;
    const float cloudSize = 0.85f * cloudBreath;
    const float edgeFogSize = 0.76f * cloudBreath;

    // Tiga gugusan rendah membentuk awan di bawah pulau lapangan.
    drawCloudCluster(-halfWidth * 0.56f + cloudOffsetX, -0.95f,
        -halfLength * 0.32f + cloudOffsetZ, 1.05f * cloudBreath, 18.0f);
    drawCloudCluster(halfWidth * 0.52f + cloudOffsetX, -1.1f,
        halfLength * 0.28f + cloudOffsetZ, 0.95f * cloudBreath, -24.0f);
    drawCloudCluster(-halfWidth * 0.3f + cloudOffsetX, -0.58f,
        halfLength * 0.5f + cloudOffsetZ, 0.78f * cloudBreath, 43.0f);

    // Empat kabut kecil yang asimetris hanya menyentuh bibir beberapa sisi.
    drawCloudCluster(-wallEdgeX - 0.2f + cloudOffsetX, 0.12f,
        -halfLength * 0.3f + cloudOffsetZ, edgeFogSize, -12.0f);
    drawCloudCluster(wallEdgeX + 0.24f + cloudOffsetX, 0.22f,
        halfLength * 0.34f + cloudOffsetZ, edgeFogSize * 0.9f, 18.0f);
    drawCloudCluster(-halfWidth * 0.32f + cloudOffsetX, 0.08f,
        -wallEdgeZ - 0.2f + cloudOffsetZ, edgeFogSize * 0.82f, 82.0f);
    drawCloudCluster(wallEdgeX + 0.16f + cloudOffsetX, 0.18f,
        wallEdgeZ + 0.16f + cloudOffsetZ, edgeFogSize * 0.7f, 43.0f);

    // Dua belas gugusan ringan menyebar di ruang langit sekitar lapangan.
    static const float distantClouds[][5] = {
        { -8.8f, -2.6f, -5.7f, 1.45f,  16.0f },
        {  8.7f, -2.2f, -6.4f, 1.20f, -28.0f },
        { -7.3f,  0.6f,  4.6f, 1.10f,  38.0f },
        {  7.5f,  0.35f, 5.2f, 1.35f, -16.0f },
        { -4.3f, -2.5f, -9.2f, 1.55f,  52.0f },
        {  4.6f, -0.8f, -8.7f, 0.95f, -35.0f },
        { -9.2f, -2.7f,  1.7f, 1.20f,  22.0f },
        {  9.3f, -1.2f,  0.5f, 1.45f, -42.0f },
        { -6.0f, -1.8f,  8.4f, 0.85f,  -8.0f },
        {  6.7f, -1.4f,  9.1f, 1.60f,  31.0f },
        { -2.8f,  0.1f,  7.8f, 1.00f, -25.0f },
        {  2.4f, -2.0f,  9.4f, 1.30f,  44.0f }
    };

    for (int i = 0; i < 12; ++i) {
        float drift = 0.7f + 0.06f * (i % 4);
        drawCloudCluster(
            distantClouds[i][0] + cloudOffsetX * drift,
            distantClouds[i][1],
            distantClouds[i][2] + cloudOffsetZ * drift,
            distantClouds[i][3] * cloudBreath,
            distantClouds[i][4]);
    }

    glMaterialfv(GL_FRONT, GL_SPECULAR, previousSpecular);
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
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
    static float cloudAnimationPhase = 0.0f;
    cloudAnimationPhase += 0.016f;
    cloudOffsetX = std::sin(cloudAnimationPhase) * 0.045f;
    cloudOffsetZ = std::cos(cloudAnimationPhase * 0.72f) * 0.05f;
    cloudBreath = 1.0f + 0.025f * std::sin(cloudAnimationPhase * 0.9f);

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

    // Render kabut setelah objek solid agar transparansi tidak menutupi objek penting.
    drawCloudScenery(curW, curL);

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
    glutCreateWindow("Cloud Mini Golf 3D - Complete with Wall Bounce");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(0, updatePhysics, 0);

    glutMainLoop();
    return 0;
}