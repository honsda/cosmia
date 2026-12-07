#include <stdio.h>
#include <ncurses.h>
#include <stdbool.h>
#include <locale.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

//definitions
#define MOVE_DELAY 100
#define MENUITEMS 6
#define INVENTORY_SIZE 10
#define MARGIN 2
#define UPGRADESV 9
#define WIN_DAY 100
#define HIGH_SCORE_FILE "cosmia_hs.dat"
#define MAX_EVENTS 12

//structs

typedef struct {
    char name[20];
    char description[50];
    int price;
    int tag;
    int amount;
} Components;

typedef struct {
    char name[20];
    int weight;
    int value;
    int rarity;
} Ore;

typedef struct {
    char name[20];
    char desc[50];
    int rscNeed[7];
    int amount;
    int need;
} Upgrade;

typedef struct {
    Components items[10];
    int count;
} Inventory;

typedef struct {
    char name[40];
    char desc[80];
    int  cash_delta;
    int  resource_delta[7];
    int  fuel_delta;
    int  price_mult_ore;
    float price_mult_val;
    int  duration;
    bool is_positive;
} RandomEvent;

typedef struct {
    int event_id;
    int days_remaining;
} ActiveEvent;

typedef struct {
    char name[30];
    char desc[60];
    int trigger_day;
    int trigger_cash;
    int trigger_pop;
    int cash_bonus;
    int bit;
} Milestone;

typedef struct {
    int cash;
    int multiplier[4];
    int resources[7];
    int components[5];
    int upgrades[UPGRADESV];
    int fuel;
    int fuelcon;
    int maxfuel;
    int income;
    int expenses;
    int population;
    int day;
    int score;
    int reason;
    int highscore;
    int total_mined;
    int events_survived;
    int milestones;
} Player;

// ===========================global variables===========================

int g_win_size[2] = { 0,0 };
int g_select_menu = 0;
int g_scene = 1;
bool play_again = true;

const char title[][300] = {
"                                            $$\\           ",
"                                            \\__|          ",
" $$$$$$$\\  $$$$$$\\   $$$$$$$\\ $$$$$$\\$$$$\\  $$\\  $$$$$$\\  ",
"$$  _____|$$  __$$\\ $$  _____|$$  _$$  _$$\\ $$ | \\____$$\\ ",
"$$ /      $$ /  $$ |\\$$$$$$\\  $$ / $$ / $$ |$$ | $$$$$$$ |",
"$$ |      $$ |  $$ | \\____$$\\ $$ | $$ | $$ |$$ |$$  __$$ |",
"\\$$$$$$$\\ \\$$$$$$  |$$$$$$$  |$$ | $$ | $$ |$$ |\\$$$$$$$ |",
" \\_______| \\______/ \\_______/ \\__| \\__| \\__|\\__| \\_______|",
"Space Mining Colony"
};

const char dayTitle[][300] = {
"  __          __                                  __           __   __ ",
" / /     ____/ /____ _ __  __   ___   ____   ____/ /___   ____/ /   \\ \\ ",
"/ /     / __  // __ `// / / /  / _ \\ / __ \\ / __  // _ \\ / __  /     \\ \\",
"\\ \\    / /_/ // /_/ // /_/ /  /  __// / / // /_/ //  __// /_/ /      / /",
" \\_\\   \\__,_/ \\__,_/ \\__, /   \\___//_/ /_/ \\__,_/ \\___/ \\__,_/      /_/ ",
"                    /____/                                              "
};

const char gameOverTitle[][300] = {
"  __      ______ ___     __  ___ ______   ____  _    __ ______ ____     __  ",
" / /     / ____//   |   /  |/  // ____/  / __ \\| |  / // ____// __ \\    \\ \\ ",
"/ /     / / __ / /| |  / /|_/ // __/    / / / /| | / // __/  / /_/ /     \\ \\",
"\\ \\    / /_/ // ___ | / /  / // /___   / /_/ / | |/ // /___ / _, _/      / /",
" \\_\\   \\____//_/  |_|/_/  /_//_____/   \\____/  |___//_____//_/ |_|      /_/ "
};

