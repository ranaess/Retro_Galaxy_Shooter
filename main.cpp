#include <GL/glut.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <string>
#include <algorithm>
#include <cmath>

struct Vec2 {
    float x, y;
};

struct Projectile {
    Vec2 pos;
    float speed;
    bool fromPlayer;
};

struct UFO {
    Vec2 pos;
    float speed;
    bool movingRight;
    int shootCooldown;
};

struct Explosion {
    Vec2 pos;
    int timer;
};

struct Star {
    Vec2 pos;
    float brightness;
    int timer;
};
struct BossUFO {
    Vec2 pos;
    float speed;
    int health;
    int shootCooldown;
    bool active;
};

int windowWidth = 800, windowHeight = 600;
Vec2 rocketPos = { 400, 50 };
std::vector<Projectile> projectiles;
std::vector<UFO> ufos;
std::vector<Explosion> explosions;
std::vector<Star> stars;

float bgShiftT = 0.0f; // Background transition factor (0.0 to 1.0)
int bgPhase = 0;       // 0: Blue->Purple, 1: Purple->Pink, 2: Pink->Blue
int hearts = 3;
int score = 0;
int level = 1;
bool gameOver = false;
int spawnTimer = 0;
int starTimer = 0;
bool shiftForward = true;
BossUFO boss = { {0, 0}, 1.5f, 10, 90, false };
bool gameWon = false;
bool pausedForWin = false;
bool continueMode = false;
int nextBossScore = 500;


bool keyLeft = false, keyRight = false, keyShoot = false;

void respawnUFO();

void drawRect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawRocket() {
    // Main triangle rocket body
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(rocketPos.x, rocketPos.y + 40);
    glVertex2f(rocketPos.x - 15, rocketPos.y);
    glVertex2f(rocketPos.x + 15, rocketPos.y);
    glEnd();

    // Draw side boosters and flickering flames
    float boosterWidth = 10;
    float boosterHeight = 18;

    for (int side = -1; side <= 1; side += 2) {
        float cx = rocketPos.x + side * 18;
        float cy = rocketPos.y + 12;

        // Booster (oval)
        glColor3f(0.7f, 0.7f, 0.7f);
        glBegin(GL_POLYGON);
        for (int i = 0; i < 30; ++i) {
            float theta = 2.0f * 3.14159f * i / 30;
            float x = boosterWidth * cos(theta);
            float y = boosterHeight * sin(theta);
            glVertex2f(cx + x, cy + y);
        }
        glEnd();

        // Flickering flame
        float flameOffsetX = (rand() % 5 - 2);  // Slight side shift
        float flameHeight = 8 + rand() % 5;     // Flicker height
        float red = 1.0f;
        float green = 0.4f + (rand() % 30) / 100.0f; // 0.4 to 0.7
        float blue = 0.0f;

        glBegin(GL_TRIANGLES);
        glColor3f(red, green, blue);
        glVertex2f(cx + flameOffsetX, cy - boosterHeight - flameHeight);
        glColor3f(1.0f, 1.0f, 0.0f);
        glVertex2f(cx - 6, cy - boosterHeight + 3);
        glVertex2f(cx + 6, cy - boosterHeight + 3);
        glEnd();
    }
}


