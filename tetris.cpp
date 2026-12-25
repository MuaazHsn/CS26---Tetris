// Roll number: BSCS26054
#include "picture.h"
#include "helper.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;

const int WIN_W = 560;
const int WIN_H = 660;

const int BOARD_COLS = 10;
const int BOARD_ROWS = 20;
const int CELL = 28;

const int BOARD_X = 40;
const int BOARD_Y = 50;

const int PANEL_X = BOARD_X + BOARD_COLS * CELL + 30;

// Key codes from manual.pdf
const int KEY_SPACE = 32;
const int KEY_RIGHT = 262;
const int KEY_LEFT  = 263;
const int KEY_DOWN  = 264;
const int KEY_UP    = 265;

// Colors: 0 = Empty, 1..7 = I, O, T, S, Z, J, L
const int PIECE_R[8] = { 22,   0, 240, 170,  40, 235,  45, 245 };
const int PIECE_G[8] = { 24, 215, 220,  60, 210,  55, 110, 150 };
const int PIECE_B[8] = { 34, 235,  40, 230,  70,  55, 235,  35 };

// 7 Tetrominoes x 4 rotations x 4 blocks (row offset, col offset)
const int SHAPES[7][4][4][2] = {
    // 0: I (Cyan)
    {
        { {1,0}, {1,1}, {1,2}, {1,3} },
        { {0,2}, {1,2}, {2,2}, {3,2} },
        { {2,0}, {2,1}, {2,2}, {2,3} },
        { {0,1}, {1,1}, {2,1}, {3,1} }
    },
    // 1: O (Yellow)
    {
        { {0,1}, {0,2}, {1,1}, {1,2} },
        { {0,1}, {0,2}, {1,1}, {1,2} },
        { {0,1}, {0,2}, {1,1}, {1,2} },
        { {0,1}, {0,2}, {1,1}, {1,2} }
    },
    // 2: T (Purple)
    {
        { {0,1}, {1,0}, {1,1}, {1,2} },
        { {0,1}, {1,1}, {1,2}, {2,1} },
        { {1,0}, {1,1}, {1,2}, {2,1} },
        { {0,1}, {1,0}, {1,1}, {2,1} }
    },
    // 3: S (Green)
    {
        { {0,1}, {0,2}, {1,0}, {1,1} },
        { {0,1}, {1,1}, {1,2}, {2,2} },
        { {1,1}, {1,2}, {2,0}, {2,1} },
        { {0,0}, {1,0}, {1,1}, {2,1} }
    },
    // 4: Z (Red)
    {
        { {0,0}, {0,1}, {1,1}, {1,2} },
        { {0,2}, {1,1}, {1,2}, {2,1} },
        { {1,0}, {1,1}, {2,1}, {2,2} },
        { {0,1}, {1,0}, {1,1}, {2,0} }
    },
    // 5: J (Blue)
    {
        { {0,0}, {1,0}, {1,1}, {1,2} },
        { {0,1}, {0,2}, {1,1}, {2,1} },
        { {1,0}, {1,1}, {1,2}, {2,2} },
        { {0,1}, {1,1}, {2,0}, {2,1} }
    },
    // 6: L (Orange)
    {
        { {0,2}, {1,0}, {1,1}, {1,2} },
        { {0,1}, {1,1}, {2,1}, {2,2} },
        { {1,0}, {1,1}, {1,2}, {2,0} },
        { {0,0}, {0,1}, {1,1}, {2,1} }
    }
};

struct Piece {
    int type; // 0..6
    int rot;  // 0..3
    int row;
    int col;
};

Picture img; // Draw everything into this Picture and display() will show it in a window.
int board[BOARD_ROWS][BOARD_COLS];
Piece current_piece;

int next_type = 0;
int hold_type = -1;
bool can_hold = true;

int score = 0;
int lines_cleared = 0;
int level = 1;

bool paused = false;
bool game_over = false;

