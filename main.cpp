// Bangladesh Countryside - Final Interactive OpenGL / FreeGLUT
// Controls: Click/T = Morning -> Sunset -> Night
// R = Rain | W = Wind | B = Rainbow | P = Pause | ESC = Exit
// Extras: banyan tree, egrets, jumping fish, lantern, rain ripples, storm clouds
// Extras: Lightning (rain), Rainbow (after rain), Kash phool, Sun rays, Mist, Chimney, River lantern reflection

#include <GL/glut.h>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <ctime>
#include <string>

const int W = 1000, H = 600;
const float PI = 3.14159265f;

// ---------------- STATE ----------------
float tod = 0, todTarget = 0;
float anim = 0, wind = 1, rainAmt = 0;
float lightning = 0, boltX[10];
float rainbowT = 0;

bool raining = false, paused = false;

float boat1X = -100, boat2X = W + 100;

struct Smoke { float x, y, life, size; };
struct Bird  { float x, y, s, phase; };
struct Cloud { float x, y, s; };
struct Drop  { float x, y, s; };
struct Duck  { float x, y, y0, s; };

struct Egret { float hx, hy, x, y, t; int state; };   // 0 stand, 1 fly away, 2 wait, 3 land

Egret egrets[2];

float fishP = -1, fishX = 0;
float splashX[2] = {0, 0}, splashT[2] = {2, 2};

std::vector<Smoke> smokes;

Bird birds[6];
Cloud clouds[4];
Drop drops[250];
const int NDUCK = 3;
Duck ducks[NDUCK];

const int NSTAR = 140;
float starX[NSTAR], starY[NSTAR], treeR[50];

// ---------------- HELPERS ----------------
float lerp(float a, float b, float t) { return a + (b - a) * t; }

float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

float mix3(float d, float s, float n) {
    return tod <= 1 ? lerp(d, s, tod) : lerp(s, n, tod - 1);
}

float nightF()  { return clampf((tod - .8f) / 1.2f, 0, 1); }
float sunsetF() { return clampf(1 - fabsf(tod - 1), 0, 1); }

void C(float dr, float dg, float db,
       float sr, float sg, float sb,
       float nr, float ng, float nb) {
    glColor3f(mix3(dr, sr, nr), mix3(dg, sg, ng), mix3(db, sb, nb));
}

void Cd(float r, float g, float b) {
    C(r, g, b,
      clampf(r * 1.05f + .08f, 0, 1), g * .78f, b * .55f,
      r * .25f, g * .28f, b * .45f);
}

void circle(float x, float y, float r, int n = 24) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= n; i++) {
        float a = 2 * PI * i / n;
        glVertex2f(x + r * cosf(a), y + r * sinf(a));
    }
    glEnd();
}

void ellipse(float x, float y, float rx, float ry, int n = 32) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= n; i++) {
        float a = 2 * PI * i / n;
        glVertex2f(x + rx * cosf(a), y + ry * sinf(a));
    }
    glEnd();
}

void rect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void tri(float x1, float y1, float x2, float y2, float x3, float y3) {
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glVertex2f(x3, y3);
    glEnd();
}

void text(float x, float y, const char* s, void* f = GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2f(x, y);
    for (; *s; s++) glutBitmapCharacter(f, *s);
}

// ---------------- INIT ----------------
void initScene() {
    for (int i = 0; i < NSTAR; i++) {
        starX[i] = rand() % W;
        starY[i] = 300 + rand() % 300;
    }
    for (int i = 0; i < 50; i++) treeR[i] = 14 + rand() % 12;

    for (int i = 0; i < 6; i++)
        birds[i] = { float(rand() % W), float(400 + rand() % 120),
                     1.f + (rand() % 10) / 10.f, float(rand() % 100) / 10.f };

    for (int i = 0; i < 4; i++)
        clouds[i] = { float(i * 280 + rand() % 100), float(420 + rand() % 130),
                      .8f + (rand() % 6) / 10.f };

    for (int i = 0; i < 250; i++)
        drops[i] = { float(rand() % W), float(rand() % H), float(9 + rand() % 7) };

    for (int i = 0; i < NDUCK; i++)
        ducks[i] = { float(450 + i * 36), 168, 168, .75f + rand() % 30 / 100.f };

    for (int i = 0; i < 10; i++) boltX[i] = 0;

    egrets[0] = {700.f, 150.f, 700.f, 150.f, 0.f, 0};
    egrets[1] = {905.f, 158.f, 905.f, 158.f, 0.f, 0};
}

