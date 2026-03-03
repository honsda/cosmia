#include "include/main.h"

// Initialize color pairs
void init() {
    start_color();
    init_color(10, 80, 70, 100);
    init_color(11, 700, 900, 650);
    init_pair(1, COLOR_BLUE, COLOR_BLACK);
    init_pair(2, COLOR_YELLOW, COLOR_BLACK);
    init_pair(3, COLOR_RED, COLOR_BLACK);
    init_pair(4, COLOR_GREEN, COLOR_BLACK);
    init_pair(5, COLOR_CYAN, COLOR_BLACK);
    init_pair(6, 11, 10);
    init_pair(7, COLOR_YELLOW, 10);
}

void drawArt(int x, int y) {
    for (int i = 0; i < 16; i++)
    {
        attron(COLOR_PAIR(6));
        mvprintw((y/2)+i-8, x/3-i, "%s", spaceArt[i]);
        attroff(COLOR_PAIR(6));
    }
};

//manual drilling
void dig() {
    for (int i = 0; i < 7; i++)
    {   
        int amt = ((rand() % (ores[i].rarity * player.multiplier[0]))) * (player.population/20);
        player.resources[i] += amt;
        mvprintw(7+i, 35, "%d", amt);
    };
}

//MINE DISP.
void mineOre() {
    int ch;
    int x, y;

    while (1) {
        clear();

        getmaxyx(stdscr, y, x);

        attron(A_REVERSE);
        mvprintw(2, 4, "ENERGY %d/%d", player.fuel, player.maxfuel);
        attroff(A_REVERSE);
        mvprintw(5, 25, "ORES");
        mvprintw(5, 40, "QUOTA");
        mvprintw(5, 5, "MINES");
        attron(COLOR_PAIR(1));
        mvprintw(7, 5, "Manual Drilling");
        attroff(COLOR_PAIR(1));
        
        for (int i = 0; i < 7; i++) mvprintw(7+i,25,"%s",ores[i].name), mvprintw(7+i, 35, "%d", player.resources[i]), 
        attron(COLOR_PAIR(1)),
        mvprintw(7+i, 40, "%d", quota[i]),
        attroff(COLOR_PAIR(1))
        ;
        

        attron(COLOR_PAIR(2)); mvprintw(y-1, 5, "Press 'm' to mine, 'e' to exit."); attroff(COLOR_PAIR(2));  
        

        ch = getch();
        switch (ch) {
            case 'm':
                if (player.fuel < player.fuelcon) /*nuh uh*/;
                else 
                {
                    player.fuel -= player.fuelcon;
                    dig();
                }
                break;
            case 'e': // Exit inventory
                return;
        }

        refresh();
    };
}

//main game disp.
void displayMain(Inventory *inventory, int select) {
    int y, x;
    getmaxyx(stdscr, y, x);
    int hotbar_y = y - 1;

    attron(A_ITALIC);
    attron(COLOR_PAIR(7));
    mvprintw(MARGIN, x-MARGIN-9, "  DAY %d  ", player.day);
    attroff(COLOR_PAIR(7));
    attroff(A_ITALIC);

    attron(COLOR_PAIR(4)); mvprintw(MARGIN, MARGIN, "%d$", player.cash); attroff(COLOR_PAIR(4));
    attron(A_REVERSE); mvprintw(MARGIN+1, MARGIN, "ENERGY %d/%d", player.fuel, player.maxfuel); attroff(A_REVERSE);
    attron(A_REVERSE); mvprintw(MARGIN+2, MARGIN, "POP %d", player.population); attroff(A_REVERSE);

    drawArt(x, y);

    for (int i = 0; i < MENUITEMS; i++) {
        if (i == select) {
            attron(A_REVERSE);
            attron(COLOR_PAIR(5));
            mvprintw(MARGIN + i*2 + 7, MARGIN, ">%s", menu[i]);
            attroff(A_REVERSE);
            attroff(COLOR_PAIR(5));
        } else {
            mvprintw(MARGIN + i*2 + 7, MARGIN, "%s", menu[i]);
        }
    }

    attron(A_ITALIC);
    mvprintw(MARGIN+y/9-2, (x/4), "\"%s\"", quotes[randomQuote]);
    attroff(A_ITALIC);

    attron(COLOR_PAIR(2));
    mvprintw(hotbar_y, 0, "Use arrow keys to navigate the menu. Press 'e' to select.");
    attroff(COLOR_PAIR(2));
    refresh();
}

