#include "raylib.h"
#include <stdio.h>    
#include <stdlib.h>   
#include <time.h>     
#include <string.h>   
#include <stdint.h>
#include <math.h>

typedef struct {
    uint8_t board[9][9]; 
    uint16_t row_masks[9];
    uint16_t col_masks[9];
    uint16_t box_masks[9];
    bool initial_board[9][9]; 
    int cells_filled;
} SudokuGame;

static int get_box_index(int r, int c) {
    return (r / 3) * 3 + (c / 3);
}

static bool is_valid(const SudokuGame* game, int r, int c, uint8_t num) {
    const uint16_t bit = 1 << (num - 1);
    const int box_idx = get_box_index(r, c);
    return !((game->row_masks[r] & bit) || (game->col_masks[c] & bit) || (game->box_masks[box_idx] & bit));
}

static void set_cell(SudokuGame* game, int r, int c, uint8_t num, bool is_initial) {
    game->board[r][c] = num;
    game->initial_board[r][c] = is_initial;
    const uint16_t bit = 1 << (num - 1);
    const int box_idx = get_box_index(r, c);
    game->row_masks[r] |= bit;
    game->col_masks[c] |= bit;
    game->box_masks[box_idx] |= bit;
    game->cells_filled++;
}

static void clear_cell(SudokuGame* game, int r, int c) {
    if (game->board[r][c] == 0) return;
    const uint8_t num = game->board[r][c];
    const uint16_t bit = 1 << (num - 1);
    const int box_idx = get_box_index(r, c);
    game->row_masks[r] &= ~bit;
    game->col_masks[c] &= ~bit;
    game->box_masks[box_idx] &= ~bit;
    game->board[r][c] = 0;
    game->initial_board[r][c] = false; 
    game->cells_filled--;
}

static int count_set_bits(uint16_t n) {
    int count = 0;
    while (n > 0) { n &= (n - 1); count++; }
    return count;
}

static bool find_best_empty_cell(SudokuGame* game, int* best_r, int* best_c) {
    int min_options = 10;
    bool found = false;
    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 9; c++) {
            if (game->board[r][c] == 0) {
                const int box_idx = get_box_index(r, c);
                const uint16_t used_mask = game->row_masks[r] | game->col_masks[c] | game->box_masks[box_idx];
                const uint16_t available_mask = (~used_mask) & 0x1FF;
                int options = count_set_bits(available_mask);
                if (options < min_options) {
                    min_options = options;
                    *best_r = r; *best_c = c;
                    found = true;
                }
                if (min_options <= 1) return true;
            }
        }
    }
    return found;
}

static bool solve_recursive(SudokuGame* game) {
    int r, c;
    if (!find_best_empty_cell(game, &r, &c)) return true; 
    const int box_idx = get_box_index(r, c);
    const uint16_t used_mask = game->row_masks[r] | game->col_masks[c] | game->box_masks[box_idx];
    const uint16_t available_mask = (~used_mask) & 0x1FF;
    for (uint8_t num = 1; num <= 9; num++) {
        if ((available_mask >> (num - 1)) & 1) {
            set_cell(game, r, c, num, false);
            if (solve_recursive(game)) return true;
            clear_cell(game, r, c);
        }
    }
    return false;
}

void init_game(SudokuGame* game, const uint8_t puzzle[9][9]) {
    memset(game, 0, sizeof(SudokuGame));
    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 9; c++) {
            uint8_t num = puzzle[r][c];
            if (num >= 1 && num <= 9) set_cell(game, r, c, num, true);
        }
    }
}

bool make_move(SudokuGame* game, int r, int c, uint8_t num) {
    if (r < 0 || r > 8 || c < 0 || c > 8 || num > 9) return false; 
    if (game->initial_board[r][c]) return false;
    if (game->board[r][c] != 0) clear_cell(game, r, c);
    if (num == 0) return true;
    if (is_valid(game, r, c, num)) {
        set_cell(game, r, c, num, false);
        return true;
    }
    return false;
}

bool is_board_solved(const SudokuGame* game) {
    return game->cells_filled == 81;
}

bool solve_sudoku(SudokuGame* game) {
    SudokuGame temp_game;
    uint8_t initial_puzzle[9][9];
    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 9; c++) {
            initial_puzzle[r][c] = game->initial_board[r][c] ? game->board[r][c] : 0;
        }
    }
    init_game(&temp_game, initial_puzzle);
    if (solve_recursive(&temp_game)) {
        memcpy(game, &temp_game, sizeof(SudokuGame));
        return true;
    }
    return false; 
}

