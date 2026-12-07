#include "include/main.h"

// ====================== FORWARD DECLARATIONS ======================
void reloadMultiplier();
void gameOver();
void winGame();

// ====================== GAME STATE FLAGS ======================
// set by gameOver()/winGame() to break out of the game loop cleanly
bool game_running = false;

// ====================== VISUAL HELPERS ======================

void drawBox(int y, int x, int h, int w, int cp) {
    if (cp) attron(COLOR_PAIR(cp));
    mvaddch(y,     x,       ACS_ULCORNER);
    mvaddch(y,     x+w-1,   ACS_URCORNER);
    mvaddch(y+h-1, x,       ACS_LLCORNER);
    mvaddch(y+h-1, x+w-1,   ACS_LRCORNER);
    for (int i = 1; i < w-1; i++) {
        mvaddch(y,     x+i, ACS_HLINE);
        mvaddch(y+h-1, x+i, ACS_HLINE);
    }
    for (int i = 1; i < h-1; i++) {
        mvaddch(y+i, x,     ACS_VLINE);
        mvaddch(y+i, x+w-1, ACS_VLINE);
    }
    if (cp) attroff(COLOR_PAIR(cp));
}

void drawProgressBar(int y, int x, int w, int cur, int mx, int cp) {
    int filled = (mx > 0) ? (cur * (w-2)) / mx : 0;
    if (filled > w-2) filled = w-2;
    mvaddch(y, x, '[');
    if (cp) attron(COLOR_PAIR(cp));
    for (int i = 0; i < w-2; i++) mvaddch(y, x+1+i, i < filled ? '#' : '.');
    if (cp) attroff(COLOR_PAIR(cp));
    mvaddch(y, x+w-1, ']');
}

// ====================== INIT ======================

void init() {
    start_color();
    if (can_change_color()) {
        init_color(10, 80,  70,  100);
        init_color(11, 700, 900, 650);
    }
    init_pair(1,  COLOR_BLUE,   COLOR_BLACK);
    init_pair(2,  COLOR_YELLOW, COLOR_BLACK);
    init_pair(3,  COLOR_RED,    COLOR_BLACK);
    init_pair(4,  COLOR_GREEN,  COLOR_BLACK);
    init_pair(5,  COLOR_CYAN,   COLOR_BLACK);
    init_pair(6,  COLOR_WHITE,  COLOR_BLUE);
    init_pair(7,  COLOR_YELLOW, COLOR_BLACK);
    init_pair(8,  COLOR_YELLOW, COLOR_BLACK);
    init_pair(9,  COLOR_GREEN,  COLOR_BLACK);
    init_pair(10, COLOR_RED,    COLOR_BLACK);
}

// ====================== TERM SIZE CHECK ======================

void checkTermSize() {
    int y, x;
    getmaxyx(stdscr, y, x);
    if (y < 24 || x < 80) {
        clear();
        attron(COLOR_PAIR(3));
        mvprintw(y/2-1, 2, "Terminal too small! Please resize to at least 80x24.");
        mvprintw(y/2,   2, "Current size: %dx%d", x, y);
        attroff(COLOR_PAIR(3));
        refresh();
    }
}

// ====================== HIGH SCORE ======================

void loadHighScore() {
    FILE *f = fopen(HIGH_SCORE_FILE, "rb");
    if (f) {
        fread(&player.highscore, sizeof(int), 1, f);
        fclose(f);
    }
}

void saveHighScore() {
    if (player.score > player.highscore) {
        player.highscore = player.score;
    }
    FILE *f = fopen(HIGH_SCORE_FILE, "wb");
    if (f) {
        fwrite(&player.highscore, sizeof(int), 1, f);
        fclose(f);
    }
}

// ====================== RESET PLAYER ======================

void resetPlayer() {
    int saved_hs = player.highscore;
    player = (Player){
        .cash = 100,
        .day = 1,
        .income = 0,
        .maxfuel = 50,
        .fuel = 50,
        .population = 20,
        .fuelcon = 25,
        .multiplier = { 1, 1, 1, 1 },
        .highscore = saved_hs,
        .total_mined = 0,
        .events_survived = 0,
        .milestones = 0
    };
    static const int def_quota[7] = {10,2,4,2,1,0,0};
    static const int def_stock[7] = {5,3,3,4,2,0,1};
    for (int i = 0; i < 7; i++) {
        quota[i] = def_quota[i];
        stock[i] = def_stock[i];
        last_dig_results[i] = 0;
    }
    sellStockV = 0.5;
    active_event.event_id = -1;
    active_event.days_remaining = 0;
    for (int i = 0; i < 5; i++) price_history[i] = 0.5;
    price_history_idx = 0;
    game_running = true;
}