//check if resource suffice needs
bool checkRsc(int select) {

    int cr = 0;

    for (int i = 0; i < 7; i++) if (player.resources[i] >= upgrades[select].rscNeed[i]*(player.upgrades[select]+1)) cr++;
    if (cr==7) return true;
    else return false;
};

// actually displays the colony stats
void displayColony() {
    int selected = 0;
    int ch;
    bool messageVisible = false;
    char message[100];

    int y, x;

    while (1) {
        clear();

        getmaxyx(stdscr, y, x);

        attron(A_REVERSE);mvprintw(2, 3, "COLONY");attroff(A_REVERSE);
        mvprintw(4, 5, "UPGRADES");
        mvprintw(4, 57, "ORES");
        mvprintw(15, 57, "INVENTORY");

        for (int i = 0; i < UPGRADESV; i++) {
            if (i == selected) {
                attron(A_REVERSE);
                attron(COLOR_PAIR(2));
                mvprintw(6+i, 5, "%s", upgrades[i].name); mvprintw(6+i, 25, "%d", player.upgrades[i]);
                attroff(COLOR_PAIR(2));
                attroff(A_REVERSE);
            } else {
                mvprintw(6+i, 5, "%s", upgrades[i].name); mvprintw(6+i, 25, "%d", player.upgrades[i]);
            }
        }

        for (int i = 0; i < 3; i++) {
            mvprintw(17 + i, 57, "%s", colonyUpAbr[i]);
            mvprintw(17 + i, 66, "%d", player.components[i]);
            if (upgrades[selected].need != -1) attron(COLOR_PAIR(3)), mvprintw(17 + upgrades[selected].need, 69, "-1"), attroff(COLOR_PAIR(3));
        }

        for (int i = 0; i < 7; i++)
        {
            mvprintw(6+i, 57, "%s", ores[i].name); mvprintw(6+i, 66, "%d", player.resources[i]);
            attron(COLOR_PAIR(3));
            mvprintw(6+i, 69, "%d", (upgrades[selected].rscNeed[i]*-1*(player.upgrades[selected]+1)));
            attroff(COLOR_PAIR(3));
        }

        attron(COLOR_PAIR(4));
        mvprintw(y-2, 5, "%s", upgrades[selected].desc);
        attroff(COLOR_PAIR(4));
        attron(COLOR_PAIR(2)); mvprintw(y-1, 5, "Use arrow keys to navigate, 'b' to upgrade, 'e' to exit."); attroff(COLOR_PAIR(2));  

        if (messageVisible) {
            mvprintw(y-3, 5, "%s", message);
        }

        ch = getch();
        switch (ch) {
            case KEY_UP:
                if (selected > 0) selected--;
                break;
            case KEY_DOWN:
                if (selected < UPGRADESV - 1) selected++;
                break;
            case 'b':
                if (!checkRsc(selected) && !player.components[selected]) snprintf(message, sizeof(message), "You don't meet the requirements!");
                else {
                    for (int i = 0; i < 7; i++) player.resources[i]-=(upgrades[selected].rscNeed[i]*(player.upgrades[selected]+1));
                    if (upgrades[selected].need >= 0) player.components[upgrades[selected].need]--;
                    player.upgrades[selected]++;
                    snprintf(message, sizeof(message), "Upgraded!");
                }
                messageVisible = true;
                break;
            case 'e':
                return;
            default:
                messageVisible = false;
                break;
        }
        refresh();
    }
}