static void load_random_puzzle(uint8_t puzzle[9][9]) {
    FILE* file = fopen("puzzle.txt", "r");
    if (!file) {
        memset(puzzle, 0, 81);
        return;
    }

    fseek(file, 0, SEEK_END);
    long filesize = ftell(file);
    
    if (filesize > 81) {
        long random_pos = (((long)rand() << 15) | rand()) % (filesize - 81);
        fseek(file, random_pos, SEEK_SET);

        int c;
        while ((c = fgetc(file)) != '\n' && c != EOF);
    } else {
        fseek(file, 0, SEEK_SET);
    }

    char buffer[100];
    if (fgets(buffer, sizeof(buffer), file) == NULL || strlen(buffer) < 81) {
        fseek(file, 0, SEEK_SET);
        fgets(buffer, sizeof(buffer), file);
    }

    for (int i = 0; i < 81; i++) {
        puzzle[i / 9][i % 9] = (buffer[i] >= '0' && buffer[i] <= '9') ? (buffer[i] - '0') : 0;
    }

    fclose(file);
}

#define BG_WARM_WHITE    (Color){ 250, 248, 247, 255 } 
#define GRID_THICK_COLOR (Color){ 110, 110, 110, 255 } 
#define TITLE_COLOR      (Color){ 80, 80, 80, 255 }    
#define INITIAL_NUM_COLOR (Color){ 50, 50, 50, 255 }    
#define USER_NUM_COLOR   (Color){ 0, 121, 241, 255 }  
#define HIGHLIGHT_COLOR  (Color){ 255, 215, 0, 100 }  
#define ERROR_COLOR      (Color){ 230, 41, 55, 255 }    
#define SOLVED_COLOR     (Color){ 0, 150, 80, 255 }    

#define GAME_WIDTH 600
#define GAME_HEIGHT 700
#define GRID_SIZE 540
#define CELL_SIZE (GRID_SIZE / 9)
#define GRID_START_X ((GAME_WIDTH - GRID_SIZE) / 2)
#define GRID_START_Y 60