// ---------------- UPDATE ----------------
void update(int) {
    if (!paused) {
        tod += (todTarget - tod) * .03f;
        rainAmt += ((raining ? 1.f : 0.f) - rainAmt) * .03f;
        anim += .016f;

        // Boats
        boat1X += 1.2f;
        if (boat1X > W + 150) boat1X = -150;
        boat2X -= .8f;
        if (boat2X < -150) boat2X = W + 150;

        // Birds
        for (int i = 0; i < 6; i++) {
            birds[i].x += birds[i].s;
            if (birds[i].x > W + 40) {
                birds[i].x = -40;
                birds[i].y = 400 + rand() % 120;
            }
        }

        // Clouds
        for (int i = 0; i < 4; i++) {
            clouds[i].x += .2f * wind;
            if (clouds[i].x > W + 120) clouds[i].x = -150;
        }

        // Smoke (from chimney)
        if ((int)(anim * 60) % 9 == 0)
            smokes.push_back({152, 238, 1, 4});

        for (size_t i = 0; i < smokes.size(); i++) {
            smokes[i].y += .8f;
            smokes[i].x += .4f * wind;
            smokes[i].size += .12f;
            smokes[i].life -= .006f;
        }
        for (int i = (int)smokes.size() - 1; i >= 0; i--)
            if (smokes[i].life <= 0) smokes.erase(smokes.begin() + i);

        // Rain
        if (rainAmt > .05f) {
            for (int i = 0; i < 250; i++) {
                drops[i].y -= drops[i].s;
                drops[i].x -= wind * .8f;
                if (drops[i].y < 0) {
                    drops[i].y = H;
                    drops[i].x = rand() % (W + 100);
                }
                if (drops[i].x < 0) drops[i].x += W;
            }
        }

        // Lightning
        if (raining && rand() % 300 == 0) {
            lightning = 1;
            float bx = 150 + rand() % 700;
            for (int i = 0; i < 10; i++)
                boltX[i] = bx + (rand() % 60 - 30) * (i > 0 ? 1 : 0);
        }
        lightning *= .92f;

        // Rainbow timer (shows for a while after rain stops)
        if (raining) rainbowT = 0;
        else rainbowT = fmaxf(0.f, rainbowT - .0006f);

        // Fish jump
        if (fishP < 0) {
            if (rand() % 260 == 0) {
                fishP = 0;
                fishX = 150 + rand() % 650;
                splashX[0] = fishX;
                splashT[0] = 0;
            }
        } else {
            fishP += .022f;
            if (fishP >= 1) {
                fishP = -1;
                splashX[1] = fishX + 50;
                splashT[1] = 0;
            }
        }
        for (int k = 0; k < 2; k++)
            if (splashT[k] < 2) splashT[k] += .03f;

        // Egrets
        for (int i = 0; i < 2; i++) {
            Egret& e = egrets[i];
            if (e.state == 0) {
                if (rand() % 900 == 0) e.state = 1;
            } else if (e.state == 1) {
                e.x += 2.4f;
                e.y += 1.1f + .6f * sinf(anim * 3 + i);
                if (e.x > W + 50) { e.state = 2; e.t = 300 + rand() % 300; }
            } else if (e.state == 2) {
                e.t -= 1;
                if (e.t <= 0) { e.state = 3; e.x = -50; e.y = e.hy + 110; }
            } else {
                e.x += 2.6f;
                float pr = (e.x + 50) / (e.hx + 50);
                if (pr >= 1) { e.x = e.hx; e.y = e.hy; e.state = 0; }
                else {
                    float q = 1 - pr;
                    e.y = e.hy + 110 * q * q + 5 * sinf(anim * 3) * q;
                }
            }
        }

        // Ducks
        for (int i = 0; i < NDUCK; i++) {
            ducks[i].x += .25f + (i * .03f);
            if (ducks[i].x > 540) ducks[i].x = 420;
            ducks[i].y = ducks[i].y0 + 2 * sinf(anim * 2 + i);
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// ---------------- RAIN RIPPLES ----------------
float hash1(float n) {
    float v = sinf(n) * 43758.5453f;
    return v - floorf(v);
}

void drawRipples(float cx, float cy, float rx, float ry, int n) {
    if (rainAmt < .05f) return;

    glLineWidth(1.2f);

    for (int i = 0; i < n; i++) {
        float t = anim * .8f + i * .37f;
        float cyc = floorf(t);
        float p = t - cyc;

        float x = cx + (hash1(cyc * 3.1f + i * 17.3f) * 2 - 1) * rx;
        float y = cy + (hash1(cyc * 7.7f + i * 5.9f) * 2 - 1) * ry;
        float r = 2 + p * 12;

        glColor4f(1, 1, 1, (1 - p) * .6f * rainAmt);

        glBegin(GL_LINE_LOOP);
        for (int k = 0; k < 20; k++) {
            float a = 2 * PI * k / 20;
            glVertex2f(x + r * cosf(a), y + r * .35f * sinf(a));
        }
        glEnd();
    }
}

// ---------------- STORM CLOUDS (rain) ----------------
void drawStormClouds() {
    if (rainAmt < .03f) return;

    float a = .85f * rainAmt;
    float g = lerp(.34f, .1f, nightF());

    for (int i = 0; i < 6; i++) {
        float x = fmodf(i * 190 + anim * 6 * wind, W + 300) - 150;
        float y = 500 + (i % 3) * 32;
        float sc = 1.3f + (i % 2) * .4f;

        glPushMatrix();
        glTranslatef(x, y, 0);
        glScalef(sc, sc, 1);

        glColor4f(g, g + .02f, g + .06f, a);
        circle(0, 0, 28);
        circle(34, 10, 36);
        circle(70, 0, 28);
        circle(34, -8, 28);

        glPopMatrix();
    }
}

// ---------------- SKY ----------------
void drawSky() {
    glBegin(GL_QUADS);
    glColor3f(mix3(.3, .35, .02), mix3(.65, .25, .03), mix3(.95, .55, .12));
    glVertex2f(0, H);
    glVertex2f(W, H);
    glColor3f(mix3(.75, 1, .1), mix3(.9, .55, .12), mix3(1, .25, .3));
    glVertex2f(W, 230);
    glVertex2f(0, 230);
    glEnd();

    // Stars (twinkling)
    glPointSize(2);
    glBegin(GL_POINTS);
    for (int i = 0; i < NSTAR; i++) {
        float tw = .5f + .5f * sinf(anim * (2.5f + (i % 5) * .6f) + i * 1.7f);
        glColor4f(1, 1, .9, nightF() * (.25f + .75f * tw));
        glVertex2f(starX[i], starY[i]);
    }
    glEnd();

    // Sparkle crosses on some stars
    glLineWidth(1);
    glBegin(GL_LINES);
    for (int i = 0; i < NSTAR; i += 9) {
        float tw = .5f + .5f * sinf(anim * 3.2f + i * 2.3f);
        float r = 2 + 4 * tw;
        glColor4f(1, 1, .95f, nightF() * tw * .9f);
        glVertex2f(starX[i] - r, starY[i]);
        glVertex2f(starX[i] + r, starY[i]);
        glVertex2f(starX[i], starY[i] - r);
        glVertex2f(starX[i], starY[i] + r);
    }
    glEnd();

    // Sun (sinks a little below horizon at night)
    float sunY = tod <= 1 ? lerp(470, 245, tod) : lerp(245, 120, tod - 1);
    float sa = 1 - nightF();

    // Sun rays (sunset)
    float ss = sunsetF();
    if (ss > .05f) {
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < 14; i++) {
            float a1 = i * PI / 7 + anim * .1f;
            float a2 = a1 + .12f;
            glColor4f(1, .8f, .3f, .16f * ss);
            glVertex2f(780, sunY);
            glVertex2f(780 + 600 * cosf(a1), sunY + 600 * sinf(a1));
            glVertex2f(780 + 600 * cosf(a2), sunY + 600 * sinf(a2));
        }
        glEnd();
    }

    glColor4f(1, .65f, .2f, .18f * sa);
    circle(780, sunY, 66);
    glColor4f(1, .72f, .25f, sa);
    circle(780, sunY, 38);

    // Moon
    float moonY = 100 + 380 * clampf(tod - 1, 0, 1);
    float ma = nightF();
    glColor4f(.9, .9, 1, .15f * ma);
    circle(180, moonY, 48);
    glColor4f(.95f, .95f, .85f, ma);
    circle(180, moonY, 30);
    glColor4f(.8f, .8f, .72f, ma);
    circle(172, moonY + 8, 5);
    circle(190, moonY - 6, 7);

    // Clouds
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glTranslatef(clouds[i].x, clouds[i].y, 0);
        glScalef(clouds[i].s * (1 + .3f * rainAmt), clouds[i].s * (1 + .3f * rainAmt), 1);

        float cr = mix3(1, 1, .22), cg = mix3(1, .75, .25), cb = mix3(1, .65, .38);
        float gr = lerp(.5f, .13f, nightF());
        float k = rainAmt * .85f;
        glColor3f(lerp(cr, gr, k), lerp(cg, gr + .02f, k), lerp(cb, gr + .06f, k));
        circle(0, 0, 26);
        circle(30, 8, 32);
        circle(62, 0, 26);
        circle(30, -6, 24);
        glPopMatrix();
    }
}

// ---------------- RAINBOW ----------------
void drawRainbow() {
    float a = clampf(rainbowT * 2.5f, 0, 1) * (1 - nightF());
    if (a < .02f) return;

    float cols[7][3] = {
        {1, 0, 0}, {1, .5f, 0}, {1, 1, 0}, {0, .8f, 0},
        {0, .5f, 1}, {.3f, 0, .8f}, {.6f, 0, .8f}
    };

    for (int k = 0; k < 7; k++) {
        float r1 = 350 - k * 12, r2 = 350 - (k + 1) * 12;
        glColor4f(cols[k][0], cols[k][1], cols[k][2], .75f * a);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 60; i++) {
            float t = PI * i / 60.f;
            glVertex2f(480 + r1 * cosf(t), 235 + r1 * .6f * sinf(t));
            glVertex2f(480 + r2 * cosf(t), 235 + r2 * .6f * sinf(t));
        }
        glEnd();
    }
}

