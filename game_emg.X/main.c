
#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>

#include "ST7735.h"
#include "LCD_GFX.h"
#include "uart.h"
#include "emg.h"
#include "buzzer.h"

// ========================================
// Game Configuration
// ========================================

#define SCREEN_W 160
#define SCREEN_H 128
#define PLAY_TOP 32

#define PLAYER_Y 108
#define PLAYER_MIN_X 11
#define PLAYER_MAX_X 148

#define MAX_BULLETS 12
#define MAX_ENEMIES 6
#define MAX_ENEMY_BULLETS 12
#define MAX_DROPS 3
#define MAX_EFFECTS 4

// Player HP
#define MAX_HP 6
#define WIN_SCORE 100

// Buff settings
#define MAX_SHIELD 5
#define MAX_RAPID 3
#define RAPID_DURATION_MS 6000UL

// Ultimate settings
#define ULT_MAX 10
#define ULT_HALF_WIDTH 9
#define ULT_DURATION_MS 3000UL
#define ULT_BOSS_HIT_MS 250UL

#define FRAME_MS 40UL
#define DROP_SPEED 3

// PC1 is now the right EMG input, so the pause button moved to PC3
#define PAUSE_BUTTON PC3
#define ULT_BUTTON PC2

#define LONG_PRESS_MS 700UL
#define DEBOUNCE_MS 25UL

// ========================================
// Game Objects
// ========================================

typedef struct {
    uint8_t x, y, active;
} Bullet;

typedef struct {
    uint8_t x, y, active;
    uint8_t type, hp, direction;
} Enemy;

typedef struct {
    uint8_t x, y, active;
    int8_t vx;
    uint8_t vy;
} EnemyBullet;

typedef struct {
    uint8_t x, y, active, type;
} Drop;

typedef struct {
    uint8_t x, y, life;
} Effect;

typedef struct {
    uint8_t x, y, hp, active;
    uint8_t direction;
    uint8_t summonSide;

    // Boss 4 laser
    // 0: idle
    // 1: warning
    // 2: firing
    uint8_t laserMode;
    uint8_t laserCounter;
    uint8_t laserX;
} Boss;

// ========================================
// Global State
// ========================================

static Bullet bullets[MAX_BULLETS];
static EnemyBullet enemyBullets[MAX_ENEMY_BULLETS];

static Enemy enemies[MAX_ENEMIES];
static Drop drops[MAX_DROPS];
static Effect effects[MAX_EFFECTS];

static Boss boss;

static uint8_t playerX = 80;

static uint8_t score = 0;
static uint8_t lives = MAX_HP;
static uint8_t level = 1;
static uint8_t paused = 0;

static uint8_t shieldStacks = 0;
static uint8_t rapidStacks = 0;
static uint32_t rapidStart = 0;

static uint8_t permanentFireLevel = 0;
static uint32_t lastShotTime = 0;

static uint8_t ultimateCharge = 0;
static uint8_t ultimateActive = 0;
static uint32_t ultimateStart = 0;
static uint32_t lastUltimateHit = 0;

static uint8_t invincible = 0;

static uint16_t frameCounter = 0;
static uint8_t spawnCounter = 0;
static uint8_t bossFireCounter = 0;
static uint8_t minionCounter = 0;

static uint8_t bossStage = 0;
static uint8_t bossThreshold = 25;

static uint16_t rng = 0xACE1;
static uint32_t gameTime = 0;

// ========================================
// Forward Declarations
// ========================================

static void damage_player(void);
static void boss_defeated(void);
static void activate_ultimate(void);
static void enemy_defeated(uint8_t type,
                           uint8_t x,
                           uint8_t y,
                           uint8_t laserKill);

// ========================================
// Millisecond Clock
// ========================================

// Timer1 belongs to emg.c now, its 1 ms interrupt also counts the time
static uint32_t millis_now(void)
{
    return emg_get_time_ms();
}

// ========================================
// Buttons
// ========================================

static void button_init(void)
{
    // PC3: Pause / Level
    // PC2: Manual Ultimate

    DDRC &= ~((1 << PAUSE_BUTTON) |
              (1 << ULT_BUTTON));

    PORTC |= (1 << PAUSE_BUTTON) |
             (1 << ULT_BUTTON);
}

// ========================================
// Random Number Generator
// ========================================

static uint8_t random8(void)
{
    rng ^= (uint16_t)(rng << 7);
    rng ^= (uint16_t)(rng >> 9);
    rng ^= (uint16_t)(rng << 8);

    if (rng == 0)
        rng = 0xACE1;

    return (uint8_t)rng;
}

static uint8_t clamp_x(int16_t x)
{
    if (x < 7) return 7;
    if (x > 152) return 152;

    return (uint8_t)x;
}

// ========================================
// Score
// Green +1 / Purple +2 / Red +3
// ========================================

static void add_score(uint8_t points)
{
    uint16_t total =
        (uint16_t)score + points;

    if (total >= WIN_SCORE)
        score = WIN_SCORE;
    else
        score = (uint8_t)total;
}

// ========================================
// Normal Enemy Difficulty
// ========================================

static uint8_t score_stage(void)
{
    uint8_t s = score / 20;

    return (s > 4) ? 4 : s;
}

static uint8_t enemy_limit(void)
{
    uint8_t count;
    uint8_t cap;

    if (level == 1) {
        count = 1 + score_stage();
        cap = 3;
    }
    else if (level == 2) {
        count = 2 + score_stage();
        cap = 5;
    }
    else {
        count = 3 + score_stage();
        cap = 6;
    }

    return (count > cap) ? cap : count;
}

static uint8_t spawn_interval(void)
{
    uint8_t interval;

    if (level == 1)
        interval = 40;
    else if (level == 2)
        interval = 34;
    else
        interval = 24;

    interval -= score_stage() * 3;

    return (interval < 8) ? 8 : interval;
}

// ========================================
// Permanent Fire Rate +15% Per Boss
// ========================================

static uint16_t firing_interval_ms(void)
{
    static const uint16_t intervals[5] = {
        400, 348, 302, 263, 229
    };

    uint16_t interval =
        intervals[permanentFireLevel];

    // Temporary Rapid Fire
    if (rapidStacks == 1)
        interval = interval * 7 / 10;
    else if (rapidStacks == 2)
        interval = interval * 5 / 10;
    else if (rapidStacks >= 3)
        interval = interval * 3 / 10;

    if (interval < 60)
        interval = 60;

    return interval;
}

// ========================================
// Boss Stats - Slightly Weakened
// ========================================

