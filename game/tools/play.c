// Plays a game by hand, from the command line, seeing no more than a person would. The game waits in a file between
// commands, and a rival may be watched from the other side of the table: see play.sh.
//   play <file> new <seed> <world, as in worlds.h> <difficulty> [people]
//   play <file> < commands          one on each line, see `help`
// With `plan` a rival of the same level says what it would do in our seat, `let` has it play the rest of our turn, and
// `try` plays on from here many times: do that before and after a move of your own, to see whether it was a better one.
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "rules/ai.h"
#include "rules/air.h"
#include "rules/caravan.h"
#include "rules/city.h"
#include "rules/combat.h"
#include "rules/game.h"
#include "rules/government.h"
#include "rules/great.h"
#include "rules/league.h"
#include "rules/map.h"
#include "rules/players.h"
#include "rules/rules.h"
#include "rules/space.h"
#include "rules/ties.h"
#include "rules/units.h"
#include "view/names.h"
#include "worlds.h"

#define QUEUE 12
typedef struct { Game g; uint8_t queue[MAX_CITIES][QUEUE], studies[TECHS], first[QUEUE]; Point sites[QUEUE]; uint8_t bound[MAX_UNITS]; int site_count; } Table;
static Table t;
static Game *g = &t.g;

static bool seen(Point p) { return g->tiles[p.y][p.x].seen & 1; }
static bool visible(Point p) { return g->tiles[p.y][p.x].visible & 1; }
static const char *who(int p) { return p == WILD ? "raiders" : p ? player_name(g, p) : "you"; }

// A name without spaces or capitals: "launchsite".
static bool named(const char *name, const char *word)
{
    for (;; name++) {
        while (*name == ' ') name++;
        if (!*word) return true;                        // the beginning is enough
        if (tolower(*name) != tolower(*word++)) return false;
    }
}

static int find_item(const char *word)
{
    for (int i = 1; i < 256; i++) {
        bool real = ITEM_IS_UNIT(i) ? UNIT_OF(i) < UNIT_TYPES : ITEM_IS_BUILDING(i) || ITEM_IS_WONDER(i) || ITEM_IS_PART(i) || i == ITEM_WEALTH;
        if (real && named(item_name(g, 0, i), word)) return i;
    }
    return ITEM_NONE;
}

static int find_tech(const char *word)
{
    for (int i = 0; i < TECHS; i++) if (named(TECHNOLOGIES[i].name, word)) return i;
    return NO_TECH;
}

// Three letters a tile: the land (~ - sea, . grass, , plains, % forest, ^ hills, A mountain, = river, @ our houses, # theirs),
// what is on it (f improved, * goods, - road, + railroad, ! village, & camp), and who stands there, in small letters if ours.
static void show_map(Point at, int range)
{
    printf("     ");
    for (int x = at.x - range; x <= at.x + range; x++) printf("%2d ", x);
    printf("\n");
    for (int y = at.y - range; y <= at.y + range; y++) {
        printf("%3d  ", y);
        for (int x = at.x - range; x <= at.x + range; x++) {
            Point p = {x, y};
            if (!map_inside(x, y) || !seen(p)) { printf(" ? "); continue; }
            const Tile *l = &g->tiles[y][x];
            char land = "~-.,%^A"[l->terrain], top = ' ', man = ' ';
            if (l->river) land = '=';
            if (l->density) land = g->cities[l->city].owner ? '#' : '@';
            if (l->density && g->cities[l->city].center.x == x && g->cities[l->city].center.y == y) land = '0' + l->city % 10;
            top = l->hut ? '!' : l->camp ? '&' : l->improved ? 'f' : good_seen(g, 0, l) ? '*' : l->rail ? '+' : l->road ? '-' : ' ';
            int unit = visible(p) ? unit_at(g, p) : -1;
            if (unit >= 0) { man = UNITS[g->units[unit].type].name[0]; if (!g->units[unit].owner) man = tolower(man); }
            printf("%c%c%c", land, top, man);
        }
        printf("\n");
    }
}

