#define SDL_MAIN_USE_CALLBACKS 1
#define _USE_MATH_DEFINES

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <string>
#include <math.h>

static SDL_Renderer *g_renderer = nullptr;

#define LOGICAL_W 1360
#define LOGICAL_H  720

static int win_w() { return LOGICAL_W; }
static int win_h() { return LOGICAL_H; }

// Grid
#define GRID_WIDTH  15
#define GRID_HEIGHT 7
#define CELL_SIZE   60
#define GRID_MARGIN 5

// HUD
#define HUD_CELL_SIZE   38
#define HUD_MARGIN       4
#define JOKER_COUNT      7
#define SCORE_ROWS       2
#define HUD_PADDING     10

#define UNDO_HISTORY 30

// ─── Animation System ────────────────────────────────────────────────────────
#define MAX_ANIMS     16
#define MAX_PARTICLES 200

typedef enum { ANIM_COLUMN_FLASH = 0, ANIM_COLOR_FLASH } AnimType;

typedef struct {
    AnimType type;
    int      data;
    Uint64   start_ms;
    Uint64   dur_ms;
} Anim;

typedef struct {
    float x, y, vx, vy, life, max_life;
    Uint8 r, g, b;
} Particle;

static Anim     g_anims[MAX_ANIMS];
static int      g_anim_n           = 0;
static Particle g_parts[MAX_PARTICLES];
static int      g_part_n           = 0;
static bool     g_gameover_spawned = false;

// ─── Types ───────────────────────────────────────────────────────────────────

typedef enum {
    COLOR_PINK,
    COLOR_BLUE,
    COLOR_YELLOW,
    COLOR_GREEN,
    COLOR_ORANGE,
    COLOR_NONE
} Color;

typedef struct {
    Color color;
    int filled;
    int hasStar;
} Cell;

typedef struct {
    Cell cellGrid[GRID_HEIGHT][GRID_WIDTH];
    int score_crossed[SCORE_ROWS][GRID_WIDTH];
    int jokers_used[JOKER_COUNT];
    int col_label_crossed[GRID_WIDTH];
    int color_score_crossed[5][SCORE_ROWS];
    int color_label_crossed[5];
    int playerPoints;
} gameContext;

typedef struct {
    SDL_Window   *window;
    SDL_Renderer *renderer;
    gameContext   ctx;
    gameContext   history[UNDO_HISTORY];
    int           history_count;
} AppState;

// ─── Score Values ─────────────────────────────────────────────────────────────

static const int SCORE_VALUES[SCORE_ROWS][GRID_WIDTH] = {
    { 5, 3, 3, 3, 2, 2, 2, 1, 2, 2, 2, 3, 3, 3, 5 },
    { 3, 2, 2, 2, 1, 1, 1, 0, 1, 1, 1, 2, 2, 2, 3 }
};

static const int COLOR_SCORE_VALUES[5][SCORE_ROWS] = {
    { 5, 3 }, { 5, 3 }, { 5, 3 }, { 5, 3 }, { 5, 3 }
};

// ─── Forward Declarations ────────────────────────────────────────────────────

static void setColor(SDL_Renderer *renderer, Color c);
static void setColorBrighter(SDL_Renderer *renderer, Color c);
static void drawFilledCircle(SDL_Renderer *renderer, int cx, int cy, int radius);
static void drawStar(SDL_Renderer *renderer, int cx, int cy, int outerR, int innerR);
static void drawCrossedX(SDL_Renderer *renderer, SDL_FRect rect);
static void drawCircleOutline(SDL_Renderer *renderer, int cx, int cy, int radius);
static void draw_button(SDL_Renderer *r, SDL_FRect rect, const char *label, SDL_Color bg, SDL_Color border);
static SDL_FRect btn_undo_rect();
static float color_hud_x();
static float color_hud_y(int colorIdx);
static SDL_AppResult handle_key_event_(gameContext *ctx, SDL_Scancode key_code);
static SDL_AppResult handle_left_click_(AppState *as, float x, float y);
static void generate_map(gameContext *ctx);
static void cross_out_column(gameContext *ctx, int col);
static void cross_out_color(gameContext *ctx, Color color);
static void check_color_complete(gameContext *ctx, Color color);
static void render_hud(AppState *as);
static void push_undo(AppState *as);
static void on_undo(AppState *as);
static bool is_game_over(gameContext *ctx);
static void anim_push(AnimType type, int data, Uint64 dur_ms);
static void spawn_confetti();
static void render_animations(SDL_Renderer *r);

// ─── Helpers ─────────────────────────────────────────────────────────────────

static float grid_start_x() {
    return win_w() / 2.0f - (GRID_WIDTH  * CELL_SIZE + GRID_MARGIN * (GRID_WIDTH  - 1)) / 2.0f;
}