// ====================== SPACE ART ======================

void drawArt(int x, int y) {
    for (int i = 0; i < 16; i++) {
        attron(COLOR_PAIR(6));
        mvprintw((y/2)+i-8, x/3-i, "%s", spaceArt[i]);
        attroff(COLOR_PAIR(6));
    }
}

// ====================== MINING ======================

void dig() {
    for (int i = 0; i < 7; i++) {
        int amt = ((rand() % (ores[i].rarity * player.multiplier[0]))) * (player.population/20);
        player.resources[i] += amt;
        last_dig_results[i] = amt;
        player.total_mined += amt;
    }
}

void mineOre() {
    int ch, x, y;
    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        checkTermSize();

        drawBox(1, 2, y-2, x-4, 5);
        attron(A_BOLD); mvprintw(1, 4, " MINE "); attroff(A_BOLD);

        mvprintw(3, 5, "ENERGY:");
        drawProgressBar(3, 13, 20, player.fuel, player.maxfuel,
                        player.fuel > player.maxfuel/3 ? 4 : 3);
        mvprintw(3, 34, "%d/%d", player.fuel, player.maxfuel);

        mvprintw(5, 5,  "ORE");
        mvprintw(5, 22, "HELD");
        mvprintw(5, 30, "QUOTA");
        mvprintw(5, 40, "LAST HAUL");

        for (int i = 0; i < 7; i++) {
            mvprintw(7+i, 5, "%-10s", ores[i].name);
            mvprintw(7+i, 22, "%-6d", player.resources[i]);
            attron(COLOR_PAIR(1));
            mvprintw(7+i, 30, "%-6d", quota[i]);
            attroff(COLOR_PAIR(1));
            if (last_dig_results[i] > 0) {
                attron(COLOR_PAIR(4));
                mvprintw(7+i, 40, "+%d", last_dig_results[i]);
                attroff(COLOR_PAIR(4));
            }
        }

        attron(COLOR_PAIR(2));
        mvprintw(y-2, 5, "Press 'm' to mine (%d fuel/trip)   'e' to exit", player.fuelcon);
        attroff(COLOR_PAIR(2));

        refresh();
        ch = getch();
        if (ch == 'm' && player.fuel >= player.fuelcon) {
            player.fuel -= player.fuelcon;
            dig();
        } else if (ch == 'e') {
            return;
        }
    }
}

// ====================== MAIN DISPLAY ======================

void displayMain(Inventory *inventory, int select) {
    int y, x;
    getmaxyx(stdscr, y, x);
    checkTermSize();

    drawBox(0, 0, 3, x, 7);
    attron(COLOR_PAIR(7) | A_BOLD);
    mvprintw(1, 2, " COSMIA ");
    attroff(COLOR_PAIR(7) | A_BOLD);
    attron(COLOR_PAIR(4));
    mvprintw(1, 12, "%d$", player.cash);
    attroff(COLOR_PAIR(4));
    mvprintw(1, 24, "POP:%d", player.population);
    mvprintw(1, 34, "DAY:%d", player.day);
    drawProgressBar(1, 44, 18, player.fuel, player.maxfuel,
                    player.fuel > player.maxfuel/3 ? 4 : 3);
    mvprintw(1, 63, "%d/%d NRG", player.fuel, player.maxfuel);

    if (active_event.event_id >= 0) {
        int ei = active_event.event_id;
        int cp = events[ei].is_positive ? 9 : 10;
        attron(COLOR_PAIR(cp) | A_BOLD);
        mvprintw(3, 2, "[EVENT] %-30s  %d day%s left",
            events[ei].name,
            active_event.days_remaining,
            active_event.days_remaining == 1 ? "" : "s");
        attroff(COLOR_PAIR(cp) | A_BOLD);
    }

    drawArt(x, y);

    for (int i = 0; i < MENUITEMS; i++) {
        if (i == select) {
            attron(A_REVERSE | COLOR_PAIR(5));
            mvprintw(MARGIN + i*2 + 7, MARGIN, "> %-14s", menu[i]);
            attroff(A_REVERSE | COLOR_PAIR(5));
        } else {
            mvprintw(MARGIN + i*2 + 7, MARGIN, "  %-14s", menu[i]);
        }
    }

    attron(COLOR_PAIR(2));
    mvprintw(y-1, 0, " Arrows: navigate | 'e': select | 'q': quit ");
    attroff(COLOR_PAIR(2));
    refresh();
}

// ====================== CHECK RESOURCE ======================

