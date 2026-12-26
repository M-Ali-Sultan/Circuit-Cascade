#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <iomanip>
using namespace std;

// ============================================================================
//  CIRCUIT CASCADE - STARTER DATA
// ============================================================================

// ---------- Board ----------
const int ROWS = 8;
const int COLS = 8;
const int CELLS = ROWS * COLS;

// ---------- Tile types ----------
const int STRAIGHT = 0;   // straight wire ("I")
const int CORNER = 1;     // corner ("L")
const int TEE = 2;        // T-junction ("T")
const int CROSS = 3;      // cross ("X"), never rotated
const int SOURCE = 4;     // source ("S"), fixed
const int BATTERY = 5;    // battery ("B"), fixed
const int TILE_TYPES = 6;
const char TILE_CODE[TILE_TYPES] = { 'I', 'L', 'T', 'X', 'S', 'B' };

// ---------- Directions ----------
const int DIRS = 4;
const int UP = 0, RIGHT = 1, DOWN = 2, LEFT = 3;
const int ROW_STEP[DIRS] = { -1, 0, 1, 0 };
const int COL_STEP[DIRS] = { 0, 1, 0, -1 };
const char DIR_LETTER[DIRS] = { 'U', 'R', 'D', 'L' };

// Open sides at rotation 0: UP, RIGHT, DOWN, LEFT.
// A tile with rotation "rot" is open toward "dir" when
// BASE_OPEN[type][(dir - rot + 4) % 4] == true.
const bool BASE_OPEN[TILE_TYPES][DIRS] = {
    { true,  false, true,  false },   // STRAIGHT: vertical (up + down)
    { true,  true,  false, false },   // CORNER:   up + right
    { true,  true,  true,  false },   // TEE:      up + right + down
    { true,  true,  true,  true },    // CROSS:    all four sides
    { true,  true,  true,  true },    // SOURCE:   all four sides
    { true,  true,  true,  true }     // BATTERY:  all four sides
};

// ---------- Random tile generation weights (out of 100) ----------
const int GEN_WEIGHT[4] = { 30, 35, 25, 10 };

// ---------- Rules ----------
const int MAX_STAGES = 10;
const int MAX_MULTIPLIER = 3;
const int POINTS_PER_TILE = 10;
const int POINTS_BATTERY = 100;
const int BONUS_PER_MOVE = 10;
const int START_TRIES = 500;

// ---------- Levels (4 levels) ----------
const int LEVELS = 4;
const char LEVEL_NAME[LEVELS][20] = { "First Spark", "Twin Cells", "Power Grid", "Ultimate Grid" };
const int LEVEL_MOVES[LEVELS] = { 25, 22, 20, 18 };
const int LEVEL_TARGET[LEVELS] = { 400, 1000, 1800, 2200 };
const int LEVEL_HINTS[LEVELS] = { 3, 3, 2, 1 };
const char LEVEL_LAYOUT[LEVELS][ROWS][COLS + 1] = {
    { "????????", "????????", "????????", "S??????B", "????????", "????????", "????????", "????????" },
    { "???????B", "????????", "????????", "????????", "S???????", "????????", "????????", "???????B" },
    { "B??????B", "????????", "????????", "???S????", "????????", "????????", "????????", "???B????" },
    { "B??????B", "????????", "????????", "???S????", "????????", "????????", "????????", "B??????B" }
};

// ---------- High scores ----------
const int MAX_SCORES = 5;
const int NAME_SIZE = 21;

// ---------- Text input ----------
const int LINE_SIZE = 200;
const int MAX_TOKENS = 6;
const int TOKEN_SIZE = 20;

// ---------- Test boards ----------
// DEV_TEST = 1 to 4  every level starts with that fixed test board
const int DEV_TEST = 0;
const char TEST_BOARD[4][ROWS][2 * COLS + 1] = {
    {
    "I0I2I2L1T0T1L3X2",
    "T3L2I0L3L3L1T1L1",
    "I1L1I2T1L3X2T2L3",
    "S0I1I1I0I1I1I1B0",
    "L1L1T2X3L2X3L1L2",
    "T0L0I0I0L1T0X1L1",
    "I0L0I2L1L0I0I0I0",
    "L2I1X1T0L0L1I0L0" },
    {
    "I0I2I2L1T0T1L3X2",
    "T3L2I0L3L3L1T1L1",
    "I1L1I2I1L3X2T2L3",
    "S0I1I1I0I1I1I1B0",
    "L1L1T2X3L2X3L1L2",
    "T0L0I0I0L1T0X1L1",
    "I0L0I2L1L0I0I0I0",
    "L2I1X1T0L0L1I0L0" },
    {
    "L3T3L3L3I1L3B0L1",
    "I3X3T1X3L1I2I0X3",
    "I3X3L0I1L3I1I0L3",
    "S0I1I1I0I1I1T2T3",
    "I3T1T3L0L1T2I0X1",
    "I1L0T3L2T0I1I0I0",
    "I1L2L1T0I2I3I0X1",
    "T1T1I0T3L2I0B0L1" },
    {
    "T0L3T0I3L2T1I3B0",
    "L2I3I2L3L2L1T2T2",
    "I3X1L3I0L1I2T2X1",
    "L3L3I2L1I3L0I3L0",
    "S0I1L1T1I0L1I2L3",
    "L1T2I0I2L2I1X1L2",
    "L3I1L3L2L0L3L1L3",
    "T1X2T3T3I1L3L1L2" }
};

// ============================================================================
//  FUNCTION PROTOTYPES
// ============================================================================

// Utility
void trim_spaces(char s[]);
bool read_input(char out[], int size);
bool validate_name(const char name[]);
int tokenize(char line[], char tokens[][TOKEN_SIZE]);
bool is_command(const char token[], const char short_form[], const char long_form[]);
int dir_from_string(const char s[]);

// Board helpers
void random_tile(int& type, int& rot);
void run_bfs(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int source_r, int source_c);
bool any_battery_powered(int tile_type[][COLS], bool powered[][COLS]);
void count_powered(int tile_type[][COLS], bool powered[][COLS],
    int& wires, int& batteries);
bool tiles_identical(int tile_type[][COLS], int tile_rot[][COLS],
    int r1, int c1, int r2, int c2);
void init_board(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int level_idx,
    int& source_r, int& source_c);

// High scores (file I/O)
bool valid_score_entry(const char nm[], int sc, int lvl);
bool load_high_scores(char high_name[][NAME_SIZE], int high_score[],
    int high_level[], int& high_count);
void save_high_scores(char high_name[][NAME_SIZE], int high_score[],
    int high_level[], int high_count);
void insert_high_score(char high_name[][NAME_SIZE], int high_score[],
    int high_level[], int& high_count,
    const char name[], int score, int level);

// Display
void print_banner();
void print_main_menu();
void print_level_menu();
void print_header(const char name[], int level_number, int moves, int score,
    int hints, int level_idx);