static float grid_start_y() {
    float grid_h       = GRID_HEIGHT * CELL_SIZE + GRID_MARGIN * (GRID_HEIGHT - 1);
    float above        = HUD_PADDING + HUD_CELL_SIZE;                          // Spaltenlabel-Zeile
    float below        = HUD_PADDING + SCORE_ROWS * (HUD_CELL_SIZE + HUD_MARGIN)  // Score-Zeilen
                       + HUD_PADDING + HUD_CELL_SIZE                           // Joker-Zeile
                       + HUD_PADDING + 55.0f;                                  // Undo-Button
    float total        = above + grid_h + below;
    return (win_h() - total) / 2.0f + above;
}

static float grid_end_y() {
    return grid_start_y() + GRID_HEIGHT * CELL_SIZE + GRID_MARGIN * (GRID_HEIGHT - 1);
}

static float hud_col_x(int col) {
    float gx = grid_start_x();
    float grid_center_x = gx + col * (CELL_SIZE + GRID_MARGIN) + CELL_SIZE / 2.0f;
    return grid_center_x - HUD_CELL_SIZE / 2.0f;
}

static float hud_score_row_y(int row) {
    return grid_end_y() + HUD_PADDING + row * (HUD_CELL_SIZE + HUD_MARGIN);
}

static float hud_joker_y() {
    return hud_score_row_y(SCORE_ROWS) + HUD_PADDING;
}

static float hud_joker_x(int i) {
    float total = JOKER_COUNT * HUD_CELL_SIZE + (JOKER_COUNT - 1) * HUD_MARGIN;
    float start = win_w() / 2.0f - total / 2.0f;
    return start + i * (HUD_CELL_SIZE + HUD_MARGIN);
}

static SDL_FRect btn_undo_rect() {
    float bw = 200.0f, bh = 55.0f;
    return { win_w() / 2.0f - bw / 2.0f, hud_joker_y() + HUD_CELL_SIZE + HUD_PADDING, bw, bh };
}

static float color_hud_x() {
    return grid_start_x() + GRID_WIDTH * (CELL_SIZE + GRID_MARGIN) + HUD_PADDING;
}

static float color_hud_y(int colorIdx) {
    return grid_start_y() + colorIdx * (HUD_CELL_SIZE + HUD_MARGIN);
}

// ─── Game Logic ──────────────────────────────────────────────────────────────

static void generate_map(gameContext *ctx) {
    std::string colors = "GGGYYYYGBBBOYYYOGYGYYOOPBBOOGGBGPGGGGPPPYYOGGBPPGOOBBGGYYOPBPOOOOPBBOOOPPPPPBBPPPPYYOPBBBOYYBBBBPYYYGGGOO";
    std::string stars  = "NNNNNNNYNNNYNNNNNYNYNNNNYNNNNNYNNNNNYNNNNNNNNNNNNNYNNNNNNNYNNNNNNNNNNNNNNNNNNNYNYNNNNYNYNNNYNNNNNNNNNNYNNN";

    for (int y = 0; y < GRID_HEIGHT; y++) {
        for (int x = 0; x < GRID_WIDTH; x++) {
            switch (colors[y * GRID_WIDTH + x]) {
                case 'P': ctx->cellGrid[y][x].color = COLOR_PINK;   break;
                case 'B': ctx->cellGrid[y][x].color = COLOR_BLUE;   break;
                case 'Y': ctx->cellGrid[y][x].color = COLOR_YELLOW; break;
                case 'G': ctx->cellGrid[y][x].color = COLOR_GREEN;  break;
                case 'O': ctx->cellGrid[y][x].color = COLOR_ORANGE; break;
                default:  ctx->cellGrid[y][x].color = COLOR_NONE;   break;
            }
            ctx->cellGrid[y][x].hasStar = (stars[y * GRID_WIDTH + x] == 'Y');
        }
    }
}

static void initialize_game(gameContext *ctx) {
    SDL_zeroa(ctx->cellGrid);
    SDL_zeroa(ctx->score_crossed);
    SDL_zeroa(ctx->jokers_used);
    SDL_zeroa(ctx->col_label_crossed);
    SDL_zeroa(ctx->color_score_crossed);
    SDL_zeroa(ctx->color_label_crossed);
    ctx->playerPoints = 0;
    generate_map(ctx);

    // Sterne = -2 pro Stern, Joker = +1 pro ungenutztem Joker
    for (int y = 0; y < GRID_HEIGHT; y++)
        for (int x = 0; x < GRID_WIDTH; x++)
            if (ctx->cellGrid[y][x].hasStar)
                ctx->playerPoints -= 2;
    ctx->playerPoints += JOKER_COUNT;
    g_gameover_spawned = false;
    g_part_n = 0;
    g_anim_n = 0;
}

static bool is_click_allowed(gameContext *ctx, int col, int row) {
    if (row < 0 || row >= GRID_HEIGHT || col < 0 || col >= GRID_WIDTH) return false;
    if (ctx->cellGrid[row][col].filled)  return true;
    if (col == GRID_WIDTH / 2)           return true;
    if (row > 0             && ctx->cellGrid[row-1][col].filled) return true;
    if (row < GRID_HEIGHT-1 && ctx->cellGrid[row+1][col].filled) return true;
    if (col > 0             && ctx->cellGrid[row][col-1].filled) return true;
    if (col < GRID_WIDTH-1  && ctx->cellGrid[row][col+1].filled) return true;
    return false;
}