static uint8_t boss_max_hp(void)
{
    static const uint8_t hp[4][3] = {
        {20, 28, 36},
        {30, 42, 55},
        {44, 62, 82},
        {62, 86, 112}
    };

    uint8_t stage =
        (bossStage < 4) ? bossStage : 3;

    return hp[stage][level - 1];
}

static uint8_t boss_fire_interval(void)
{
    // Larger interval = slower shooting
    static const uint8_t interval[4][3] = {
        {30, 26, 23},
        {26, 22, 19},
        {18, 15, 13},
        {15, 13, 11}
    };

    return interval[bossStage][level - 1];
}

static uint8_t boss_summon_interval(void)
{
    // Boss 2, 3, 4
    static const uint8_t interval[3][3] = {
        {46, 40, 34},
        {38, 33, 28},
        {32, 28, 24}
    };

    return interval[bossStage - 1][level - 1];
}

// ========================================
// Display Numbers
// ========================================

static void draw_number(uint8_t x,
                        uint8_t y,
                        uint8_t n,
                        uint16_t color)
{
    char s[4];

    s[0] = '0' + n / 100;
    s[1] = '0' + (n / 10) % 10;
    s[2] = '0' + n % 10;
    s[3] = '\0';

    LCD_drawString(x, y, s, color, BLACK);
}

// ========================================
// HUD
// ========================================

static void draw_hud(void)
{
    LCD_drawBlock(0, 0, 159, 23, BLACK);

    LCD_drawString(2, 2, "S:", WHITE, BLACK);
    draw_number(14, 2, score, YELLOW);

    LCD_drawString(55, 2, "LV:", WHITE, BLACK);

    LCD_drawChar(
        73, 2,
        '0' + level,
        CYAN, BLACK
    );

    // Temporary Rapid Fire
    if (rapidStacks > 0) {
        LCD_drawChar(
            85, 2, 'F', YELLOW, BLACK
        );

        LCD_drawChar(
            91, 2,
            '0' + rapidStacks,
            YELLOW, BLACK
        );
    }

    // Shield stacks
    if (shieldStacks > 0) {
        LCD_drawChar(
            106, 2, 'D', CYAN, BLACK
        );

        LCD_drawChar(
            112, 2,
            '0' + shieldStacks,
            CYAN, BLACK
        );
    }

    LCD_drawString(
        130, 2, "HP:", GREEN, BLACK
    );

    LCD_drawChar(
        148, 2,
        '0' + lives,
        GREEN, BLACK
    );

    // Ultimate bar
    LCD_drawString(
        2, 12, "ULT", WHITE, BLACK
    );

    LCD_drawBlock(
        26, 12, 155, 18, WHITE
    );

    LCD_drawBlock(
        27, 13, 154, 17, BLACK
    );

    uint8_t width =
        (uint8_t)(
            (uint16_t)ultimateCharge *
            128 / ULT_MAX
        );

    if (width > 0) {
        LCD_drawBlock(
            27, 13,
            (uint8_t)(26 + width),
            17,
            YELLOW
        );
    }

    LCD_drawBlock(
        0, 23, 159, 23, BLUE
    );
}

// ========================================
// Player Aircraft
// ========================================

static void draw_player(void)
{
    uint8_t x = playerX;

    if (invincible && (frameCounter & 2))
        return;

    LCD_drawBlock(
        x - 2, PLAYER_Y - 8,
        x + 2, PLAYER_Y + 7, CYAN
    );

    LCD_drawBlock(
        x - 8, PLAYER_Y + 1,
        x - 3, PLAYER_Y + 5, BLUE
    );

    LCD_drawBlock(
        x + 3, PLAYER_Y + 1,
        x + 8, PLAYER_Y + 5, BLUE
    );

    LCD_drawLine(
        x, PLAYER_Y - 11,
        x - 2, PLAYER_Y - 8, WHITE
    );

    LCD_drawLine(
        x, PLAYER_Y - 11,
        x + 2, PLAYER_Y - 8, WHITE
    );

    LCD_drawBlock(
        x - 5, PLAYER_Y + 6,
        x + 5, PLAYER_Y + 9, CYAN
    );

    if (shieldStacks > 0) {
        LCD_drawLine(
            x - 10, PLAYER_Y - 12,
            x + 10, PLAYER_Y - 12,
            CYAN
        );

        LCD_drawLine(
            x - 10, PLAYER_Y - 12,
            x - 10, PLAYER_Y + 11,
            CYAN
        );

        LCD_drawLine(
            x + 10, PLAYER_Y - 12,
            x + 10, PLAYER_Y + 11,
            CYAN
        );
    }
}

static void erase_player(void)
{
    LCD_drawBlock(
        playerX - 11, PLAYER_Y - 12,
        playerX + 11, PLAYER_Y + 11,
        BLACK
    );
}

static void update_player(void)
{
    // left arm moves left, right arm moves right
    int8_t direction = emg_get_direction();

    if (direction == DIR_LEFT) {
        if (playerX > PLAYER_MIN_X + 3)
            playerX -= 3;
        else
            playerX = PLAYER_MIN_X;
    }
    else if (direction == DIR_RIGHT) {
        if (playerX < PLAYER_MAX_X - 3)
            playerX += 3;
        else
            playerX = PLAYER_MAX_X;
    }
}

// ========================================
// Player Bullets
// ========================================

static void draw_bullet(const Bullet *b,
                        uint16_t color)
{
    LCD_drawBlock(
        b->x - 1, b->y,
        b->x + 1, b->y + 4, color
    );
}

static void fire_bullet(void)
{
    for (uint8_t i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            bullets[i].x = playerX;
            bullets[i].y = PLAYER_Y - 17;
            bullets[i].active = 1;
            return;
        }
    }
}

static void update_bullets(void)
{
    for (uint8_t i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active)
            continue;

        if (bullets[i].y <= PLAY_TOP + 5)
            bullets[i].active = 0;
        else
            bullets[i].y -= 5;
    }
}

// ========================================
// Enemy Bullets
// ========================================

static void enemy_fire(uint8_t x,
                       uint8_t y,
                       int8_t vx,
                       uint8_t vy)
{
    for (uint8_t i = 0;
         i < MAX_ENEMY_BULLETS; i++) {

        if (enemyBullets[i].active)
            continue;

        enemyBullets[i].x = x;
        enemyBullets[i].y = y;
        enemyBullets[i].vx = vx;
        enemyBullets[i].vy = vy;
        enemyBullets[i].active = 1;

        return;
    }
}