bool checkRsc(int select) {
    int cr = 0;
    for (int i = 0; i < 7; i++)
        if (player.resources[i] >= upgrades[select].rscNeed[i]*(player.upgrades[select]+1)) cr++;
    return cr == 7;
}

// ====================== COLONY DISPLAY ======================

void displayColony() {
    int selected = 0, ch;
    bool messageVisible = false;
    char message[100];
    int y, x;

    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        checkTermSize();

        drawBox(1, 1, y-2, 50, 5);
        attron(A_BOLD); mvprintw(1, 3, " UPGRADES "); attroff(A_BOLD);
        drawBox(1, 53, y-2, x-55, 1);
        attron(A_BOLD); mvprintw(1, 55, " RESOURCES "); attroff(A_BOLD);

        for (int i = 0; i < UPGRADESV; i++) {
            if (i == selected) {
                attron(A_REVERSE | COLOR_PAIR(2));
                mvprintw(3+i, 3, "%-22s Lv%d", upgrades[i].name, player.upgrades[i]);
                attroff(A_REVERSE | COLOR_PAIR(2));
            } else {
                mvprintw(3+i, 3, "%-22s Lv%d", upgrades[i].name, player.upgrades[i]);
            }
        }

        for (int i = 0; i < 7; i++) {
            mvprintw(3+i, 55, "%-10s %4d", ores[i].name, player.resources[i]);
            attron(COLOR_PAIR(3));
            mvprintw(3+i, 70, "-%d", upgrades[selected].rscNeed[i]*(player.upgrades[selected]+1));
            attroff(COLOR_PAIR(3));
        }

        mvprintw(12, 55, "COMPONENTS:");
        for (int i = 0; i < 3; i++) {
            mvprintw(13+i, 55, "%-10s %2d", colonyUpAbr[i], player.components[i]);
            if (upgrades[selected].need == i) {
                attron(COLOR_PAIR(3));
                mvprintw(13+i, 68, "-1");
                attroff(COLOR_PAIR(3));
            }
        }

        attron(COLOR_PAIR(4));
        mvprintw(y-3, 3, "%s", upgrades[selected].desc);
        attroff(COLOR_PAIR(4));
        if (messageVisible) mvprintw(y-4, 3, "%s", message);
        attron(COLOR_PAIR(2));
        mvprintw(y-2, 3, "Arrow keys: navigate | 'b': upgrade | 'e': exit");
        attroff(COLOR_PAIR(2));

        refresh();
        ch = getch();
        switch (ch) {
            case KEY_UP:   if (selected > 0) selected--; break;
            case KEY_DOWN: if (selected < UPGRADESV-1) selected++; break;
            case 'b': {
                bool has_comp = (upgrades[selected].need < 0 ||
                                 player.components[upgrades[selected].need] >= 1);
                if (!checkRsc(selected) || !has_comp)
                    snprintf(message, sizeof(message), "You don't meet the requirements!");
                else {
                    for (int i = 0; i < 7; i++)
                        player.resources[i] -= upgrades[selected].rscNeed[i]*(player.upgrades[selected]+1);
                    if (upgrades[selected].need >= 0) player.components[upgrades[selected].need]--;
                    player.upgrades[selected]++;
                    snprintf(message, sizeof(message), "Upgraded %s to Lv%d!", upgrades[selected].name, player.upgrades[selected]);
                }
                messageVisible = true;
                break;
            }
            case 'e': return;
            default:  messageVisible = false; break;
        }
    }
}

// ====================== SHOP ======================

void displayShop(Inventory *shop) {
    int selected = 0, ch;
    bool messageVisible = false;
    char message[100];
    int y, x;

    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        (void)x;
        checkTermSize();

        drawBox(1, 2, y-2, 60, 1);
        attron(A_BOLD); mvprintw(1, 4, " SHOP "); attroff(A_BOLD);
        attron(COLOR_PAIR(4)); mvprintw(3, 5, "Cash: %d$", player.cash); attroff(COLOR_PAIR(4));

        for (int i = 0; i < shop->count; i++) {
            if (i == selected) {
                attron(A_REVERSE | COLOR_PAIR(2));
                mvprintw(5+i, 5, "%-24s  %d$", shop->items[i].name, shop->items[i].price);
                attroff(A_REVERSE | COLOR_PAIR(2));
            } else {
                mvprintw(5+i, 5, "%-24s  %d$", shop->items[i].name, shop->items[i].price);
            }
        }

        attron(COLOR_PAIR(4));
        mvprintw(5+shop->count+1, 5, "%s", shop->items[selected].description);
        attroff(COLOR_PAIR(4));
        if (messageVisible) mvprintw(5+shop->count+3, 5, "%s", message);
        attron(COLOR_PAIR(2));
        mvprintw(y-2, 5, "Arrow keys: navigate | 'b': buy | 'e': exit");
        attroff(COLOR_PAIR(2));

        refresh();
        ch = getch();
        switch (ch) {
            case KEY_UP:   if (selected > 0) selected--; break;
            case KEY_DOWN: if (selected < shop->count-1) selected++; break;
            case 'b':
                if (player.cash < shop->items[selected].price)
                    snprintf(message, sizeof(message), "Need %d$ more!", shop->items[selected].price - player.cash);
                else {
                    player.cash -= shop->items[selected].price;
                    player.components[selected]++;
                    snprintf(message, sizeof(message), "Bought %s!", shop->items[selected].name);
                }
                messageVisible = true;
                break;
            case 'e': return;
            default:  messageVisible = false; break;
        }
    }
}