void plot_pixel(Picture& pic, int x, int y, int r, int g, int b) {
    if (x >= 0 && x < pic.W && y >= 0 && y < pic.H) {
        pic.pic[y][x][0] = (unsigned char)r;
        pic.pic[y][x][1] = (unsigned char)g;
        pic.pic[y][x][2] = (unsigned char)b;
    }
}

void fill_rect(Picture& pic, int x, int y, int w, int h, int r, int g, int b) {
    int dy = 0;
    while (dy < h) {
        int dx = 0;
        while (dx < w) {
            plot_pixel(pic, x + dx, y + dy, r, g, b);
            dx++;
        }
        dy++;
    }
}

void draw_rect_outline(Picture& pic, int x, int y, int w, int h, int r, int g, int b) {
    int dx = 0;
    while (dx < w) {
        plot_pixel(pic, x + dx, y, r, g, b);
        plot_pixel(pic, x + dx, y + h - 1, r, g, b);
        dx++;
    }
    int dy = 0;
    while (dy < h) {
        plot_pixel(pic, x, y + dy, r, g, b);
        plot_pixel(pic, x + w - 1, y + dy, r, g, b);
        dy++;
    }
}

// 3x5 bitmap font helper (returns 5 rows of 3 bits packed into 15-bit int)
int get_glyph(char ch) {
    if (ch == '0') { return 0b111101101101111; }
    if (ch == '1') { return 0b010110010010111; }
    if (ch == '2') { return 0b111001111100111; }
    if (ch == '3') { return 0b111001111001111; }
    if (ch == '4') { return 0b101101111001001; }
    if (ch == '5') { return 0b111100111001111; }
    if (ch == '6') { return 0b111100111101111; }
    if (ch == '7') { return 0b111001001010010; }
    if (ch == '8') { return 0b111101111101111; }
    if (ch == '9') { return 0b111101111001111; }
    if (ch == 'A') { return 0b111101111101101; }
    if (ch == 'C') { return 0b111100100100111; }
    if (ch == 'D') { return 0b110101101101110; }
    if (ch == 'E') { return 0b111100110100111; }
    if (ch == 'G') { return 0b111100101101111; }
    if (ch == 'H') { return 0b101101111101101; }
    if (ch == 'I') { return 0b111010010010111; }
    if (ch == 'L') { return 0b100100100100111; }
    if (ch == 'M') { return 0b101111111101101; }
    if (ch == 'N') { return 0b101111111101101; }
    if (ch == 'O') { return 0b111101101101111; }
    if (ch == 'P') { return 0b111101111100100; }
    if (ch == 'R') { return 0b110101110101101; }
    if (ch == 'S') { return 0b111100111001111; }
    if (ch == 'T') { return 0b111010010010010; }
    if (ch == 'U') { return 0b101101101101111; }
    if (ch == 'V') { return 0b101101101101010; }
    if (ch == 'X') { return 0b101101010101101; }
    return 0;
}

void draw_char(Picture& pic, int x, int y, char ch, int scale, int r, int g, int b) {
    int bits = get_glyph(ch);
    int row = 0;
    while (row < 5) {
        int col = 0;
        while (col < 3) {
            int bit_index = 14 - (row * 3 + col);
            if ((bits >> bit_index) & 1) {
                fill_rect(pic, x + col * scale, y + row * scale, scale, scale, r, g, b);
            }
            col++;
        }
        row++;
    }
}

void draw_text(Picture& pic, int x, int y, const char str[], int scale, int r, int g, int b) {
    int i = 0;
    while (str[i] != '\0') {
        draw_char(pic, x + i * (4 * scale), y, str[i], scale, r, g, b);
        i++;
    }
}