static void update_enemy_bullets(void)
{
    for (uint8_t i = 0;
         i < MAX_ENEMY_BULLETS; i++) {

        if (!enemyBullets[i].active)
            continue;

        EnemyBullet *b = &enemyBullets[i];

        int16_t nx =
            (int16_t)b->x + b->vx;

        int16_t ny =
            (int16_t)b->y + b->vy;

        if (nx < 2 ||
            nx > 157 ||
            ny >= 124) {

            b->active = 0;
        }
        else {
            b->x = (uint8_t)nx;
            b->y = (uint8_t)ny;
        }
    }
}

static void draw_enemy_bullets(uint16_t color)
{
    for (uint8_t i = 0;
         i < MAX_ENEMY_BULLETS; i++) {

        if (!enemyBullets[i].active)
            continue;

        LCD_drawBlock(
            enemyBullets[i].x - 1,
            enemyBullets[i].y,
            enemyBullets[i].x + 1,
            enemyBullets[i].y + 3,
            color
        );
    }
}

// ========================================
// Explosion Effects
// ========================================

static void add_explosion(uint8_t x, uint8_t y)
{
    for (uint8_t i = 0; i < MAX_EFFECTS; i++) {
        if (effects[i].life == 0) {
            effects[i].x = x;
            effects[i].y = y;
            effects[i].life = 4;
            return;
        }
    }
}

static void draw_effects(uint16_t color)
{
    for (uint8_t i = 0; i < MAX_EFFECTS; i++) {
        if (!effects[i].life)
            continue;

        uint8_t x = effects[i].x;
        uint8_t y = effects[i].y;

        if (x < 5 || x > 154 ||
            y < PLAY_TOP + 5 || y > 122)
            continue;

        LCD_drawBlock(
            x - 2, y - 2,
            x + 2, y + 2,
            color
        );

        LCD_drawPixel(x - 4, y, color);
        LCD_drawPixel(x + 4, y, color);
        LCD_drawPixel(x, y - 4, color);
        LCD_drawPixel(x, y + 4, color);
    }
}

static void update_effects(void)
{
    for (uint8_t i = 0; i < MAX_EFFECTS; i++) {
        if (effects[i].life)
            effects[i].life--;
    }
}

// ========================================
// Enemy Drawing
// ========================================

static void draw_enemy(const Enemy *e,
                       uint8_t erase)
{
    if (erase) {
        LCD_drawBlock(
            e->x - 5, e->y - 7,
            e->x + 5, e->y + 4,
            BLACK
        );
        return;
    }

    uint16_t color;

    if (e->type == 1)
        color = GREEN;
    else if (e->type == 2)
        color = MAGENTA;
    else
        color = RED;

    LCD_drawBlock(
        e->x - 5, e->y - 2,
        e->x + 5, e->y + 2,
        color
    );

    LCD_drawBlock(
        e->x - 3, e->y - 4,
        e->x + 3, e->y + 4,
        color
    );

    for (uint8_t h = 0; h < e->hp; h++) {
        LCD_drawPixel(
            e->x - 3 + 3 * h,
            e->y - 6,
            WHITE
        );
    }
}

// ========================================
// Enemy Creation
// ========================================

static uint8_t active_enemy_count(void)
{
    uint8_t count = 0;

    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active)
            count++;
    }

    return count;
}

static void create_enemy(uint8_t minion)
{
    if (active_enemy_count() >= enemy_limit())
        return;

    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active)
            continue;

        uint8_t type;
        uint8_t x;
        uint8_t y;

        if (minion && boss.active) {

            // Boss 2 summons Green
            // Boss 3 summons Purple
            // Boss 4 summons Red
            if (bossStage == 1)
                type = 1;
            else if (bossStage == 2)
                type = 2;
            else
                type = 3;

            // Spawn from Boss sides
            if (boss.summonSide == 0) {
                x = clamp_x(
                    (int16_t)boss.x - 27
                );

                boss.summonSide = 1;
            }
            else {
                x = clamp_x(
                    (int16_t)boss.x + 27
                );

                boss.summonSide = 0;
            }

            y = boss.y + 18;
        }
        else {

            // Normal enemy probabilities
            uint8_t r = random8() % 100;

            if (level == 1) {
                // Green 70%
                // Purple 20%
                // Red 10%
                type = (r < 70) ? 1 :
                       ((r < 90) ? 2 : 3);
            }
            else if (level == 2) {
                // Green 50%
                // Purple 30%
                // Red 20%
                type = (r < 50) ? 1 :
                       ((r < 80) ? 2 : 3);
            }
            else {
                // Green 30%
                // Purple 40%
                // Red 30%
                type = (r < 30) ? 1 :
                       ((r < 70) ? 2 : 3);
            }

            x = 7 + random8() % 146;
            y = 39;
        }

        enemies[i].type = type;
        enemies[i].hp = type;

        enemies[i].x = x;
        enemies[i].y = y;

        enemies[i].direction = random8() & 1;
        enemies[i].active = 1;

        return;
    }
}

static void spawn_enemy(void)
{
    if (boss.active ||
        bossStage >= 4 ||
        score >= bossThreshold)
        return;

    create_enemy(0);
}

// ========================================
// Enemy Movement
// ========================================

static void update_enemies(void)
{
    uint8_t interval;

    if (level == 1)
        interval = 3;
    else if (level == 2)
        interval = 2;
    else
        interval = 1;

    if (score >= 60 && interval > 1)
        interval--;

    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active)
            continue;

        Enemy *e = &enemies[i];

        if (frameCounter % interval == 0)
            e->y++;

        // Purple: Zigzag
        if (e->type == 2 &&
            frameCounter % 3 == 0) {

            if (e->direction == 0) {
                if (e->x > 8)
                    e->x--;
                else
                    e->direction = 1;
            }
            else {
                if (e->x < 151)
                    e->x++;
                else
                    e->direction = 0;
            }
        }

        // Red: Follow player
        if (e->type == 3 &&
            frameCounter % 4 == 0) {

            if (e->x < playerX && e->x < 151)
                e->x++;
            else if (e->x > playerX && e->x > 8)
                e->x--;
        }

        if (e->y >= SCREEN_H - 5) {
            e->active = 0;
            damage_player();
        }
    }
}

// ========================================
// Enemy Shooting
// Only Purple and Red
// ========================================

static void update_enemy_shooting(void)
{
    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {

        if (!enemies[i].active)
            continue;

        // Green never shoots
        if (enemies[i].type == 1)
            continue;

        uint8_t chance;

        if (enemies[i].type == 2) {
            // Purple
            if (level == 1)
                chance = 80;
            else if (level == 2)
                chance = 70;
            else
                chance = 60;
        }
        else {
            // Red
            if (level == 1)
                chance = 45;
            else if (level == 2)
                chance = 38;
            else
                chance = 32;
        }

        if (random8() % chance == 0) {
            uint8_t speed =
                (level == 3) ? 4 : 3;

            enemy_fire(
                enemies[i].x,
                enemies[i].y + 6,
                0,
                speed
            );
        }
    }
}