static void cross_out_column(gameContext *ctx, int col) {
    if (col < 0 || col >= GRID_WIDTH) return;
    for (int sr = 0; sr < SCORE_ROWS; sr++)
        if (ctx->score_crossed[sr][col]) return;

    int score_row = ctx->col_label_crossed[col] ? 1 : 0;
    ctx->col_label_crossed[col] = 1;
    ctx->score_crossed[score_row][col] = 1;
    ctx->playerPoints += SCORE_VALUES[score_row][col];
    anim_push(ANIM_COLUMN_FLASH, col, 800);
}

static void cross_out_color(gameContext *ctx, Color color) {
    int ci = (int)color;
    if (ci < 0 || ci >= 5) return;
    for (int sr = 0; sr < SCORE_ROWS; sr++)
        if (ctx->color_score_crossed[ci][sr]) return;

    int score_row = ctx->color_label_crossed[ci] ? 1 : 0;
    ctx->color_label_crossed[ci] = 1;
    ctx->color_score_crossed[ci][score_row] = 1;
    ctx->playerPoints += COLOR_SCORE_VALUES[ci][score_row];
    anim_push(ANIM_COLOR_FLASH, ci, 1000);
}

static void check_color_complete(gameContext *ctx, Color color) {
    if (color == COLOR_NONE) return;
    for (int y = 0; y < GRID_HEIGHT; y++)
        for (int x = 0; x < GRID_WIDTH; x++)
            if (ctx->cellGrid[y][x].color == color && !ctx->cellGrid[y][x].filled)
                return;
    cross_out_color(ctx, color);
}

static void push_undo(AppState *as) {
    if (as->history_count < UNDO_HISTORY) {
        as->history[as->history_count++] = as->ctx;
    } else {
        for (int i = 0; i < UNDO_HISTORY - 1; i++)
            as->history[i] = as->history[i + 1];
        as->history[UNDO_HISTORY - 1] = as->ctx;
    }
}

static void on_undo(AppState *as) {
    if (as->history_count == 0) return;
    as->ctx = as->history[--as->history_count];
}

static bool is_game_over(gameContext *ctx) {
    for (int i = 0; i < 5; i++)
        if (!ctx->color_label_crossed[i]) return false;
    return true;
}

// ─── Animation Functions ────────────────────────────────────────────────────

static void anim_push(AnimType type, int data, Uint64 dur_ms) {
    for (int i = 0; i < g_anim_n; i++) {
        if (g_anims[i].type == type && g_anims[i].data == data) {
            g_anims[i].start_ms = SDL_GetTicks();
            return;
        }
    }
    if (g_anim_n < MAX_ANIMS)
        g_anims[g_anim_n++] = { type, data, SDL_GetTicks(), dur_ms };
}

static void spawn_confetti() {
    if (g_gameover_spawned) return;
    g_gameover_spawned = true;
    const Uint8 pal[][3] = {
        {210,70,140},{50,100,220},{240,210,60},{60,180,90},{240,140,50},
        {255,80,80},{80,200,255},{255,255,100},{200,100,255},{100,255,200}
    };
    for (int i = 0; i < 180 && g_part_n < MAX_PARTICLES; i++) {
        int ci  = SDL_rand(10);
        float px  = (float)SDL_rand(LOGICAL_W);
        float vy  = -(float)(SDL_rand(5) + 4);
        float vx  = ((float)SDL_rand(100) - 50) / 30.0f;
        float life = (float)(SDL_rand(2000) + 2000);
        g_parts[g_part_n++] = { px, (float)(LOGICAL_H + 5),
                                 vx, vy, life, life,
                                 pal[ci][0], pal[ci][1], pal[ci][2] };
    }
}

