// ============================================================
//  M5 MARIO  -  A Mario-like platformer for M5Stack
//  Controls:  A = Move Left  |  B = Jump  |  C = Move Right
// ============================================================
#include <M5Stack.h>

// ── Screen / Physics ─────────────────────────────────────────
#define SCREEN_W    320
#define SCREEN_H    240
#define LEVEL_W     960   // Scrolling level width

#define GRAVITY     0.45f
#define JUMP_VEL   -9.5f
#define MOVE_SPEED  2.8f

// ── Colors ───────────────────────────────────────────────────
#define COL_SKY    0x5D1F
#define COL_GRASS  0x07E0
#define COL_DIRT   0xC240
#define COL_BRICK  0xCA00
#define COL_SKIN   0xFDA0
#define COL_BROWN  0x8400

// ── Game State ───────────────────────────────────────────────
enum State { TITLE, PLAY, DEAD, GAMEOVER };

// ── Data Structures ──────────────────────────────────────────
struct Plat  { int x, y, w, h; };
struct Enemy { float x, y; float spd; int L, R; bool alive; };
struct Coin  { int x, y; bool got; };

// ── Globals ───────────────────────────────────────────────────
#define N_PLAT   10
#define N_ENEMY   5
#define N_COIN   12

Plat    plats[N_PLAT];
Enemy   enemies[N_ENEMY];
Coin    coins[N_COIN];
State   gState;

// Player state
float   px, py, pvx, pvy;
bool    pGround;
int     lives, score;
float   camX;
uint32_t deadAt;

// ── Collision helper ─────────────────────────────────────────
bool hit(float ax, float ay, int aw, int ah,
         float bx, float by, int bw, int bh) {
    return ax < bx+bw && ax+aw > bx && ay < by+bh && ay+ah > by;
}

// ── Level Init ───────────────────────────────────────────────
void initLevel() {
    camX = 0;

    // Ground (full width) + 9 floating platforms
    plats[0] = {0,   196, LEVEL_W, 44};
    plats[1] = {100, 158,  80, 12};
    plats[2] = {240, 143,  80, 12};
    plats[3] = {380, 128,  80, 12};
    plats[4] = {480, 163,  80, 12};
    plats[5] = {620, 148,  80, 12};
    plats[6] = {740, 133,  80, 12};
    plats[7] = {840, 153,  80, 12};
    plats[8] = {180, 118,  60, 12};
    plats[9] = {680, 118,  60, 12};

    // Patrol enemies (x, y, speed, leftBound, rightBound)
    enemies[0] = {230, 180, 1.2f, 100, 380, true};
    enemies[1] = {400, 112, 0.9f, 380, 460, true};
    enemies[2] = {630, 180, 1.0f, 480, 740, true};
    enemies[3] = {750, 117, 0.8f, 740, 820, true};
    enemies[4] = {850, 137, 1.1f, 840, 920, true};

    // Coins above platforms
    int cx[] = {110,128,146, 250,268, 390,408,426, 630,648, 750,768};
    int cy[] = {138,138,138, 123,123, 108,108,108, 128,128, 113,113};
    for (int i = 0; i < N_COIN; i++) coins[i] = {cx[i], cy[i], false};
}

void initPlayer() {
    px = 40; py = 170;
    pvx = 0; pvy = 0;
    pGround = false;
}

// ── Sprite Drawing ───────────────────────────────────────────
void drawPlayer(int sx, int sy) {
    // Hat
    M5.Lcd.fillRect(sx+2, sy,    10, 4, TFT_RED);
    M5.Lcd.fillRect(sx,   sy+3,  14, 4, TFT_RED);
    // Face
    M5.Lcd.fillRect(sx+1, sy+6,  12, 7, COL_SKIN);
    M5.Lcd.fillRect(sx+3, sy+8,   2, 2, TFT_BLACK);  // left eye
    M5.Lcd.fillRect(sx+9, sy+8,   2, 2, TFT_BLACK);  // right eye
    M5.Lcd.fillRect(sx+4, sy+11,  5, 1, COL_BROWN);  // mustache
    // Overalls
    M5.Lcd.fillRect(sx+2, sy+13, 10, 7, TFT_BLUE);
    M5.Lcd.fillRect(sx,   sy+13,  2, 5, COL_SKIN);   // left arm
    M5.Lcd.fillRect(sx+12,sy+13,  2, 5, COL_SKIN);   // right arm
    // Shoes
    M5.Lcd.fillRect(sx+1, sy+20,  5, 4, COL_BROWN);
    M5.Lcd.fillRect(sx+8, sy+20,  5, 4, COL_BROWN);
}