// ========================================
// Boss Drawing
// ========================================

static uint16_t boss_color(void)
{
    if (bossStage == 0) return GREEN;
    if (bossStage == 1) return MAGENTA;
    if (bossStage == 2) return RED;

    return YELLOW;
}

static void draw_boss(uint8_t erase)
{
    if (!boss.active)
        return;

    uint8_t x = boss.x;
    uint8_t y = boss.y;

    if (erase) {
        LCD_drawBlock(
            x - 19, y - 11,
            x + 19, y + 11,
            BLACK
        );
        return;
    }

    uint16_t c = boss_color();

    LCD_drawBlock(
        x - 9, y - 8,
        x + 9, y + 8,
        c
    );

    if (bossStage == 0) {

        // Boss 1: Fighter
        LCD_drawBlock(
            x - 18, y - 2,
            x - 10, y + 5,
            GREEN
        );

        LCD_drawBlock(
            x + 10, y - 2,
            x + 18, y + 5,
            GREEN
        );

        LCD_drawBlock(
            x - 3, y - 10,
            x + 3, y - 6,
            WHITE
        );
    }
    else if (bossStage == 1) {

        // Boss 2: Carrier
        LCD_drawBlock(
            x - 18, y - 8,
            x - 10, y + 9,
            MAGENTA
        );

        LCD_drawBlock(
            x + 10, y - 8,
            x + 18, y + 9,
            MAGENTA
        );

        LCD_drawBlock(
            x - 5, y - 3,
            x + 5, y + 5,
            CYAN
        );
    }
    else if (bossStage == 2) {

        // Boss 3: Battleship
        LCD_drawBlock(
            x - 19, y - 4,
            x - 10, y + 9,
            RED
        );

        LCD_drawBlock(
            x + 10, y - 4,
            x + 19, y + 9,
            RED
        );

        LCD_drawBlock(
            x - 5, y - 10,
            x + 5, y - 5,
            WHITE
        );

        LCD_drawBlock(
            x - 4, y + 2,
            x + 4, y + 7,
            YELLOW
        );
    }
    else {

        // Boss 4: Laser Flagship
        LCD_drawBlock(
            x - 19, y - 8,
            x - 10, y + 10,
            YELLOW
        );

        LCD_drawBlock(
            x + 10, y - 8,
            x + 19, y + 10,
            YELLOW
        );

        LCD_drawBlock(
            x - 5, y - 10,
            x + 5, y - 5,
            RED
        );

        LCD_drawBlock(
            x - 4, y + 1,
            x + 4, y + 8,
            CYAN
        );
    }
}

// ========================================
// Boss Health Bar
// ========================================

static void clear_boss_health_bar(void)
{
    LCD_drawBlock(
        25, 25,
        135, 31,
        BLACK
    );
}

static void draw_boss_health_bar(void)
{
    if (!boss.active)
        return;

    clear_boss_health_bar();

    LCD_drawBlock(
        30, 26, 130, 29,
        WHITE
    );

    LCD_drawBlock(
        31, 27, 129, 28,
        BLACK
    );

    uint8_t width =
        (uint8_t)(
            (uint16_t)boss.hp * 98 /
            boss_max_hp()
        );

    if (width > 0) {
        LCD_drawBlock(
            31, 27,
            (uint8_t)(30 + width),
            28,
            RED
        );
    }
}

// ========================================
// Boss Spawning
// ========================================

static void spawn_boss(void)
{
    if (boss.active ||
        bossStage >= 4 ||
        score < bossThreshold)
        return;

    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
        enemies[i].active = 0;

    for (uint8_t i = 0;
         i < MAX_ENEMY_BULLETS; i++)
        enemyBullets[i].active = 0;

    boss.active = 1;

    boss.x = 80;
    boss.y = 51;

    boss.hp = boss_max_hp();
    boss.direction = 1;

    boss.summonSide = 0;

    boss.laserMode = 0;
    boss.laserCounter = 0;
    boss.laserX = boss.x;

    bossFireCounter = 0;
    minionCounter = 0;
}

// ========================================
// Boss Defeated
// Full HP Recovery
// ========================================

static void boss_defeated(void)
{
    if (!boss.active)
        return;

    uint8_t oldX = boss.x;
    uint8_t oldY = boss.y;

    boss.active = 0;
    boss.laserMode = 0;

    // Erase Boss
    LCD_drawBlock(
        oldX - 19, oldY - 11,
        oldX + 19, oldY + 11,
        BLACK
    );

    // Remove Boss HP bar
    clear_boss_health_bar();

    add_explosion(oldX, oldY);

    bossStage++;

    // Permanent 15% firing speed upgrade
    if (permanentFireLevel < 4)
        permanentFireLevel++;

    // NEW: Restore all player HP
    lives = MAX_HP;

    // Clear enemy attacks
    for (uint8_t i = 0;
         i < MAX_ENEMY_BULLETS; i++)
        enemyBullets[i].active = 0;

    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
        enemies[i].active = 0;

    // Set next Boss threshold
    if (bossStage < 4)
        bossThreshold = 25 * (bossStage + 1);
    else
        bossThreshold = 255;
}

// ========================================
// Boss Attack System
// ========================================