static void render_animations(SDL_Renderer *r) {
    Uint64 now = SDL_GetTicks();

    // ── Spalten- und Farb-Flash-Animationen ───────────────────────────────────
    int keep = 0;
    for (int i = 0; i < g_anim_n; i++) {
        Anim *a = &g_anims[i];
        float t = (float)(now - a->start_ms) / (float)a->dur_ms;
        if (t >= 1.0f) continue;
        g_anims[keep++] = *a;
        float fade = 1.0f - t;

        if (a->type == ANIM_COLUMN_FLASH) {
            float sx = grid_start_x() + a->data * (CELL_SIZE + GRID_MARGIN);
            float sy = grid_start_y();
            float ch = GRID_HEIGHT * (CELL_SIZE + GRID_MARGIN) - GRID_MARGIN;
            // Heller gelber Schimmer ueber der ganzen Spalte
            SDL_FRect rect = { sx, sy, (float)CELL_SIZE, ch };
            SDL_SetRenderDrawColor(r, 255, 255, 150, (Uint8)(fade * 160));
            SDL_RenderFillRect(r, &rect);
            // Leuchtender Rahmen
            SDL_SetRenderDrawColor(r, 255, 200, 0, (Uint8)(fade * 255));
            for (int th = 0; th < 4; th++) {
                SDL_FRect br = { rect.x - th, rect.y - th,
                                 rect.w + th*2, rect.h + th*2 };
                SDL_RenderRect(r, &br);
            }
        } else if (a->type == ANIM_COLOR_FLASH) {
            float chx = color_hud_x();
            float cx  = chx + HUD_CELL_SIZE / 2.0f;
            float cy  = color_hud_y(a->data) + HUD_CELL_SIZE / 2.0f;
            // 3 expandierende Ringe
            for (int ring = 0; ring < 3; ring++) {
                float rt = t + ring * 0.22f;
                if (rt > 1.0f) rt = 1.0f;
                int   radius = (int)(rt * 100.0f);
                Uint8 alpha  = (Uint8)((1.0f - rt) * 230.0f);
                SDL_SetRenderDrawColor(r, 255, 220, 50, alpha);
                drawCircleOutline(r, (int)cx, (int)cy, radius);
            }
        }
    }
    g_anim_n = keep;

    // ── Konfetti-Partikel ─────────────────────────────────────────────────────
    static Uint64 last_tick = 0;
    float dt_ms = last_tick ? (float)(now - last_tick) : 16.0f;
    last_tick = now;

    int pkeep = 0;
    for (int i = 0; i < g_part_n; i++) {
        Particle *p = &g_parts[i];
        p->life -= dt_ms;
        if (p->life <= 0.0f) continue;
        p->x  += p->vx;
        p->y  += p->vy;
        p->vy += 0.10f;  // Schwerkraft
        g_parts[pkeep++] = *p;

        Uint8 alpha = (Uint8)(p->life / p->max_life * 255.0f);
        SDL_SetRenderDrawColor(r, p->r, p->g, p->b, alpha);
        SDL_FRect pr = { p->x - 5.0f, p->y - 5.0f, 10.0f, 10.0f };
        SDL_RenderFillRect(r, &pr);
    }
    g_part_n = pkeep;
}

// ─── Rendering ───────────────────────────────────────────────────────────────

static void setColor(SDL_Renderer *renderer, Color c) {
    switch (c) {
        case COLOR_PINK:   SDL_SetRenderDrawColor(renderer, 210,  70, 140, 255); break;
        case COLOR_BLUE:   SDL_SetRenderDrawColor(renderer,  50, 100, 220, 255); break;
        case COLOR_YELLOW: SDL_SetRenderDrawColor(renderer, 240, 210,  60, 255); break;
        case COLOR_GREEN:  SDL_SetRenderDrawColor(renderer,  60, 180,  90, 255); break;
        case COLOR_ORANGE: SDL_SetRenderDrawColor(renderer, 240, 140,  50, 255); break;
        default:           SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255); break;
    }
}

static void setColorBrighter(SDL_Renderer *renderer, Color c) {
    switch (c) {
        case COLOR_PINK:   SDL_SetRenderDrawColor(renderer, 240, 120, 180, 255); break;
        case COLOR_BLUE:   SDL_SetRenderDrawColor(renderer, 100, 150, 255, 255); break;
        case COLOR_YELLOW: SDL_SetRenderDrawColor(renderer, 250, 225,  80, 255); break;
        case COLOR_GREEN:  SDL_SetRenderDrawColor(renderer, 110, 220, 140, 255); break;
        case COLOR_ORANGE: SDL_SetRenderDrawColor(renderer, 255, 185, 110, 255); break;
        default:           SDL_SetRenderDrawColor(renderer, 230, 230, 230, 255); break;
    }
}

static void drawFilledCircle(SDL_Renderer *renderer, int cx, int cy, int radius) {
    for (int dy = -radius; dy <= radius; dy++) {
        int dx = (int)SDL_sqrt((double)(radius * radius - dy * dy));
        SDL_RenderLine(renderer, (float)(cx - dx), (float)(cy + dy), (float)(cx + dx), (float)(cy + dy));
    }
}

static void drawStar(SDL_Renderer *renderer, int cx, int cy, int outerR, int innerR) {
    const int points = 10;
    SDL_FPoint p[points];
    for (int i = 0; i < points; i++) {
        double angle = (M_PI / 5.0) * i - M_PI / 2.0;
        int r = (i % 2 == 0) ? outerR : innerR;
        p[i].x = (float)(cx + cos(angle) * r);
        p[i].y = (float)(cy + sin(angle) * r);
    }
    for (int t = -1; t <= 1; t++) {
        for (int i = 0; i < points; i++) {
            int next = (i + 1) % points;
            SDL_RenderLine(renderer, p[i].x + (float)t, p[i].y, p[next].x + (float)t, p[next].y);
            SDL_RenderLine(renderer, p[i].x, p[i].y + (float)t, p[next].x, p[next].y + (float)t);
        }
    }
}

static void drawCrossedX(SDL_Renderer *renderer, SDL_FRect rect) {
    float m = rect.w * 0.12f;
    for (int t = -2; t <= 2; t++) {
        SDL_RenderLine(renderer, rect.x+m+(float)t, rect.y+m, rect.x+rect.w-m+(float)t, rect.y+rect.h-m);
        SDL_RenderLine(renderer, rect.x+rect.w-m+(float)t, rect.y+m, rect.x+m+(float)t, rect.y+rect.h-m);
    }
}