void drawUFO(const UFO& ufo, float scale = 1.0f) {
    float radius = 20.0f * scale;
    int segments = 50;

    // Draw top half - light red
    glColor3f(1.0f, 0.4f, 0.4f);
    glBegin(GL_POLYGON);
    for (int i = 0; i <= segments / 2; ++i) {
        float angle = 3.14159f * i / (segments / 2);
        float x = cos(angle) * radius;
        float y = sin(angle) * radius;
        glVertex2f(ufo.pos.x + x, ufo.pos.y + y);
    }
    glEnd();

    // Draw bottom half - dark red
    glColor3f(0.6f, 0.0f, 0.0f);
    glBegin(GL_POLYGON);
    for (int i = segments / 2; i <= segments; ++i) {
        float angle = 3.14159f * i / (segments / 2);
        float x = cos(angle) * radius;
        float y = sin(angle) * radius;
        glVertex2f(ufo.pos.x + x, ufo.pos.y + y);
    }
    glEnd();

    // Draw middle ring - gray belt (slightly thicker and overlaps both halves)
    glColor3f(0.7f, 0.7f, 0.7f);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= segments; ++i) {
        float angle = 2.0f * 3.14159f * i / segments;
        float x = cos(angle) * radius;
        float y = sin(angle) * 5.0f; // flatten vertically for 3D illusion

        glVertex2f(ufo.pos.x + x, ufo.pos.y + y + 2.0f);  // outer ring
        glVertex2f(ufo.pos.x + x * 0.85f, ufo.pos.y + y); // inner ring
    }
    glEnd();

    // Green flames at the bottom - flickering effect
    float flameOffset = 10.0f * scale;
    float flameLength = (8.0f + rand() % 5) * scale;

    for (int i = -1; i <= 1; ++i) {
        float fx = ufo.pos.x + i * 8 * scale;
        float fy = ufo.pos.y - radius - 2;

        glBegin(GL_TRIANGLES);
        glColor3f(0.0f, 1.0f, 0.0f); // Bright green
        glVertex2f(fx, fy - flameLength); // tip of the flame
        glColor3f(0.3f, 1.0f, 0.3f); // light green
        glVertex2f(fx - 3, fy);
        glVertex2f(fx + 3, fy);
        glEnd();
    }
}



void drawProjectile(const Projectile& p) {
    if (p.fromPlayer)
        glColor3f(1.0f, 1.0f, 0.0f);
    else
        glColor3f(1.0f, 0.0f, 0.0f);
    drawRect(p.pos.x - 2, p.pos.y, 4, 10);
}

void drawHearts() {
    for (int i = 0; i < hearts; ++i) {
        float x = 10 + i * 30;
        float y = windowHeight - 30;
        float size = 10.0f;

        glColor3f(0.0f, 1.0f, 0.0f); // Green color

        glBegin(GL_TRIANGLES);
        glVertex2f(x + size, y);                  // bottom tip
        glVertex2f(x, y + size);                  // left corner
        glVertex2f(x + 2 * size, y + size);       // right corner
        glEnd();

        glBegin(GL_POLYGON); // left circle
        for (int j = 0; j <= 180; ++j) {
            float angle = 3.14159f * j / 180.0f;
            float cx = x + size * 0.5f + cos(angle) * size * 0.5f;
            float cy = y + size + sin(angle) * size * 0.5f;
            glVertex2f(cx, cy);
        }
        glEnd();

        glBegin(GL_POLYGON); // right circle
        for (int j = 0; j <= 180; ++j) {
            float angle = 3.14159f * j / 180.0f;
            float cx = x + size * 1.5f + cos(angle) * size * 0.5f;
            float cy = y + size + sin(angle) * size * 0.5f;
            glVertex2f(cx, cy);
        }
        glEnd();
    }
}


void drawScore() {
    glColor3f(0.9f, 0.9f, 0.9f);
    glRasterPos2f(10, windowHeight - 50);
    std::string text = "SCORE: " + std::to_string(score);
    for (char c : text)
        glutBitmapCharacter(GLUT_BITMAP_9_BY_15, c);

    glRasterPos2f(10, windowHeight - 70);
    std::string levelText = "LEVEL: " + std::to_string(level);
    for (char c : levelText)
        glutBitmapCharacter(GLUT_BITMAP_9_BY_15, c);
}