void print_board(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS]);
void print_command_help();
void print_rules();
void print_high_scores(char high_name[][NAME_SIZE], int high_score[],
    int high_level[], int high_count);

// Command handlers
bool do_rotate(int tile_type[][COLS], int tile_rot[][COLS],
    char token[][TOKEN_SIZE], int token_count, char message[]);
bool do_swap(int tile_type[][COLS], int tile_rot[][COLS],
    char token[][TOKEN_SIZE], int token_count, char message[]);
bool find_hint_move(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int source_r, int source_c, char hint_command[]);
void do_hint(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int source_r, int source_c, int& remaining_hints, char message[]);
bool confirm_quit(char message[]);
int  run_cascade(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int source_r, int source_c, int score);

// Higher-level flow
void read_player_name(char name[]);
void read_choice(char out[], int min_val, int max_val);
void play_level(const char name[], int level_idx,
    int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int& source_r, int& source_c,
    char high_name[][NAME_SIZE], int high_score[], int high_level[],
    int& high_count);
void run_level_menu(const char name[],
    int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int& source_r, int& source_c,
    char high_name[][NAME_SIZE], int high_score[], int high_level[],
    int& high_count);
void main_menu(const char name[],
    int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int& source_r, int& source_c,
    char high_name[][NAME_SIZE], int high_score[], int high_level[],
    int& high_count);

// ============================================================================
//  MAIN
// ============================================================================

int main()
{
    int tile_type[ROWS][COLS];
    int tile_rot[ROWS][COLS];
    bool powered[ROWS][COLS];
    int queue_r[CELLS];
    int queue_c[CELLS];
    int source_r = 0;
    int source_c = 0;
    char high_name[MAX_SCORES][NAME_SIZE];
    int high_score[MAX_SCORES];
    int high_level[MAX_SCORES];
    int high_count = 0;
    char name[NAME_SIZE];

    srand((unsigned int)time(0));

    bool scores_ok = load_high_scores(high_name, high_score, high_level, high_count);
    if (!scores_ok) {
        cout << endl;
        cout << "\033[91m WARNING: The high scores file is damaged. Starting with a new one. \033[0m" << endl;
        cout << endl;
    }

    print_banner();
    cout << endl;
    read_player_name(name);
    main_menu(name, tile_type, tile_rot, powered, queue_r, queue_c,
        source_r, source_c, high_name, high_score, high_level, high_count);
    return 0;
}

// ============================================
//  UTILITY FUNCTIONS
// ============================================

// Removes leading and trailing spaces from a C string.
void trim_spaces(char s[])
{
    // Leading Spaces Removal
    int len = (int)strlen(s);
    while (len > 0 && s[0] == ' ') {
        for (int i = 0; i < len; i++) {
            s[i] = s[i + 1];
        }
        len = len - 1;
    }

    // Trailing Spaces Removal
    while (len > 0 && s[len - 1] == ' ') {
        s[len - 1] = '\0';
        len = len - 1;
    }
}

// Read one full line from cin, trim it, and copy.
bool read_input(char out[], int size)
{
    char buffer[LINE_SIZE];
    cin.getline(buffer, LINE_SIZE);
    if (!cin) {
        cin.clear();
        cin.ignore(LINE_SIZE, '\n');
        out[0] = '\0';
        return false;
    }
    trim_spaces(buffer);
    int len = (int)strlen(buffer);
    if (len > size - 1) {
        return false;
    }
    for (int i = 0; i < len; i++) {
        out[i] = buffer[i];
    }
    out[len] = '\0';
    return true;
}

// Name validation: 1 to 20 chars, at least one letter, no special chars.
bool validate_name(const char name[])
{
    int len = (int)strlen(name);
    if (len <= 0) {
        return false;
    }
    int alphabet_count = 0;
    int special_count = 0;
    for (int i = 0; i < len; i++) {
        if ((name[i] >= 'a' && name[i] <= 'z') ||
            (name[i] >= 'A' && name[i] <= 'Z')) {
            alphabet_count = alphabet_count + 1;
        }
        else if ((name[i] >= '0' && name[i] <= '9') || name[i] == ' ') {
            // allowed characters
            continue;
        }
        else {
            special_count = special_count + 1;
        }
    }
    if (alphabet_count == 0 || special_count > 0) {
        return false;
    }
    return true;
}

// Split a line by spaces into tokens, and uppercase each token.
// Returns the number of tokens produced.
int tokenize(char line[], char tokens[][TOKEN_SIZE])
{
    int count = 0;
    int pos = 0;
    while (line[pos] != '\0' && count < MAX_TOKENS) {
        while (line[pos] == ' ') {
            pos++;
        }
        if (line[pos] == '\0') {
            break;
        }
        int t = 0;
        while (line[pos] != '\0' && line[pos] != ' ' && t < TOKEN_SIZE - 1) {
            char ch = line[pos];
            if (ch >= 'a' && ch <= 'z') {
                ch = ch - 32;
            }
            tokens[count][t] = ch;
            t++;
            pos++;
        }
        tokens[count][t] = '\0';
        count++;
        while (line[pos] != '\0' && line[pos] != ' ') {
            pos++;
        }
    }
    return count;
}

// True if token matches either the short or long form of a command.
bool is_command(const char token[], const char short_form[], const char long_form[])
{
    return strcmp(token, short_form) == 0 || strcmp(token, long_form) == 0;
}

// Convert a direction word ("U", "UP") to a direction index, or -1.
int dir_from_string(const char s[])
{
    if (strcmp(s, "U") == 0 || strcmp(s, "UP") == 0)
        return UP;
    if (strcmp(s, "R") == 0 || strcmp(s, "RIGHT") == 0)
        return RIGHT;
    if (strcmp(s, "D") == 0 || strcmp(s, "DOWN") == 0)
        return DOWN;
    if (strcmp(s, "L") == 0 || strcmp(s, "LEFT") == 0)
        return LEFT;
    return -1;
}

// ============================================================================
//  BOARD HELPERS
// ============================================================================

// Was DUPLICATE RANDOM TILE GENERATION 1-2 OF 2 in Phase 2.
// Picks a weighted random tile type and a random rotation.
// CROSS is always rotation 0 because rotating it produces the same shape.
void random_tile(int& type, int& rot)
{
    int pick = rand() % 100;
    if (pick < GEN_WEIGHT[0]) {
        type = STRAIGHT;
    }
    else if (pick < GEN_WEIGHT[0] + GEN_WEIGHT[1]) {
        type = CORNER;
    }
    else if (pick < GEN_WEIGHT[0] + GEN_WEIGHT[1] + GEN_WEIGHT[2]) {
        type = TEE;
    }
    else {
        type = CROSS;
    }
    rot = rand() % 4;
    if (type == CROSS) {
        rot = 0;
    }
}