static void show_city(int i)
{
    const City *c = &g->cities[i];
    printf("city %d %s (%d,%d) people %d/%d food %+d prod %d trade %d: %s %d turns", i, city_name(g, i), c->center.x, c->center.y, c->population, city_room(g, c), c->food, city_production(g, c), c->trade,
           c->item ? item_name(g, 0, c->item) : "NOTHING", c->item ? city_turns_to_make(g, i, c->item) : 0);
    if (city_buy_cost(g, i)) printf(" (buy %d)", city_buy_cost(g, i));
    for (int q = 0; q < QUEUE && t.queue[i][q]; q++) printf(", %s", item_name(g, 0, t.queue[i][q]));
    int guards = 0;
    for (int u = 0; u < g->unit_count; u++) guards += g->units[u].active && !g->units[u].owner && unit_is_soldier(g->units[u].type) && g->units[u].at.x == c->center.x && g->units[u].at.y == c->center.y;
    printf("%s\n", guards ? "" : "  UNGUARDED");
}

static void show_units(bool all)
{
    for (int i = 0; i < g->unit_count; i++) {
        const Unit *u = &g->units[i];
        if (!u->active || u->owner || (!all && (!u->moves || u->order != ORDER_NONE))) continue;
        printf("unit %d %s%s (%d,%d) moves %d%s%s\n", i, unit_of(g, u)->name, u->squad ? " squad" : "", u->at.x, u->at.y, u->moves, u->damage ? " hurt" : "", u->order ? " busy" : "");
    }
}

static void show_foes(void)
{
    for (int i = 0; i < g->unit_count; i++) {
        const Unit *u = &g->units[i];
        if (!u->active || !u->owner || !visible(u->at)) continue;
        int near = 99;
        for (int c = 0; c < g->city_count; c++) if (!g->cities[c].owner) {
            int dx = abs(g->cities[c].center.x - u->at.x), dy = abs(g->cities[c].center.y - u->at.y), d = dx > dy ? dx : dy;
            if (d < near) near = d;
        }
        printf("%s %s%s (%d,%d) health %d, %d from a city%s\n", who(u->owner), unit_of(g, u)->name, u->squad ? " squad" : "", u->at.x, u->at.y, HEALTH - u->damage, near, at_war(g, 0, u->owner) ? " AT WAR" : "");
    }
}

static void show_world(void)
{
    const Player_State *me = &g->players[0];
    printf("turn %d gold %d (%+d) science %d (%+d) study %s %d%% focus %d government %s goods %x\n", g->turn, me->gold, me->gold_rate, me->science, me->science_rate,
           me->researching < TECHS ? TECHNOLOGIES[me->researching].name : "NOTHING", tech_progress(g, 0), me->focus, GOVERNMENT[me->government % GOVERNMENTS].name, me->goods);
    for (int p = 0; p < g->player_count; p++) {
        const Player_State *o = &g->players[p];
        if (!o->alive || (p && me->relation[p] == UNMET)) continue;
        printf("%d %s: land %d%% score %d cities %d techs %d strength %d ship %d league %d/%d", p, who(p), o->land * 100 / (g->land ? g->land : 1), o->score, player_cities(g, p), tech_count(g, p), player_strength(g, p),
               space_count(g, p), league_offices(g, p), league_needed(g, p));
        if (p) printf("  %s %d turns, feels %d, asks %d", me->relation[p] == WAR ? "WAR" : "peace", me->since[p], ties_feeling(g, p, 0), o->offers & 1 ? 1 : 0);
        if (space_flying(g, p)) printf("  SHIP FLIES: %d", space_turns(g, p));
        printf("\n");
    }
}