static void drawCircleOutline(SDL_Renderer *renderer, int cx, int cy, int radius) {
    for (int t = -2; t <= 2; t++) {
        int r = radius + t;
        for (int deg = 0; deg < 360; deg++) {
            double angle = deg * M_PI / 180.0;
            SDL_RenderPoint(renderer,
                (float)(cx + cos(angle) * r),
                (float)(cy + sin(angle) * r));
        }
    }
}

static void draw_button(SDL_Renderer *r, SDL_FRect rect, const char *label, SDL_Color bg, SDL_Color border) {
    SDL_SetRenderDrawColor(r, bg.r, bg.g, bg.b, bg.a);
    SDL_RenderFillRect(r, &rect);
    SDL_SetRenderDrawColor(r, border.r, border.g, border.b, border.a);
    SDL_RenderRect(r, &rect);

    int len = (int)SDL_strlen(label);
    float tx = rect.x + rect.w / 2.0f - (len * 16) / 2.0f;
    float ty = rect.y + rect.h / 2.0f - 8.0f;
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_SetRenderScale(r, 2.0f, 2.0f);
    SDL_RenderDebugText(r, tx / 2.0f, ty / 2.0f, label);
    SDL_SetRenderScale(r, 1.0f, 1.0f);
}

static void render_hud(AppState *as) {
    SDL_Renderer *r = as->renderer;
    gameContext  *ctx = &as->ctx;
    Color colors[5] = { COLOR_PINK, COLOR_BLUE, COLOR_YELLOW, COLOR_GREEN, COLOR_ORANGE };

    // ── Column labels A–O ────────────────────────────────────────────────────
    float label_y = grid_start_y() - 40.0f;
    for (int col = 0; col < GRID_WIDTH; col++) {
        float cx = grid_start_x() + col * (CELL_SIZE + GRID_MARGIN) + CELL_SIZE / 2.0f;
        char label[2] = { (char)('A' + col), '\0' };

        SDL_SetRenderDrawColor(r, 220, 220, 220, 255);
        SDL_SetRenderScale(r, 3.0f, 3.0f);
        SDL_RenderDebugText(r, (cx - 12.0f) / 3.0f, label_y / 3.0f, label);
        SDL_SetRenderScale(r, 1.0f, 1.0f);

        if (ctx->col_label_crossed[col]) {
            SDL_SetRenderDrawColor(r, 220, 50, 50, 255);
            float line_y = label_y + 12.0f;
            for (int t = -1; t <= 1; t++)
                SDL_RenderLine(r, cx - 12.0f, line_y + t, cx + 12.0f, line_y + t);
        }
    }

    // ── Score rows ───────────────────────────────────────────────────────────
    for (int row = 0; row < SCORE_ROWS; row++) {
        float ry = hud_score_row_y(row);
        for (int col = 0; col < GRID_WIDTH; col++) {
            SDL_FRect rect = { hud_col_x(col), ry, (float)HUD_CELL_SIZE, (float)HUD_CELL_SIZE };
            int cx = (int)(rect.x + rect.w / 2);
            int cy = (int)(rect.y + rect.h / 2);

            SDL_SetRenderDrawColor(r, 60, 60, 60, 255);
            SDL_RenderFillRect(r, &rect);
            SDL_SetRenderDrawColor(r, 180, 180, 180, 255);
            SDL_RenderRect(r, &rect);

            char buf[4];
            SDL_snprintf(buf, sizeof(buf), "%d", SCORE_VALUES[row][col]);
            int char_count = (int)SDL_strlen(buf);
            float text_x = cx - (char_count * 14) / 2.0f;
            float text_y = (float)(cy - 8);
            SDL_SetRenderDrawColor(r, 220, 220, 220, 255);
            SDL_SetRenderScale(r, 2.0f, 2.0f);
            SDL_RenderDebugText(r, text_x / 2.0f, text_y / 2.0f, buf);
            SDL_SetRenderScale(r, 1.0f, 1.0f);

            if (ctx->score_crossed[row][col]) {
                SDL_SetRenderDrawColor(r, 220, 50, 50, 255);
                drawCircleOutline(r, cx, cy, (int)(rect.w / 2) - 4);
            }
        }
    }

    // ── Jokers ───────────────────────────────────────────────────────────────
    float jy = hud_joker_y();

    SDL_SetRenderDrawColor(r, 200, 200, 200, 255);
    SDL_SetRenderScale(r, 2.0f, 2.0f);
    SDL_RenderDebugText(r, (win_w() / 2.0f - 22.0f) / 2.0f, (jy - 22.0f) / 2.0f, "Joker");
    SDL_SetRenderScale(r, 1.0f, 1.0f);

    for (int i = 0; i < JOKER_COUNT; i++) {
        SDL_FRect rect = { hud_joker_x(i), jy, (float)HUD_CELL_SIZE, (float)HUD_CELL_SIZE };
        int cx = (int)(rect.x + rect.w / 2);
        int cy = (int)(rect.y + rect.h / 2);

        SDL_SetRenderDrawColor(r, 70, 60, 90, 255);
        SDL_RenderFillRect(r, &rect);
        SDL_SetRenderDrawColor(r, 180, 140, 255, 255);
        SDL_RenderRect(r, &rect);

        if (!ctx->jokers_used[i]) {
            SDL_SetRenderDrawColor(r, 200, 180, 255, 255);
            drawStar(r, cx, cy, HUD_CELL_SIZE / 3, HUD_CELL_SIZE / 6);
        } else {
            SDL_SetRenderDrawColor(r, 220, 50, 50, 255);
            drawCrossedX(r, rect);
        }
    }

    // ── Color scores (rechts vom Grid) ───────────────────────────────────────
    float chx = color_hud_x();

    SDL_SetRenderDrawColor(r, 200, 200, 200, 255);
    SDL_SetRenderScale(r, 2.0f, 2.0f);
    SDL_RenderDebugText(r, chx / 2.0f, (grid_start_y() - 22.0f) / 2.0f, "Farbe");
    SDL_SetRenderScale(r, 1.0f, 1.0f);

    for (int i = 0; i < 5; i++) {
        float cy_base = color_hud_y(i);

        SDL_FRect icon = { chx, cy_base, (float)HUD_CELL_SIZE, (float)HUD_CELL_SIZE };
        int icx = (int)(icon.x + icon.w / 2);
        int icy = (int)(icon.y + icon.h / 2);

        setColor(r, colors[i]);
        SDL_RenderFillRect(r, &icon);
        setColorBrighter(r, colors[i]);
        drawFilledCircle(r, icx, icy, (int)(icon.w / 2) - 4);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderRect(r, &icon);

        if (ctx->color_label_crossed[i]) {
            SDL_SetRenderDrawColor(r, 220, 50, 50, 255);
            float line_y = cy_base + HUD_CELL_SIZE / 2.0f;
            for (int t = -1; t <= 1; t++)
                SDL_RenderLine(r, chx, line_y + t, chx + HUD_CELL_SIZE, line_y + t);
        }

        for (int sr = 0; sr < SCORE_ROWS; sr++) {
            SDL_FRect rect = {
                chx + HUD_CELL_SIZE + HUD_MARGIN + sr * (HUD_CELL_SIZE + HUD_MARGIN),
                cy_base,
                (float)HUD_CELL_SIZE,
                (float)HUD_CELL_SIZE
            };
            int rcx = (int)(rect.x + rect.w / 2);
            int rcy = (int)(rect.y + rect.h / 2);

            SDL_SetRenderDrawColor(r, 60, 60, 60, 255);
            SDL_RenderFillRect(r, &rect);
            SDL_SetRenderDrawColor(r, 180, 180, 180, 255);
            SDL_RenderRect(r, &rect);

            char buf[4];
            SDL_snprintf(buf, sizeof(buf), "%d", COLOR_SCORE_VALUES[i][sr]);
            int char_count = (int)SDL_strlen(buf);
            float text_x = rcx - (char_count * 14) / 2.0f;
            SDL_SetRenderDrawColor(r, 220, 220, 220, 255);
            SDL_SetRenderScale(r, 2.0f, 2.0f);
            SDL_RenderDebugText(r, text_x / 2.0f, (rcy - 8.0f) / 2.0f, buf);
            SDL_SetRenderScale(r, 1.0f, 1.0f);

            if (ctx->color_score_crossed[i][sr]) {
                SDL_SetRenderDrawColor(r, 220, 50, 50, 255);
                drawCircleOutline(r, rcx, rcy, (int)(rect.w / 2) - 4);
            }
        }
    }

    // ── Score Display (links vom Grid) ───────────────────────────────────────
    float score_w = 160.0f;
    float score_h = 100.0f;
    float score_x = grid_start_x() - score_w - HUD_PADDING;
    float score_y = grid_start_y();

    SDL_FRect score_rect = { score_x, score_y, score_w, score_h };
    SDL_SetRenderDrawColor(r, 40, 40, 40, 255);
    SDL_RenderFillRect(r, &score_rect);
    SDL_SetRenderDrawColor(r, 200, 200, 200, 255);
    SDL_RenderRect(r, &score_rect);

    SDL_SetRenderScale(r, 2.0f, 2.0f);
    SDL_SetRenderDrawColor(r, 180, 180, 180, 255);
    SDL_RenderDebugText(r, (score_x + score_w / 2.0f - 24.0f) / 2.0f, (score_y + 10.0f) / 2.0f, "SCORE");
    SDL_SetRenderScale(r, 1.0f, 1.0f);

    char score_buf[16];
    SDL_snprintf(score_buf, sizeof(score_buf), "%d", ctx->playerPoints);
    int sc_len = (int)SDL_strlen(score_buf);
    float sc_x = score_x + score_w / 2.0f - (sc_len * 24) / 2.0f;
    SDL_SetRenderScale(r, 4.0f, 4.0f);
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_RenderDebugText(r, sc_x / 4.0f, (score_y + 50.0f) / 4.0f, score_buf);
    SDL_SetRenderScale(r, 1.0f, 1.0f);

    // ── Buttons ──────────────────────────────────────────────────────────────
    draw_button(r, btn_undo_rect(), "Undo",
        { 80, 50, 40, 255 }, { 200, 120, 80, 255 });

    // ── Game Over Overlay ─────────────────────────────────────────────────────
    if (is_game_over(ctx)) {
        SDL_SetRenderDrawColor(r, 0, 0, 0, 180);
        SDL_FRect overlay = { 0, 0, (float)win_w(), (float)win_h() };
        SDL_RenderFillRect(r, &overlay);

        float cx = win_w()  / 2.0f;
        float cy = win_h() / 2.0f;

        const char *title = "Spiel vorbei!";
        float title_w = SDL_strlen(title) * 8.0f * 6.0f;
        SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
        SDL_SetRenderScale(r, 6.0f, 6.0f);
        SDL_RenderDebugText(r, (cx - title_w / 2.0f) / 6.0f, (cy - 60.0f) / 6.0f, title);
        SDL_SetRenderScale(r, 1.0f, 1.0f);

        char buf[32];
        SDL_snprintf(buf, sizeof(buf), "Score: %d", ctx->playerPoints);
        float score_w = SDL_strlen(buf) * 8.0f * 4.0f;
        SDL_SetRenderDrawColor(r, 255, 220, 80, 255);
        SDL_SetRenderScale(r, 4.0f, 4.0f);
        SDL_RenderDebugText(r, (cx - score_w / 2.0f) / 4.0f, (cy + 10.0f) / 4.0f, buf);
        SDL_SetRenderScale(r, 1.0f, 1.0f);

        // Reset-Button
        SDL_FRect reset_btn = { cx - 100.0f, cy + 80.0f, 200.0f, 60.0f };
        draw_button(r, reset_btn, "Neu starten",
            { 40, 120, 60, 255 }, { 80, 220, 100, 255 });
    }
}