void draw_number(Picture& pic, int x, int y, int num, int scale, int r, int g, int b) {
    char buf[16];
    int len = 0;
    if (num == 0) {
        buf[0] = '0';
        len = 1;
    } else {
        int temp = num;
        while (temp > 0 && len < 15) {
            buf[len] = (char)('0' + (temp % 10));
            temp = temp / 10;
            len++;
        }
        int left = 0;
        int right = len - 1;
        while (left < right) {
            char t = buf[left];
            buf[left] = buf[right];
            buf[right] = t;
            left++;
            right--;
        }
    }
    buf[len] = '\0';
    draw_text(pic, x, y, buf, scale, r, g, b);
}

int clamp_color(int val) {
    if (val < 0) {
        return 0;
    }
    if (val > 255) {
        return 255;
    }
    return val;
}

void draw_cell(Picture& pic, int x, int y, int size, int color_id) {
    int r = PIECE_R[color_id];
    int g = PIECE_G[color_id];
    int b = PIECE_B[color_id];

    fill_rect(pic, x + 1, y + 1, size - 2, size - 2, r, g, b);

    // Subtle top/left highlight
    int hi_r = clamp_color(r + 45);
    int hi_g = clamp_color(g + 45);
    int hi_b = clamp_color(b + 45);
    int i = 1;
    while (i < size - 1) {
        plot_pixel(pic, x + i, y + 1, hi_r, hi_g, hi_b);
        plot_pixel(pic, x + 1, y + i, hi_r, hi_g, hi_b);
        i++;
    }

    // Subtle bottom/right shadow
    int sh_r = clamp_color(r - 45);
    int sh_g = clamp_color(g - 45);
    int sh_b = clamp_color(b - 45);
    i = 1;
    while (i < size - 1) {
        plot_pixel(pic, x + i, y + size - 2, sh_r, sh_g, sh_b);
        plot_pixel(pic, x + size - 2, y + i, sh_r, sh_g, sh_b);
        i++;
    }
}

void clear_board() {
    int r = 0;
    while (r < BOARD_ROWS) {
        int c = 0;
        while (c < BOARD_COLS) {
            board[r][c] = 0;
            c++;
        }
        r++;
    }
}

bool can_place(int type, int rot, int row, int col) {
    int i = 0;
    while (i < 4) {
        int br = row + SHAPES[type][rot][i][0];
        int bc = col + SHAPES[type][rot][i][1];

        if (bc < 0 || bc >= BOARD_COLS || br >= BOARD_ROWS) {
            return false;
        }
        if (br >= 0) {
            if (board[br][bc] != 0) {
                return false;
            }
        }
        i++;
    }
    return true;
}

void spawn_piece() {
    current_piece.type = next_type;
    next_type = rand() % 7;
    current_piece.rot = 0;
    current_piece.row = 0;
    current_piece.col = 3;
    can_hold = true;

    if (!can_place(current_piece.type, current_piece.rot, current_piece.row, current_piece.col)) {
        game_over = true;
    }
}

void reset_game() {
    clear_board();
    score = 0;
    lines_cleared = 0;
    level = 1;
    hold_type = -1;
    can_hold = true;
    paused = false;
    game_over = false;
    next_type = rand() % 7;
    spawn_piece();
}

void hold_current_piece() {
    if (!can_hold) {
        return;
    }

    if (hold_type == -1) {
        hold_type = current_piece.type;
        current_piece.type = next_type;
        next_type = rand() % 7;
    } else {
        int temp = hold_type;
        hold_type = current_piece.type;
        current_piece.type = temp;
    }

    current_piece.rot = 0;
    current_piece.row = 0;
    current_piece.col = 3;
    can_hold = false;
}

void try_rotate(int dir) {
    int new_rot = (current_piece.rot + dir + 4) % 4;
    int kicks[5] = { 0, -1, 1, -2, 2 };
    int i = 0;
    while (i < 5) {
        int test_col = current_piece.col + kicks[i];
        if (can_place(current_piece.type, new_rot, current_piece.row, test_col)) {
            current_piece.rot = new_rot;
            current_piece.col = test_col;
            return;
        }
        i++;
    }
}