//shop disp.
void displayShop(Inventory *shop) {
    int selected = 0;
    int ch;
    bool messageVisible = false;
    char message[100];

    while (1) {
        clear();
        attron(COLOR_PAIR(4));
        mvprintw(2, 4, "%d$", player.cash);
        attroff(COLOR_PAIR(4));
        mvprintw(5, 5, "Shop:");
        for (int i = 0; i < shop->count; i++) {
            if (i == selected) {
                attron(A_REVERSE); 
                attron(COLOR_PAIR(2));
                mvprintw(6 + i, 5, "%d: %s", i + 1, shop->items[i].name);
                attroff(A_REVERSE);
                attroff(COLOR_PAIR(2));
            } else {
                mvprintw(6 + i, 5, "%d: %s", i + 1, shop->items[i].name);
            }
        }

        attron(COLOR_PAIR(4));
        mvprintw(7 + shop->count, 5, "Description: %s Price: %d$", shop->items[selected].description, shop->items[selected].price);
        attroff(COLOR_PAIR(4));
        attron(COLOR_PAIR(2)); mvprintw(8 + shop->count, 5, "Use arrow keys to navigate, press 'b' to buy, 'e' to exit."); attroff(COLOR_PAIR(2));

        if (messageVisible) {
            mvprintw(10 + shop->count, 5, "%s", message);
        }

        ch = getch();
        switch (ch) {
            case KEY_UP:
                if (selected > 0) selected--;
                break;
            case KEY_DOWN:
                if (selected < shop->count - 1) selected++;
                break;
            case 'b':
                if (player.cash < shop->items[selected].price) snprintf(message, sizeof(message), "You need %d$ more to buy this!", (shop->items[selected].price - player.cash));
                else {
                    player.cash -= shop->items[selected].price;
                    player.components[selected]++;
                    snprintf(message, sizeof(message), "Bought %s!", shop->items[selected].name);
                }
                messageVisible = true;
                break;
            case 'e':
                return;
            default:
                messageVisible = false;
                break;
        }

        refresh();
    }
}

//baseval
void sellValue() {
    //BASE VALUE * MULTIPLIER (determined by rand value per day)
    int totalWeight;
    int lowBound = totalWeight*3/5;
    for (int i=0;i<7;i++) totalWeight+=stock[i]*ores[i].weight;
    sellStockV = (0.25*(rand()%(totalWeight-lowBound+1)+lowBound)/10000);
};

//refresh stock every 4 days
void refreshStock() {
    if (player.day % 4 == 0)
    for (int i = 0; i < 7; i++) stock[i] = (rand() % ores[i].weight);
};

//trade/market disp.
void displayTrade() {
    int selected = 0;
    int amount = 1;
    int ch;

    bool messageVisible = false;
    char message[100];

    while (1) {
        clear();
        attron(COLOR_PAIR(4));
        mvprintw(2, 4, "%d$", player.cash);
        attroff(COLOR_PAIR(4));
        mvprintw(5, 5, "ORE");
        mvprintw(5, 15, "BUY");
        mvprintw(5, 20, "SELL");
        mvprintw(5, 26, "STOCK");
        mvprintw(5, 33, "INVENTORY");
        mvprintw(5, 50, "%lf", sellStockV);
        for (int i = 0; i < 7; i++) {

            int sellv = ores[i].value*sellStockV; //BASE VALUE * MULTIPLIER (determined by rand value per day)
            int buyv = ores[i].value*1.5 - (ores[i].value*sellStockV)*0.75 + (ores[i].weight/3);

            if (i == selected) {
                attron(A_REVERSE); // Highlight selected item
                attron(COLOR_PAIR(2));
                mvprintw(7 + i, 5, "%s", ores[i].name); mvprintw(7 + i, 15, "%d", buyv); mvprintw(7 + i, 20, "%d", sellv); mvprintw(7+i, 26, "%d", stock[i]); mvprintw(7+i,33,"%d", player.resources[i]);
                attroff(A_REVERSE);
                attroff(COLOR_PAIR(2));
            } else {
                mvprintw(7 + i, 5, "%s", ores[i].name); mvprintw(7 + i, 15, "%d", buyv); mvprintw(7 + i, 20, "%d", sellv); mvprintw(7+i, 26, "%d", stock[i]); mvprintw(7+i,33,"%d", player.resources[i]);
            }
        }

        attron(COLOR_PAIR(4));
        mvprintw(14, 5, "Amount: %d", amount);
        attroff(COLOR_PAIR(4));
        mvprintw(15, 5, "Use arrow keys to navigate, increase/decrease the amount.");
        attron(COLOR_PAIR(2)); mvprintw(16, 5, "Press 'b' to buy, 's' to sell, 'e' to exit."); attroff(COLOR_PAIR(2));

        if (messageVisible) {
            mvprintw(17, 5, "%s", message);
        }

        ch = getch();
        switch (ch) {
            case KEY_UP:
                if (selected > 0) selected--;
                break;
            case KEY_DOWN:
                if (selected < 7 - 1) selected++;
                break;
            case KEY_LEFT:
                if (amount-1 > 0) amount--;
                break;
            case KEY_RIGHT:
                if (amount+1 <= 10) amount++;
                break;
            case 'b':
                if (player.cash < ores[selected].value*amount) snprintf(message, sizeof(message), "You need %d$ more to buy this!", ores[selected].value*amount+player.cash);
                else if (stock[selected] < amount) snprintf(message, sizeof(message), "You can't buy more than what the market has!");
                else {
                    player.cash -= ores[selected].value*amount;
                    player.resources[selected] += amount;
                    stock[selected] -= amount;
                    snprintf(message, sizeof(message), "Bought %d %s!", amount, ores[selected].name);
                }
                messageVisible = true;
                break;
            case 's':
                if (player.resources[selected] < amount) snprintf(message, sizeof(message), "You can't sell more than what you have!");
                else {
                    player.cash += ores[selected].value*sellStockV*amount;
                    player.resources[selected] -= amount;
                    stock[selected] += amount;
                    snprintf(message, sizeof(message), "Sold %d %s!", amount, ores[selected].name);
                };
                messageVisible = true;
                break;
            case 'e':
                return;
            default:
                messageVisible = false;
                break;
        }

        refresh();
    }
}