// ---------------- LAND AND RIVER ----------------
void drawLand() {
    // Distant tree line
    Cd(.12, .38, .18);
    for (int i = 0; i < 50; i++)
        circle(i * 21.f, 250 + treeR[i] * .3f, treeR[i], 14);

    // Ground
    Cd(.35, .65, .22);
    glBegin(GL_QUAD_STRIP);
    for (int x = 0; x <= W; x += 10) {
        glVertex2f(x, 122 + 6 * sinf(x * .02f));
        glVertex2f(x, 252);
    }
    glEnd();

    // River
    Cd(.2, .52, .75);
    glBegin(GL_QUAD_STRIP);
    for (int x = 0; x <= W; x += 10) {
        glVertex2f(x, 0);
        glVertex2f(x, 122 + 6 * sinf(x * .02f));
    }
    glEnd();

    // Sunset reflection
    glColor4f(1, .55f, .18f, .3f * sunsetF());
    for (int i = 0; i < 9; i++) {
        float ww = 30 + (i % 4) * 18;
        rect(735 + (i % 3) * 12, 28 + i * 8, ww, 3);
    }

    // River ripples
    glLineWidth(2);
    glBegin(GL_LINES);
    for (int i = 0; i < 18; i++) {
        float x = fmodf(anim * 18 + i * 70, W + 100) - 50;
        float y = 12 + (i % 6) * 17;
        glColor4f(1, 1, 1, .3f * (1 - .7f * nightF()));
        glVertex2f(x, y);
        glVertex2f(x + 26, y + 3);
    }
    glEnd();

    // Hut light reflection on river (night)
    glColor4f(1, .8f, .3f, .25f * nightF());
    for (int i = 0; i < 6; i++)
        rect(100 + sinf(anim * 3 + i) * 6, 100 - i * 14, 30 - i * 3, 3);

    // Rain ripples on river
    drawRipples(500, 60, 480, 45, 26);
}