void lock_piece() {
    int i = 0;
    while (i < 4) {
        int br = current_piece.row + SHAPES[current_piece.type][current_piece.rot][i][0];
        int bc = current_piece.col + SHAPES[current_piece.type][current_piece.rot][i][1];
        if (br >= 0 && br < BOARD_ROWS && bc >= 0 && bc < BOARD_COLS) {
            board[br][bc] = current_piece.type + 1;
        }
        i++;
    }
}

int clear_full_lines() {
    int cleared = 0;
    int r = BOARD_ROWS - 1;
    while (r >= 0) {
        bool full = true;
        int c = 0;
        while (c < BOARD_COLS) {
            if (board[r][c] == 0) {
                full = false;
            }
            c++;
        }

        if (full) {
            cleared++;
            int shift_r = r;
            while (shift_r > 0) {
                int sc = 0;
                while (sc < BOARD_COLS) {
                    board[shift_r][sc] = board[shift_r - 1][sc];
                    sc++;
                }
                shift_r--;
            }
            int tc = 0;
            while (tc < BOARD_COLS) {
                board[0][tc] = 0;
                tc++;
            }
        } else {
            r--;
        }
    }
    return cleared;
}

void add_line_score(int cleared) {
    if (cleared == 1) {
        score = score + 100 * level;
    } else if (cleared == 2) {
        score = score + 300 * level;
    } else if (cleared == 3) {
        score = score + 500 * level;
    } else if (cleared >= 4) {
        score = score + 800 * level;
    }

    lines_cleared = lines_cleared + cleared;
    level = (lines_cleared / 10) + 1;
}

double get_fall_interval() {
    double interval = 0.65 - (level - 1) * 0.05;
    if (interval < 0.10) {
        interval = 0.10;
    }
    return interval;
}

int get_ghost_row() {
    int gr = current_piece.row;
    while (can_place(current_piece.type, current_piece.rot, gr + 1, current_piece.col)) {
        gr++;
    }
    return gr;
}

void draw_ghost_piece(Picture& pic) {
    int gr = get_ghost_row();
    int cid = current_piece.type + 1;
    int r = clamp_color(PIECE_R[cid] / 2 + 25);
    int g = clamp_color(PIECE_G[cid] / 2 + 25);
    int b = clamp_color(PIECE_B[cid] / 2 + 25);

    int i = 0;
    while (i < 4) {
        int br = gr + SHAPES[current_piece.type][current_piece.rot][i][0];
        int bc = current_piece.col + SHAPES[current_piece.type][current_piece.rot][i][1];
        if (br >= 0 && br < BOARD_ROWS && bc >= 0 && bc < BOARD_COLS) {
            int cx = BOARD_X + bc * CELL;
            int cy = BOARD_Y + br * CELL;
            draw_rect_outline(pic, cx + 2, cy + 2, CELL - 4, CELL - 4, r, g, b);
        }
        i++;
    }
}

void draw_active_piece(Picture& pic) {
    int i = 0;
    while (i < 4) {
        int br = current_piece.row + SHAPES[current_piece.type][current_piece.rot][i][0];
        int bc = current_piece.col + SHAPES[current_piece.type][current_piece.rot][i][1];
        if (br >= 0 && br < BOARD_ROWS && bc >= 0 && bc < BOARD_COLS) {
            int cx = BOARD_X + bc * CELL;
            int cy = BOARD_Y + br * CELL;
            draw_cell(pic, cx, cy, CELL, current_piece.type + 1);
        }
        i++;
    }
}

void draw_preview_piece(Picture& pic, int box_x, int box_y, int type) {
    if (type < 0 || type > 6) {
        return;
    }
    int mini = 20;
    int offset_x = box_x + 42;
    int offset_y = box_y + 42;

    if (type == 0) {
        offset_x = box_x + 45;
        offset_y = box_y + 38;
    } else if (type == 1) {
        offset_x = box_x + 45;
        offset_y = box_y + 46;
    }

    int i = 0;
    while (i < 4) {
        int pr = SHAPES[type][0][i][0];
        int pc = SHAPES[type][0][i][1];
        draw_cell(pic, offset_x + pc * mini, offset_y + pr * mini, mini, type + 1);
        i++;
    }
}

