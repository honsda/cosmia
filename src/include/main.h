#include <stdio.h>
#include <ncurses.h>
#include <locale.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

//definitions

#define MOVE_DELAY 100 // delay in milliseconds
#define MENUITEMS 5  // number of nav items in menu
#define INVENTORY_SIZE 10 // total inventory size
#define MARGIN 2 //margin window
#define UPGRADESV 6 //upgrades amt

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
    int weight; //stock rarity
    int value;
    int rarity; //mining rarity
} Ore;

typedef struct  
{
    char name[20];
    char desc[50];
    int rscNeed[7]; //resources needed
    int amount;
    int need;
} Upgrade;

typedef struct {
    Components items[10];
    int count;
} Inventory;

typedef struct {
    int cash;
    int multiplier[4]; //resource output mltp. | 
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
} Player; //game

// ===========================================global variable============================================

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
    .multiplier = {
        1, //ore quantity mult
        1, //
        1  //
    }
};

Inventory inventory = { .count = 0 };

Ore ores[7] = {
    {"Iron", 18, 8, 4},
    {"Nickel", 12, 12, 2},
    {"Cobalt", 15, 20, 3},
    {"Carbon", 8, 25, 2},
    {"Gold", 8, 40, 2},
    {"Platinum", 4, 100, 1},
    {"Cosmium", 3, 400, 1}
};

//name, desc, ore needs, amount(level), component needed (index)
Upgrade upgrades[6] = {
    {"Advanced Chip", "Reduces energy consumption, increases maintenance", {2,0,0,2,1,0,0}, 0, 0},
    {"Battery Cells", "Increases the energy capacity", {0,1,2,1,0,0,0}, 0, -1},
    {"Silicate Miners", "Increases income by 30 and uses energy", {10,6,6,4,4,0,0}, 0, 1},
    {"Supply Depots", "Extends the amount of debt the colony can sustain", {6,4,4,10,2,0,0}, 0, 2},
    {"Space Settlement", "Increases the population of the colony", {6,4,4,4,0,0,0}, 0, 2},
    {"Orefinder Algorithm", "Increases the chance to find rarer ores", {10,5,5,6,4,1,0}, 0, 0}
};

int stock[7] = {
    5,
    3,
    3,
    4,
    2,
    0,
    1
};

int quota[7] = {
    10,
    2,
    4,
    2,
    1,
    0,
    0
};

const char reasons[][60] = {
    "The colony didn't meet quota and deemed ineffective",
    "The colony ran out of supplies"
};

Inventory colonyUp = {
    {    
        {"Base Processor Chip", "A reliable computing chip.", 300, 0},
        {"Drill Head", "A drill head. Literally.", 500, 1},
        {"Construct Materials", "Quite self-explanatory.", 200, 2}
    },
    3
};

const char colonyUpAbr[][10] = {
    "BPChip",
    "DrllHead",
    "ConMats",
};

const char menu[][20] = {
    "COLONY",
    "SHOP",
    "TRADE",
    "MINE",
    ">> END DAY"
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

void menuHandler();
void gameOver();

void init();