static bool render_game(AppState *as) {
    float startX = grid_start_x();
    float startY = grid_start_y();

    for (int y = 0; y < GRID_HEIGHT; y++) {
        for (int x = 0; x < GRID_WIDTH; x++) {
            Cell cell = as->ctx.cellGrid[y][x];

            SDL_FRect rect = {
                startX + x * (CELL_SIZE + GRID_MARGIN),
                startY + y * (CELL_SIZE + GRID_MARGIN),
                (float)CELL_SIZE,
                (float)CELL_SIZE
            };

            int cx = (int)(rect.x + rect.w / 2);
            int cy = (int)(rect.y + rect.h / 2);

            setColor(as->renderer, cell.color);
            SDL_RenderFillRect(as->renderer, &rect);

            setColorBrighter(as->renderer, cell.color);
            drawFilledCircle(as->renderer, cx, cy, (int)(rect.w / 2) - 4);

            SDL_SetRenderDrawColor(as->renderer, 0, 0, 0, 255);
            SDL_RenderRect(as->renderer, &rect);

            if (cell.hasStar) {
                SDL_SetRenderDrawColor(as->renderer, 255, 255, 255, 255);
                drawStar(as->renderer, cx, cy, (int)rect.w / 3, (int)rect.w / 6);
            }

            if (cell.filled) {
                SDL_SetRenderDrawColor(as->renderer, 0, 0, 0, 255);
                drawCrossedX(as->renderer, rect);
            }
        }
    }
    return true;
}

