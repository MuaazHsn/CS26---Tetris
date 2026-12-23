// Roll number: BSCS26054
#include "picture.h"
#include "helper.h"
#include <iostream>
using namespace std;

const int WIN_W = 560;
const int WIN_H = 660;

const int BOARD_COLS = 10;
const int BOARD_ROWS = 20;
const int CELL = 28;

const int BOARD_X = 40;
const int BOARD_Y = 50;

const int PANEL_X = BOARD_X + BOARD_COLS * CELL + 30;

Picture img; // Draw everything into this Picture and display() will show it in a window.
int board[BOARD_ROWS][BOARD_COLS];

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

void draw_scene(Picture& pic) {
    // Background
    fill_rect(pic, 0, 0, pic.W, pic.H, 16, 18, 26);

    // Outer border around the 10x20 board
    int board_w = BOARD_COLS * CELL;
    int board_h = BOARD_ROWS * CELL;
    draw_rect_outline(pic, BOARD_X - 2, BOARD_Y - 2, board_w + 4, board_h + 4, 140, 155, 185);

    // Empty board grid cells
    int r = 0;
    while (r < BOARD_ROWS) {
        int c = 0;
        while (c < BOARD_COLS) {
            int cx = BOARD_X + c * CELL;
            int cy = BOARD_Y + r * CELL;
            fill_rect(pic, cx, cy, CELL, CELL, 22, 24, 34);
            draw_rect_outline(pic, cx, cy, CELL, CELL, 34, 38, 52);
            c++;
        }
        r++;
    }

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
    img.W = WIN_W;
    img.H = WIN_H;

    clear_board();
    cout << "Q: quit\n";

    while (display(img, 60)) {
        if (is_key_pressed('Q')) {
            close_display();   // display() returns false next time, so the loop ends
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