// BFS from S to mark all powered cells in powered[][]. Two tiles connect only
// when BOTH have an arm on the shared side.
void run_bfs(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int source_r, int source_c)
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            powered[r][c] = false;
        }
    }
    int head = 0;
    int tail = 0;
    powered[source_r][source_c] = true;
    queue_r[tail] = source_r;
    queue_c[tail] = source_c;
    tail++;
    while (head < tail) {
        int cr = queue_r[head];
        int cc = queue_c[head];
        head++;
        for (int d = 0; d < DIRS; d++) {
            bool open_here = BASE_OPEN[tile_type[cr][cc]][(d - tile_rot[cr][cc] + 4) % 4];
            if (!open_here) continue;
            int nr = cr + ROW_STEP[d];
            int nc = cc + COL_STEP[d];
            if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) continue;
            int opposite = (d + 2) % 4;
            bool open_there = BASE_OPEN[tile_type[nr][nc]][(opposite - tile_rot[nr][nc] + 4) % 4];
            if (!open_there) continue;
            if (!powered[nr][nc]) {
                powered[nr][nc] = true;
                queue_r[tail] = nr;
                queue_c[tail] = nc;
                tail++;
            }
        }
    }
}

// Was DUPLICATE BATTERY CHECK 1-4 OF 4 in Phase 2.
bool any_battery_powered(int tile_type[][COLS], bool powered[][COLS])
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (tile_type[r][c] == BATTERY && powered[r][c]) {
                return true;
            }
        }
    }
    return false;
}

// Count powered wire tiles (not S/B) and powered batteries.
void count_powered(int tile_type[][COLS], bool powered[][COLS],
    int& wires, int& batteries)
{
    wires = 0;
    batteries = 0;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (powered[r][c]) {
                if (tile_type[r][c] == BATTERY) {
                    batteries++;
                }
                else if (tile_type[r][c] != SOURCE) {
                    wires++;
                }
            }
        }
    }
}

// Two tiles are identical if their open sides after rotation match.
bool tiles_identical(int tile_type[][COLS], int tile_rot[][COLS],
    int r1, int c1, int r2, int c2)
{
    for (int d = 0; d < DIRS; d++) {
        bool a = BASE_OPEN[tile_type[r1][c1]][(d - tile_rot[r1][c1] + 4) % 4];
        bool b = BASE_OPEN[tile_type[r2][c2]][(d - tile_rot[r2][c2] + 4) % 4];
        if (a != b) {
            return false;
        }
    }
    return true;
}

// Build the start board for a level.
//   DEV_TEST 1..4 : load fixed test board (V1..V4) from TEST_BOARD[]
//   DEV_TEST 0    : normal random fill from LEVEL_LAYOUT, retried until
//                   no battery is powered at start (pre-made circuit)
void init_board(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int level_idx,
    int& source_r, int& source_c)
{
    bool has_circuit;
    int tries = 0;
    do {
        if (DEV_TEST >= 1 && DEV_TEST <= 4) {
            // ---------- DEV_TEST mode: load fixed test board ----------
            int tb = DEV_TEST - 1;
            for (int r = 0; r < ROWS; r++) {
                for (int c = 0; c < COLS; c++) {
                    char code = TEST_BOARD[tb][r][2 * c];
                    int rot_val = TEST_BOARD[tb][r][2 * c + 1] - '0';
                    if (code == 'S') {
                        tile_type[r][c] = SOURCE;
                        tile_rot[r][c] = 0;
                        source_r = r;
                        source_c = c;
                    }
                    else if (code == 'B') {
                        tile_type[r][c] = BATTERY;
                        tile_rot[r][c] = 0;
                    }
                    else if (code == 'I') {
                        tile_type[r][c] = STRAIGHT;
                        tile_rot[r][c] = rot_val;
                    }
                    else if (code == 'L') {
                        tile_type[r][c] = CORNER;
                        tile_rot[r][c] = rot_val;
                    }
                    else if (code == 'T') {
                        tile_type[r][c] = TEE;
                        tile_rot[r][c] = rot_val;
                    }
                    else if (code == 'X') {
                        tile_type[r][c] = CROSS;
                        tile_rot[r][c] = 0;
                    }
                }
            }
        }
        else {
            // ---------- Normal mode: random tiles from LEVEL_LAYOUT ----------
            for (int r = 0; r < ROWS; r++) {
                for (int c = 0; c < COLS; c++) {
                    char layout_ch = LEVEL_LAYOUT[level_idx][r][c];
                    if (layout_ch == 'S') {
                        tile_type[r][c] = SOURCE;
                        tile_rot[r][c] = 0;
                        source_r = r;
                        source_c = c;
                    }
                    else if (layout_ch == 'B') {
                        tile_type[r][c] = BATTERY;
                        tile_rot[r][c] = 0;
                    }
                    else {
                        random_tile(tile_type[r][c], tile_rot[r][c]);
                    }
                }
            }
        }
        run_bfs(tile_type, tile_rot, powered, queue_r, queue_c, source_r, source_c);
        has_circuit = any_battery_powered(tile_type, powered);
        tries++;
    } while (has_circuit && tries < START_TRIES);
}

// ============================================================================
//  HIGH SCORE FILE I/O
//  File format (highscores.txt, in same folder as exe):
//      Line 1        : N (0..5) — number of stored players
//      For each player i in 0..N-1:
//          next line : name (may contain spaces)
//          next line : score level (one space between)
//  Table stored sorted by score, highest first.
//  Missing/empty file -> empty table, no warning.
//  Damaged file = empty table, returns false (caller prints warning);
//                  file is NOT modified until the next win.
//  On any win: full table is rewritten in ios::out  mode,
//  sorted highest score first, capped at MAX_SCORES.
// ============================================================================

bool valid_score_entry(const char nm[], int sc, int lvl)
{
    if ((int)strlen(nm) == 0) {
        return false;
    }
    if (sc < 0) {
        return false;
    }
    if (lvl < 1 || lvl > LEVELS) {
        return false;
    }
    return true;
}