void drawExplosions() {
    for (auto& e : explosions) {
        int spikes = 16;  // Number of spikes (feel free to increase for more spikes)
        float radius = 30.0f + (e.timer * 0.5f);  // Radius increases with time
        float spikeLength = 30.0f + (30 - e.timer) * 0.7f; // Spike length varies over time
        float alpha = e.timer / 30.0f;  // Fade effect for explosion

        glColor4f(1.0f, 0.7f, 0.2f, alpha);  // Orange-yellow color with fading alpha

        glBegin(GL_TRIANGLES); // Draw spikes
        for (int i = 0; i < spikes; ++i) {
            float angle = 2.0f * 3.14159f * i / spikes;
            float nextAngle = 2.0f * 3.14159f * (i + 1) / spikes;

            // Points at the center of the explosion
            float x1 = e.pos.x + cos(angle) * radius;
            float y1 = e.pos.y + sin(angle) * radius;

            // Points at the tip of each spike
            float x2 = e.pos.x + cos(angle) * spikeLength;
            float y2 = e.pos.y + sin(angle) * spikeLength;

            float x3 = e.pos.x + cos(nextAngle) * spikeLength;
            float y3 = e.pos.y + sin(nextAngle) * spikeLength;

            // Create a triangle between the center and two points forming the spike
            glVertex2f(e.pos.x, e.pos.y);  // Explosion center
            glVertex2f(x1, y1);            // First spike point
            glVertex2f(x2, y2);            // Second spike point

            glVertex2f(e.pos.x, e.pos.y);  // Explosion center
            glVertex2f(x2, y2);            // Second spike point
            glVertex2f(x3, y3);            // Third spike point
        }
        glEnd();
    }

}


void drawStars() {
    for (auto& star : stars) {
        float alpha = star.brightness * (star.timer / 60.0f);
        glColor4f(1.0f, 1.0f, 1.0f, alpha);

        // Draw a four-pointed star
        float starSize = 5.0f; // Size of the star
        glBegin(GL_LINES);
        glVertex2f(star.pos.x, star.pos.y); // Center of the star
        glVertex2f(star.pos.x, star.pos.y + starSize); // Vertical line

        glVertex2f(star.pos.x, star.pos.y); // Center of the star
        glVertex2f(star.pos.x + starSize, star.pos.y); // Horizontal line

        glVertex2f(star.pos.x, star.pos.y); // Center of the star
        glVertex2f(star.pos.x - starSize, star.pos.y); // Horizontal line

        glVertex2f(star.pos.x, star.pos.y); // Center of the star
        glVertex2f(star.pos.x, star.pos.y - starSize); // Vertical line
        glEnd();
    }
}


void drawGameOver() {

    if (!gameOver) return;
    std::string msg = "GAME OVER - PRESS 'R' TO RESTART";
    glColor3f(1, 0, 0);
    glRasterPos2f(windowWidth / 2 - 150, windowHeight / 2);
    for (char c : msg)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
}


void drawWinScreen() {
    if (!pausedForWin) return;

    std::string msg = "YOU WIN! PRESS 'C' TO CONTINUE OR 'R' TO RESTART";
    glColor3f(0.0f, 1.0f, 0.0f); // Green text
    glRasterPos2f(windowWidth / 2 - 230, windowHeight / 2);

    for (char c : msg)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
}

void display() {
    // Define colors based on current phase
    float colorA[3], colorB[3];

    if (bgPhase == 0) {
        // Blue to Purple
        colorA[0] = 0.0f;  colorA[1] = 0.0f;  colorA[2] = 0.3f;
        colorB[0] = 0.2f;  colorB[1] = 0.0f;  colorB[2] = 0.2f;
    }
    else if (bgPhase == 1) {
        // Purple to Pink
        colorA[0] = 0.2f;  colorA[1] = 0.0f;  colorA[2] = 0.2f;
        colorB[0] = 0.4f;  colorB[1] = 0.0f;  colorB[2] = 0.1f;
    }
    else {
        // Pink to Blue
        colorA[0] = 0.4f;  colorA[1] = 0.0f;  colorA[2] = 0.1f;
        colorB[0] = 0.0f;  colorB[1] = 0.0f;  colorB[2] = 0.3f;
    }

    // Interpolate colors
    float r = (1.0f - bgShiftT) * colorA[0] + bgShiftT * colorB[0];
    float g = (1.0f - bgShiftT) * colorA[1] + bgShiftT * colorB[1];
    float b = (1.0f - bgShiftT) * colorA[2] + bgShiftT * colorB[2];

    glClearColor(r, g, b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);



    drawStars();
    drawRocket();
    for (auto& u : ufos) drawUFO(u, 1.0f);
    if (boss.active) drawUFO({ boss.pos, boss.speed, true, boss.shootCooldown }, 1.5f);
    if (boss.active) {
        drawUFO({ boss.pos, boss.speed, true, boss.shootCooldown }); // reuse drawUFO, but scale it
    }
    for (auto& p : projectiles) drawProjectile(p);
    drawExplosions();
    drawHearts();
    drawScore();
    drawGameOver();
    drawWinScreen();
    glutSwapBuffers();
}