// Places to settle near a unit, the best first.
static void show_sites(int unit)
{
    Point from = g->units[unit].at;
    int shown[6][3] = {{0}};
    for (int y = 0; y < map_size; y++)
        for (int x = 0; x < map_size; x++) {
            Point p = {x, y};
            if (!seen(p) || !map_buildable(g, x, y)) continue;
            int away = 99, worth = 0;
            for (int c = 0; c < g->city_count; c++) {
                int dx = abs(g->cities[c].center.x - x), dy = abs(g->cities[c].center.y - y), d = dx > dy ? dx : dy;
                if (d < away) away = d;
            }
            int holder = land_holder(g, x, y);
            if (away < 5 || (holder < MAX_PLAYERS && holder)) continue;
            for (int b = -3; b <= 3; b++) for (int a = -3; a <= 3; a++) if (map_inside(x + a, y + b) && seen((Point){x + a, y + b})) {
                const Tile *l = &g->tiles[y + b][x + a];
                Yield w = tile_yield(g, 0, l);
                worth += w.food * 3 + w.production * 2 + w.trade * 2 + (good_seen(g, 0, l) ? 8 : 0);
            }
            int dx = abs(from.x - x), dy = abs(from.y - y);
            worth -= (dx > dy ? dx : dy) * 12;
            for (int i = 0; i < 6; i++) if (worth > shown[i][0]) {
                if (i && abs(shown[i - 1][1] - x) < 3 && abs(shown[i - 1][2] - y) < 3) break;
                memmove(shown[i + 1 < 6 ? i + 1 : 5], shown[i], (size_t)(5 - i) * sizeof shown[0]);
                shown[i][0] = worth, shown[i][1] = x, shown[i][2] = y;
                break;
            }
        }
    for (int i = 0; i < 6; i++) if (shown[i][0]) printf("site (%d,%d) worth %d\n", shown[i][1], shown[i][2], shown[i][0]);
}

static void next_item(int c)
{
    while (t.queue[c][0]) {
        int item = t.queue[c][0];
        memmove(t.queue[c], t.queue[c] + 1, QUEUE - 1), t.queue[c][QUEUE - 1] = 0;
        if (city_can_make(g, c, item)) { city_set_item(g, c, item); return; }
    }
}

// What a person would be told, in short. True if it is worth a stop.
static bool tell(const Event *e)
{
    bool mine = !e->who, on_me = !e->other;
    switch ((EventKind)e->kind) {
    case EVENT_FIGHT: case EVENT_SHOT:
        if (!on_me && !mine) return false;
        printf("  fight: %s %s against %s %s at (%d,%d): %s\n", who(e->who), UNITS[e->what].name, who(e->other), e->foe == NOBODY ? "townsfolk" : UNITS[e->foe].name, e->at.x, e->at.y, e->extra ? "won" : "not won");
        return on_me;
    case EVENT_CAPTURE: printf("  CAPTURE: %s takes %s from %s\n", who(e->who), city_name(g, e->what), who(e->other)); return true;
    case EVENT_BUILT: if (!mine) return false; printf("  built %s in %s\n", item_name(g, 0, e->what), city_name(g, e->other)); return false;
    case EVENT_TECH: if (mine) printf("  learned %s\n", TECHNOLOGIES[e->what].name); return false;
    case EVENT_WAR: if (g->players[0].relation[e->who < SEATS ? e->who : 0] == UNMET && !on_me && !mine) return false; printf("  WAR: %s on %s, cause %d\n", who(e->who), who(e->other), e->what); return on_me;
    case EVENT_PEACE: printf("  peace: %s and %s\n", who(e->who), who(e->other)); return on_me || mine;
    case EVENT_MET: if (mine || on_me) printf("  met %s\n", who(mine ? e->other : e->who)); return false;
    case EVENT_SEIZED: if (mine || on_me) printf("  SEIZED: %s takes a %s of %s\n", who(e->who), UNITS[e->what].name, who(e->other)); return on_me;
    case EVENT_GREAT: if (mine) printf("  a great person in %s\n", city_name(g, e->what)); return mine;
    case EVENT_BROKE: if (mine) printf("  OUT OF GOLD\n"); return mine;
    case EVENT_SACKED: if (on_me) printf("  SACKED %s\n", city_name(g, e->what)); return on_me;
    case EVENT_LAUNCH: printf("  LAUNCH by %s\n", who(e->who)); return true;
    case EVENT_LEAGUE: printf("  %s leads the league\n", who(e->who)); return true;
    case EVENT_SHIP_HIT: case EVENT_SHIP_LOST: case EVENT_NUKE: printf("  event %d by %s on %s\n", e->kind, who(e->who), who(e->other)); return true;
    default: if (mine || on_me) printf("  event %d by %s on %s: %d\n", e->kind, who(e->who), e->other < SEATS ? who(e->other) : "-", e->what); return false;
    }
}

static void drop_site(int i) { memmove(t.sites + i, t.sites + i + 1, (size_t)(QUEUE - 1 - i) * sizeof *t.sites); t.site_count--; }