bool load_high_scores(char high_name[][NAME_SIZE], int high_score[],
    int high_level[], int& high_count)
{
    high_count = 0;
    ifstream fin("highscores.txt");
    if (!fin) {
        return true;   // no file yet => empty table, not damaged
    }
    char count_line[LINE_SIZE];
    if (!fin.getline(count_line, LINE_SIZE)) {
        fin.close();
        return true;   // empty file -> empty table, not damaged
    }
    trim_spaces(count_line);
    if ((int)strlen(count_line) == 0) {
        fin.close();
        return true;   // blank first line -> empty table
    }
    // Parse count line strictly: digits only.
    bool count_ok = true;
    int num_players = 0;
    for (int i = 0; count_line[i] != '\0'; i++) {
        if (count_line[i] < '0' || count_line[i] > '9') {
            count_ok = false;
        }
        else {
            num_players = num_players * 10 + (count_line[i] - '0');
            if (num_players > MAX_SCORES) {
                num_players = MAX_SCORES;
            }
        }
    }
    if (!count_ok) {
        fin.close();
        return false;   // damaged count line
    }
    if (num_players > MAX_SCORES) {
        num_players = MAX_SCORES;
    }
    bool any_damage = false;
    for (int i = 0; i < num_players; i++) {
        char name_line[LINE_SIZE];
        if (!fin.getline(name_line, LINE_SIZE)) {
            any_damage = true;
            break;
        }
        trim_spaces(name_line);
        int name_len = (int)strlen(name_line);
        if (name_len > NAME_SIZE - 1) {
            name_len = NAME_SIZE - 1;
        }
        char nm[NAME_SIZE];
        for (int k = 0; k < name_len; k++) {
            nm[k] = name_line[k];
        }
        nm[name_len] = '\0';
        char data_line[LINE_SIZE];
        if (!fin.getline(data_line, LINE_SIZE)) {
            any_damage = true;
            break;
        }
        trim_spaces(data_line);
        int sc = 0;
        int lvl = 0;
        int pos = 0;
        while (data_line[pos] == ' ') pos++;
        bool ok = (data_line[pos] >= '0' && data_line[pos] <= '9');
        while (ok && data_line[pos] >= '0' && data_line[pos] <= '9') {
            sc = sc * 10 + (data_line[pos] - '0');
            pos++;
        }
        while (data_line[pos] == ' ') pos++;
        ok = ok && (data_line[pos] >= '0' && data_line[pos] <= '9');
        while (ok && data_line[pos] >= '0' && data_line[pos] <= '9') {
            lvl = lvl * 10 + (data_line[pos] - '0');
            pos++;
        }
        while (data_line[pos] == ' ') pos++;
        ok = ok && (data_line[pos] == '\0');
        if (!ok || !valid_score_entry(nm, sc, lvl)) {
            any_damage = true;
            continue;
        }
        strcpy(high_name[high_count], nm);
        high_score[high_count] = sc;
        high_level[high_count] = lvl;
        high_count++;
    }
    if (high_count < num_players) {
        any_damage = true;
    }
    fin.close();
    if (any_damage) {
        high_count = 0;
        return false;
    }
    // Ensure that file order is sorted as high to low scroes
    for (int i = 0; i < high_count - 1; i++) {
        for (int j = 0; j < high_count - 1 - i; j++) {
            if (high_score[j] < high_score[j + 1]) {
                char tn[NAME_SIZE];
                strcpy(tn, high_name[j]);
                strcpy(high_name[j], high_name[j + 1]);
                strcpy(high_name[j + 1], tn);
                int ts = high_score[j];
                high_score[j] = high_score[j + 1];
                high_score[j + 1] = ts;
                int tl = high_level[j];
                high_level[j] = high_level[j + 1];
                high_level[j + 1] = tl;
            }
        }
    }
    return true;
}

// Always rewrites the whole file in Output mode (ios::out),
// sorted highest score first, at most MAX_SCORES entries.
void save_high_scores(char high_name[][NAME_SIZE], int high_score[],
    int high_level[], int high_count)
{
    ofstream fout("highscores.txt", ios::out);
    if (!fout) {
        cout << "\033[91m Could not write highscores.txt. \033[0m" << endl;
        return;
    }
    fout << high_count << endl;
    for (int i = 0; i < high_count; i++) {
        fout << high_name[i] << endl;
        fout << high_score[i] << " " << high_level[i] << endl;
    }
    fout.close();
}

// Insert a new score into the sorted (descending) high-score table.
void insert_high_score(char high_name[][NAME_SIZE], int high_score[],
    int high_level[], int& high_count,
    const char name[], int score, int level)
{
    if (score < 0 || level < 1 || level > LEVELS) {
        return;
    }
    char safe_name[NAME_SIZE];
    int name_len = (int)strlen(name);
    if (name_len > NAME_SIZE - 1) {
        name_len = NAME_SIZE - 1;
    }
    for (int k = 0; k < name_len; k++) {
        safe_name[k] = name[k];
    }
    safe_name[name_len] = '\0';
    int insert_pos = high_count;
    if (high_count >= MAX_SCORES) {
        insert_pos = MAX_SCORES;
    }
    for (int i = 0; i < high_count && i < MAX_SCORES; i++) {
        if (score > high_score[i]) {
            insert_pos = i;
            break;
        }
    }
    if (insert_pos < MAX_SCORES) {
        int last = high_count;
        if (last >= MAX_SCORES) {
            last = MAX_SCORES - 1;
        }
        for (int i = last; i > insert_pos; i--) {
            strcpy(high_name[i], high_name[i - 1]);
            high_score[i] = high_score[i - 1];
            high_level[i] = high_level[i - 1];
        }
        strcpy(high_name[insert_pos], safe_name);
        high_score[insert_pos] = score;
        high_level[insert_pos] = level;
        if (high_count < MAX_SCORES) {
            high_count++;
        }
    }
}

// ============================================================================
//  DISPLAY
// ============================================================================

