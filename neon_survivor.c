#include <furi.h>
#include <gui/gui.h>
#include <input/input.h>
#include <stdlib.h>

#define SCREEN_W 128
#define SCREEN_H 64
#define PLAYER_W 7
#define PLAYER_H 6
#define OBSTACLE_COUNT 4

typedef enum {
    GameMenu,
    GamePlaying,
    GameOver,
} GameState;

typedef struct {
    int x;
    int y;
    int speed;
    bool active;
} Obstacle;

typedef struct {
    ViewPort* view_port;
    Gui* gui;
    FuriTimer* timer;
    FuriMutex* mutex;
    GameState state;
    int player_x;
    int score;
    int best;
    int lives;
    int tick;
    bool exit;
    Obstacle obstacles[OBSTACLE_COUNT];
} NeonGame;

static void reset_game(NeonGame* game) {
    game->player_x = SCREEN_W / 2 - PLAYER_W / 2;
    game->score = 0;
    game->lives = 3;
    game->tick = 0;
    for(int i = 0; i < OBSTACLE_COUNT; i++) {
        game->obstacles[i].x = 10 + (rand() % 108);
        game->obstacles[i].y = -((i + 1) * 18);
        game->obstacles[i].speed = 2 + (i % 2);
        game->obstacles[i].active = true;
    }
}

static void draw_callback(Canvas* canvas, void* context) {
    NeonGame* game = context;
    furi_mutex_acquire(game->mutex, FuriWaitForever);

    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    if(game->state == GameMenu) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, 64, 13, AlignCenter, AlignCenter, "NEON SURVIVOR");
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 64, 29, AlignCenter, AlignCenter, "DODGE THE GLITCHES");
        canvas_draw_str_aligned(canvas, 64, 43, AlignCenter, AlignCenter, "LEFT/RIGHT - MOVE");
        canvas_draw_str_aligned(canvas, 64, 56, AlignCenter, AlignCenter, "OK - START");
    } else if(game->state == GamePlaying) {
        char hud[24];
        snprintf(hud, sizeof(hud), "S:%03d  HP:%d", game->score, game->lives);
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 2, 8, hud);
        canvas_draw_line(canvas, 0, 11, 127, 11);

        // Player ship
        canvas_draw_box(canvas, game->player_x, 53, PLAYER_W, PLAYER_H);
        canvas_draw_line(canvas, game->player_x + 3, 49, game->player_x, 53);
        canvas_draw_line(canvas, game->player_x + 3, 49, game->player_x + 6, 53);

        // Falling glitches
        for(int i = 0; i < OBSTACLE_COUNT; i++) {
            if(game->obstacles[i].active) {
                canvas_draw_frame(canvas, game->obstacles[i].x, game->obstacles[i].y, 6, 6);
                canvas_draw_dot(canvas, game->obstacles[i].x + 2, game->obstacles[i].y + 2);
            }
        }
    } else {
        char score_text[24];
        snprintf(score_text, sizeof(score_text), "SCORE: %d", game->score);
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, 64, 15, AlignCenter, AlignCenter, "SYSTEM FAILURE");
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, 64, 30, AlignCenter, AlignCenter, score_text);
        canvas_draw_str_aligned(canvas, 64, 45, AlignCenter, AlignCenter, "OK - TRY AGAIN");
        canvas_draw_str_aligned(canvas, 64, 57, AlignCenter, AlignCenter, "BACK - EXIT");
    }

    furi_mutex_release(game->mutex);
}

static void update_callback(void* context) {
    NeonGame* game = context;
    furi_mutex_acquire(game->mutex, FuriWaitForever);

    if(game->state == GamePlaying) {
        game->tick++;

        for(int i = 0; i < OBSTACLE_COUNT; i++) {
            Obstacle* obstacle = &game->obstacles[i];
            obstacle->y += obstacle->speed;

            if(obstacle->y > SCREEN_H) {
                obstacle->y = -((rand() % 30) + 8);
                obstacle->x = 3 + (rand() % 119);
                obstacle->speed = 2 + (game->score / 10);
                if(obstacle->speed > 6) obstacle->speed = 6;
                game->score++;
            }

            bool hit_x = obstacle->x + 6 >= game->player_x &&
                         obstacle->x <= game->player_x + PLAYER_W;
            bool hit_y = obstacle->y + 6 >= 51 && obstacle->y <= 59;
            if(hit_x && hit_y) {
                obstacle->y = -10;
                obstacle->x = 3 + (rand() % 119);
                game->lives--;
                if(game->lives <= 0) {
                    game->state = GameOver;
                    if(game->score > game->best) game->best = game->score;
                    break;
                }
            }
        }
    }

    furi_mutex_release(game->mutex);
    view_port_update(game->view_port);
}

static void input_callback(InputEvent* event, void* context) {
    NeonGame* game = context;
    if(event->type != InputTypePress) return;

    furi_mutex_acquire(game->mutex, FuriWaitForever);

    if(event->key == InputKeyBack) {
        game->exit = true;
    } else if(event->key == InputKeyOk) {
        if(game->state == GameMenu || game->state == GameOver) {
            reset_game(game);
            game->state = GamePlaying;
        }
    } else if(game->state == GamePlaying) {
        if(event->key == InputKeyLeft) {
            game->player_x -= 7;
            if(game->player_x < 1) game->player_x = 1;
        } else if(event->key == InputKeyRight) {
            game->player_x += 7;
            if(game->player_x > SCREEN_W - PLAYER_W - 1) {
                game->player_x = SCREEN_W - PLAYER_W - 1;
            }
        }
    }

    furi_mutex_release(game->mutex);
    view_port_update(game->view_port);
}

int32_t neon_survivor_app(void* p) {
    UNUSED(p);
    NeonGame* game = malloc(sizeof(NeonGame));
    furi_check(game);
    *game = (NeonGame){0};
    game->state = GameMenu;
    game->mutex = furi_mutex_alloc(FuriMutexTypeNormal);

    game->gui = furi_record_open(RECORD_GUI);
    game->view_port = view_port_alloc();
    view_port_draw_callback_set(game->view_port, draw_callback, game);
    view_port_input_callback_set(game->view_port, input_callback, game);
    gui_add_view_port(game->gui, game->view_port, GuiLayerFullscreen);

    game->timer = furi_timer_alloc(update_callback, FuriTimerTypePeriodic, game);
    furi_timer_start(game->timer, 150);

    while(!game->exit) {
        furi_delay_ms(20);
    }

    furi_timer_stop(game->timer);
    furi_timer_free(game->timer);
    gui_remove_view_port(game->gui, game->view_port);
    view_port_free(game->view_port);
    furi_record_close(RECORD_GUI);
    furi_mutex_free(game->mutex);
    free(game);
    return 0;
}