void draw_scene(Picture& pic) {
    // Background
    fill_rect(pic, 0, 0, pic.W, pic.H, 16, 18, 26);

    // Outer border around the 10x20 board
    int board_w = BOARD_COLS * CELL;
    int board_h = BOARD_ROWS * CELL;
    draw_rect_outline(pic, BOARD_X - 2, BOARD_Y - 2, board_w + 4, board_h + 4, 140, 155, 185);

    // Board grid cells (empty or locked)
    int r = 0;
    while (r < BOARD_ROWS) {
        int c = 0;
        while (c < BOARD_COLS) {
            int cx = BOARD_X + c * CELL;
            int cy = BOARD_Y + r * CELL;
            if (board[r][c] == 0) {
                fill_rect(pic, cx, cy, CELL, CELL, 22, 24, 34);
                draw_rect_outline(pic, cx, cy, CELL, CELL, 34, 38, 52);
            } else {
                draw_cell(pic, cx, cy, CELL, board[r][c]);
            }
            c++;
        }
        r++;
    }

    // Ghost landing preview + active falling piece
    if (!game_over) {
        draw_ghost_piece(pic);
        draw_active_piece(pic);
    }

    // Overlay banner for Pause or Game Over
    if (paused && !game_over) {
        fill_rect(pic, BOARD_X + 35, BOARD_Y + 235, 210, 70, 20, 22, 34);
        draw_rect_outline(pic, BOARD_X + 35, BOARD_Y + 235, 210, 70, 240, 220, 40);
        draw_text(pic, BOARD_X + 92, BOARD_Y + 260, "PAUSED", 4, 240, 220, 40);
    }
    if (game_over) {
        fill_rect(pic, BOARD_X + 25, BOARD_Y + 220, 230, 100, 24, 18, 22);
        draw_rect_outline(pic, BOARD_X + 25, BOARD_Y + 220, 230, 100, 235, 55, 55);
        draw_text(pic, BOARD_X + 70, BOARD_Y + 240, "GAME OVER", 4, 235, 55, 55);
        draw_text(pic, BOARD_X + 68, BOARD_Y + 286, "R RESTART", 3, 220, 225, 235);
    }

    // Right-hand side panel boxes (Next, Hold, Stats)
    int panel_w = 170;

    fill_rect(pic, PANEL_X, BOARD_Y, panel_w, 120, 24, 27, 38);
    draw_rect_outline(pic, PANEL_X, BOARD_Y, panel_w, 120, 90, 100, 125);
    draw_text(pic, PANEL_X + 12, BOARD_Y + 10, "NEXT", 2, 185, 195, 220);
    draw_preview_piece(pic, PANEL_X, BOARD_Y, next_type);

    fill_rect(pic, PANEL_X, BOARD_Y + 140, panel_w, 120, 24, 27, 38);
    draw_rect_outline(pic, PANEL_X, BOARD_Y + 140, panel_w, 120, 90, 100, 125);
    draw_text(pic, PANEL_X + 12, BOARD_Y + 150, "HOLD", 2, 185, 195, 220);
    draw_preview_piece(pic, PANEL_X, BOARD_Y + 140, hold_type);

    fill_rect(pic, PANEL_X, BOARD_Y + 280, panel_w, 170, 24, 27, 38);
    draw_rect_outline(pic, PANEL_X, BOARD_Y + 280, panel_w, 170, 90, 100, 125);
    draw_text(pic, PANEL_X + 12, BOARD_Y + 294, "SCORE", 2, 185, 195, 220);
    draw_number(pic, PANEL_X + 12, BOARD_Y + 314, score, 3, 255, 255, 255);

    draw_text(pic, PANEL_X + 12, BOARD_Y + 346, "LEVEL", 2, 185, 195, 220);
    draw_number(pic, PANEL_X + 12, BOARD_Y + 366, level, 3, 240, 220, 40);

    draw_text(pic, PANEL_X + 12, BOARD_Y + 398, "LINES", 2, 185, 195, 220);
    draw_number(pic, PANEL_X + 12, BOARD_Y + 418, lines_cleared, 3, 40, 210, 70);
}