void print_banner()
{
    /*cout << "=====================================================================" << endl;
    cout << "                  \033[93mC I R C U I T   C A S C A D E\033[0m                     " << endl;
    cout << "        Connect the source to the batteries. Trigger cascades.       " << endl;
    cout << "=====================================================================" << endl;*/

    // CIRCUIT
    cout << "   ################################################################################" << endl;
    cout << " #####\033[91m**************************************************************************\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m##########################################################################\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m######\033[92m*****\033[0m####\033[92m*****\033[0m####\033[92m*****\033[0m#####\033[92m*****\033[0m####\033[92m*\033[0m#####\033[92m*\033[0m###\033[92m*****\033[0m###\033[92m*******\033[0m######\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m###\033[92m*\033[0m#####\033[92m*\033[0m###\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m########\033[92m*\033[0m#########\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m#####\033[92m*\033[0m###########\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m###\033[92m*\033[0m#########\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m########\033[92m*\033[0m#########\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m#####\033[92m*\033[0m###########\033[92m*\033[0m#####\033[92m******\033[0m####\033[92m*\033[0m#########\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m########\033[92m*\033[0m#########\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m#####\033[92m*\033[0m###########\033[92m*\033[0m#####\033[92m*\033[0m#\033[92m*\033[0m#######\033[92m*\033[0m#########\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m########\033[92m*\033[0m#########\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m###\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m###\033[92m*\033[0m#####\033[92m*\033[0m#####\033[92m*\033[0m########\033[92m*\033[0m#########\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m######\033[92m*****\033[0m####\033[92m*****\033[0m###\033[92m*\033[0m#####\033[92m*\033[0m####\033[92m*****\033[0m#####\033[92m*****\033[0m####\033[92m*****\033[0m######\033[92m*\033[0m#########\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m##########################################################################\033[91m*\033[0m#####" << endl;
    // CASCADE
    cout << "#####\033[91m*\033[0m##############\033[96m***\033[0m####\033[96m***\033[0m####\033[96m****\033[0m###\033[96m***\033[0m###\033[96m***\033[0m###\033[96m***\033[0m####\033[96m****\033[0m################\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m#############\033[96m*\033[0m###\033[96m*\033[0m##\033[96m*\033[0m###\033[96m*\033[0m##\033[96m*\033[0m######\033[96m*\033[0m#####\033[96m*\033[0m###\033[96m*\033[0m##\033[96m*\033[0m###\033[96m*\033[0m##\033[96m*\033[0m###################\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m#############\033[96m*\033[0m######\033[96m*****\033[0m###\033[96m***\033[0m###\033[96m*\033[0m#####\033[96m*****\033[0m##\033[96m*\033[0m###\033[96m*\033[0m##\033[96m***\033[0m#################\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m#############\033[96m*\033[0m###\033[96m*\033[0m##\033[96m*\033[0m###\033[96m*\033[0m######\033[96m*\033[0m##\033[96m*\033[0m#####\033[96m*\033[0m###\033[96m*\033[0m##\033[96m*\033[0m###\033[96m*\033[0m##\033[96m*\033[0m###################\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m##############\033[96m***\033[0m###\033[96m*\033[0m###\033[96m*\033[0m##\033[96m****\033[0m####\033[96m***\033[0m##\033[96m*\033[0m###\033[96m*\033[0m##\033[96m***\033[0m####\033[96m****\033[0m################\033[91m*\033[0m#####" << endl;
    cout << "#####\033[91m*\033[0m##########################################################################\033[91m*\033[0m#####" << endl;
    cout << " #####\033[91m**************************************************************************\033[0m#####" << endl;
    cout << "   ################################################################################" << endl;
}

void print_main_menu()
{
    cout << endl;
    cout << "MAIN MENU" << endl;
    cout << "  1  Play a level" << endl;
    cout << "  2  How to play" << endl;
    cout << "  3  High scores" << endl;
    cout << "  0  Exit" << endl;
}

void print_level_menu()
{
    cout << endl;
    cout << "CHOOSE A LEVEL" << endl;
    for (int i = 0; i < LEVELS; i++) {
        cout << "  " << i + 1 << "  " << left << setw(15) << LEVEL_NAME[i]
            << " moves " << LEVEL_MOVES[i]
            << " target " << right << setw(5) << LEVEL_TARGET[i]
            << " hints " << LEVEL_HINTS[i] << endl;
    }
    cout << "  0  Back" << endl;
}

void print_header(const char name[], int level_number, int moves, int score,
    int hints, int level_idx)
{
    cout << endl;
    cout << "=====================================================================" << endl;
    cout << "  LEVEL " << level_number << ": " << LEVEL_NAME[level_idx]
        << "             Player: " << name << endl;
    cout << "  Moves left: " << moves << "/" << LEVEL_MOVES[level_idx]
        << "       Score: \033[93m" << score << " / " << LEVEL_TARGET[level_idx]
        << "\033[0m       Hints: " << hints << endl;
    cout << "=====================================================================" << endl;
}

// Print the 8x8 board with counting labels on all four sides.
// Each cell is 3 lines tall (top arm / middle / bottom arm), 5 chars wide.
// Powered wire tiles are drawn in yellow. Source and battery stay white.
void print_board(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS])
{
    // Column labels above .
    cout << "  ";
    for (int c = 0; c < COLS; c++) {
        cout << "  \033[96m" << c + 1 << "\033[0m  ";
    }
    cout << endl;
    for (int r = 0; r < ROWS; r++) {
        // ---- Top arm row (no row label) ----
        cout << "  ";
        for (int c = 0; c < COLS; c++) {
            bool up_open = BASE_OPEN[tile_type[r][c]][(UP - tile_rot[r][c] + 4) % 4];
            bool is_powered_wire = powered[r][c] &&
                tile_type[r][c] != SOURCE &&
                tile_type[r][c] != BATTERY;
            if (up_open) {
                if (is_powered_wire) {
                    cout << "\033[93m  |  \033[0m";
                }
                else {
                    cout << "  |  ";
                }
            }
            else {
                cout << "     ";
            }
        }
        cout << endl;
        // ---- Middle row: left label, cells, right label ----
        cout << "\033[96m" << r + 1 << "\033[0m ";
        for (int c = 0; c < COLS; c++) {
            bool left_open = BASE_OPEN[tile_type[r][c]][(LEFT - tile_rot[r][c] + 4) % 4];
            bool right_open = BASE_OPEN[tile_type[r][c]][(RIGHT - tile_rot[r][c] + 4) % 4];
            bool is_powered_wire = powered[r][c] &&
                tile_type[r][c] != SOURCE &&
                tile_type[r][c] != BATTERY;
            if (tile_type[r][c] == STRAIGHT) {
                if (left_open || right_open) {
                    if (is_powered_wire) {
                        cout << "\033[93m--*--\033[0m";
                    }
                    else {
                        cout << "-----";
                    }
                }
                else {
                    if (is_powered_wire) {
                        cout << "\033[93m  *  \033[0m";
                    }
                    else {
                        cout << "  |  ";
                    }
                }
            }
            else if (tile_type[r][c] == CROSS) {
                if (is_powered_wire) {
                    cout << "\033[93m--*--\033[0m";
                }
                else {
                    cout << "--+--";
                }
            }
            else {
                char center_ch = '+';
                if (tile_type[r][c] == SOURCE) {
                    center_ch = 'S';
                }
                else if (tile_type[r][c] == BATTERY) {
                    center_ch = 'B';
                }
                else if (is_powered_wire) {
                    center_ch = '*';
                }
                if (tile_type[r][c] == SOURCE || tile_type[r][c] == BATTERY) {
                    cout << '-' << ' ' << center_ch << ' ' << '-';
                }
                else {
                    if (is_powered_wire) {
                        cout << "\033[93m";
                    }
                    if (left_open && right_open) {
                        cout << "--" << center_ch << "--";
                    }
                    else if (left_open) {
                        cout << "--" << center_ch << "  ";
                    }
                    else if (right_open) {
                        cout << "  " << center_ch << "--";
                    }
                    else {
                        cout << "  " << center_ch << "  ";
                    }
                    if (is_powered_wire) {
                        cout << "\033[0m";
                    }
                }
            }
        }
        cout << " \033[96m" << r + 1 << "\033[0m";
        cout << endl;
        // ---- Bottom arm row ----
        cout << "  ";
        for (int c = 0; c < COLS; c++) {
            bool down_open = BASE_OPEN[tile_type[r][c]][(DOWN - tile_rot[r][c] + 4) % 4];
            bool is_powered_wire = powered[r][c] &&
                tile_type[r][c] != SOURCE &&
                tile_type[r][c] != BATTERY;
            if (down_open) {
                if (is_powered_wire) {
                    cout << "\033[93m  |  \033[0m";
                }
                else {
                    cout << "  |  ";
                }
            }
            else {
                cout << "     ";
            }
        }
        cout << endl;
    }
    // Column labels below (cyan).
    cout << "  ";
    for (int c = 0; c < COLS; c++) {
        cout << "  \033[96m" << c + 1 << "\033[0m  ";
    }
    cout << endl;
}