// Standing orders: settlers go to the sites on the list, the first in it first, workers work, and soldiers made in a town stay there.
static void standing_orders(void)
{
    for (int i = 0; i < g->unit_count; i++) {
        Unit *u = &g->units[i];
        if (!u->active || u->owner || !u->moves || u->order != ORDER_NONE) continue;
        const Tile *l = &g->tiles[u->at.y][u->at.x];
        if (u->type == U_WORKER) { unit_order(g, i, ORDER_AUTO); ai_worker(g, i); }
        else if (u->type == U_SCOUT) { unit_order(g, i, ORDER_AUTO); ai_scout(g, i); }
        else if (unit_is_soldier(u->type) && l->density && !g->cities[l->city].owner && !t.bound[i]) { unit_order(g, i, ORDER_FORTIFY); t.bound[i] = 1; printf("  unit %d %s holds (%d,%d)\n", i, unit_of(g, u)->name, u->at.x, u->at.y); }
        else if (u->type == U_SETTLER) {
            for (int s = 0; s < t.site_count; s++) if (t.sites[s].x == u->at.x && t.sites[s].y == u->at.y) {
                int c = unit_found(g, i);
                printf(c >= 0 ? "  founded c%d %s (%d,%d)\n" : "  cannot found\n", c, c >= 0 ? city_name(g, c) : "", u->at.x, u->at.y);
                if (c >= 0) { memcpy(t.queue[c], t.first, QUEUE); next_item(c); }
                drop_site(s);
                break;
            }
            if (u->active && u->type == U_SETTLER && u->order == ORDER_NONE && t.site_count) {
                int which = 0;
                for (int s = 0; s < t.site_count; s++) {
                    bool free = true;
                    for (int o = 0; o < g->unit_count; o++) free &= !(o != i && g->units[o].active && !g->units[o].owner && g->units[o].type == U_SETTLER && g->units[o].order == ORDER_GOTO && g->units[o].goal.x == t.sites[s].x && g->units[o].goal.y == t.sites[s].y);
                    if (free) { which = s + 1; break; }
                }
                if (which) unit_go(g, i, t.sites[which - 1]);
            }
        }
    }
}

static bool end_turn(void)
{
    bool stop = false;
    FILE *f = fopen("build/play/before.game", "wb");        // to look at a turn again
    if (f) { fwrite(&t, sizeof t, 1, f); fclose(f); }
    game_end_turn(g);
    for (int i = 0; i < g->event_count; i++) stop |= tell(&g->events[i]);
    for (int c = 0; c < g->city_count; c++) if (!g->cities[c].owner && g->cities[c].item == ITEM_NONE) {
        next_item(c);
        if (g->cities[c].item == ITEM_NONE) stop = true;
    }
    Player_State *me = &g->players[0];
    for (int i = 0; i < TECHS && me->researching >= TECHS; i++) if (t.studies[i] && tech_available(g, 0, t.studies[i] - 1)) me->researching = t.studies[i] - 1, t.studies[i] = 0;
    if (me->researching >= TECHS) stop = true;
    for (int i = 0; i < MAX_UNITS; i++) if (!g->units[i].active) t.bound[i] = 0;
    standing_orders();
    for (int i = 0; i < g->unit_count; i++) if (g->units[i].active && !g->units[i].owner && g->units[i].moves && g->units[i].order == ORDER_NONE) { printf("  unit %d %s waits at (%d,%d)\n", i, UNITS[g->units[i].type].name, g->units[i].at.x, g->units[i].at.y); stop = true; }
    for (int p = 1; p < g->player_count; p++) stop |= g->players[p].alive && g->players[p].offers & 1;
    return stop || g->win_kind || !g->players[0].alive;
}