void drawGoomba(int sx, int sy) {
    M5.Lcd.fillRoundRect(sx+1, sy+1,  14, 10, 4, COL_BROWN);
    M5.Lcd.fillRect(sx,   sy+9,   6,  7, COL_BROWN);
    M5.Lcd.fillRect(sx+8, sy+9,   6,  7, COL_BROWN);
    // Eyes
    M5.Lcd.fillRect(sx+2, sy+3,   4,  4, TFT_WHITE);
    M5.Lcd.fillRect(sx+9, sy+3,   4,  4, TFT_WHITE);
    M5.Lcd.fillRect(sx+3, sy+4,   2,  3, TFT_BLACK);
    M5.Lcd.fillRect(sx+10,sy+4,   2,  3, TFT_BLACK);
    // Angry brows
    M5.Lcd.drawLine(sx+2, sy+2, sx+5,  sy+3, TFT_BLACK);
    M5.Lcd.drawLine(sx+9, sy+2, sx+12, sy+3, TFT_BLACK);
}

void drawPlat(Plat& p) {
    int sx = p.x - (int)camX;
    if (sx + p.w < 0 || sx > SCREEN_W) return;
    if (p.y >= 190) {
        M5.Lcd.fillRect(sx, p.y,      p.w,       6, COL_GRASS);
        M5.Lcd.fillRect(sx, p.y + 6,  p.w, p.h - 6, COL_DIRT);
    } else {
        M5.Lcd.fillRect(sx, p.y, p.w, p.h, COL_BRICK);
        M5.Lcd.drawRect(sx, p.y, p.w, p.h, COL_BROWN);
        for (int gx = sx + 8; gx < sx + p.w; gx += 16)
            M5.Lcd.drawLine(gx, p.y, gx, p.y + p.h, COL_BROWN);
    }
}

// ── Render ───────────────────────────────────────────────────
void renderFrame() {
    // Sky
    M5.Lcd.fillRect(0, 0, SCREEN_W, 196, COL_SKY);

    // Scrolling clouds (parallax 25 %)
    int off = (int)(camX * 0.25f);
    for (int ci = 0; ci < 4; ci++) {
        int cx = ((ci * 120 + 50 - off) % (SCREEN_W + 120) + SCREEN_W + 120) % (SCREEN_W + 120) - 20;
        int cy = 18 + (ci * 17) % 26;
        M5.Lcd.fillRoundRect(cx,    cy,    70, 18, 6, TFT_WHITE);
        M5.Lcd.fillRoundRect(cx + 8, cy - 10, 45, 18, 6, TFT_WHITE);
    }

    // Platforms
    for (int i = 0; i < N_PLAT; i++) drawPlat(plats[i]);

    // Coins
    for (int i = 0; i < N_COIN; i++) {
        if (coins[i].got) continue;
        int cx = coins[i].x - (int)camX;
        if (cx > -8 && cx < SCREEN_W)
            M5.Lcd.fillCircle(cx + 4, coins[i].y + 4, 4, TFT_YELLOW);
    }

    // Enemies
    for (int i = 0; i < N_ENEMY; i++) {
        if (!enemies[i].alive) continue;
        int ex = (int)enemies[i].x - (int)camX;
        if (ex > -16 && ex < SCREEN_W) drawGoomba(ex, (int)enemies[i].y);
    }

    // Player
    drawPlayer((int)px - (int)camX, (int)py);

    // HUD bar
    M5.Lcd.fillRect(0, 0, SCREEN_W, 12, TFT_BLACK);
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(2, 2);
    M5.Lcd.printf("SCORE:%06d  LIVES:%d  [A]<  [B]Jump  [C]>", score, lives);
}

// ── Update ───────────────────────────────────────────────────
void handleInput() {
    if      (M5.BtnA.isPressed()) pvx = -MOVE_SPEED;
    else if (M5.BtnC.isPressed()) pvx =  MOVE_SPEED;
    else                          pvx =  0;

    if (M5.BtnB.wasPressed() && pGround) {
        pvy = JUMP_VEL;
        pGround = false;
    }
}