void print_command_help()
{
    cout << "COMMANDS (capital or small letters both work)" << endl;
    cout << " R row col          Rotate a tile a quarter turn clockwise.Example: R 4 2" << endl;
    cout << " S row col dir      Swap a tile with its neighbour U, D, L or R.Example : S 4 2 R" << endl;
    cout << " H                  Hint : suggests a good move (limited, does not use a move)" << endl;
    cout << " HELP               Show this list" << endl;
    cout << " Q                  Quit the level (asks to confirm)" << endl;
    cout << endl;
    cout << "SYMBOLS" << endl;
    cout << " S = source(energy starts here)     B = battery (connect it to score)" << endl;
    cout << " | and -= straight wire + = corner, T - junction or cross * = powered wire" << endl;
    cout << " Yellow = powered.White = connected, no power.Red arm = powered but leads nowhere." << endl;
    cout << " Two tiles connect only when BOTH have an arm on the side they share." << endl;
}

void print_rules()
{
    cout << endl;
    cout << "HOW TO PLAY" << endl;
    cout << "The board is an 8 x 8 grid of wire tiles.Energy leaves the source S and" << endl;
    cout << "flows along wires.Two tiles connect only when both have an arm on the shared side." << endl;
    cout << "Rotate or swap tiles to build a path from S to a battery B." << endl;
    cout << endl;
    cout << "When a battery is powered you complete a CIRCUIT :" << endl;
    cout << "  - Every powered wire tile is removed and replaced by a new random tile." << endl;
    cout << "  - Points = tiles x 10 x stage multiplier + 100 for each powered battery." << endl;
    cout << "  - If the new tiles form another circuit, it is a CASCADE : the next stage" << endl;
    cout << "  scores again with a bigger multiplier(x2, then x3 at most), up to 10 stages." << endl;
    cout << endl;
    cout << "Each rotate or swap uses one move.Hints and help are free." << endl;
    cout << "Reach the target score before your moves run out to win the level." << endl;
    cout << "Moves you have left give a bonus of 10 points each." << endl;
    cout << endl;
    print_command_help();
}

void print_high_scores(char high_name[][NAME_SIZE], int high_score[],
    int high_level[], int high_count)
{
    cout << endl;
    cout << "HIGH SCORES" << endl;
    if (high_count == 0) {
        cout << "  No levels Compeleted yet." << endl;
    }
    else {
        cout << "Rank  Name                 Score  Level" << endl;
        for (int i = 0; i < high_count; i++) {
            cout << right << setw(4) << i + 1 << "  "
                << left << setw(20) << high_name[i]
                << right << setw(6) << high_score[i]
                << setw(7) << high_level[i] << endl;
        }
    }
}

// ============================================================================
//  COMMAND HANDLERS
// ============================================================================

// R / ROTATE. Returns true if the move was accepted.
bool do_rotate(int tile_type[][COLS], int tile_rot[][COLS],
    char token[][TOKEN_SIZE], int token_count, char message[])
{
    if (token_count != 3) {
        strcpy(message, "\033[91m Usage: R row col   (example: R 5 3) \033[0m");
        return false;
    }
    int row = -1;
    int col = -1;
    if (strlen(token[1]) == 1 && token[1][0] >= '1' && token[1][0] <= '8') {
        row = token[1][0] - '1';
    }
    if (strlen(token[2]) == 1 && token[2][0] >= '1' && token[2][0] <= '8') {
        col = token[2][0] - '1';
    }
    if (row < 0 || col < 0) {
        strcpy(message, "\033[91m Invalid row or column. \033[0m");
        return false;
    }
    if (tile_type[row][col] == SOURCE || tile_type[row][col] == BATTERY) {
        strcpy(message, "\033[91m That tile ( S or B ) is fixed and cannot be rotated. \033[0m");
        return false;
    }
    if (tile_type[row][col] == CROSS) {
        strcpy(message, "\033[91m A cross looks the same in every direction. Rotating it changes nothing. \033[0m");
        return false;
    }
    tile_rot[row][col] = (tile_rot[row][col] + 1) % 4;
    // Feedback includes the row and column that were rotated.
    strcpy(message, "OK. Rotated the tile at row ");
    strcat(message, token[1]);
    strcat(message, ", column ");
    strcat(message, token[2]);
    strcat(message, ".");
    return true;
}

// S / SWAP. Returns true if the move was accepted.
bool do_swap(int tile_type[][COLS], int tile_rot[][COLS],
    char token[][TOKEN_SIZE], int token_count, char message[])
{
    if (token_count != 4) {
        strcpy(message, "\033[91m Usage: S row col U/D/L/R   ( Example S 4 7 U ).\033[0m");
        return false;
    }
    int row = -1;
    int col = -1;
    if (strlen(token[1]) == 1 && token[1][0] >= '1' && token[1][0] <= '8') {
        row = token[1][0] - '1';
    }
    if (strlen(token[2]) == 1 && token[2][0] >= '1' && token[2][0] <= '8') {
        col = token[2][0] - '1';
    }
    int dir = dir_from_string(token[3]);
    if (row < 0 || col < 0 || dir < 0) {
        strcpy(message, "\033[91m Invalid swap command. \033[0m");
        return false;
    }
    int nr = row + ROW_STEP[dir];
    int nc = col + COL_STEP[dir];
    if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) {
        strcpy(message, "\033[91m Both tiles must be on the board \033[0m");
        return false;
    }
    if (tile_type[row][col] == SOURCE || tile_type[row][col] == BATTERY ||
        tile_type[nr][nc] == SOURCE || tile_type[nr][nc] == BATTERY) {
        strcpy(message, "\033[91m That tile ( S or B ) is fixed and cannot be swapped. \033[0m");
        return false;
    }
    if (tiles_identical(tile_type, tile_rot, row, col, nr, nc)) {
        strcpy(message, "\033[91m The two tiles are identical. Swapping changes nothing.\033[0m");
        return false;
    }
    // Swap both type and rotation.
    int temp_type = tile_type[row][col];
    int temp_rot = tile_rot[row][col];
    tile_type[row][col] = tile_type[nr][nc];
    tile_rot[row][col] = tile_rot[nr][nc];
    tile_type[nr][nc] = temp_type;
    tile_rot[nr][nc] = temp_rot;
    // Feedback includes the row and column that were swapped.
    strcpy(message, "OK. Swapped the tile at row ");
    strcat(message, token[1]);
    strcat(message, ", column ");
    strcat(message, token[2]);
    strcat(message, " with its neighbour.");
    return true;
}