static void unit_command(int unit, const char *what, int x, int y)
{
    static const struct { const char *word; Order order; } ORDERS[] = {{"improve", ORDER_IMPROVE}, {"post", ORDER_POST}, {"road", ORDER_ROAD}, {"rail", ORDER_RAIL}, {"fort", ORDER_FORT}, {"hold", ORDER_FORTIFY}, {"heal", ORDER_SLEEP}, {"wake", ORDER_NONE}};
    if (unit < 0 || unit >= g->unit_count || !g->units[unit].active || g->units[unit].owner) { printf("no unit %d of yours\n", unit); return; }
    Unit *u = &g->units[unit];
    Point to = {x, y}, was = u->at;
    for (unsigned i = 0; i < sizeof ORDERS / sizeof *ORDERS; i++) if (!strcmp(what, ORDERS[i].word)) { unit_order(g, unit, ORDERS[i].order); return; }
    if (!strcmp(what, "go")) { unit_go(g, unit, to); if (u->at.x == was.x && u->at.y == was.y) printf("unit %d does not move\n", unit); }
    else if (!strcmp(what, "found")) { int c = unit_found(g, unit); if (c >= 0) show_city(c); else printf("cannot found here\n"); }
    else if (!strcmp(what, "attack")) {
        int before = g->event_count;
        if (unit_is_plane(u->type)) { printf("odds %d\n", combat_odds(g, unit, to)); air_fly(g, unit, to); }
        else if (!combat_can_attack(g, unit, to)) { printf("unit %d cannot attack there\n", unit); return; }
        else { printf("odds %d\n", combat_odds(g, unit, to)); combat_attack(g, unit, to); }
        for (int i = before; i < g->event_count; i++) tell(&g->events[i]);
    } else if (!strcmp(what, "odds")) printf("odds %d\n", combat_can_attack(g, unit, to) ? combat_odds(g, unit, to) : -1);
    else if (!strcmp(what, "auto")) { unit_order(g, unit, ORDER_AUTO); if (u->type == U_WORKER) ai_worker(g, unit); else ai_scout(g, unit); }
    else if (!strcmp(what, "skip")) u->moves = 0;
    else if (!strcmp(what, "up")) printf("%s\n", unit_upgrade(g, unit) ? "upgraded" : "no upgrade");
    else if (!strcmp(what, "join")) printf("%s\n", unit_join(g, unit) ? "a squad" : "no squad");
    else if (!strcmp(what, "live")) { const Tile *l = &g->tiles[u->at.y][u->at.x]; printf("%s\n", l->density && city_join(g, l->city, unit) ? "joined" : "no"); }
    else if (!strcmp(what, "study")) great_use(g, unit, GREAT_STUDY);
    else if (!strcmp(what, "build")) great_use(g, unit, GREAT_BUILD);
    else if (!strcmp(what, "trade")) { Trip trip; if (u->type == U_GREAT) great_use(g, unit, GREAT_TRADE); else if (caravan_trips(g, unit, &trip, 1)) caravan_send(g, unit, trip.city, trip.help); else printf("no trip\n"); }
    else if (!strcmp(what, "sites")) show_sites(unit);
    else printf("what is %s?\n", what);
}

static void talk(const char *what, int p)
{
    if (p < 1 || p >= g->player_count || g->players[0].relation[p] == UNMET) { printf("not met\n"); return; }
    if (!strcmp(what, "war")) { if (war_allowed(g, 0, p)) war_declare(g, 0, p, CAUSE_NONE); else printf("not yet\n"); }
    else if (!strcmp(what, "peace")) {
        int price = g->players[p].offers & 1 ? 0 : ai_peace_price(g, p, 0);
        printf("price %d\n", price);
        if (price == 0) peace_make(g, 0, p);
        else if (price > 0 && g->players[0].gold >= price) peace_buy(g, 0, p, price);
        g->players[p].offers &= ~1;
    } else if (!strcmp(what, "gift")) printf("%s\n", ties_give(g, 0, p) ? "given" : "no");
    else if (!strcmp(what, "ally")) { if (ties_ally_allowed(g, 0, p) && ai_accepts_ally(g, p, 0)) ties_ally_make(g, 0, p); else printf("no\n"); }
}