int main(void) {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(GAME_WIDTH, GAME_HEIGHT, "Sudoku Master");
    
    InitAudioDevice();
    Sound errorSound = LoadSound("resources/error.wav");

    srand((unsigned int)time(NULL));

    RenderTexture2D target = LoadRenderTexture(GAME_WIDTH, GAME_HEIGHT);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

    float gameTimer = 0, startTime = 0;
    bool timerRunning = false, darkMode = false, solvedState = false;
    int selectedRow = -1, selectedCol = -1;
    char message[256] = "Click cell: 'H'-Hint, 'S'-Solve, 'F'-Full, 'N'-New";

    uint8_t initial_puzzle[9][9] = {0};
    load_random_puzzle(initial_puzzle);

    SudokuGame game;
    init_game(&game, initial_puzzle);
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        float sw = (float)GetScreenWidth();
        float sh = (float)GetScreenHeight();

        if (IsKeyPressed(KEY_F)) {
            if (!IsWindowFullscreen()) {
                int monitor = GetCurrentMonitor();
                SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
                ToggleFullscreen();
            } else {
                ToggleFullscreen();
                SetWindowSize(GAME_WIDTH, GAME_HEIGHT);
            }
        }

        if (IsKeyPressed(KEY_D)) darkMode = !darkMode;

        float scale = fminf(sw / GAME_WIDTH, sh / GAME_HEIGHT);
        Vector2 mouse = GetMousePosition();
        
        float offsetX = (sw - (GAME_WIDTH * scale)) * 0.5f;
        float offsetY = (sh - (GAME_HEIGHT * scale)) * 0.5f;

        Vector2 virtualMouse = {
            (mouse.x - offsetX) / scale,
            (mouse.y - offsetY) / scale
        };

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (virtualMouse.x >= GRID_START_X && virtualMouse.x < (GRID_START_X + GRID_SIZE) &&
                virtualMouse.y >= GRID_START_Y && virtualMouse.y < (GRID_START_Y + GRID_SIZE)) {
                selectedCol = (int)((virtualMouse.x - GRID_START_X) / CELL_SIZE);
                selectedRow = (int)((virtualMouse.y - GRID_START_Y) / CELL_SIZE);
                if (!timerRunning && !solvedState) { timerRunning = true; startTime = GetTime(); }
            } else {
                selectedRow = -1;
                selectedCol = -1;
            }
        }

        if (timerRunning && !solvedState) gameTimer = GetTime() - startTime;

        int key = GetKeyPressed();
        if (selectedRow != -1 && !solvedState) {
            if (key >= KEY_ONE && key <= KEY_NINE) {
                if (!make_move(&game, selectedRow, selectedCol, (uint8_t)(key - KEY_ONE + 1))) {
                    PlaySound(errorSound);
                }
            } else if (key == KEY_ZERO || key == KEY_BACKSPACE) {
                if (!make_move(&game, selectedRow, selectedCol, 0)) {
                    PlaySound(errorSound);
                }
            } else if (key == KEY_H) {
                if (!game.initial_board[selectedRow][selectedCol]) {
                    SudokuGame temp = game;
                    if (game.board[selectedRow][selectedCol] != 0) clear_cell(&temp, selectedRow, selectedCol);
                    if (solve_sudoku(&temp)) {
                        uint8_t val = temp.board[selectedRow][selectedCol];
                        if (game.board[selectedRow][selectedCol] != 0) clear_cell(&game, selectedRow, selectedCol);
                        set_cell(&game, selectedRow, selectedCol, val, false);
                        strcpy(message, "Hint Applied!");
                    }
                } else {
                    PlaySound(errorSound);
                }
            }
        }

        if (key == KEY_S) { if (solve_sudoku(&game)) { solvedState = true; timerRunning = false; strcpy(message, "Solved!"); } }
        if (key == KEY_N) {
            load_random_puzzle(initial_puzzle);
            init_game(&game, initial_puzzle);
            solvedState = false; timerRunning = false; gameTimer = 0; selectedRow = -1; selectedCol = -1;
            strcpy(message, "New Game Started");
        }

        if (!solvedState && is_board_solved(&game)) { solvedState = true; timerRunning = false; strcpy(message, "Finished!"); }

        BeginTextureMode(target);
            ClearBackground(darkMode ? (Color){30, 30, 30, 255} : BG_WARM_WHITE);
            Color gridColor = darkMode ? (Color){100, 100, 100, 255} : GRID_THICK_COLOR;
            Color textColor = darkMode ? RAYWHITE : TITLE_COLOR;
            
            DrawText(TextFormat("Time: %.1fs", gameTimer), GRID_START_X, 15, 20, textColor);
            for (int i = 0; i <= 9; i++) {
                float thk = (i % 3 == 0) ? 3.0f : 1.0f;
                DrawLineEx((Vector2){GRID_START_X, GRID_START_Y + i * CELL_SIZE}, (Vector2){GRID_START_X + GRID_SIZE, GRID_START_Y + i * CELL_SIZE}, thk, gridColor);
                DrawLineEx((Vector2){GRID_START_X + i * CELL_SIZE, GRID_START_Y}, (Vector2){GRID_START_X + i * CELL_SIZE, GRID_START_Y + GRID_SIZE}, thk, gridColor);
            }
            if (selectedRow != -1) DrawRectangle(GRID_START_X + selectedCol * CELL_SIZE, GRID_START_Y + selectedRow * CELL_SIZE, CELL_SIZE, CELL_SIZE, HIGHLIGHT_COLOR);
            for (int i = 0; i < 9; i++) {
                for (int j = 0; j < 9; j++) {
                    if (game.board[i][j] != 0) {
                        Color c = game.initial_board[i][j] ? (darkMode ? SKYBLUE : INITIAL_NUM_COLOR) : USER_NUM_COLOR;
                        DrawText(TextFormat("%d", game.board[i][j]), GRID_START_X + j * CELL_SIZE + 20, GRID_START_Y + i * CELL_SIZE + 10, 40, c);
                    }
                }
            }
            DrawText(message, GRID_START_X, GRID_START_Y + GRID_SIZE + 20, 20, textColor);
        EndTextureMode();

        BeginDrawing();
            ClearBackground(BLACK);
            DrawTexturePro(target.texture, (Rectangle){ 0, 0, (float)target.texture.width, (float)-target.texture.height },
                           (Rectangle){ offsetX, offsetY, GAME_WIDTH * scale, GAME_HEIGHT * scale }, (Vector2){ 0, 0 }, 0.0f, WHITE);
        EndDrawing();
    }
    
    UnloadSound(errorSound);
    UnloadRenderTexture(target); 
    CloseAudioDevice(); 
    CloseWindow();
    
    return 0;
}