int main() {
    srand((unsigned int)time(0));

    img.W = WIN_W;
    img.H = WIN_H;

    reset_game();

    double soft_drop_interval = 0.05;
    double last_fall_time = get_time();
    double last_soft_drop_time = get_time();

    cout << "Left/Right: move | Up/Z: rotate | Down: soft drop | Space: hard drop | C: hold | P: pause | R: restart | Q: quit\n";

    while (display(img, 60)) {
        double now = get_time();

        if (is_key_pressed('Q')) {
            close_display();
        }
        if (is_key_pressed('R')) {
            reset_game();
            last_fall_time = now;
        }
        if (is_key_pressed('P')) {
            if (!game_over) {
                paused = !paused;
                last_fall_time = now;
            }
        }

        if (!paused && !game_over) {
            // Horizontal movement
            if (is_key_pressed(KEY_LEFT)) {
                if (can_place(current_piece.type, current_piece.rot, current_piece.row, current_piece.col - 1)) {
                    current_piece.col--;
                }
            }
            if (is_key_pressed(KEY_RIGHT)) {
                if (can_place(current_piece.type, current_piece.rot, current_piece.row, current_piece.col + 1)) {
                    current_piece.col++;
                }
            }

            // Rotation with wall kicks
            if (is_key_pressed(KEY_UP)) {
                try_rotate(1);
            }
            if (is_key_pressed('Z')) {
                try_rotate(-1);
            }

            // Hold piece
            if (is_key_pressed('C')) {
                hold_current_piece();
                last_fall_time = now;
            }

            // Hard drop (Space)
            if (is_key_pressed(KEY_SPACE)) {
                int dropped = 0;
                while (can_place(current_piece.type, current_piece.rot, current_piece.row + 1, current_piece.col)) {
                    current_piece.row++;
                    dropped++;
                }
                score = score + dropped * 2;
                lock_piece();
                int cleared = clear_full_lines();
                if (cleared > 0) {
                    add_line_score(cleared);
                }
                spawn_piece();
                last_fall_time = now;
            }

            // Soft drop (hold Down)
            if (is_key_down(KEY_DOWN)) {
                if (now - last_soft_drop_time >= soft_drop_interval) {
                    if (can_place(current_piece.type, current_piece.rot, current_piece.row + 1, current_piece.col)) {
                        current_piece.row++;
                        score = score + 1;
                        last_fall_time = now;
                    }
                    last_soft_drop_time = now;
                }
            }

            // Timer-based gravity
            if (now - last_fall_time >= get_fall_interval()) {
                if (can_place(current_piece.type, current_piece.rot, current_piece.row + 1, current_piece.col)) {
                    current_piece.row++;
                } else {
                    lock_piece();
                    int cleared = clear_full_lines();
                    if (cleared > 0) {
                        add_line_score(cleared);
                    }
                    spawn_piece();
                }
                last_fall_time = now;
            }
        }

        draw_scene(img);
    }

    return 0;
}


/*
Build and run on Windows (in the w64devkit terminal that comes with the raylib installer):
g++ tetris.cpp helper.cpp -o tetris_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./tetris_app.exe

Build and run on macOS:
g++ -std=c++17 tetris.cpp helper.cpp -o tetris_app -I$(brew --prefix)/include -L$(brew --prefix)/lib -lraylib
./tetris_app

Build and run on Linux:
g++ -std=c++17 -O2 tetris.cpp helper.cpp -o tetris_app -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./tetris_app
*/