static void city_command(int c, const char *what, const char *rest)
{
    if (c < 0 || c >= g->city_count || g->cities[c].owner) { printf("no city %d of yours\n", c); return; }
    if (!strcmp(what, "make") || !strcmp(what, "then")) {
        char words[200], *save = NULL;
        snprintf(words, sizeof words, "%s", rest);
        int n = 0;
        if (*what == 'm') memset(t.queue[c], 0, QUEUE); else while (n < QUEUE && t.queue[c][n]) n++;
        for (char *w = strtok_r(words, " ,\n", &save); w && n < QUEUE; w = strtok_r(NULL, " ,\n", &save)) {
            int item = find_item(w);
            if (item) t.queue[c][n++] = item; else printf("what is %s?\n", w);
        }
        if (*what == 'm' || g->cities[c].item == ITEM_NONE) next_item(c);
    } else if (!strcmp(what, "buy")) printf("%s\n", city_buy(g, c) ? "bought" : "cannot buy");
    else if (!strcmp(what, "spot")) { int x, y; if (sscanf(rest, "%d %d", &x, &y) == 2) city_steer(g, c, (Point){x, y}); }
    else if (!strcmp(what, "can")) {
        for (int i = 1; i < 256; i++) if ((ITEM_IS_UNIT(i) || ITEM_IS_BUILDING(i) || ITEM_IS_WONDER(i) || ITEM_IS_PART(i)) && city_can_make(g, c, i)) printf("%s %d, ", item_name(g, 0, i), city_turns_to_make(g, c, i));
        printf("\n");
    } else show_city(c);
}

// For studying a rival, not for playing: all that it has.
static void peek(int p)
{
    const Player_State *o = &g->players[p];
    int count[UNIT_TYPES] = {0}, made = 0;
    for (int i = 0; i < g->unit_count; i++) if (g->units[i].active && g->units[i].owner == p) count[g->units[i].type] += unit_men(&g->units[i]);
    printf("%s (people %d): gold %d %+d, science %+d, stance %d marching %d target %s aim %d, government %s\n ", who(p), o->nature, o->gold, o->gold_rate, o->science_rate, o->stance, o->marching, o->target_city < g->city_count ? city_name(g, o->target_city) : "-", o->aim, GOVERNMENT[o->government % GOVERNMENTS].name);
    for (int k = 0; k < UNIT_TYPES; k++) if (count[k]) printf(" %s %d", unit_info(g, p, k)->name, count[k]);
    printf("\n ");
    for (int c = 0; c < g->city_count; c++) if (g->cities[c].owner == p) { made += city_production(g, &g->cities[c]); printf(" [%d people, makes %d, %s]", g->cities[c].population, city_production(g, &g->cities[c]), g->cities[c].item ? item_name(g, p, g->cities[c].item) : "-"); }
    printf("\n  makes %d in all\n", made);
}

// --- A rival in our seat ---

// It takes what is left of our turn: units that have moved and cities that are at work stay as they are.
static void rival_plays(void)
{
    g->players[0].human = 0;
    ai_start(g, 0);
    while (ai_step(g)) {}
    g->players[0].human = 1;
}

// What it would do now, without doing it.
static void show_plan(void)
{
    static Game was;
    was = *g;
    int events = g->event_count;
    rival_plays();
    const Player_State *me = &g->players[0], *old = &was.players[0];
    printf("plan: stance %d (was %d), target %s, aim %d, gold %d (was %d)\n", me->stance, old->stance, me->target_city < g->city_count ? city_name(g, me->target_city) : "none", me->aim, me->gold, old->gold);
    if (me->researching != old->researching && me->researching < TECHS) printf("  studies %s\n", TECHNOLOGIES[me->researching].name);
    if (me->focus != old->focus) printf("  focus %d\n", me->focus);
    for (int c = 0; c < g->city_count; c++) if (!g->cities[c].owner) {
        if (c >= was.city_count) printf("  founds a city at (%d,%d)\n", g->cities[c].center.x, g->cities[c].center.y);
        else if (g->cities[c].item != was.cities[c].item) printf("  c%d makes %s, not %s\n", c, item_name(g, 0, g->cities[c].item), was.cities[c].item ? item_name(&was, 0, was.cities[c].item) : "anything");
    }
    for (int i = 0; i < was.unit_count; i++) {
        const Unit *u = &was.units[i], *v = &g->units[i];
        if (!u->active || u->owner || !u->moves) continue;
        if (!v->active || v->type != u->type) printf("  unit %d %s is used up\n", i, unit_of(&was, u)->name);
        else if (v->at.x != u->at.x || v->at.y != u->at.y) printf("  unit %d %s (%d,%d) to (%d,%d)\n", i, unit_of(&was, u)->name, u->at.x, u->at.y, v->at.x, v->at.y);
    }
    for (int i = events; i < g->event_count; i++) tell(&g->events[i]);
    *g = was;
}