bool checkQuota() {
    int cr = 0;
    for (int i = 0; i < 7; i++) if (player.resources[i] >= quota[i]) cr++;
    if (cr==7) return true;
    else return false;
};

//quota satisfaction every week
void meetQuota() {
    if (player.day % 8 == 0)
    if (checkQuota()) {
        for (int i = 0; i < 7; i++)
        {
            player.resources[i] -= quota[i];
            quota[i] = (rand() % ((ores[i].rarity)*(player.day/4))); //quota mult
        }
    }
    else {
        player.reason=0;
        gameOver(0);
    }
};

//check if in debt
void checkDebt() {
    if (player.cash <= -1*player.population*5*player.multiplier[2]) {
        gameOver(1);
    };
};

//game over menu
void gameOver(int reason) {
    int ch;
    int x, y;

    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        for (int i = 0; i < 5; i++) {
            attron(COLOR_PAIR(3));
            mvprintw((y/3)+i-2, (x/2)-36, gameOverTitle[i]);
            attroff(COLOR_PAIR(3));
        }
        attron(COLOR_PAIR(2));
        mvprintw(y/3+5, (x/3), "DAY %d", player.day);
        attroff(COLOR_PAIR(2));
        mvprintw(y/3+7, (x/3), "SCORE");
        attron(COLOR_PAIR(1)); mvprintw(y/3+7, (x/2), "%d", player.score); attroff(COLOR_PAIR(1));

        attron(COLOR_PAIR(2));
        mvprintw(y/3+9, (x/3), "%s", reasons[reason]);
        attroff(COLOR_PAIR(2));

        mvprintw(y/3+12, (x/2)-11, "Press 's' to Restart");
        mvprintw(y/3+13, (x/2)-11, "Press 'q' to Quit");
        refresh();

        ch = getch();
        if (ch == 's') {
            endwin();
            char* args[] = { "./play", NULL };
            execvp(args[0], args);
            perror("execvp");
            exit(EXIT_FAILURE);
            break;
        }
    }
}