// ====================== SELL VALUE ======================

void sellValue() {
    int totalWeight = 0;
    for (int i = 0; i < 7; i++) totalWeight += stock[i] * ores[i].weight;
    if (totalWeight < 1) totalWeight = 1;
    int lowBound = totalWeight * 3 / 5;
    sellStockV = (0.25 * ((double)(rand() % (totalWeight - lowBound + 1) + lowBound)) / 10000.0);
    if (sellStockV < 0.01) sellStockV = 0.01;
    price_history[price_history_idx] = sellStockV;
    price_history_idx = (price_history_idx + 1) % 5;
}

void refreshStock() {
    if (player.day % 4 == 0)
        for (int i = 0; i < 7; i++) stock[i] = (rand() % (ores[i].weight + 1));
}

// ====================== TRADE DISPLAY ======================

void displayTrade() {
    int selected = 0, amount = 1, ch;
    bool messageVisible = false;
    char message[100];
    int y, x;

    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        checkTermSize();

        drawBox(1, 2, y-2, x-4, 1);
        attron(A_BOLD); mvprintw(1, 4, " MARKET "); attroff(A_BOLD);
        attron(COLOR_PAIR(4)); mvprintw(3, 5, "Cash: %d$", player.cash); attroff(COLOR_PAIR(4));

        double avg = 0;
        for (int i = 0; i < 5; i++) avg += price_history[i];
        avg /= 5.0;
        char trend = '=';
        if (sellStockV > avg + 0.005) trend = '^';
        else if (sellStockV < avg - 0.005) trend = 'v';
        mvprintw(3, 30, "Market: %.4f [%c]", sellStockV, trend);

        mvprintw(5, 5,  "ORE");
        mvprintw(5, 18, "BUY");
        mvprintw(5, 25, "SELL");
        mvprintw(5, 32, "STOCK");
        mvprintw(5, 40, "HELD");

        for (int i = 0; i < 7; i++) {
            float ev_mult = 1.0f;
            if (active_event.event_id >= 0) {
                int ei = active_event.event_id;
                if (events[ei].price_mult_ore == -1 || events[ei].price_mult_ore == i)
                    ev_mult = events[ei].price_mult_val;
            }
            float ref_mult = 1.0f + 0.15f * player.upgrades[8];
            int sellv = (int)(ores[i].value * sellStockV * ev_mult * ref_mult);
            int buyv  = (int)(ores[i].value * 1.5 - ores[i].value * sellStockV * 0.75 + ores[i].weight / 3.0);
            if (buyv < 1) buyv = 1;

            if (i == selected) {
                attron(A_REVERSE | COLOR_PAIR(2));
                mvprintw(7+i, 5, "%-12s %4d  %4d  %5d  %4d", ores[i].name, buyv, sellv, stock[i], player.resources[i]);
                attroff(A_REVERSE | COLOR_PAIR(2));
            } else {
                mvprintw(7+i, 5, "%-12s %4d  %4d  %5d  %4d", ores[i].name, buyv, sellv, stock[i], player.resources[i]);
            }
        }

        attron(COLOR_PAIR(4));
        mvprintw(15, 5, "Amount: %d  (Left/Right arrows to adjust)", amount);
        attroff(COLOR_PAIR(4));
        if (messageVisible) mvprintw(16, 5, "%s", message);
        attron(COLOR_PAIR(2));
        mvprintw(y-2, 5, "'b':buy  's':sell  Arrow keys:navigate  'e':exit");
        attroff(COLOR_PAIR(2));

        refresh();
        ch = getch();
        switch (ch) {
            case KEY_UP:    if (selected > 0) selected--; break;
            case KEY_DOWN:  if (selected < 6) selected++; break;
            case KEY_LEFT:  if (amount > 1) amount--; break;
            case KEY_RIGHT: if (amount < 50) amount++; break;
            case 'b': {
                int buyv = (int)(ores[selected].value * 1.5 - ores[selected].value * sellStockV * 0.75 + ores[selected].weight / 3.0);
                if (buyv < 1) buyv = 1;
                if (player.cash < buyv*amount)
                    snprintf(message, sizeof(message), "Need %d$ more!", buyv*amount - player.cash);
                else if (stock[selected] < amount)
                    snprintf(message, sizeof(message), "Not enough stock in market!");
                else {
                    player.cash -= buyv*amount;
                    player.resources[selected] += amount;
                    stock[selected] -= amount;
                    snprintf(message, sizeof(message), "Bought %d %s!", amount, ores[selected].name);
                }
                messageVisible = true;
                break;
            }
            case 's': {
                float ev_mult = 1.0f;
                if (active_event.event_id >= 0) {
                    int ei = active_event.event_id;
                    if (events[ei].price_mult_ore == -1 || events[ei].price_mult_ore == selected)
                        ev_mult = events[ei].price_mult_val;
                }
                float ref_mult = 1.0f + 0.15f * player.upgrades[8];
                int sellv = (int)(ores[selected].value * sellStockV * ev_mult * ref_mult);
                if (player.resources[selected] < amount)
                    snprintf(message, sizeof(message), "You don't have enough!");
                else {
                    player.cash += sellv*amount;
                    player.resources[selected] -= amount;
                    stock[selected] += amount;
                    snprintf(message, sizeof(message), "Sold %d %s for %d$!", amount, ores[selected].name, sellv*amount);
                }
                messageVisible = true;
                break;
            }
            case 'e': return;
            default:  messageVisible = false; break;
        }
    }
}