// How good is our place? Rivals play all seats from here to the end, many times, with other luck in battle.
#define PARTS 12
static void try_out(int games)
{
    int ends[PARTS][2], sums[6] = {0};
    fflush(stdout);
    for (int p = 0; p < PARTS; p++) {
        if (pipe(ends[p])) return;
        if (fork()) { close(ends[p][1]); continue; }
        int out[6] = {0};                       // games, won, by kind: land, capitals, space or League; turns
        static Game start;
        g->players[0].human = 0;
        start = *g;
        for (int i = p; i < games; i += PARTS) {
            *g = start;
            g->rng = start.rng * 2654435761u + (uint32_t)i * 2246822519u + 1;
            ai_start(g, 0);                     // the rest of this turn; then whole rounds
            while (ai_step(g)) {}
            TurnWork w;
            turn_start(g, &w);
            w.phase = TURN_RIVALS, w.index = 1;
            while (turn_step(g, &w)) {}
            while (!g->win_kind) game_end_turn(g);
            out[0]++, out[5] += g->turn;
            if (g->winner == 0) out[1]++, out[2] += g->win_kind == WIN_DOMINION || g->win_kind == WIN_CONQUEST, out[3] += g->win_kind == WIN_SPACE, out[4] += g->win_kind == WIN_LEAGUE;
        }
        if (write(ends[p][1], out, sizeof out) != sizeof out) _exit(1);
        _exit(0);
    }
    for (int p = 0; p < PARTS; p++) {
        int got[6] = {0};
        if (read(ends[p][0], got, sizeof got) == sizeof got) for (int i = 0; i < 6; i++) sums[i] += got[i];
        close(ends[p][0]);
    }
    while (wait(NULL) > 0) {}
    if (sums[0]) printf("tried %d: we win %d%% (land or capitals %d, space %d, League %d), turn %d\n", sums[0], sums[1] * 100 / sums[0], sums[2], sums[3], sums[4], sums[5] / sums[0]);
}

static void status(void)
{
    show_world();
    for (int c = 0; c < g->city_count; c++) if (!g->cities[c].owner) show_city(c);
    show_units(false);
}

