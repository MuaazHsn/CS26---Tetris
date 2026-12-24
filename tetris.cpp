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
    current_piece.type = rand() % 7;
    current_piece.rot = 0;
    current_piece.row = 0;
    current_piece.col = 3;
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

    // Active falling piece
    draw_active_piece(pic);

    // Right-hand side panel placeholder boxes (Next, Hold, Stats)
    int panel_w = 170;
    fill_rect(pic, PANEL_X, BOARD_Y, panel_w, 120, 24, 27, 38);
    draw_rect_outline(pic, PANEL_X, BOARD_Y, panel_w, 120, 90, 100, 125);

    fill_rect(pic, PANEL_X, BOARD_Y + 140, panel_w, 120, 24, 27, 38);
    draw_rect_outline(pic, PANEL_X, BOARD_Y + 140, panel_w, 120, 90, 100, 125);

    fill_rect(pic, PANEL_X, BOARD_Y + 280, panel_w, 150, 24, 27, 38);
    draw_rect_outline(pic, PANEL_X, BOARD_Y + 280, panel_w, 150, 90, 100, 125);
}

int main() {
    srand((unsigned int)time(0));

    img.W = WIN_W;
    img.H = WIN_H;

    clear_board();
    spawn_piece();

    double fall_interval = 0.65;
    double soft_drop_interval = 0.05;
    double last_fall_time = get_time();
    double last_soft_drop_time = get_time();

    cout << "Left/Right: move | Up/Z: rotate | Down: soft drop | Q: quit\n";

    while (display(img, 60)) {
        double now = get_time();

        if (is_key_pressed('Q')) {
            close_display();   // display() returns false next time, so the loop ends
        }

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

        // Soft drop (hold Down)
        if (is_key_down(KEY_DOWN)) {
            if (now - last_soft_drop_time >= soft_drop_interval) {
                if (can_place(current_piece.type, current_piece.rot, current_piece.row + 1, current_piece.col)) {
                    current_piece.row++;
                    last_fall_time = now;
                }
                last_soft_drop_time = now;
            }
        }

        // Timer-based gravity
        if (now - last_fall_time >= fall_interval) {
            if (can_place(current_piece.type, current_piece.rot, current_piece.row + 1, current_piece.col)) {
                current_piece.row++;
            } else {
                lock_piece();
                spawn_piece();
            }
            last_fall_time = now;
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