const char winTitle[][300] = {
" __  __  ____  __  __   _       __ ____  _  __  ",
" \\ \\/ / / __ \\/ / / /  | |     / /  _/ / |/ /  ",
"  \\  / / /_/ / /_/ /   | | /| / // /  /    /   ",
"  / / / ____/ __  /    | |/ |/ // /  / /|  /   ",
" /_/ /_/   /_/ /_/     |__/|__/___/ /_/ |_/    "
};

const char spaceArt[][300] = {
" .              +   .                .   . .     .  .   ",
"                   .                    .       .     * ",
"  .       *                        . . . .  .   .  + .  ",
"                                      .   .  +  . . .   ",
".                               .  .   .    .    . .    ",
"                              .     .     . +.    +  .  ",
"                                .       .   . .         ",
"        . .                  .    * . . .  .  +   .     ",
"           +      .           .   .      +              ",
"                            .       . +  .+. .          ",
"  .                      .     . + .  . .     .      .  ",
"           .      .    .     . .   . . .        ! /     ",
"      *             .    . .  +    .  .       - O -     ",
"          .     .    .  +   . .  *  .       . / |       ",
"               . + .  .  .  .. +  .                     ",
".      .  .  .  *   .  *  . +..  .            *         ",
" .      .   . .   .   .   . .  +   .    .            +  "
};

Player player = {
    .cash = 100,
    .day = 1,
    .income = 0,
    .maxfuel = 50,
    .fuel = 50,
    .population = 20,
    .fuelcon = 25,
    .multiplier = { 1, 1, 1, 1 },
    .highscore = 0,
    .total_mined = 0,
    .events_survived = 0,
    .milestones = 0
};

Inventory inventory = { .count = 0 };

Ore ores[7] = {
    {"Iron",     18, 8,   4},
    {"Nickel",   12, 12,  2},
    {"Cobalt",   15, 20,  3},
    {"Carbon",    8, 25,  2},
    {"Gold",      8, 40,  2},
    {"Platinum",  4, 100, 1},
    {"Cosmium",   3, 400, 1}
};

Upgrade upgrades[UPGRADESV] = {
    {"Advanced Chip",    "Reduces energy consumption, increases maintenance", {2,0,0,2,1,0,0}, 0,  0},
    {"Battery Cells",    "Increases the energy capacity",                     {0,1,2,1,0,0,0}, 0, -1},
    {"Silicate Miners",  "Increases income by 30 and uses energy",            {10,6,6,4,4,0,0}, 0, 1},
    {"Supply Depots",    "Extends the amount of debt the colony can sustain", {6,4,4,10,2,0,0}, 0, 2},
    {"Space Settlement", "Increases the population of the colony",            {6,4,4,4,0,0,0},  0, 2},
    {"Orefinder Algo",   "Increases the chance to find rarer ores",           {10,5,5,6,4,1,0}, 0, 0},
    {"Atmo Processors",  "Converts gases into income (+20$/day)",             {8,4,4,12,0,0,0}, 0, 2},
    {"Warp Drive Mk1",   "Reduces fuel use by 5 per trip",                    {0,3,6,0,4,1,0},  0, 1},
    {"Orbital Refinery", "All ore sell prices +15% permanently",              {12,8,8,8,6,2,1}, 0, 1}
};

int stock[7] = { 5, 3, 3, 4, 2, 0, 1 };

int quota[7] = { 10, 2, 4, 2, 1, 0, 0 };

const char reasons[][60] = {
    "The colony didn't meet quota and deemed ineffective",
    "The colony ran out of supplies"
};

Inventory colonyUp = {
    {
        {"Base Processor Chip", "A reliable computing chip.", 300, 0},
        {"Drill Head",          "A drill head. Literally.",   500, 1},
        {"Construct Materials", "Quite self-explanatory.",    200, 2}
    },
    3
};

const char colonyUpAbr[][10] = { "BPChip", "DrllHead", "ConMats" };