// ---------------- MORNING MIST ----------------
void drawMist() {
    float m = clampf(1 - tod * 2, 0, 1) * .25f;
    if (m < .01f) return;
    for (int i = 0; i < 5; i++) {
        float x = fmodf(anim * 10 + i * 220, W + 300) - 150;
        glColor4f(1, 1, 1, m);
        ellipse(x, 125 + (i % 2) * 15, 160, 18, 24);
    }
}

// ---------------- PADDY FIELD ----------------
void drawPaddy() {
    Cd(.5, .78, .25);
    rect(640, 138, 360, 100);

    Cd(.6, .45, .25);
    rect(640, 134, 360, 5);

    float sway = wind * (1 + rainAmt);

    glLineWidth(2);
    glBegin(GL_LINES);
    for (int r = 0; r < 7; r++) {
        float y = 142 + r * 14;
        float len = 17 - r * 1.3f;
        for (float x = 645; x < 1000; x += 9) {
            float wv = sinf(anim * 1.2f - x * .015f);   // travelling wave
            float s = (sinf(anim * 2.2f + x * .05f + r) + 1.3f * wv) * 2.6f * sway;
            if (wv > .55f) Cd(.7, .9, .3);
            else if ((int)(x / 9) % 2) Cd(.3, .65, .15);
            else Cd(.55, .82, .2);
            glVertex2f(x, y);
            glVertex2f(x + s, y + len);
        }
    }
    glEnd();
}

// ---------------- POND ----------------
void drawPond() {
    float cx = 480, cy = 168;

    Cd(.35, .55, .35);
    ellipse(cx, cy, 76, 24);

    Cd(.22, .5, .65);
    ellipse(cx, cy, 70, 20);

    // Lily pads
    Cd(.15, .55, .2);
    ellipse(cx - 35, cy - 2, 12, 4);
    ellipse(cx + 10, cy + 6, 14, 4.5);
    ellipse(cx + 40, cy - 5, 11, 4);

    // Shapla flowers
    float f[3][2] = { {cx - 35, cy + 2}, {cx + 12, cy + 10}, {cx + 40, cy - 1} };

    for (int i = 0; i < 3; i++) {
        for (int p = 0; p < 5; p++) {
            glPushMatrix();
            glTranslatef(f[i][0], f[i][1], 0);
            glRotatef(-60 + p * 30 + sinf(anim * 2 + i) * 3, 0, 0, 1);
            Cd(1, .85, .9);
            ellipse(0, 6, 2.6, 6, 10);
            glPopMatrix();
        }
        Cd(1, .85, .1);
        circle(f[i][0], f[i][1] + 1, 2, 8);
    }

    // Rain ripples on pond
    drawRipples(cx, cy, 48, 11, 7);

    // Ducks
    for (int i = 0; i < NDUCK; i++) {
        glPushMatrix();
        glTranslatef(ducks[i].x, ducks[i].y, 0);
        glScalef(ducks[i].s, ducks[i].s, 1);

        Cd(.95, .78, .25);
        ellipse(0, 0, 10, 6);
        circle(8, 4, 4);

        Cd(.9, .35, .08);
        tri(11, 4, 16, 3, 11, 2);

        glColor3f(0, 0, 0);
        circle(9, 5, 1, 6);

        glPopMatrix();
    }
}

// ---------------- HUT ----------------
void drawHut(float x, float y, float w, float h, bool thatch) {
    // Walls
    Cd(.7, .52, .32);
    rect(x, y, w, h);

    // Door
    Cd(.35, .2, .1);
    rect(x + w * .5f - 11, y, 22, 40);

    // Window
    C(.55, .35, .2, .8, .5, .25, 1, .8, .3);
    rect(x + 12, y + h - 36, 20, 20);

    // Night glow
    float nf = nightF();
    glColor4f(1, .78f, .25f, .3f * nf);
    circle(x + 22, y + h - 26, 32);
    glColor4f(1, .72f, .2f, .18f * nf);
    circle(x + w * .5f, y + 22, 40);

    float ax = x + w / 2;
    float by = y + h;
    float ay = by + 48;
    float lx = x - 16;
    float rx = x + w + 16;

    // Chimney (behind roof)
    if (thatch) {
        Cd(.45, .3, .2);
        rect(x + w * .7f, by + 10, 10, 26);
        Cd(.3, .2, .14);
        rect(x + w * .7f - 2, by + 34, 14, 4);
    }

    // Roof
    if (thatch) {
        Cd(.86, .7, .3);
        tri(lx, by, rx, by, ax, ay);

        Cd(.62, .45, .16);
        glBegin(GL_LINES);
        for (int i = 0; i <= 10; i++) {
            float t = i / 10.f;
            glVertex2f(ax, ay);
            glVertex2f(lerp(lx, rx, t), by);
        }
        glEnd();
    } else {
        Cd(.55, .6, .66);
        tri(lx, by, rx, by, ax, ay);

        Cd(.4, .45, .5);
        glBegin(GL_LINES);
        for (int i = 1; i < 8; i++) {
            float t = i / 8.f;
            glVertex2f(lerp(lx, rx, t), by);
            glVertex2f(ax, lerp(by, ay, 1 - fabsf(2 * t - 1)));
        }
        glEnd();
    }
}