// ====================== QUOTA ======================

bool checkQuota() {
    int cr = 0;
    for (int i = 0; i < 7; i++) if (player.resources[i] >= quota[i]) cr++;
    return cr == 7;
}

// ====================== EVENT POPUP ======================

void displayEventPopup(int ei) {
    int y, x;
    getmaxyx(stdscr, y, x);
    int pw = 62, ph = 9;
    int py = y/2 - ph/2, px = x/2 - pw/2;
    if (px < 0) px = 0;
    if (py < 0) py = 0;

    int cp = events[ei].is_positive ? 9 : 10;
    drawBox(py, px, ph, pw, cp);
    attron(COLOR_PAIR(cp) | A_BOLD);
    if (events[ei].is_positive)
        mvprintw(py+1, px+2, ">>> EVENT: %-40s <<<", events[ei].name);
    else
        mvprintw(py+1, px+2, "!!! EVENT: %-40s !!!", events[ei].name);
    attroff(COLOR_PAIR(cp) | A_BOLD);
    mvprintw(py+3, px+2, "%.58s", events[ei].desc);

    int row = py+5;
    if (events[ei].cash_delta != 0) {
        attron(events[ei].cash_delta > 0 ? COLOR_PAIR(4) : COLOR_PAIR(3));
        mvprintw(row, px+2, "Cash: %+d$", events[ei].cash_delta);
        attroff(events[ei].cash_delta > 0 ? COLOR_PAIR(4) : COLOR_PAIR(3));
    }
    if (events[ei].fuel_delta != 0) {
        mvprintw(row, px+20, "Fuel: %+d", events[ei].fuel_delta);
    }
    if (events[ei].price_mult_val != 1.0f) {
        if (events[ei].price_mult_ore >= 0)
            mvprintw(row, px+35, "%s price x%.1f", ores[events[ei].price_mult_ore].name, events[ei].price_mult_val);
        else
            mvprintw(row, px+35, "All prices x%.1f", events[ei].price_mult_val);
    }
    if (events[ei].duration > 1) {
        mvprintw(py+6, px+2, "Duration: %d days", events[ei].duration);
    }
    mvprintw(py+ph-2, px+2, "Press any key...");
    refresh();
    napms(1200);
    getch();
}

// ====================== RANDOM EVENTS ======================

void triggerRandomEvent() {
    if (active_event.event_id >= 0) return;
    if ((rand() % 100) >= 30) return;

    int ei = rand() % MAX_EVENTS;
    active_event.event_id = ei;
    active_event.days_remaining = events[ei].duration;

    player.cash += events[ei].cash_delta;
    player.fuel += events[ei].fuel_delta;
    if (player.fuel > player.maxfuel) player.fuel = player.maxfuel;
    if (player.fuel < 0) player.fuel = 0;
    for (int i = 0; i < 7; i++) {
        player.resources[i] += events[ei].resource_delta[i];
        if (player.resources[i] < 0) player.resources[i] = 0;
    }
    player.events_survived++;
    displayEventPopup(ei);
}