void resetGame() {
    hearts = 3;
    score = 0;
    rocketPos = { 400, 50 };
    ufos.clear();
    projectiles.clear();
    explosions.clear();
    stars.clear();
    gameOver = false;
    gameWon = false;
    pausedForWin = false;
    continueMode = false;
    nextBossScore = 500;


    // Reset boss state
    boss.active = false;
    boss.health = 0;
    boss.pos = { 0.0f, 0.0f };
    boss.shootCooldown = 0;

    respawnUFO();
}


void respawnUFO() {
    if (ufos.size() >= 10) return;
    UFO ufo;
    float newX = rand() % (windowWidth - 40);
    float newY = rand() % 50 + 550;
    ufo.pos = { newX, newY };
    ufo.movingRight = (rand() % 2 == 0);
    ufo.speed = 1.0f;
    ufo.shootCooldown = rand() % 60 + 30;
    ufos.push_back(ufo);
}

void update(int) {
    if (!boss.active && score >= nextBossScore && (!pausedForWin || continueMode)) {
        boss.active = true;
        boss.pos = { static_cast<float>(windowWidth) / 2.0f, static_cast<float>(windowHeight) - 80.0f };
        boss.health = 20;
        boss.shootCooldown = 60;
        nextBossScore += 500; // Schedule next boss at next milestone
    }
    int newLevel = score / 500 + 1;
    if (newLevel > level) {
        level = newLevel;
    // يمكنك إضافة تأثير صوتي أو وميض هنا إن أردت
    }


    static int shootCooldown = 0;

    // 🎯 Add this block to pause game on score 1000 (win condition)
    if (score >= 1000 && !continueMode) {
        pausedForWin = true;
        gameWon = true;
    }

    if (!gameOver) {
        if (pausedForWin) {
            glutPostRedisplay();
            glutTimerFunc(33, update, 0);
            return;
        }

        const float playerSpeed = 3.0f;
        if (keyLeft && rocketPos.x > 20)
            rocketPos.x -= playerSpeed;
        if (keyRight && rocketPos.x < windowWidth - 20)
            rocketPos.x += playerSpeed;

        if (keyShoot && shootCooldown == 0) {
            projectiles.push_back({ {rocketPos.x, rocketPos.y + 40}, 10, true });
            shootCooldown = 10;
        }
        if (shootCooldown > 0) shootCooldown--;

        // Handle UFO movement and shooting
        for (auto& u : ufos) {
            u.pos.x += u.movingRight ? u.speed : -u.speed;
            if (u.pos.x > windowWidth - 20) {
                u.movingRight = false;
                u.pos.x = windowWidth - 20;
            }
            if (u.pos.x < 20) {
                u.movingRight = true;
                u.pos.x = 20;
            }
            if (--u.shootCooldown <= 0) {
                projectiles.push_back({ {u.pos.x, u.pos.y}, 2, false });
                u.shootCooldown = rand() % 60 + 60;
            }
        }

        // Boss logic for movement and shooting
        if (boss.active) {
            boss.pos.x += sin(glutGet(GLUT_ELAPSED_TIME) * 0.001f) * boss.speed;

            if (--boss.shootCooldown <= 0) {
                projectiles.push_back({ {boss.pos.x, boss.pos.y - 20}, 3, false });
                boss.shootCooldown = 30;
            }
        }

        // Handle projectiles movement
        for (auto& p : projectiles)
            p.pos.y += (p.fromPlayer ? p.speed : -p.speed);

        projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
            [](Projectile& p) { return p.pos.y < 0 || p.pos.y > windowHeight; }), projectiles.end());

        // Handle collisions between projectiles and other objects (player/UFOs)
        for (auto p = projectiles.begin(); p != projectiles.end(); ) {
            bool removed = false;

            // Collision with player
            if (!p->fromPlayer &&
                p->pos.x > rocketPos.x - 15 && p->pos.x < rocketPos.x + 15 &&
                p->pos.y > rocketPos.y && p->pos.y < rocketPos.y + 40) {
                hearts--;
                p = projectiles.erase(p);
                removed = true;
                if (hearts <= 0) gameOver = true;
            }

            // Collision with UFOs
            if (!removed && p->fromPlayer) {
                for (auto u = ufos.begin(); u != ufos.end(); ++u) {
                    if (p->pos.x > u->pos.x - 20 && p->pos.x < u->pos.x + 20 &&
                        p->pos.y > u->pos.y && p->pos.y < u->pos.y + 20) {
                        explosions.push_back({ u->pos, 30 });
                        ufos.erase(u);
                        p = projectiles.erase(p);
                        score += 10;
                        respawnUFO();
                        removed = true;
                        break;
                    }
                }
            }

            // Collision with boss
            if (!removed && boss.active && p->fromPlayer) {
                if (p->pos.x > boss.pos.x - 30 && p->pos.x < boss.pos.x + 30 &&
                    p->pos.y > boss.pos.y - 20 && p->pos.y < boss.pos.y + 20) {
                    boss.health--;
                    explosions.push_back({ p->pos, 20 });
                    p = projectiles.erase(p);
                    removed = true;

                    if (boss.health <= 0) {
                        boss.active = false;
                        score += 100;
                        explosions.push_back({ boss.pos, 60 });
                    }
                }
            }

            if (!removed) ++p;
        }

        // Handle explosions and stars
        for (auto it = explosions.begin(); it != explosions.end(); )
            if (--it->timer <= 0) it = explosions.erase(it);
            else ++it;

        if (++starTimer > 20) {
            stars.push_back({ {float(rand() % windowWidth), float(rand() % windowHeight)}, float(rand() % 2 + 2), rand() % 60 + 30 });
            starTimer = 0;
        }

        stars.erase(std::remove_if(stars.begin(), stars.end(),
            [](Star& s) { return s.timer-- <= 0; }), stars.end());

        // Spawn new UFOs based on whether the boss is active or not
        if (boss.active) {
            int activeEnemies = 0;
            // Count how many UFOs are currently active
            for (auto& u : ufos) {
                if (u.pos.y > 0) activeEnemies++; // Check if UFO is still active
            }

            // Only spawn new UFOs if there are less than 7 active UFOs
            if (activeEnemies < 7) {
                respawnUFO(); // Call respawn function to create new UFO
            }
        }
        else {
            // Regular enemy spawning logic when the boss is not active
            if (ufos.size() < 10 && spawnTimer <= 0) {
                respawnUFO();
                spawnTimer = 120;
            }
        }

        // Update spawn timer and respawn enemies
        spawnTimer--;
    }

    glutPostRedisplay();
    glutTimerFunc(33, update, 0);

    // Update background transition
    bgShiftT += 0.005f; // Adjust for speed
    if (bgShiftT >= 1.0f) {
        bgShiftT = 0.0f;
        bgPhase = (bgPhase + 1) % 3;
    }
}



void keyboardDown(unsigned char key, int, int) {
    if (key == 32) keyShoot = true;
    else if (key == 'r' || key == 'R') {
        resetGame();
    }

    else if (key == 'c' || key == 'C' && pausedForWin) {
        pausedForWin = false;
        continueMode = true;
    }
}
void keyboardUp(unsigned char key, int, int) {
    if (key == 32) keyShoot = false;
}
void specialDown(int key, int, int) {
    if (key == GLUT_KEY_LEFT) keyLeft = true;
    if (key == GLUT_KEY_RIGHT) keyRight = true;
}
void specialUp(int key, int, int) {
    if (key == GLUT_KEY_LEFT) keyLeft = false;
    if (key == GLUT_KEY_RIGHT) keyRight = false;
}

void init() {
    glMatrixMode(GL_PROJECTION);
    gluOrtho2D(0, windowWidth, 0, windowHeight);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.05f, 0.0f, 0.1f, 1.0f); // Dark purple background
    std::srand(std::time(nullptr));
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("RETRO GALAXY SHOOTER");
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutTimerFunc(0, update, 0);
    init();
    resetGame();
    glutMainLoop();
    return 0;
}