// ─── Event Handlers ──────────────────────────────────────────────────────────

static SDL_AppResult handle_left_click_(AppState *as, float x, float y) {
    gameContext *ctx = &as->ctx;
    float startX = grid_start_x();
    float startY = grid_start_y();

    // ── Button clicks ────────────────────────────────────────────────────────
    SDL_FRect btn_undo = btn_undo_rect();
    if (x >= btn_undo.x && x <= btn_undo.x + btn_undo.w &&
        y >= btn_undo.y && y <= btn_undo.y + btn_undo.h) {
        on_undo(as);
        return SDL_APP_CONTINUE;
    }

    // ── Game Over – nur Reset-Button reagiert ────────────────────────────────
    if (is_game_over(ctx)) {
        float cx = win_w()  / 2.0f;
        float cy = win_h() / 2.0f;
        SDL_FRect reset_btn = { cx - 100.0f, cy + 80.0f, 200.0f, 60.0f };
        if (x >= reset_btn.x && x <= reset_btn.x + reset_btn.w &&
            y >= reset_btn.y && y <= reset_btn.y + reset_btn.h) {
            initialize_game(ctx);
            as->history_count = 0;
        }
        return SDL_APP_CONTINUE;
    }

    // ── Label click A–O ──────────────────────────────────────────────────────
    float label_y = startY - 40.0f;
    for (int c = 0; c < GRID_WIDTH; c++) {
        float cx = startX + c * (CELL_SIZE + GRID_MARGIN) + CELL_SIZE / 2.0f;
        if (x >= cx - 15.0f && x <= cx + 15.0f && y >= label_y - 5.0f && y <= label_y + 30.0f) {
            push_undo(as);
            ctx->col_label_crossed[c] = 1;
            return SDL_APP_CONTINUE;
        }
    }

    // ── Grid click ───────────────────────────────────────────────────────────
    float gridEndX = startX + GRID_WIDTH  * (CELL_SIZE + GRID_MARGIN);
    float gridEndY = startY + GRID_HEIGHT * (CELL_SIZE + GRID_MARGIN);

    if (x >= startX && x < gridEndX && y >= startY && y < gridEndY) {
        int col = (int)(x - startX) / (CELL_SIZE + GRID_MARGIN);
        int row = (int)(y - startY) / (CELL_SIZE + GRID_MARGIN);

        if (col >= 0 && col < GRID_WIDTH && row >= 0 && row < GRID_HEIGHT) {
            if (is_click_allowed(ctx, col, row) && !ctx->cellGrid[row][col].filled) {
                push_undo(as);
                Color cellColor = ctx->cellGrid[row][col].color;
                ctx->cellGrid[row][col].filled = 1;

                if (ctx->cellGrid[row][col].hasStar)
                    ctx->playerPoints += 2;

                check_color_complete(ctx, cellColor);

                int filled_count = 0;
                for (int r = 0; r < GRID_HEIGHT; r++)
                    if (ctx->cellGrid[r][col].filled) filled_count++;
                if (filled_count == GRID_HEIGHT)
                    cross_out_column(ctx, col);
                if (is_game_over(ctx))
                    spawn_confetti();
            }
        }
        return SDL_APP_CONTINUE;
    }

    // ── Joker click ──────────────────────────────────────────────────────────
    float jy = hud_joker_y();
    for (int i = 0; i < JOKER_COUNT; i++) {
        SDL_FRect rect = { hud_joker_x(i), jy, (float)HUD_CELL_SIZE, (float)HUD_CELL_SIZE };
        if (x >= rect.x && x <= rect.x + rect.w && y >= rect.y && y <= rect.y + rect.h) {
            if (!ctx->jokers_used[i]) {
                push_undo(as);
                ctx->jokers_used[i] = 1;
                ctx->playerPoints -= 1;
            }
            return SDL_APP_CONTINUE;
        }
    }

    // ── Color icon click ─────────────────────────────────────────────────────
    float chx = color_hud_x();
    for (int i = 0; i < 5; i++) {
        float cy_base = color_hud_y(i);
        SDL_FRect icon = { chx, cy_base, (float)HUD_CELL_SIZE, (float)HUD_CELL_SIZE };
        if (x >= icon.x && x <= icon.x + icon.w && y >= icon.y && y <= icon.y + icon.h) {
            push_undo(as);
            ctx->color_label_crossed[i] = 1;
            return SDL_APP_CONTINUE;
        }
    }

    return SDL_APP_CONTINUE;
}