void tickActiveEvent() {
    if (active_event.event_id < 0) return;
    active_event.days_remaining--;
    if (active_event.days_remaining <= 0) {
        active_event.event_id = -1;
        active_event.days_remaining = 0;
    }
}

// ====================== MILESTONE POPUP ======================

void showMilestonePopup(int mi) {
    int y, x;
    getmaxyx(stdscr, y, x);
    int pw = 55, ph = 7;
    int py = y/2 - ph/2, px = x/2 - pw/2;
    if (px < 0) px = 0;
    if (py < 0) py = 0;

    drawBox(py, px, ph, pw, 4);
    attron(COLOR_PAIR(4) | A_BOLD);
    mvprintw(py+1, px+2, "MILESTONE UNLOCKED: %s", milestones[mi].name);
    attroff(COLOR_PAIR(4) | A_BOLD);
    mvprintw(py+3, px+2, "%.51s", milestones[mi].desc);
    if (milestones[mi].cash_bonus > 0) {
        attron(COLOR_PAIR(4));
        mvprintw(py+4, px+2, "Bonus awarded: +%d$", milestones[mi].cash_bonus);
        attroff(COLOR_PAIR(4));
    }
    mvprintw(py+ph-2, px+2, "Press any key...");
    refresh();
    napms(1000);
    getch();
}

// ====================== MILESTONES ======================

void checkMilestones() {
    for (int i = 0; i < 8; i++) {
        if (player.milestones & milestones[i].bit) continue;

        bool earned = false;
        if (i == 6) {
            bool all = true;
            for (int j = 0; j < UPGRADESV; j++) if (player.upgrades[j] < 1) { all = false; break; }
            if (all) earned = true;
        } else {
            bool day_ok  = (milestones[i].trigger_day  <= 0 || player.day  >= milestones[i].trigger_day);
            bool cash_ok = (milestones[i].trigger_cash <= 0 || player.cash >= milestones[i].trigger_cash);
            bool pop_ok  = (milestones[i].trigger_pop  <= 0 || player.population >= milestones[i].trigger_pop);
            if (day_ok && cash_ok && pop_ok) earned = true;
        }

        if (earned) {
            player.milestones |= milestones[i].bit;
            player.cash += milestones[i].cash_bonus;
            showMilestonePopup(i);
        }
    }
}

// ====================== WIN SCREEN ======================

void winGame() {
    reloadMultiplier();
    saveHighScore();
    bool new_hs = (player.score > 0 && player.score >= player.highscore);
    int ch, y, x;

    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        for (int i = 0; i < 5; i++) {
            attron(COLOR_PAIR(4) | A_BOLD);
            mvprintw((y/4)+i, (x/2)-24, "%s", winTitle[i]);
            attroff(COLOR_PAIR(4) | A_BOLD);
        }
        attron(COLOR_PAIR(2));
        mvprintw(y/4+6,  x/3, "DAY     %d / %d", player.day, WIN_DAY);
        mvprintw(y/4+7,  x/3, "SCORE   %d", player.score);
        mvprintw(y/4+8,  x/3, "MINED   %d units total", player.total_mined);
        mvprintw(y/4+9,  x/3, "EVENTS  %d survived", player.events_survived);
        attroff(COLOR_PAIR(2));

        if (new_hs) {
            attron(COLOR_PAIR(4) | A_BLINK | A_BOLD);
            mvprintw(y/4+11, x/3, "*** NEW HIGH SCORE: %d ***", player.score);
            attroff(COLOR_PAIR(4) | A_BLINK | A_BOLD);
        } else {
            attron(COLOR_PAIR(1));
            mvprintw(y/4+11, x/3, "High Score: %d", player.highscore);
            attroff(COLOR_PAIR(1));
        }
        mvprintw(y/4+13, x/3, "Press 's' to Play Again  |  'q' to Quit");
        refresh();

        ch = getch();
        if (ch == 'q') { play_again = false; game_running = false; return; }
        if (ch == 's') { play_again = true;  game_running = false; return; }
    }
}

// ====================== GAME OVER ======================