// ---------------- PALM TREE ----------------
void drawPalm(float x, float y, float s, float phase) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1);
    glRotatef(sinf(anim * 1.3f + phase) * 1.5f * wind, 0, 0, 1);

    Cd(.45, .33, .2);

    float px = 0, py = 0;

    for (int k = 0; k < 10; k++) {
        float nx = (k + 1) * (k + 1) * .25f;
        float ny = (k + 1) * 14;
        float wb = 6 - k * .3f;
        float wt = 6 - (k + 1) * .3f;

        glBegin(GL_QUADS);
        glVertex2f(px - wb, py);
        glVertex2f(px + wb, py);
        glVertex2f(nx + wt, ny);
        glVertex2f(nx - wt, ny);
        glEnd();

        px = nx;
        py = ny;
    }

    glTranslatef(px, py, 0);

    float ang[7] = {-30, 10, 50, 90, 130, 170, 210};

    for (int i = 0; i < 7; i++) {
        glPushMatrix();
        glRotatef(ang[i] + sinf(anim * 2.5f + phase + i) * 4 * wind, 0, 0, 1);

        Cd(.12, .5, .14);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(0, 0);
        glVertex2f(25, 9);
        glVertex2f(55, 6);
        glVertex2f(78, -8);
        glVertex2f(55, -3);
        glVertex2f(25, -4);
        glEnd();

        glPopMatrix();
    }

    Cd(.4, .28, .1);
    circle(-4, -6, 5, 10);
    circle(6, -8, 5, 10);

    glPopMatrix();
}

// ---------------- BANANA TREE ----------------
void drawBanana(float x, float y, float s, float phase) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1);

    Cd(.55, .72, .35);
    rect(-5, 0, 10, 45);

    float a[4] = {20, 70, 110, 160};

    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glTranslatef(0, 45, 0);
        glRotatef(a[i] + sinf(anim * 2 + phase + i) * 5 * wind, 0, 0, 1);

        Cd(.28, .7, .18);
        ellipse(30, 0, 32, 7);

        Cd(.18, .52, .1);
        glBegin(GL_LINES);
        glVertex2f(0, 0);
        glVertex2f(60, 0);
        glEnd();

        glPopMatrix();
    }

    Cd(.85, .8, .2);
    circle(7, 36, 4, 8);
    circle(9, 30, 4, 8);

    glPopMatrix();
}

// ---------------- COW ----------------
void drawCow(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1);

    Cd(.92, .88, .8);
    ellipse(0, 28, 34, 17);

    Cd(.55, .35, .2);
    ellipse(8, 32, 12, 9);

    Cd(.85, .8, .72);
    rect(-24, 0, 6, 15);
    rect(-10, 0, 6, 15);
    rect(10, 0, 6, 15);
    rect(24, 0, 6, 15);

    // Tail
    Cd(.4, .3, .2);
    glBegin(GL_LINES);
    glVertex2f(34, 32);
    glVertex2f(42 + sinf(anim * 3) * 4, 14);
    glEnd();

    // Head
    glPushMatrix();
    glTranslatef(-30, 34, 0);
    glRotatef(-25 + sinf(anim * 1.5) * 22, 0, 0, 1);

    Cd(.92, .88, .8);
    ellipse(-10, 0, 13, 8);

    Cd(.3, .2, .15);
    circle(-18, 1, 3, 8);

    glColor3f(0, 0, 0);
    circle(-6, 3, 1.6f, 6);

    Cd(.95, .95, .9);
    tri(-4, 6, 0, 14, 3, 6);

    glPopMatrix();
    glPopMatrix();
}

// ---------------- SCARECROW ----------------
void drawScarecrow(float x, float y) {
    glPushMatrix();
    glTranslatef(x, y, 0);

    Cd(.4, .28, .12);
    rect(-2, 0, 4, 52);

    glPushMatrix();
    glTranslatef(0, 40, 0);
    glRotatef(sinf(anim * 2) * 4 * wind, 0, 0, 1);

    glLineWidth(3);
    glBegin(GL_LINES);
    glVertex2f(-24, 0);
    glVertex2f(24, 0);
    glEnd();

    Cd(.8, .2, .2);
    rect(-12, -14, 24, 20);
    glPopMatrix();

    // Head
    Cd(.65, .35, .2);
    circle(0, 62, 10);

    glColor3f(0, 0, 0);
    circle(-3.5f, 64, 1.5f, 6);
    circle(3.5f, 64, 1.5f, 6);

    glBegin(GL_LINES);
    glVertex2f(-4, 58);
    glVertex2f(4, 58);
    glEnd();

    // Hat
    Cd(.9, .75, .3);
    tri(-16, 69, 16, 69, 0, 82);

    glPopMatrix();
}

// ---------------- BOAT ----------------
void drawBoat(float x, float y, float s, int dir, bool sail) {
    glPushMatrix();
    glTranslatef(x, y + sinf(anim * 2 + x * .02f) * 2, 0);
    glRotatef(sinf(anim * 1.7f + x * .01f) * 2, 0, 0, 1);
    glScalef(dir * s, s, 1);

    // Water ripple
    glColor4f(1, 1, 1, .3f * (1 - .6f * nightF()));
    ellipse(0, -14, 58, 4);

    // Boat body
    Cd(.4, .22, .1);
    glBegin(GL_QUADS);
    glVertex2f(-52, 10);
    glVertex2f(-40, -13);
    glVertex2f(40, -13);
    glVertex2f(52, 10);
    glEnd();

    Cd(.65, .4, .2);
    rect(-38, -2, 76, 4);

    // Sail
    if (sail) {
        Cd(.35, .22, .1);
        rect(-1.5, 8, 3, 62);

        Cd(.96, .92, .85);
        tri(2, 68, 2, 14, 38, 16);

        Cd(.85, .3, .25);
        tri(-2, 62, -2, 14, -26, 16);
    }

    // Boatman
    Cd(.2, .3, .6);
    rect(-26, 8, 8, 12);

    Cd(.9, .7, .55);
    circle(-22, 24, 4.5, 10);

    Cd(.9, .9, .9);
    tri(-28, 28, -16, 28, -22, 33);

    // Paddle
    if (!sail) {
        glColor3f(.3, .2, .1);
        glLineWidth(2);
        glBegin(GL_LINES);
        glVertex2f(-22, 14);
        glVertex2f(10, -12 + sinf(anim * 3) * 6);
        glEnd();
    }

    glPopMatrix();
}