// Search for a hint with three phases:
//   1. A rotate that completes a circuit.
//   2. A swap that completes a circuit.
//   3. A rotate that increases powered wire count (fallback).
// Returns true and fills hint_command when a candidate is found.
bool find_hint_move(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int source_r, int source_c, char hint_command[])
{
    int temp_type[ROWS][COLS];
    int temp_rot[ROWS][COLS];
    bool temp_powered[ROWS][COLS];
    int temp_queue_r[CELLS];
    int temp_queue_c[CELLS];
    // ---- Phase 1: rotate completing circuit ----
    for (int hr = 0; hr < ROWS; hr++) {
        for (int hc = 0; hc < COLS; hc++) {
            if (tile_type[hr][hc] == SOURCE ||
                tile_type[hr][hc] == BATTERY ||
                tile_type[hr][hc] == CROSS) {
                continue;
            }
            for (int r = 0; r < ROWS; r++) {
                for (int c = 0; c < COLS; c++) {
                    temp_type[r][c] = tile_type[r][c];
                    temp_rot[r][c] = tile_rot[r][c];
                }
            }
            temp_rot[hr][hc] = (temp_rot[hr][hc] + 1) % 4;
            run_bfs(temp_type, temp_rot, temp_powered, temp_queue_r, temp_queue_c,
                source_r, source_c);
            if (any_battery_powered(temp_type, temp_powered)) {
                hint_command[0] = 'R';
                hint_command[1] = ' ';
                hint_command[2] = (char)('1' + hr);
                hint_command[3] = ' ';
                hint_command[4] = (char)('1' + hc);
                hint_command[5] = '\0';
                return true;
            }
        }
    }
    // ---- Phase 2: swap completing circuit ----
    for (int hr = 0; hr < ROWS; hr++) {
        for (int hc = 0; hc < COLS; hc++) {
            if (tile_type[hr][hc] == SOURCE || tile_type[hr][hc] == BATTERY) {
                continue;
            }
            for (int d = 0; d < DIRS; d++) {
                int nr = hr + ROW_STEP[d];
                int nc = hc + COL_STEP[d];
                if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) continue;
                if (tile_type[nr][nc] == SOURCE || tile_type[nr][nc] == BATTERY) continue;
                if (tiles_identical(tile_type, tile_rot, hr, hc, nr, nc)) continue;
                for (int r = 0; r < ROWS; r++) {
                    for (int c = 0; c < COLS; c++) {
                        temp_type[r][c] = tile_type[r][c];
                        temp_rot[r][c] = tile_rot[r][c];
                    }
                }
                int tt = temp_type[hr][hc];
                int tr = temp_rot[hr][hc];
                temp_type[hr][hc] = temp_type[nr][nc];
                temp_rot[hr][hc] = temp_rot[nr][nc];
                temp_type[nr][nc] = tt;
                temp_rot[nr][nc] = tr;
                run_bfs(temp_type, temp_rot, temp_powered, temp_queue_r, temp_queue_c,
                    source_r, source_c);
                if (any_battery_powered(temp_type, temp_powered)) {
                    hint_command[0] = 'S';
                    hint_command[1] = ' ';
                    hint_command[2] = (char)('1' + hr);
                    hint_command[3] = ' ';
                    hint_command[4] = (char)('1' + hc);
                    hint_command[5] = ' ';
                    hint_command[6] = DIR_LETTER[d];
                    hint_command[7] = '\0';
                    return true;
                }
            }
        }
    }
    // ---- Phase 3: rotate that increases powered wire count ----
    int base_wires = 0;
    int base_batteries = 0;
    count_powered(tile_type, powered, base_wires, base_batteries);
    int best_wires = base_wires;
    int best_r = -1;
    int best_c = -1;
    for (int hr = 0; hr < ROWS; hr++) {
        for (int hc = 0; hc < COLS; hc++) {
            if (tile_type[hr][hc] == SOURCE ||
                tile_type[hr][hc] == BATTERY ||
                tile_type[hr][hc] == CROSS) {
                continue;
            }
            for (int r = 0; r < ROWS; r++) {
                for (int c = 0; c < COLS; c++) {
                    temp_type[r][c] = tile_type[r][c];
                    temp_rot[r][c] = tile_rot[r][c];
                }
            }
            temp_rot[hr][hc] = (temp_rot[hr][hc] + 1) % 4;
            run_bfs(temp_type, temp_rot, temp_powered, temp_queue_r, temp_queue_c,
                source_r, source_c);
            int new_wires = 0;
            int new_bat = 0;
            count_powered(temp_type, temp_powered, new_wires, new_bat);
            if (new_wires > best_wires) {
                best_wires = new_wires;
                best_r = hr;
                best_c = hc;
            }
        }
    }
    if (best_r != -1) {
        hint_command[0] = 'R';
        hint_command[1] = ' ';
        hint_command[2] = (char)('1' + best_r);
        hint_command[3] = ' ';
        hint_command[4] = (char)('1' + best_c);
        hint_command[5] = '\0';
        return true;
    }
    return false;
}

// H / HINT - consumes one hint and fills message with a suggestion.
void do_hint(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int source_r, int source_c, int& remaining_hints, char message[])
{
    if (remaining_hints <= 0) {
        strcpy(message, "No hints left.");
        return;
    }
    remaining_hints--;
    char hint_command[TOKEN_SIZE];
    hint_command[0] = '\0';
    if (find_hint_move(tile_type, tile_rot, powered, source_r, source_c, hint_command)) {
        strcpy(message, "\033[96m Hint: \033[0m");
        strcat(message, hint_command);
    }
    else {
        strcpy(message, "No useful move found.");
    }
}

// Ask the player to confirm quitting. Returns true if they said yes.
bool confirm_quit(char message[])
{
    cout << "Quit this level? Your score will not be saved. (Y/N): ";
    char confirm_line[LINE_SIZE];
    read_input(confirm_line, LINE_SIZE);
    if (confirm_line[0] == 'Y' || confirm_line[0] == 'y') {
        strcpy(message, "Level quit.");
        return true;
    }
    strcpy(message, "OK. Back to Game.");
    return false;
}