void physicsStep() {
    // Gravity & movement
    pvy += GRAVITY;
    px  += pvx;
    py  += pvy;

    // Level bounds
    if (px < 0)        px = 0;
    if (px + 14 > LEVEL_W) px = LEVEL_W - 14;

    // Platform collision
    pGround = false;
    for (int i = 0; i < N_PLAT; i++) {
        Plat& p = plats[i];
        if (!hit(px, py, 14, 24, p.x, p.y, p.w, p.h)) continue;
        float prevBot = py + 24 - pvy;
        if      (pvy >= 0 && prevBot <= p.y + 3)          { py = p.y - 24;  pvy = 0; pGround = true; }
        else if (pvy <  0 && (py - pvy) >= p.y + p.h - 3) { py = p.y + p.h; pvy = 0; }
        else {
            if      (pvx > 0) px = p.x - 14;
            else if (pvx < 0) px = p.x + p.w;
            pvx = 0;
        }
    }

    // Coin pickup
    for (int i = 0; i < N_COIN; i++)
        if (!coins[i].got && hit(px, py, 14, 24, coins[i].x, coins[i].y, 8, 8))
            { coins[i].got = true; score += 100; }

    // Enemy collision
    for (int i = 0; i < N_ENEMY; i++) {
        if (!enemies[i].alive) continue;
        if (!hit(px, py, 14, 24, enemies[i].x, enemies[i].y, 16, 16)) continue;
        float prevBot = py + 24 - pvy;
        if (pvy > 0 && prevBot <= enemies[i].y + 4) {
            // Stomp!
            enemies[i].alive = false;
            pvy = -6.0f;
            score += 200;
        } else {
            // Player hit
            gState = DEAD;
            deadAt = millis();
            return;
        }
    }

    // Fall off screen
    if (py > SCREEN_H + 30) {
        gState = DEAD;
        deadAt = millis();
        return;
    }

    // Camera follow
    camX = px - 100;
    if (camX < 0)             camX = 0;
    if (camX > LEVEL_W - SCREEN_W) camX = LEVEL_W - SCREEN_W;
}

void updateEnemies() {
    for (int i = 0; i < N_ENEMY; i++) {
        if (!enemies[i].alive) continue;
        enemies[i].x += enemies[i].spd;
        if (enemies[i].x <= enemies[i].L || enemies[i].x + 16 >= enemies[i].R)
            enemies[i].spd = -enemies[i].spd;
    }
}

// ── Static Screens ───────────────────────────────────────────
void showTitle() {
    M5.Lcd.fillScreen(0x000F);
    // Stars
    for (int i = 0; i < 40; i++)
        M5.Lcd.drawPixel((i * 53 + 17) % SCREEN_W, (i * 31 + 11) % 210, TFT_WHITE);

    M5.Lcd.setTextColor(TFT_YELLOW); M5.Lcd.setTextSize(4);
    M5.Lcd.setCursor(24, 50);  M5.Lcd.print("M5 MARIO");

    M5.Lcd.setTextColor(TFT_WHITE); M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(16, 120); M5.Lcd.print("A: Left  B: Jump  C: Right");

    M5.Lcd.setTextColor(TFT_YELLOW); M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(72, 185); M5.Lcd.print("Press any button to START!");

    // Mini Mario on title
    drawPlayer(152, 200);
}

void showGameOver() {
    M5.Lcd.fillScreen(TFT_BLACK);
    M5.Lcd.setTextColor(TFT_RED); M5.Lcd.setTextSize(4);
    M5.Lcd.setCursor(28, 70);  M5.Lcd.print("GAME OVER");

    M5.Lcd.setTextColor(TFT_WHITE); M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(60, 140); M5.Lcd.printf("SCORE: %06d", score);

    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(68, 200); M5.Lcd.print("Press any button to retry");
}

// ── Arduino Entry Points ─────────────────────────────────────
void setup() {
    M5.begin();
    M5.Lcd.setRotation(1);   // Landscape 320x240
    M5.Lcd.fillScreen(TFT_BLACK);
    gState = TITLE;
    showTitle();
}

void loop() {
    M5.update();
    bool anyBtn = M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || M5.BtnC.wasPressed();

    switch (gState) {

        case TITLE:
            if (anyBtn) {
                lives = 3; score = 0;
                initLevel(); initPlayer();
                gState = PLAY;
            }
            break;

        case PLAY:
            handleInput();
            physicsStep();
            if (gState == PLAY) {   // still alive after physics
                updateEnemies();
                renderFrame();
            }
            break;

        case DEAD:
            // Brief death pause (1.2 s), then lose a life
            if (millis() - deadAt > 1200) {
                lives--;
                if (lives <= 0) { gState = GAMEOVER; showGameOver(); }
                else            { initPlayer(); gState = PLAY; }
            }
            break;

        case GAMEOVER:
            if (anyBtn) {
                lives = 3; score = 0;
                initLevel(); initPlayer();
                gState = PLAY;
            }
            break;
    }

    delay(16);   // ~60 fps target
}