// ---------------- BIRDS ----------------
void drawBirds() {
    glLineWidth(2.5);
    float a = clampf(2 - tod, 0, 1);

    for (int i = 0; i < 6; i++) {
        float y = birds[i].y + 12 * sinf(anim * 2 + birds[i].phase);
        float wing = sinf(anim * 10 + birds[i].phase) * 10;

        glColor4f(.1, .1, .1, a);
        glBegin(GL_LINE_STRIP);
        glVertex2f(birds[i].x - 12, y + wing);
        glVertex2f(birds[i].x, y);
        glVertex2f(birds[i].x + 12, y + wing);
        glEnd();
    }
}

// ---------------- FIREFLIES ----------------
void drawFireflies() {
    float nf = nightF();
    if (nf < .05) return;

    for (int i = 0; i < 22; i++) {
        float x = 330 + i * 32 + 25 * sinf(anim * .8f + i * 1.7f);
        float y = 140 + (i % 6) * 14 + 14 * cosf(anim * 1.1f + i);
        float a = nf * (.5f + .5f * sinf(anim * 4 + i));

        glColor4f(.9, 1, .3, a * .35f);
        circle(x, y, 7, 10);

        glColor4f(1, 1, .5, a);
        circle(x, y, 2.5f, 8);
    }
}

// ---------------- SMOKE ----------------
void drawSmoke() {
    for (auto& s : smokes) {
        float g = lerp(.8, .45, nightF());
        glColor4f(g, g, g, s.life * .55f);
        circle(s.x, s.y, s.size, 14);
    }
}

// ---------------- KASH PHOOL (river bank) ----------------
void drawKash() {
    for (int i = 0; i < 6; i++) {
        float x = 90 + i * 160 + (i % 3) * 25;
        float y = 108 + 6 * sinf(x * .02f);

        for (int k = 0; k < 3; k++) {
            float s = sinf(anim * 1.8f + i + k) * 5 * wind;
            float tx = x + (k - 1) * 6 + s;
            float ty = y + 28 + (k % 2) * 6;

            Cd(.5, .6, .4);
            glLineWidth(1.5f);
            glBegin(GL_LINES);
            glVertex2f(x, y);
            glVertex2f(tx, ty);
            glEnd();

            Cd(.97, .97, .93);
            ellipse(tx, ty + 2, 3, 6, 8);
        }
    }
}

// ---------------- FOREGROUND GRASS ----------------
void drawGrass() {
    glLineWidth(2);
    glBegin(GL_LINES);
    for (int i = 0; i < 100; i++) {
        float x = i * 10;
        float y = 4 + (i % 4) * 3;
        float sw = sinf(anim * 2 + x * .05f) * 6 * wind;

        Cd(.15, .45, .12);
        glVertex2f(x, y);
        glVertex2f(x + sw, y + 18 + (i % 3) * 5);
    }
    glEnd();
}

// ---------------- RAIN ----------------
void drawRain() {
    if (rainAmt < .02f) return;

    glColor4f(.1, .12, .2, .25f * rainAmt);
    rect(0, 0, W, H);

    glColor4f(.7, .8, 1, .7f * rainAmt);
    glLineWidth(1.5);
    glBegin(GL_LINES);
    for (int i = 0; i < 250; i++) {
        glVertex2f(drops[i].x, drops[i].y);
        glVertex2f(drops[i].x - wind * 2.5f, drops[i].y - 14);
    }
    glEnd();

    // Puddle ripples
    glColor4f(.75, .85, 1, .35f * rainAmt);
    for (int i = 0; i < 12; i++) {
        float x = fmodf(i * 83 + anim * 50, W);
        float y = 5 + (i % 3) * 8;
        ellipse(x, y, 8 + fmodf(anim * 8, 12), 1.5f, 20);
    }
}

// ---------------- LIGHTNING ----------------
void drawLightning() {
    if (lightning < .02f) return;

    // Screen flash
    glColor4f(1, 1, 1, lightning * .55f);
    rect(0, 0, W, H);

    // Bolt
    if (lightning > .35f) {
        glLineWidth(3);
        glColor4f(1, 1, .85f, lightning);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i < 10; i++)
            glVertex2f(boltX[i], H - i * 38);
        glEnd();
    }
}