static void update_boss(void)
{
    if (!boss.active)
        return;

    // Boss movement
    uint8_t moveInterval;

    if (level == 1 && bossStage < 2)
        moveInterval = 2;
    else
        moveInterval = 1;

    uint8_t moveStep = 1;

    if (level == 3 && bossStage >= 2)
        moveStep = 2;

    if (frameCounter % moveInterval == 0) {

        if (boss.direction) {
            if (boss.x + moveStep < 140)
                boss.x += moveStep;
            else
                boss.direction = 0;
        }
        else {
            if (boss.x > 20 + moveStep)
                boss.x -= moveStep;
            else
                boss.direction = 1;
        }
    }

    // Boss projectiles
    if (++bossFireCounter >= boss_fire_interval()) {
        bossFireCounter = 0;

        uint8_t speed;

        if (level == 1)
            speed = 3;
        else if (level == 2)
            speed = 4;
        else
            speed = 5;

        if (bossStage == 0) {

            // Boss 1: Single shot
            enemy_fire(
                boss.x,
                boss.y + 12,
                0, speed
            );
        }
        else if (bossStage == 1) {

            // Boss 2: Double shot
            enemy_fire(
                boss.x - 8,
                boss.y + 12,
                0, speed
            );

            enemy_fire(
                boss.x + 8,
                boss.y + 12,
                0, speed
            );
        }
        else {

            // Boss 3 and 4: Three-way shot
            enemy_fire(
                boss.x - 10,
                boss.y + 12,
                -1, speed
            );

            enemy_fire(
                boss.x,
                boss.y + 12,
                0, speed
            );

            enemy_fire(
                boss.x + 10,
                boss.y + 12,
                1, speed
            );
        }
    }

    // Boss 2/3/4 summon small aircraft
    if (bossStage >= 1) {

        if (++minionCounter >=
            boss_summon_interval()) {

            minionCounter = 0;

            // Beside Boss, not random
            create_enemy(1);
        }
    }

    // Boss 4 laser
    if (bossStage == 3) {

        boss.laserCounter++;

        uint8_t idleFrames;
        uint8_t warningFrames;
        uint8_t fireFrames;

        if (level == 1) {
            idleFrames = 75;
            warningFrames = 18;
            fireFrames = 20;
        }
        else if (level == 2) {
            idleFrames = 64;
            warningFrames = 16;
            fireFrames = 22;
        }
        else {
            idleFrames = 54;
            warningFrames = 15;
            fireFrames = 25;
        }

        if (boss.laserMode == 0) {

            if (boss.laserCounter >= idleFrames) {
                boss.laserMode = 1;
                boss.laserCounter = 0;

                boss.laserX = boss.x;
            }
        }
        else if (boss.laserMode == 1) {

            if (boss.laserCounter >= warningFrames) {
                boss.laserMode = 2;
                boss.laserCounter = 0;
            }
        }
        else {

            if (boss.laserCounter >= fireFrames) {
                boss.laserMode = 0;
                boss.laserCounter = 0;
            }
        }
    }
}

// ========================================
// Boss 4 Laser
// ========================================

static uint8_t boss_laser_half_width(void)
{
    if (level == 1) return 4;
    if (level == 2) return 5;

    return 6;
}

static void draw_boss_laser(uint16_t color)
{
    if (!boss.active ||
        bossStage != 3 ||
        boss.laserMode == 0)
        return;

    uint8_t half = boss_laser_half_width();
    uint8_t x = boss.laserX;

    LCD_drawBlock(
        x - half,
        boss.y + 12,
        x + half,
        127,
        color
    );
}

// ========================================
// Reward Drawing
// ========================================

static void draw_drop(const Drop *d,
                      uint8_t erase)
{
    uint16_t color;

    if (erase)
        color = BLACK;
    else if (d->type == 1)
        color = CYAN;
    else
        color = GREEN;

    LCD_drawBlock(
        d->x - 3, d->y - 3,
        d->x + 3, d->y + 3,
        color
    );

    if (!erase) {
        LCD_drawBlock(
            d->x - 1, d->y - 1,
            d->x + 1, d->y + 1,
            YELLOW
        );
    }
}

// ========================================
// Buff Collection
// type 1 = Rapid Fire
// type 2 = Shield
// ========================================

static void collect_reward(uint8_t type)
{
    if (type == 1) {

        // Rapid Fire stacks up to 3
        if (rapidStacks < MAX_RAPID)
            rapidStacks++;

        // Refresh 6-second duration
        rapidStart = gameTime;
    }
    else {

        // Shield stacks up to 5
        if (shieldStacks < MAX_SHIELD)
            shieldStacks++;
    }
}

// ========================================
// 30% Dropped Reward
// Used by Green and Purple
// ========================================

static void maybe_drop_reward(uint8_t x,
                              uint8_t y)
{
    if (random8() % 10 >= 3)
        return;

    for (uint8_t i = 0; i < MAX_DROPS; i++) {
        if (drops[i].active)
            continue;

        drops[i].x = x;
        drops[i].y = y;

        // 60% Rapid Fire
        // 40% Shield
        drops[i].type =
            (random8() % 10 < 6) ? 1 : 2;

        drops[i].active = 1;
        return;
    }
}

// ========================================
// NEW: Guaranteed Red Enemy Buff
// Immediate, no item pickup
// ========================================

static void award_red_buff(void)
{
    uint8_t type;

    // 50% Rapid Fire
    // 50% Shield
    if (random8() & 1)
        type = 1;
    else
        type = 2;

    collect_reward(type);
}

// ========================================
// Unified Enemy Kill Rewards
// ========================================

static void enemy_defeated(uint8_t type,
                           uint8_t x,
                           uint8_t y,
                           uint8_t laserKill)
{
    // Green +1, Purple +2, Red +3
    add_score(type);

    add_explosion(x, y);

    if (type == 3) {

        // Red enemy:
        // ALWAYS grants an immediate buff.
        // No physical drop.
        award_red_buff();
    }
    else {

        // Green and Purple:
        // 30% chance to drop a reward.
        maybe_drop_reward(x, y);
    }

    // Only regular bullet kills charge ULT
    if (!laserKill) {
        if (ultimateCharge < ULT_MAX)
            ultimateCharge++;
    }
}

// ========================================
// Reward Movement
// ========================================

static void update_drops(void)
{
    for (uint8_t i = 0; i < MAX_DROPS; i++) {

        if (!drops[i].active)
            continue;

        if (drops[i].y >= 120)
            drops[i].active = 0;
        else
            drops[i].y += DROP_SPEED;
    }
}

// ========================================
// Player Damage
// ========================================

static void damage_player(void)
{
    if (invincible)
        return;

    if (shieldStacks > 0)
        shieldStacks--;
    else if (lives > 0) {
        lives--;
        // short high beep when the player loses health
        buzzer_beep(BUZZER_HIT_TOP, 100);
    }

    invincible = 20;

    add_explosion(playerX, PLAYER_Y);
}

// ========================================
// Player Ultimate Laser
// ========================================

static uint8_t ultimate_hits(uint8_t x,
                             uint8_t halfWidth)
{
    return (
        (int16_t)x + halfWidth >=
            (int16_t)playerX - ULT_HALF_WIDTH &&

        (int16_t)x - halfWidth <=
            (int16_t)playerX + ULT_HALF_WIDTH
    );
}