// Run the cascade after a move. Returns the updated score.
int run_cascade(int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int source_r, int source_c, int score)
{
    int stage = 1;
    while (stage <= MAX_STAGES) {
        run_bfs(tile_type, tile_rot, powered, queue_r, queue_c, source_r, source_c);
        int powered_wires = 0;
        int powered_batteries = 0;
        count_powered(tile_type, powered, powered_wires, powered_batteries);
        if (powered_batteries == 0) {
            break;
        }
        int multiplier = stage;
        if (multiplier > MAX_MULTIPLIER) {
            multiplier = MAX_MULTIPLIER;
        }
        int stage_points = powered_wires * POINTS_PER_TILE * multiplier
            + powered_batteries * POINTS_BATTERY;
        score += stage_points;
        cout << "\033[92mCIRCUIT! Stage " << stage << ": "
            << powered_wires << " tiles x 10 x " << multiplier
            << " + " << powered_batteries << " battery x 100 = "
            << stage_points << " points\033[0m" << endl;
        // Replace every powered wire tile (not S/B) with a fresh random tile.
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                if (powered[r][c] &&
                    tile_type[r][c] != SOURCE &&
                    tile_type[r][c] != BATTERY) {
                    random_tile(tile_type[r][c], tile_rot[r][c]);
                }
            }
        }
        stage++;
    }
    return score;
}

// ============================================================================
//  HIGHER-LEVEL FLOW
// ============================================================================

void read_player_name(char name[])
{
    bool valid = false;
    while (!valid) {
        cout << "Enter your name: ";
        read_input(name, NAME_SIZE);
        valid = validate_name(name);
        if (!valid) {
            cout << "Invalid name. Use 1 to 20 letters, digits or spaces, with at least one letter." << endl;
        }
    }
    cout << "Welcome, " << name << "!" << endl;
}

// Was DUPLICATE CHOICE VALIDATION 1-2 OF 2 in Phase 2.
// Prompts "Choice: " until a single digit in [min_val, max_val] is entered.
void read_choice(char out[], int min_val, int max_val)
{
    bool valid = false;
    while (!valid) {
        cout << "Choice: ";
        read_input(out, LINE_SIZE);
        int len = (int)strlen(out);
        if (len == 0 || out[1] != '\0') {
            cout << "  Please type a Number." << endl;
            continue;
        }
        if (out[0] < '0' + min_val || out[0] > '0' + max_val) {
            cout << "  Please choose a Number btween " << min_val << " and " << max_val << "." << endl;
            continue;
        }
        valid = true;
    }
}

// Play one full level: init board, game loop, cascade, win/lose.
void play_level(const char name[], int level_idx,
    int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int& source_r, int& source_c,
    char high_name[][NAME_SIZE], int high_score[], int high_level[],
    int& high_count)
{
    int level_number = level_idx + 1;
    int score = 0;
    int remaining_moves = LEVEL_MOVES[level_idx];
    int remaining_hints = LEVEL_HINTS[level_idx];
    char message[LINE_SIZE];
    init_board(tile_type, tile_rot, powered, queue_r, queue_c,
        level_idx, source_r, source_c);

    strcpy(message, "OK. Build a path from S to a battery B.");
    bool level_over = false;
    bool won_level = false;
    while (!level_over) {
        print_header(name, level_number, remaining_moves, score, remaining_hints, level_idx);
        print_board(tile_type, tile_rot, powered);
        cout << "Command Feedback" << endl;
        cout << "  " << message << endl;
        cout << endl;
        cout << "Commands: R row col | S row col U/D/L/R | H = hint | HELP | Q = quit" << endl;
        cout << "> ";
        char line[LINE_SIZE];
        if (!read_input(line, LINE_SIZE)) {
            strcpy(message, "Invalid input.");
            continue;
        }
        char token[MAX_TOKENS][TOKEN_SIZE];
        int token_count = tokenize(line, token);
        if (token_count == 0) {
            strcpy(message, "Invalid command. Type HELP for the list.");
            continue;
        }
        bool accepted_move = false;
        if (is_command(token[0], "R", "ROTATE")) {
            accepted_move = do_rotate(tile_type, tile_rot, token, token_count, message);
        }
        else if (is_command(token[0], "S", "SWAP")) {
            accepted_move = do_swap(tile_type, tile_rot, token, token_count, message);
        }
        else if (is_command(token[0], "H", "HINT")) {
            do_hint(tile_type, tile_rot, powered, source_r, source_c, remaining_hints, message);
        }
        else if (strcmp(token[0], "HELP") == 0) {
            print_command_help();
            strcpy(message, "OK. Help displayed.");
        }
        else if (is_command(token[0], "Q", "QUIT")) {
            if (confirm_quit(message)) {
                level_over = true;
            }
        }
        else {
            strcpy(message, "\033[91m Unknown command. Type HELP for the list.\033[0m");
        }
        if (accepted_move) {
            remaining_moves--;
            score = run_cascade(tile_type, tile_rot, powered,
                queue_r, queue_c, source_r, source_c, score);
            if (score >= LEVEL_TARGET[level_idx]) {
                int bonus = remaining_moves * BONUS_PER_MOVE;
                score += bonus;
                won_level = true;
                level_over = true;
                cout << "*** LEVEL COMPLETE! ***" << endl;
                cout << "Score " << score - bonus << " + bonus " << bonus
                    << " = " << score << endl;
                insert_high_score(high_name, high_score, high_level, high_count,
                    name, score, level_number);
                save_high_scores(high_name, high_score, high_level, high_count);
            }
            else if (remaining_moves == 0) {
                level_over = true;
                cout << "\033[91m*** OUT OF MOVES ***\033[0m" << endl;
            }
        }
    }
    if (!won_level && level_over) {
        cout << "Level not completed. Score not saved." << endl;
    }
}

void run_level_menu(const char name[],
    int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int& source_r, int& source_c,
    char high_name[][NAME_SIZE], int high_score[], int high_level[],
    int& high_count)
{
    bool go_back = false;
    while (!go_back) {
        print_level_menu();
        char line[LINE_SIZE];
        read_choice(line, 0, LEVELS);
        if (line[0] == '0') {
            go_back = true;
        }
        else {
            int level_idx = line[0] - '1';
            play_level(name, level_idx, tile_type, tile_rot, powered,
                queue_r, queue_c, source_r, source_c,
                high_name, high_score, high_level, high_count);
        }
    }
}

void main_menu(const char name[],
    int tile_type[][COLS], int tile_rot[][COLS], bool powered[][COLS],
    int queue_r[], int queue_c[], int& source_r, int& source_c,
    char high_name[][NAME_SIZE], int high_score[], int high_level[],
    int& high_count)
{
    bool exit_program = false;
    while (!exit_program) {
        print_main_menu();
        char line[LINE_SIZE];
        read_choice(line, 0, 3);
        if (line[0] == '0') {
            exit_program = true;
        }
        else if (line[0] == '1') {
            run_level_menu(name, tile_type, tile_rot, powered, queue_r, queue_c,
                source_r, source_c,
                high_name, high_score, high_level, high_count);
        }
        else if (line[0] == '2') {
            print_rules();
        }
        else if (line[0] == '3') {
            print_high_scores(high_name, high_score, high_level, high_count);
        }
    }
}