//end day disp.
void endDay() {
    int ch;
    int x, y;

    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        for (int i = 0; i < 6; i++) {
            attron(COLOR_PAIR(1));
            mvprintw((y/3)+i-2, (x/2)-36, dayTitle[i]);
            attroff(COLOR_PAIR(1));
        }
        attron(COLOR_PAIR(2));
        mvprintw(y/3+5, (x/3), "DAY %d", player.day);
        attroff(COLOR_PAIR(2));
        if (player.income>player.expenses) {
            mvprintw(y/3+7, (x/3), "CASH"); mvprintw(y/3+8, (x/3), "INCOME"); mvprintw(y/3+9, (x/3), "NET");
            attron(COLOR_PAIR(2)); mvprintw(y/3+7, (x/2), "%d$", player.cash); attroff(COLOR_PAIR(2));
            attron(COLOR_PAIR(4)); mvprintw(y/3+8, (x/2), "+%d$", player.income-player.expenses); attroff(COLOR_PAIR(4));
            attron(COLOR_PAIR(4)); mvprintw(y/3+9, (x/2), "%d$", player.cash+player.income-player.expenses); attroff(COLOR_PAIR(4));
        }
        else {
            mvprintw(y/3+7, (x/3), "CASH"); mvprintw(y/3+8, (x/3), "INCOME"); mvprintw(y/3+9, (x/3), "NET");
            attron(COLOR_PAIR(2)); mvprintw(y/3+7, (x/2), "%d$", player.cash); attroff(COLOR_PAIR(2));
            attron(COLOR_PAIR(3)); mvprintw(y/3+8, (x/2), "%d$", player.income-player.expenses); attroff(COLOR_PAIR(3));
            attron(COLOR_PAIR(2)); mvprintw(y/3+9, (x/2), "%d$", player.cash+player.income-player.expenses); attroff(COLOR_PAIR(2));
        };
        mvprintw(y/3+12, (x/2)-11, "Press 's' to Continue");
        mvprintw(y/3+13, (x/2)-11, "Press 'q' to Quit");
        refresh();

        ch = getch();
        if (ch == 's') {
            player.day++;
            player.cash += (player.income-player.expenses);
            player.fuel = player.maxfuel;
            randomQuote = rand() % QAMT;
            refreshStock();
            meetQuota();
            sellValue();
            checkDebt();
            break;
        }
    }
}

//display menu
void displayStartMenu() {
    int ch;
    int y, x;

    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        for (int i = 0; i < 9; i++) {
            attron(COLOR_PAIR(1));
            mvprintw((y/3)+i, (x/3)-5, title[i]);
            attroff(COLOR_PAIR(1));
        }
        mvprintw(y/3+10, x/3, "Press 's' to Start");
        mvprintw(y/3+11, x/3, "Press 'q' to Quit");
        refresh();

        ch = getch();
        if (ch == 'q') {
            endwin();
            break;
        } else if (ch == 's') {
            break;
        }
    }
}

void menuHandler(int select) {
    switch (select)
    {
    case 0:
        displayColony();
        break;
    case 1:
        displayShop(&colonyUp);
        break;
    case 2:
        displayTrade();
        break;
    case 3:
        mineOre();
        break;
    case 4:
        endDay();
        break;
    }
};

//reloader for mult
void reloadMultiplier() {

    player.population = 20 + //base value
                        (10*player.upgrades[4]) //space settlement
                        ;

    player.income =     player.population +
                        (30*player.upgrades[2]) //silicate miner +30
                        ;

    player.expenses =   player.population/2 + //base value
                        (10*player.upgrades[0]) + //drill upgrade maintenance -10
                        (5*player.upgrades[1]) //battery upgrade maintenance -5
                        ;
                        
    player.score =      (player.day*100) +
                        player.cash +
                        (player.population*2)
                        ; //score mults

    player.maxfuel =    50 + //base value
                        (25*player.upgrades[1]) +
                        (-1*25*player.upgrades[2])
                        ;
    
    player.multiplier[0] = 1 + (1*player.upgrades[5]);
    player.multiplier[2] = 1 + (1*player.upgrades[3]);

};

// Main function
int main() {

    initscr();
    noecho();
    cbreak();
    keypad(stdscr, TRUE);
    curs_set(0);
    init();
    
    displayStartMenu(); 
    int ch;

    int select = 0; // select on menu
    while (1) {

        clear();

        reloadMultiplier();
        displayMain(&inventory, select); //hotbar

        ch = getch();
        switch (ch) {
            case 'q': //quit
                endwin();
                return 0;
            case KEY_UP: //navigate to up
                if (select > 0) select--;
                break;
            case KEY_DOWN: //navigate to down
                if (select < MENUITEMS - 1) select++;
                break;
            case 'e':
                menuHandler(select);
                break;  
        }

        refresh();

        //delay
        napms(MOVE_DELAY);
    }

    endwin();
    return 0;
}