const char menu[][20] = {
    "COLONY",
    "SHOP",
    "TRADE",
    "MINE",
    ">> END DAY",
    "HELP"
};

const int QAMT = 8;
const char quotes[][60] = {
    "The space is sure vast...",
    "I wonder if we are really the only sentient creatures",
    "What if... there's life out there..",
    "Sure is a great day to be alive",
    "Man, I hope I can go home to Earth",
    "The universe never quit to amaze me",
    "That one supernova looks mesmerizing...",
    "That supernova looks horrifying, imagine if it reaches us",
    "A comet passes by..."
};

int randomQuote = 0;
double sellStockV = 0.5;

ActiveEvent active_event = { .event_id = -1, .days_remaining = 0 };

RandomEvent events[MAX_EVENTS] = {
    {"Solar Flare Bonus",  "Radiation surge charges fuel cells!",           0,  {0,0,0,0,0,0,0},  30,  -1, 1.0f, 1, true},
    {"Trade Convoy",       "A convoy drops off extra resources.",            0,  {8,4,4,6,2,0,0},   0,  -1, 1.0f, 1, true},
    {"Cosmium Rush",       "Cosmium prices triple this week!",               0,  {0,0,0,0,0,0,0},   0,   6, 3.0f, 3, true},
    {"Corporate Grant",    "A megacorp awards your colony a grant.",       500,  {0,0,0,0,0,0,0},   0,  -1, 1.0f, 1, true},
    {"Automated Survey",   "Probes find small ore deposits nearby.",         0,  {5,3,2,3,1,0,0},   0,  -1, 1.0f, 1, true},
    {"Gravity Anomaly",    "Odd gravity concentrates Carbon and Gold.",       0,  {0,0,0,8,0,3,0},   0,  -1, 1.0f, 1, true},
    {"Drill Breakdown",    "Main drill malfunctions. Repairs needed.",     -150, {0,0,0,0,0,0,0}, -25,  -1, 1.0f, 1, false},
    {"Supply Embargo",     "Trade routes blocked. Sell prices drop.",         0,  {0,0,0,0,0,0,0},   0,  -1, 0.6f, 3, false},
    {"Micrometeorite",     "A micrometeorite punctures the habitat.",      -300, {0,0,0,0,0,0,0},   0,  -1, 1.0f, 1, false},
    {"Population Unrest",  "Workers strike. Morale hits income.",          -100, {0,0,0,0,0,0,0},   0,  -1, 1.0f, 1, false},
    {"Fuel Leak",          "A fuel line ruptures. Energy lost.",              0,  {0,0,0,0,0,0,0}, -20,  -1, 1.0f, 1, false},
    {"Iron Shortage",      "Galactic iron shortage drives prices up!",        0,  {0,0,0,0,0,0,0},   0,   0, 3.0f, 2, true}
};

Milestone milestones[8] = {
    {"First Week",    "Survive your first 7 days.",         7,   0,   0,  500,  (1<<0)},
    {"Cash Flush",    "Accumulate 5000$ cash.",             0,5000,   0,  750,  (1<<1)},
    {"Boom Town",     "Grow colony to 50 population.",      0,   0,  50, 1000,  (1<<2)},
    {"Veteran",       "Survive 30 days.",                  30,   0,   0, 2000,  (1<<3)},
    {"Hardened",      "Survive 50 days.",                  50,   0,   0, 3500,  (1<<4)},
    {"Capitalist",    "Accumulate 15000$ cash.",            0,15000,  0, 2500,  (1<<5)},
    {"Well Supplied", "Max out all upgrades to level 1.",   0,   0,   0, 5000,  (1<<6)},
    {"Century",       "Reach day 100 — the WIN condition!",100,  0,   0,    0,  (1<<7)}
};

int last_dig_results[7] = {0};
double price_history[5] = {0.5, 0.5, 0.5, 0.5, 0.5};
int price_history_idx = 0;

void menuHandler();
void gameOver();
void winGame();
void init();