static SDL_AppResult handle_key_event_(gameContext *ctx, SDL_Scancode key_code) {
    (void)ctx;
    switch (key_code) {
        default: break;
    }
    return SDL_APP_CONTINUE;
}

// ─── SDL Callbacks ───────────────────────────────────────────────────────────

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {
    (void)argc; (void)argv;

    if (!SDL_SetAppMetadata("Noch Mal!", "1.0", "com.MarvinD00.myGame")) return SDL_APP_FAILURE;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK)) return SDL_APP_FAILURE;
    SDL_srand((Uint32)SDL_GetTicks());

    AppState *as = (AppState *)SDL_calloc(1, sizeof(AppState));
    if (!as) return SDL_APP_FAILURE;
    *appstate = as;

#ifdef __ANDROID__
    if (!SDL_CreateWindowAndRenderer("Noch Mal!", 0, 0,
                                     0, &as->window, &as->renderer))
#else
    if (!SDL_CreateWindowAndRenderer("Noch Mal!", 1920, 1080,
                                     SDL_WINDOW_RESIZABLE, &as->window, &as->renderer))
#endif
        return SDL_APP_FAILURE;

    g_renderer = as->renderer;
    SDL_SetRenderLogicalPresentation(as->renderer, LOGICAL_W, LOGICAL_H,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawBlendMode(as->renderer, SDL_BLENDMODE_BLEND);
    initialize_game(&as->ctx);
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    AppState *as = (AppState *)appstate;

    SDL_SetRenderDrawColor(as->renderer, 30, 30, 30, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(as->renderer);
    render_game(as);
    render_hud(as);
    render_animations(as->renderer);
    SDL_RenderPresent(as->renderer);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    AppState *as = (AppState *)appstate;
    switch (event->type) {
        case SDL_EVENT_QUIT:
            return SDL_APP_SUCCESS;
        case SDL_EVENT_KEY_DOWN:
            return handle_key_event_(&as->ctx, event->key.scancode);
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event->button.button == SDL_BUTTON_LEFT) {
                float lx, ly;
                SDL_RenderCoordinatesFromWindow(as->renderer,
                    event->button.x, event->button.y, &lx, &ly);
                return handle_left_click_(as, lx, ly);
            }
            break;
        default: break;
    }
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    (void)result;
    if (appstate) {
        AppState *as = (AppState *)appstate;
        SDL_DestroyRenderer(as->renderer);
        SDL_DestroyWindow(as->window);
        SDL_free(as);
    }
}