// ---------------- BANYAN TREE ----------------
void drawBanyan(float x, float y, float s) {
    // Shadow on ground
    glColor4f(0, 0, 0, .16f);
    ellipse(x + 10, y - 4, 70 * s, 9 * s, 24);

    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1);

    float sw = sinf(anim * 1.2f) * 1.5f * wind;

    // Trunk
    Cd(.38, .27, .17);
    glBegin(GL_QUADS);
    glVertex2f(-12, 0);
    glVertex2f(12, 0);
    glVertex2f(8, 75);
    glVertex2f(-8, 75);
    glEnd();

    tri(-12, 0, -26, 0, -9, 24);
    tri(12, 0, 26, 0, 9, 24);

    // Hanging aerial roots
    Cd(.35, .25, .15);
    glLineWidth(2);
    glBegin(GL_LINES);
    for (int k = 0; k < 7; k++) {
        float xx = -48 + k * 16;
        glVertex2f(xx + sw, 90 - (k % 2) * 6);
        glVertex2f(xx * .95f + sw * .5f, 48 + (k % 3) * 12);
    }
    glEnd();

    // Two thick roots reaching the ground
    glLineWidth(4);
    glBegin(GL_LINES);
    glVertex2f(-36 + sw, 88);
    glVertex2f(-38, 0);
    glVertex2f(40 + sw, 88);
    glVertex2f(42, 0);
    glEnd();

    // Canopy (dark layer)
    Cd(.12, .42, .15);
    circle(-48 + sw, 100, 26);
    circle(-22 + sw, 118, 32);
    circle(10 + sw, 124, 34);
    circle(40 + sw, 114, 30);
    circle(58 + sw, 98, 22);
    circle(-4 + sw, 100, 32);
    circle(22 + sw, 98, 28);
    circle(-34 + sw, 88, 20);
    circle(44 + sw, 88, 20);

    // Canopy (light highlights)
    Cd(.2, .58, .2);
    circle(-20 + sw, 130, 16);
    circle(14 + sw, 136, 18);
    circle(40 + sw, 124, 14);
    circle(-44 + sw, 110, 12);

    glPopMatrix();
}

// ---------------- LANTERN ----------------
void drawLantern(float x, float y) {
    float nf = nightF();
    float fl = .85f + .15f * sinf(anim * 9);

    glPushMatrix();
    glTranslatef(x, y, 0);
    glRotatef(sinf(anim * 1.6f) * 5 * wind, 0, 0, 1);

    glColor3f(.25f, .18f, .1f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2f(0, 0);
    glVertex2f(0, -8);
    glEnd();

    tri(-5, -13, 5, -13, 0, -8);

    glColor3f(1, lerp(.5f, .85f, nf), lerp(.15f, .35f, nf));
    rect(-4.5f, -29, 9, 16);

    glColor3f(.25f, .18f, .1f);
    rect(-5.5f, -31, 11, 3);

    glColor4f(1, .8f, .3f, .35f * nf * fl);
    circle(0, -22, 22);
    glColor4f(1, .75f, .25f, .15f * nf * fl);
    circle(0, -22, 44);

    glPopMatrix();
}

// ---------------- JUMPING FISH ----------------
void drawFish() {
    // Splash rings
    for (int k = 0; k < 2; k++) {
        if (splashT[k] >= 1) continue;

        float p = splashT[k];

        for (int j = 0; j < 2; j++) {
            float pp = p - j * .2f;
            if (pp < 0) continue;

            float r = 3 + pp * 26;

            glLineWidth(2);
            glColor4f(1, 1, 1, (1 - pp) * .7f);

            glBegin(GL_LINE_LOOP);
            for (int n = 0; n < 24; n++) {
                float a = 2 * PI * n / 24;
                glVertex2f(splashX[k] + r * cosf(a), 28 + r * .3f * sinf(a));
            }
            glEnd();
        }
    }

    if (fishP < 0) return;

    float t = fishP;
    float x = fishX + 50 * t;
    float y = 28 + 46 * sinf(PI * t);
    float ang = atan2f(46 * PI * cosf(PI * t), 50.f) * 180.f / PI;

    // Droplets near water
    if (t < .3f || t > .7f) {
        float u = t < .3f ? t / .3f : (1 - t) / .3f;
        glColor4f(1, 1, 1, .8f);
        for (int k = 0; k < 4; k++)
            circle(x + (k - 1.5f) * 7, 28 + 14 * u * (k % 2 ? 1.f : .6f), 1.6f, 6);
    }

    glPushMatrix();
    glTranslatef(x, y, 0);
    glRotatef(ang, 0, 0, 1);

    Cd(.95, .65, .2);
    ellipse(0, 0, 10, 4.2f, 16);

    Cd(1, .85, .5);
    ellipse(1, -1.5f, 7, 2, 12);

    Cd(.9, .45, .12);
    tri(-8, 0, -16, 6, -16, -6);
    tri(-1, 3, 4, 3, -1, 8);

    glColor3f(0, 0, 0);
    circle(6, 1, 1, 6);

    glPopMatrix();
}

// ---------------- EGRET (bok) ----------------
void drawEgret(const Egret& e) {
    glPushMatrix();
    glTranslatef(e.x, e.y, 0);
    glScalef(.8f, .8f, 1);

    if (e.state == 0) {
        float hb = sinf(anim * 1.5f + e.hx) * 2;

        // Legs
        glLineWidth(1.5f);
        Cd(.35, .28, .18);
        glBegin(GL_LINES);
        glVertex2f(-2, 0);
        glVertex2f(-2, 15);
        glVertex2f(3, 0);
        glVertex2f(3, 15);
        glEnd();

        // Body + tail
        Cd(.98, .98, .96);
        ellipse(0, 19, 10, 5.5f, 16);
        tri(-8, 21, -17, 15, -7, 16);

        // Neck
        glLineWidth(3);
        glBegin(GL_LINE_STRIP);
        glVertex2f(7, 21);
        glVertex2f(11, 28);
        glVertex2f(9 + hb * .5f, 35);
        glVertex2f(12 + hb, 41);
        glEnd();

        // Head + beak
        circle(13 + hb, 42, 3, 10);

        Cd(.95, .75, .15);
        tri(15 + hb, 43, 23 + hb, 41, 15 + hb, 40);

        glColor3f(0, 0, 0);
        circle(14 + hb, 43, .8f, 5);

    } else {
        float f = sinf(anim * 11 + e.hx);

        // Trailing legs
        glLineWidth(1.5f);
        Cd(.35, .28, .18);
        glBegin(GL_LINES);
        glVertex2f(-9, -1);
        glVertex2f(-20, -3);
        glVertex2f(-9, -2);
        glVertex2f(-19, -5);
        glEnd();

        // Body
        Cd(.98, .98, .96);
        ellipse(0, 0, 10, 4.5f, 16);

        // Wings (flapping)
        tri(-8, 2, 4, 2, -4, 2 + 18 * f);
        tri(-9, 1, 1, 1, -5, 1 + 12 * f);

        // Neck + head
        glLineWidth(3);
        glBegin(GL_LINE_STRIP);
        glVertex2f(7, 1);
        glVertex2f(11, 4);
        glVertex2f(13, 3);
        glEnd();

        circle(14, 4, 2.6f, 8);

        Cd(.95, .75, .15);
        tri(16, 4.5f, 23, 3.5f, 16, 3);
    }

    glPopMatrix();
}

// ---------------- UI ----------------
void drawUI() {
    // Left panel
    glColor4f(.04, .08, .12, .7);
    rect(10, H - 88, 340, 72);

    glColor4f(.9, .95, 1, .95);
    text(22, H - 32, "BANGLADESH COUNTRYSIDE");

    const char* tm = tod < .5f ? "MORNING" : (tod < 1.5f ? "SUNSET" : "NIGHT");
    text(22, H - 49, tm);

    text(22, H - 66, raining ? "Weather: RAIN ON" : "Weather: CLEAR");
    text(170, H - 66,
         wind < 1.5f ? "Wind: LOW" : (wind < 2.5f ? "Wind: MEDIUM" : "Wind: HIGH"));

    // Right panel (widened)
    glColor4f(.04, .08, .12, .7);
    rect(W - 350, H - 104, 340, 88);

    glColor4f(1, 1, 1, .95);
    text(W - 338, H - 32, "CONTROLS");
    text(W - 338, H - 49, "CLICK / T: Change Time");
    text(W - 338, H - 66, "R: Rain | W: Wind | P: Pause | ESC: Exit");
    text(W - 338, H - 83, "B: Rainbow (show / hide)");

    if (paused) {
        glColor4f(.1, .1, .1, .6);
        rect(390, 270, 220, 60);

        glColor3f(1, 1, 1);
        text(470, 302, "PAUSED", GLUT_BITMAP_HELVETICA_18);
    }
}

// ---------------- DISPLAY ----------------
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    drawSky();
    drawStormClouds();
    drawRainbow();
    drawLand();
    drawMist();
    drawPaddy();
    drawPond();

    // Houses
    drawHut(70, 140, 110, 58, true);
    drawHut(215, 150, 90, 52, false);
    drawLantern(58, 196);

    // Trees
    drawPalm(28, 128, 1, 0);
    drawPalm(197, 132, .85f, 1.8f);
    drawPalm(580, 135, 1, 3.2f);
    drawPalm(975, 130, 1.1f, 4.4f);

    drawBanyan(385, 138, .9f);

    drawBanana(612, 148, .9f, 2.5f);

    // Other objects
    drawCow(400, 140, .9f);
    drawScarecrow(820, 175);
    drawEgret(egrets[0]);
    drawEgret(egrets[1]);

    // Boats
    drawBoat(boat2X, 38, .7f, -1, false);
    drawBoat(boat1X, 70, 1, 1, true);
    drawFish();

    // Effects
    drawSmoke();
    drawBirds();
    drawFireflies();
    drawKash();
    drawGrass();
    drawRain();
    drawLightning();

    drawUI();

    glutSwapBuffers();
}