void gameOver() {
    reloadMultiplier();
    saveHighScore();
    bool new_hs = (player.score > 0 && player.score >= player.highscore);
    int ch, y, x;

    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        for (int i = 0; i < 5; i++) {
            attron(COLOR_PAIR(3));
            mvprintw((y/3)+i-2, (x/2)-36, gameOverTitle[i]);
            attroff(COLOR_PAIR(3));
        }
        attron(COLOR_PAIR(2));
        mvprintw(y/3+5, x/3, "DAY %d", player.day);
        attroff(COLOR_PAIR(2));
        mvprintw(y/3+7,  x/3, "SCORE      %d", player.score);
        mvprintw(y/3+8,  x/3, "HIGH SCORE %d", player.highscore);
        if (new_hs) {
            attron(COLOR_PAIR(4) | A_BLINK | A_BOLD);
            mvprintw(y/3+9, x/3, "*** NEW HIGH SCORE! ***");
            attroff(COLOR_PAIR(4) | A_BLINK | A_BOLD);
        }
        attron(COLOR_PAIR(2));
        mvprintw(y/3+10, x/3, "%s", reasons[player.reason]);
        attroff(COLOR_PAIR(2));
        mvprintw(y/3+12, (x/2)-11, "Press 's' to Restart");
        mvprintw(y/3+13, (x/2)-11, "Press 'q' to Quit");
        refresh();

        ch = getch();
        if (ch == 'q') { play_again = false; game_running = false; return; }
        if (ch == 's') { play_again = true;  game_running = false; return; }
    }
}

// ====================== QUOTA / DEBT ======================

void meetQuota() {
    if (player.day % 8 != 0) return;
    if (checkQuota()) {
        for (int i = 0; i < 7; i++) {
            player.resources[i] -= quota[i];
            quota[i] = (rand() % (ores[i].rarity * (player.day/4) + 1));
        }
    } else {
        player.reason = 0;
        gameOver();
    }
}

void checkDebt() {
    int limit = player.population * 5 * (1 + player.upgrades[3]);
    if (player.cash < -1 * limit) {
        player.reason = 1;
        gameOver();
    }
}

// ====================== END DAY ======================

void endDay() {
    int ch, y, x;

    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        for (int i = 0; i < 6; i++) {
            attron(COLOR_PAIR(1));
            mvprintw((y/3)+i-2, (x/2)-36, dayTitle[i]);
            attroff(COLOR_PAIR(1));
        }
        attron(COLOR_PAIR(2));
        mvprintw(y/3+5, x/3, "DAY %d", player.day);
        attroff(COLOR_PAIR(2));
        int net = player.income - player.expenses;
        mvprintw(y/3+7, x/3, "CASH    %d$", player.cash);
        if (net >= 0) {
            attron(COLOR_PAIR(4));
            mvprintw(y/3+8, x/3, "NET     +%d$", net);
            attroff(COLOR_PAIR(4));
        } else {
            attron(COLOR_PAIR(3));
            mvprintw(y/3+8, x/3, "NET     %d$", net);
            attroff(COLOR_PAIR(3));
        }
        mvprintw(y/3+12, (x/2)-11, "Press 's' to Continue");
        mvprintw(y/3+13, (x/2)-11, "Press 'q' to Quit");
        refresh();

        ch = getch();
        if (ch == 'q') { endwin(); exit(0); }
        if (ch == 's') {
            player.day++;
            player.cash += net;
            player.fuel = player.maxfuel;

            refreshStock();
            sellValue();
            triggerRandomEvent();
            if (!game_running) break;
            tickActiveEvent();
            checkMilestones();
            reloadMultiplier();
            checkDebt();
            if (!game_running) break;
            meetQuota();
            if (!game_running) break;

            if (player.day >= WIN_DAY) {
                winGame();
                break;
            }
            break;
        }
    }
}

// ====================== HELP SCREEN ======================

void displayHelp() {
    int y, x, ch;
    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        drawBox(1, 2, y-2, x-4, 5);
        attron(A_BOLD); mvprintw(1, 4, " HELP "); attroff(A_BOLD);

        attron(COLOR_PAIR(4) | A_BOLD); mvprintw(3, 5, "OBJECTIVE"); attroff(COLOR_PAIR(4) | A_BOLD);
        mvprintw(4, 5, "Survive %d days managing your space mining colony.", WIN_DAY);
        mvprintw(5, 5, "Meet weekly quotas, avoid debt, and grow your colony.");

        attron(COLOR_PAIR(4) | A_BOLD); mvprintw(7, 5, "CONTROLS"); attroff(COLOR_PAIR(4) | A_BOLD);
        mvprintw(8,  5, "Arrow keys    Navigate menus");
        mvprintw(9,  5, "'e'           Select / Enter");
        mvprintw(10, 5, "'q'           Quit / Back");
        mvprintw(11, 5, "'m'           Mine (in Mine screen)");
        mvprintw(12, 5, "'b'/'s'       Buy / Sell");

        attron(COLOR_PAIR(4) | A_BOLD); mvprintw(7, 40, "ORE BASE VALUES"); attroff(COLOR_PAIR(4) | A_BOLD);
        for (int i = 0; i < 7; i++)
            mvprintw(8+i, 40, "%-10s  %3d$  rarity %d", ores[i].name, ores[i].value, ores[i].rarity);

        attron(COLOR_PAIR(4) | A_BOLD); mvprintw(14, 5, "TIPS"); attroff(COLOR_PAIR(4) | A_BOLD);
        mvprintw(15, 5, "Build Battery Cells early for more mining trips.");
        mvprintw(16, 5, "Silicate Miners boost income but consume maxfuel.");
        mvprintw(17, 5, "Supply Depots raise your debt tolerance.");
        mvprintw(18, 5, "Watch for random events - positives give big bonuses!");
        mvprintw(19, 5, "Orbital Refinery gives a permanent 15%% sell bonus.");
        mvprintw(20, 5, "Milestones award cash bonuses - push for them!");

        attron(COLOR_PAIR(2));
        mvprintw(y-2, 5, "Press 'e' or 'q' to return");
        attroff(COLOR_PAIR(2));
        refresh();

        ch = getch();
        if (ch == 'e' || ch == 'q') return;
    }
}