static void draw_ultimate(uint16_t color)
{
    if (!ultimateActive)
        return;

    uint8_t left =
        playerX - ULT_HALF_WIDTH;

    uint8_t right =
        playerX + ULT_HALF_WIDTH;

    LCD_drawBlock(
        left, PLAY_TOP,
        left + 1, PLAYER_Y - 13,
        color
    );

    LCD_drawBlock(
        right - 1, PLAY_TOP,
        right, PLAYER_Y - 13,
        color
    );

    LCD_drawBlock(
        playerX - 3, PLAY_TOP,
        playerX + 3, PLAYER_Y - 13,
        color
    );
}

static void activate_ultimate(void)
{
    if (ultimateCharge < ULT_MAX)
        return;

    if (ultimateActive)
        return;

    ultimateCharge = 0;
    ultimateActive = 1;

    ultimateStart = gameTime;

    lastUltimateHit =
        gameTime - ULT_BOSS_HIT_MS;
}

static void update_ultimate(void)
{
    if (!ultimateActive)
        return;

    if ((uint32_t)(gameTime - ultimateStart)
        >= ULT_DURATION_MS) {

        ultimateActive = 0;
        return;
    }

    // Ordinary enemies inside laser
    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {

        if (!enemies[i].active)
            continue;

        if (ultimate_hits(enemies[i].x, 5)) {

            uint8_t type = enemies[i].type;
            uint8_t x = enemies[i].x;
            uint8_t y = enemies[i].y;

            enemies[i].active = 0;

            // Red still gives immediate buff!
            enemy_defeated(type, x, y, 1);
        }
    }

    // Boss damage: 3 every 250 ms
    if (boss.active &&
        ultimate_hits(boss.x, 18) &&

        (uint32_t)(gameTime - lastUltimateHit)
            >= ULT_BOSS_HIT_MS) {

        lastUltimateHit = gameTime;

        if (boss.hp <= 3)
            boss_defeated();
        else
            boss.hp -= 3;
    }
}

// ========================================
// Collisions
// ========================================

static void check_collisions(void)
{
    // Player bullets vs enemies
    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {

        if (!enemies[i].active)
            continue;

        for (uint8_t j = 0; j < MAX_BULLETS; j++) {

            if (!bullets[j].active)
                continue;

            if (
                (int16_t)bullets[j].x + 1 >=
                    (int16_t)enemies[i].x - 5 &&

                (int16_t)bullets[j].x - 1 <=
                    (int16_t)enemies[i].x + 5 &&

                (int16_t)bullets[j].y + 4 >=
                    (int16_t)enemies[i].y - 4 &&

                (int16_t)bullets[j].y <=
                    (int16_t)enemies[i].y + 4
            ) {

                bullets[j].active = 0;

                if (enemies[i].hp > 0)
                    enemies[i].hp--;

                if (enemies[i].hp == 0) {

                    uint8_t type = enemies[i].type;
                    uint8_t x = enemies[i].x;
                    uint8_t y = enemies[i].y;

                    enemies[i].active = 0;

                    enemy_defeated(type, x, y, 0);
                }

                break;
            }
        }

        if (!enemies[i].active)
            continue;

        // Enemy body vs player
        if (
            (int16_t)enemies[i].x + 5 >=
                (int16_t)playerX - 8 &&

            (int16_t)enemies[i].x - 5 <=
                (int16_t)playerX + 8 &&

            (int16_t)enemies[i].y + 4 >=
                PLAYER_Y - 11 &&

            (int16_t)enemies[i].y - 4 <=
                PLAYER_Y + 9
        ) {
            enemies[i].active = 0;
            damage_player();
        }
    }

    // Player bullets vs Boss
    if (boss.active) {

        for (uint8_t j = 0; j < MAX_BULLETS; j++) {

            if (!bullets[j].active)
                continue;

            if (
                (int16_t)bullets[j].x + 1 >=
                    (int16_t)boss.x - 18 &&

                (int16_t)bullets[j].x - 1 <=
                    (int16_t)boss.x + 18 &&

                (int16_t)bullets[j].y + 4 >=
                    (int16_t)boss.y - 9 &&

                (int16_t)bullets[j].y <=
                    (int16_t)boss.y + 9
            ) {
                bullets[j].active = 0;

                if (boss.hp > 0)
                    boss.hp--;

                if (boss.hp == 0) {
                    boss_defeated();
                    break;
                }
            }
        }
    }

    // Enemy bullets vs player
    for (uint8_t i = 0;
         i < MAX_ENEMY_BULLETS; i++) {

        if (!enemyBullets[i].active)
            continue;

        if (
            (int16_t)enemyBullets[i].x + 1 >=
                (int16_t)playerX - 8 &&

            (int16_t)enemyBullets[i].x - 1 <=
                (int16_t)playerX + 8 &&

            (int16_t)enemyBullets[i].y + 3 >=
                PLAYER_Y - 11 &&

            (int16_t)enemyBullets[i].y <=
                PLAYER_Y + 9
        ) {
            enemyBullets[i].active = 0;
            damage_player();
        }
    }

    // Boss 4 laser vs player
    if (boss.active &&
        bossStage == 3 &&
        boss.laserMode == 2) {

        uint8_t half =
            boss_laser_half_width();

        if (
            (int16_t)playerX + 8 >=
                (int16_t)boss.laserX - half &&

            (int16_t)playerX - 8 <=
                (int16_t)boss.laserX + half
        ) {
            damage_player();
        }
    }

    // Physical reward collection
    for (uint8_t i = 0; i < MAX_DROPS; i++) {

        if (!drops[i].active)
            continue;

        if (
            (int16_t)drops[i].x + 3 >=
                (int16_t)playerX - 8 &&

            (int16_t)drops[i].x - 3 <=
                (int16_t)playerX + 8 &&

            (int16_t)drops[i].y + 3 >=
                PLAYER_Y - 11 &&

            (int16_t)drops[i].y - 3 <=
                PLAYER_Y + 9
        ) {
            collect_reward(drops[i].type);
            drops[i].active = 0;
        }
    }
}

// ========================================
// Scene Erasing
// ========================================

static void erase_scene(void)
{
    erase_player();

    for (uint8_t i = 0; i < MAX_BULLETS; i++) {
        if (bullets[i].active)
            draw_bullet(&bullets[i], BLACK);
    }

    draw_enemy_bullets(BLACK);

    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active)
            draw_enemy(&enemies[i], 1);
    }

    for (uint8_t i = 0; i < MAX_DROPS; i++) {
        if (drops[i].active)
            draw_drop(&drops[i], 1);
    }

    draw_boss(1);
    draw_boss_laser(BLACK);
    draw_effects(BLACK);
    draw_ultimate(BLACK);

    if (boss.active)
        clear_boss_health_bar();
}

// ========================================
// Scene Drawing
// ========================================