int main(int argc, char **argv)
{
    if (argc < 2) return 1;
    FILE *f;
    if (argc > 5 && !strcmp(argv[2], "new")) {
        int world = atoi(argv[4]);
        game_setup_with(g, &(GameSetup){.seed = atoi(argv[3]), .players = 4, .humans = 1, .difficulty = atoi(argv[5]), .world = tool_world(world), .size = tool_size(world), .people = {argc > 6 ? atoi(argv[6]) : ANYONE, ANYONE, ANYONE, ANYONE}});
        g->now = 0;
    } else {
        if (!(f = fopen(argv[1], "rb")) || fread(&t, sizeof t, 1, f) != 1) { printf("no game there\n"); return 1; }
        fclose(f);
        map_size = g->size ? g->size : MAP_SIZE;
    }
    char line[256], a[32], b[32], rest[200];
    while (fgets(line, sizeof line, stdin)) {
        int n = 0, x = -1, y = -1;
        *a = *b = *rest = 0;
        if (sscanf(line, "%31s %n", a, &n) < 1 || *a == '#') continue;
        if (isdigit((unsigned char)*a) || ((*a == 'c') && isdigit((unsigned char)a[1]))) {
            bool city = *a == 'c';
            int k = 0;
            sscanf(line + n, "%31s %n", b, &k);
            snprintf(rest, sizeof rest, "%s", line + n + k);
            sscanf(rest, "%d %d", &x, &y);
            if (city) city_command(atoi(a + 1), b, rest); else unit_command(atoi(a), b, x, y);
            continue;
        }
        sscanf(line + n, "%199[^\n]", rest);
        sscanf(rest, "%d %d", &x, &y);
        if (!strcmp(a, "end")) { int turns = x > 0 ? x : 1; while (turns-- && !g->win_kind) { printf("-- turn %d\n", g->turn + 1); if (end_turn()) break; } }
        else if (!strcmp(a, "site") && t.site_count < QUEUE) t.sites[t.site_count++] = (Point){x, y};
        else if (!strcmp(a, "sites")) { if (!strcmp(rest, "clear")) t.site_count = 0; for (int i = 0; i < t.site_count; i++) printf("(%d,%d) ", t.sites[i].x, t.sites[i].y); printf("\n"); }
        else if (!strcmp(a, "first")) { char *save = NULL; int k = 0; memset(t.first, 0, QUEUE); for (char *w = strtok_r(rest, " ,", &save); w && k < QUEUE; w = strtok_r(NULL, " ,", &save)) { int item = find_item(w); if (item) t.first[k++] = item; else printf("what is %s?\n", w); } }
        else if (!strcmp(a, "map")) { int range = 7; sscanf(rest, "%*d %*d %d", &range); show_map((Point){x, y}, range); }
        else if (!strcmp(a, "units")) show_units(true);
        else if (!strcmp(a, "foes")) show_foes();
        else if (!strcmp(a, "study")) {
            char *save = NULL;
            memset(t.studies, 0, sizeof t.studies);
            int k = 0;
            for (char *w = strtok_r(rest, " ,", &save); w && k < TECHS; w = strtok_r(NULL, " ,", &save)) { int tech = find_tech(w); if (tech < TECHS) t.studies[k++] = tech + 1; else printf("what is %s?\n", w); }
            for (int i = 0; i < k; i++) if (tech_available(g, 0, t.studies[i] - 1)) { g->players[0].researching = t.studies[i] - 1; t.studies[i] = 0; break; }
        } else if (!strcmp(a, "techs")) { for (int i = 0; i < TECHS; i++) if (tech_available(g, 0, i)) printf("%s %d, ", TECHNOLOGIES[i].name, tech_turns(g, 0, i)); printf("\n"); }
        else if (!strcmp(a, "focus")) g->players[0].focus = x;
        else if (!strcmp(a, "rule")) { for (int i = 0; i < GOVERNMENTS; i++) if (named(GOVERNMENT[i].name, rest)) printf("%s\n", government_change(g, 0, i) ? "changing" : "cannot"); }
        else if (!strcmp(a, "war") || !strcmp(a, "peace") || !strcmp(a, "gift") || !strcmp(a, "ally")) talk(a, x);
        else if (!strcmp(a, "towns")) { for (int c = 0; c < g->city_count; c++) if (g->cities[c].owner && seen(g->cities[c].center)) printf("town %d %s of %s (%d,%d) people %d\n", c, city_name(g, c), who(g->cities[c].owner), g->cities[c].center.x, g->cities[c].center.y, g->cities[c].population); }
        else if (!strcmp(a, "plan")) show_plan();
        else if (!strcmp(a, "try")) try_out(x > 0 ? x : 96);
        else if (!strcmp(a, "let")) for (int turns = x > 0 ? x : 1; turns-- && !g->win_kind;) {     // it plays for us
            rival_plays();
            printf("-- turn %d\n", g->turn + 1);
            game_end_turn(g);
            bool stop = false;
            for (int i = 0; i < g->event_count; i++) stop |= tell(&g->events[i]);
            if (stop && y != 0) break;
        }
        else if (!strcmp(a, "peek")) { for (int p = 0; p < g->player_count; p++) peek(p); }
        else if (!strcmp(a, "status")) status();
        else printf("site x y (settlers go there), sites [clear], first a b.. (for new cities), plan, let [n] [0: do not stop], try [n], status, map x y [range], units, foes, towns, techs, study a b.., focus 0-2, rule name, war/peace/gift/ally p, end [n]\n<unit> go/attack/odds x y, found, sites, improve, post, road, rail, fort, hold, heal, auto, skip, up, join, live, trade\nc<city> make a b.., then a.., buy, spot x y, can\n");
    }
    if (g->win_kind) printf("GAME OVER turn %d: %s wins, kind %d\n", g->turn, who(g->winner), g->win_kind);
    if (!(f = fopen(argv[1], "wb")) || fwrite(&t, sizeof t, 1, f) != 1) { printf("could not save\n"); return 1; }
    fclose(f);
    return 0;
}