// ====================== MENU HANDLER ======================

void menuHandler(int select) {
    switch (select) {
        case 0: displayColony();        break;
        case 1: displayShop(&colonyUp); break;
        case 2: displayTrade();         break;
        case 3: mineOre();              break;
        case 4: endDay();               break;
        case 5: displayHelp();          break;
    }
}

// ====================== RELOAD MULTIPLIER ======================

void reloadMultiplier() {
    player.population = 20 +
                        (10 * player.upgrades[4]);

    player.income =     player.population +
                        (30 * player.upgrades[2]) +
                        (20 * player.upgrades[6]);

    player.expenses =   player.population/2 +
                        (10 * player.upgrades[0]) +
                        (5  * player.upgrades[1]);

    int sum_upg = 0;
    for (int i = 0; i < UPGRADESV; i++) sum_upg += player.upgrades[i];

    int ms_count = 0;
    for (int b = player.milestones; b; b &= b-1) ms_count++;

    player.score =      (player.day * 100) +
                        player.cash +
                        (player.population * 2) +
                        (player.events_survived * 50) +
                        player.total_mined +
                        (ms_count * 500) +
                        (sum_upg * 100);

    player.maxfuel = 50 +
                     (25 * player.upgrades[1]) +
                     (-25 * player.upgrades[2]);
    if (player.maxfuel < 10) player.maxfuel = 10;

    player.multiplier[0] = 1 + player.upgrades[5];

    player.fuelcon = 25 - (5 * player.upgrades[7]);
    if (player.fuelcon < 5) player.fuelcon = 5;
}

// ====================== START MENU ======================

void displayStartMenu() {
    int ch, y, x;
    while (1) {
        clear();
        getmaxyx(stdscr, y, x);
        for (int i = 0; i < 9; i++) {
            attron(COLOR_PAIR(1));
            mvprintw((y/3)+i, (x/3)-5, "%s", title[i]);
            attroff(COLOR_PAIR(1));
        }
        mvprintw(y/3+10, x/3, "Press 's' to Start");
        mvprintw(y/3+11, x/3, "Press 'q' to Quit");
        if (player.highscore > 0) {
            attron(COLOR_PAIR(2));
            mvprintw(y/3+13, x/3, "Best Score: %d", player.highscore);
            attroff(COLOR_PAIR(2));
        }
        refresh();
        ch = getch();
        if (ch == 'q') { endwin(); exit(0); }
        if (ch == 's') return;
    }
}

// ====================== MAIN ======================

int main() {
    srand((unsigned int)time(NULL));

    initscr();
    noecho();
    cbreak();
    keypad(stdscr, TRUE);
    curs_set(0);
    init();

    loadHighScore();
    displayStartMenu();

    play_again = true;
    while (play_again) {
        resetPlayer();
        reloadMultiplier();
        game_running = true;

        int select = 0;

        while (game_running) {
            clear();
            reloadMultiplier();
            displayMain(&inventory, select);

            int ch = getch();
            switch (ch) {
                case 'q':
                    endwin();
                    return 0;
                case KEY_UP:
                    if (select > 0) select--;
                    break;
                case KEY_DOWN:
                    if (select < MENUITEMS - 1) select++;
                    break;
                case 'e':
                    menuHandler(select);
                    break;
            }

            refresh();
            napms(MOVE_DELAY);
        }

        // game ended (win or lose); if play_again, show start menu then restart
        if (play_again) {
            displayStartMenu();
        }
    }

    endwin();
    return 0;
}