static void draw_scene(void)
{
    for (uint8_t i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active)
            draw_enemy(&enemies[i], 0);
    }

    draw_boss(0);

    for (uint8_t i = 0; i < MAX_DROPS; i++) {
        if (drops[i].active)
            draw_drop(&drops[i], 0);
    }

    for (uint8_t i = 0; i < MAX_BULLETS; i++) {
        if (bullets[i].active)
            draw_bullet(&bullets[i], YELLOW);
    }

    draw_enemy_bullets(RED);
    draw_effects(YELLOW);

    if (boss.active &&
        bossStage == 3 &&
        boss.laserMode != 0) {

        draw_boss_laser(
            boss.laserMode == 1 ?
            YELLOW : RED
        );
    }

    draw_ultimate(CYAN);
    draw_player();

    if (boss.active)
        draw_boss_health_bar();
}

// ========================================
// Pause Screen
// ========================================

static void pause_screen(void)
{
    LCD_setScreen(BLACK);

    LCD_drawString(
        52, 39,
        "PAUSED",
        YELLOW, BLACK
    );

    LCD_drawString(
        52, 58,
        "LEVEL:",
        WHITE, BLACK
    );

    LCD_drawChar(
        94, 58,
        '0' + level,
        CYAN, BLACK
    );

    LCD_drawString(
        20, 82,
        "SHORT: RESUME",
        WHITE, BLACK
    );

    LCD_drawString(
        20, 95,
        "LONG: LEVEL",
        GREEN, BLACK
    );
}

static void restore_screen(void)
{
    LCD_setScreen(BLACK);
    draw_hud();
    draw_scene();
}

static void change_level(void)
{
    level++;

    if (level > 3)
        level = 1;

    spawnCounter = 0;

    if (paused)
        pause_screen();
    else
        draw_hud();
}

// ========================================
// PC3 Pause / Level Button
// ========================================

static uint8_t pauseStable = 0;
static uint8_t pauseRawPrev = 0;
static uint8_t pauseLongDone = 0;

static uint32_t pauseDebounceStart = 0;
static uint32_t pauseButtonStart = 0;

static void handle_pause_button(uint32_t now)
{
    uint8_t rawPressed =
        !(PINC & (1 << PAUSE_BUTTON));

    if (rawPressed != pauseRawPrev) {
        pauseRawPrev = rawPressed;
        pauseDebounceStart = now;
    }

    if (
        (uint32_t)(now - pauseDebounceStart)
            >= DEBOUNCE_MS &&

        rawPressed != pauseStable
    ) {
        pauseStable = rawPressed;

        if (pauseStable) {
            pauseLongDone = 0;
            pauseButtonStart = now;
        }
        else {
            if (!pauseLongDone) {
                paused = !paused;

                if (paused)
                    pause_screen();
                else
                    restore_screen();
            }
        }
    }

    if (
        pauseStable &&
        !pauseLongDone &&

        (uint32_t)(now - pauseButtonStart)
            >= LONG_PRESS_MS
    ) {
        pauseLongDone = 1;
        change_level();
    }
}

// ========================================
// PC2 Manual Ultimate
// ========================================

static uint8_t ultStable = 0;
static uint8_t ultRawPrev = 0;
static uint32_t ultDebounceStart = 0;

static void handle_ultimate_button(uint32_t now)
{
    uint8_t rawPressed =
        !(PINC & (1 << ULT_BUTTON));

    if (rawPressed != ultRawPrev) {
        ultRawPrev = rawPressed;
        ultDebounceStart = now;
    }

    if (
        (uint32_t)(now - ultDebounceStart)
            >= DEBOUNCE_MS &&

        rawPressed != ultStable
    ) {
        ultStable = rawPressed;

        if (ultStable && !paused) {

            if (ultimateCharge >= ULT_MAX &&
                !ultimateActive) {

                activate_ultimate();
            }
        }
    }
}

// ========================================
// Reset Game
// ========================================

static void reset_game(void)
{
    playerX = 80;

    score = 0;
    lives = MAX_HP;
    level = 1;
    paused = 0;

    shieldStacks = 0;
    rapidStacks = 0;
    rapidStart = 0;

    permanentFireLevel = 0;
    lastShotTime = 0;

    ultimateCharge = 0;
    ultimateActive = 0;
    ultimateStart = 0;
    lastUltimateHit = 0;

    invincible = 0;

    frameCounter = 0;
    spawnCounter = 0;
    bossFireCounter = 0;
    minionCounter = 0;

    bossStage = 0;
    bossThreshold = 25;

    boss.active = 0;
    boss.laserMode = 0;
    boss.summonSide = 0;

    gameTime = 0;

    pauseStable = 0;
    pauseRawPrev = 0;
    pauseLongDone = 0;
    pauseDebounceStart = millis_now();

    ultStable = 0;
    ultRawPrev = 0;
    ultDebounceStart = millis_now();

    for (uint8_t i = 0; i < MAX_BULLETS; i++)
        bullets[i].active = 0;

    for (uint8_t i = 0;
         i < MAX_ENEMY_BULLETS; i++)
        enemyBullets[i].active = 0;

    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
        enemies[i].active = 0;

    for (uint8_t i = 0; i < MAX_DROPS; i++)
        drops[i].active = 0;

    for (uint8_t i = 0; i < MAX_EFFECTS; i++)
        effects[i].life = 0;

    LCD_setScreen(BLACK);
    draw_hud();
    draw_scene();
}

// ========================================
// Game Over / Victory
// ========================================

static void end_screen(uint8_t won)
{
    uint8_t held = 0;

    // long low beep when the game ends
    buzzer_beep(BUZZER_END_TOP, 600);

    LCD_setScreen(BLACK);

    if (won) {
        LCD_drawString(
            36, 32,
            "YOU WIN!",
            GREEN, BLACK
        );
    }
    else {
        LCD_drawString(
            36, 32,
            "GAME OVER",
            RED, BLACK
        );
    }

    LCD_drawString(
        36, 56,
        "SCORE:",
        WHITE, BLACK
    );

    draw_number(
        78, 56, score, YELLOW
    );

    LCD_drawString(
        8, 88,
        "HOLD RIGHT",
        CYAN, BLACK
    );

    LCD_drawString(
        8, 100,
        "TO RESTART",
        CYAN, BLACK
    );

    while (1) {

        buzzer_update();

        // hold the right arm to restart
        if (emg_get_direction() == DIR_RIGHT) {
            if (++held >= 35)
                return;
        }
        else {
            held = 0;
        }

        _delay_ms(35);
    }
}

// ========================================
// Main
// ========================================