// ---------------- INPUT ----------------
void nextTime() {
    todTarget = todTarget >= 2 ? 0 : todTarget + 1;
}

void mouse(int b, int s, int, int) {
    if (b == GLUT_LEFT_BUTTON && s == GLUT_DOWN) nextTime();
}

void keyboard(unsigned char k, int, int) {
    switch (k) {
        case 27:
            exit(0);

        case 't':
        case 'T':
            nextTime();
            break;

        case 'r':
        case 'R':
            raining = !raining;
            if (!raining) rainbowT = 1;   // rainbow appears after rain stops
            break;

        case 'w':
        case 'W':
            wind += .5f;
            if (wind > 3) wind = .5f;
            break;

        case 'p':
        case 'P':
            paused = !paused;
            break;

        case 'b':
        case 'B':
            rainbowT = rainbowT > 0 ? 0.f : 1.f;   // manual rainbow toggle
            break;
    }
}

// ---------------- RESIZE ----------------
void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, W, 0, H);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// ---------------- MAIN ----------------
int main(int argc, char** argv) {
    srand((unsigned)time(NULL));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(W, H);
    glutInitWindowPosition(150, 60);
    glutCreateWindow("Bangladesh Countryside - Final");

    gluOrtho2D(0, W, 0, H);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_POINT_SMOOTH);

    initScene();

    glutDisplayFunc(display);
    glutMouseFunc(mouse);
    glutKeyboardFunc(keyboard);
    glutReshapeFunc(reshape);

    glutTimerFunc(16, update, 0);
    glutMainLoop();

    return 0;
}