// ========================================
// EMG Calibration on the LCD
// ========================================

// draws a value from 0 to 9999, the ADC goes up to 1023
static void draw_value(uint8_t x,
                       uint8_t y,
                       uint16_t value,
                       uint16_t color)
{
    char s[5];

    s[0] = '0' + value / 1000;
    s[1] = '0' + (value / 100) % 10;
    s[2] = '0' + (value / 10) % 10;
    s[3] = '0' + value % 10;
    s[4] = '\0';

    LCD_drawString(x, y, s, color, BLACK);
}

// shows the arm and what to do, counts 3 2 1, then measures for 1 s
static uint16_t calibration_step(char *arm,
                                 char *action,
                                 uint8_t channel)
{
    LCD_setScreen(BLACK);
    LCD_drawString(50, 24, arm, CYAN, BLACK);
    LCD_drawString(56, 44, action, YELLOW, BLACK);

    LCD_drawString(77, 68, "3", WHITE, BLACK);
    _delay_ms(1000);
    LCD_drawString(77, 68, "2", WHITE, BLACK);
    _delay_ms(1000);
    LCD_drawString(77, 68, "1", WHITE, BLACK);
    _delay_ms(1000);

    LCD_drawString(44, 68, "MEASURING...", GREEN, BLACK);
    uint16_t value = emg_measure_average(channel);
    return value;
}

// measures one arm relaxed and contracted, repeats until they are far enough apart
static void calibrate_arm_on_lcd(char *arm, uint8_t channel)
{
    while (1) {
        uint16_t relaxed = calibration_step(arm, "RELAX", channel);
        uint16_t contracted = calibration_step(arm, "CONTRACT", channel);

        LCD_setScreen(BLACK);
        LCD_drawString(50, 24, arm, CYAN, BLACK);
        LCD_drawString(20, 48, "RELAXED:", WHITE, BLACK);
        draw_value(92, 48, relaxed, YELLOW);
        LCD_drawString(20, 60, "CONTRACTED:", WHITE, BLACK);
        draw_value(92, 60, contracted, YELLOW);

        if (emg_set_threshold(channel, relaxed, contracted)) {
            LCD_drawString(62, 84, "OK!", GREEN, BLACK);
            _delay_ms(1500);
            return;
        }

        LCD_drawString(20, 84, "TOO WEAK, TRY AGAIN", RED, BLACK);
        _delay_ms(2000);
    }
}

// 1 while SW0, the pause button or the ultimate button is held
static uint8_t any_button_pressed(void)
{
    if (!(PINB & (1 << PB7))) {
        return 1;
    }
    if (!(PINC & (1 << PAUSE_BUTTON))) {
        return 1;
    }
    if (!(PINC & (1 << ULT_BUTTON))) {
        return 1;
    }
    return 0;
}

// waits for one press and release of any of the three buttons
static void wait_for_any_button(void)
{
    while (!any_button_pressed()) {
    }
    _delay_ms(50);
    while (any_button_pressed()) {
    }
    _delay_ms(50);
}

// whole calibration, any button starts it and any button starts the game after it
static void calibrate_on_lcd(void)
{
    LCD_setScreen(BLACK);
    LCD_drawString(47, 30, "CALIBRATION", YELLOW, BLACK);
    LCD_drawString(38, 60, "PRESS A BUTTON", WHITE, BLACK);
    wait_for_any_button();

    calibrate_arm_on_lcd("LEFT ARM", 0);
    calibrate_arm_on_lcd("RIGHT ARM", 1);

    LCD_setScreen(BLACK);
    LCD_drawString(62, 30, "READY", GREEN, BLACK);
    LCD_drawString(17, 60, "PRESS A BUTTON TO PLAY", WHITE, BLACK);
    wait_for_any_button();
}

int main(void)
{
    uart_init();
    lcd_init();
    button_init();
    buzzer_init();
    emg_init();
    sei();

    LCD_brightness(220);

    calibrate_on_lcd();

    for (;;) {

        // the EMG noise and the time are different every game
        rng ^= emg_get_left();
        rng ^= emg_get_right();
        rng ^= (uint16_t)emg_get_time_ms();

        if (rng == 0)
            rng = 0xACE1;

        reset_game();

        uint32_t lastFrame = millis_now();

        while (
            lives > 0 &&
            !(score >= WIN_SCORE &&
              bossStage >= 4)
        ) {

            uint32_t now = millis_now();
            uint8_t wasPaused = paused;

            // turns the beep off when its time is over
            buzzer_update();

            // Buttons
            handle_pause_button(now);
            handle_ultimate_button(now);

            if (wasPaused != paused)
                lastFrame = millis_now();

            if (paused) {
                lastFrame = millis_now();
                _delay_ms(5);
                continue;
            }

            uint32_t elapsed = now - lastFrame;

            if (elapsed < FRAME_MS) {
                _delay_ms(1);
                continue;
            }

            lastFrame = now;
            gameTime += elapsed;

            uint8_t oldScore = score;
            uint8_t oldLives = lives;
            uint8_t oldCharge = ultimateCharge;
            uint8_t oldShield = shieldStacks;
            uint8_t oldRapid = rapidStacks;

            // Clear previous positions
            erase_scene();

            // Player movement
            update_player();

            frameCounter++;

            // Move game objects
            update_bullets();
            update_enemy_bullets();
            update_enemies();
            update_boss();
            update_drops();
            update_effects();

            if (invincible > 0)
                invincible--;

            // Rapid Fire expiration
            if (
                rapidStacks > 0 &&

                (uint32_t)(gameTime - rapidStart)
                    >= RAPID_DURATION_MS
            ) {
                rapidStacks = 0;
            }

            // Automatic player fire
            if (
                (uint32_t)(gameTime - lastShotTime)
                    >= firing_interval_ms()
            ) {
                lastShotTime = gameTime;
                fire_bullet();
            }

            // Normal enemy spawning
            if (++spawnCounter >= spawn_interval()) {
                spawnCounter = 0;
                spawn_enemy();
            }

            // Only Purple and Red shoot
            update_enemy_shooting();

            // Collision and buff handling
            check_collisions();

            // Manual Ultimate effect
            update_ultimate();

            // Boss progression
            spawn_boss();

            // Draw updated objects
            draw_scene();

            // HUD refresh
            if (
                score != oldScore ||
                lives != oldLives ||
                ultimateCharge != oldCharge ||
                shieldStacks != oldShield ||
                rapidStacks != oldRapid
            ) {
                draw_hud();
            }
        }

        end_screen(
            score >= WIN_SCORE &&
            bossStage >= 4
        );
    }
}




















