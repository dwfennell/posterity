// Trades of goods, open borders, warnings, and what it costs to betray someone.
#include "world.h"
#include "../src/rules/ai.h"
#include "../src/rules/pacts.h"
#include "../src/rules/ties.h"
#include "../src/view/menu.h"
#include "../src/view/names.h"
#include "../src/view/player.h"
#include "../src/view/save_format.h"
#include "../src/view/slots.h"

static Player p;

// Three players in a row at peace. 0 has horses to spare, 1 has iron.
static void ready(void)
{
    world();
    g.player_count = 3;
    g.turn = 60;
    g.players[2] = g.players[1];
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) if (i != j) { g.players[i].relation[j] = PEACE; g.players[i].since[j] = 30; }
    for (int i = 0; i < 3; i++) g.players[i].nature = STONEKIN, g.players[i].gold = 100, settle_at(i, 8 + i * 12, 20);
    for (int y = 0; y < MAP_SIZE; y++) for (int x = 0; x < MAP_SIZE; x++) g.tiles[y][x].seen = 7;
    g.players[0].goods = g.deals[0].spare = 1 << GOOD_HORSES;
    g.players[1].goods = g.deals[1].spare = 1 << GOOD_IRON;
    g.players[0].human = 1;
    g.players[0].researching = K_POTTERY;
    for (int i = 1; i < 3; i++) while (ties_bond(&g, i, 0) != 1) ties_warm(&g, i, 0, ties_bond(&g, i, 0) < 1 ? 1 : -1);
    player_start(&p, &g);
    p.screen = SCREEN_MAP;
}

static void press(Input in) { player_update(&p, &g, in, 1 / 60.0f); for (int i = 0; i < 10; i++) player_update(&p, &g, (Input){0}, 1 / 60.0f); }

static int line_with(const char *words)
{
    for (int i = 0; i < p.menu.count; i++) if (strstr(p.menu.lines[i].text, words)) return i;
    return -1;
}

static void talk_to(int who) { p.talk = who; p.screen = SCREEN_TALK; p.menu.at = 0; press((Input){0}); }

static void choose_line(const char *words)
{
    int line = line_with(words);
    CHECK_MSG(line >= 0 && p.menu.lines[line].on, "%s", words);
    p.menu.at = line;
    press((Input){.a = true});
}

static void both_have_what_they_swap(void)
{
    ready();
    Trade t = pact_trade_for(&g, 0, 1);
    CHECK(t.gives == GOOD_HORSES && t.gets == GOOD_IRON && !player_holds(&g, 0, GOOD_IRON));
    talk_to(1);
    CHECK_MSG(strstr(p.menu.lines[line_with("Trade")].text, "your horses for iron"), "%s", p.menu.lines[line_with("Trade")].text);
    int before = ties_bond(&g, 1, 0);
    choose_line("Trade");
    CHECK(pact_trading(&g, 1, 0) && player_holds(&g, 0, GOOD_IRON) && player_holds(&g, 0, GOOD_HORSES) && player_holds(&g, 1, GOOD_HORSES));
    CHECK(pact_income(&g, 0) == 0 && ties_bond(&g, 1, 0) == before + 1);
    war_declare(&g, 2, 1, CAUSE_NONE);
    CHECK(pact_trading(&g, 0, 1));
    war_declare(&g, 1, 0, CAUSE_NONE);
    CHECK(!pact_trading(&g, 0, 1) && !player_holds(&g, 0, GOOD_IRON));
}

static void gold_makes_up_for_the_other(void)
{
    ready();
    g.deals[1].spare = 0;                                   // one iron mine: it keeps that
    Trade t = pact_trade_for(&g, 1, 0);
    CHECK(!t.gives && t.gets == GOOD_HORSES);
    pact_trade(&g, 0, 1);
    CHECK(pact_income(&g, 0) == TRADE_GOLD && pact_income(&g, 1) == -TRADE_GOLD && player_holds(&g, 1, GOOD_HORSES));
    int gold, science, less;
    player_income_under(&g, 0, GOV_CHIEFDOM, &gold, &science);
    pact_trade_end(&g, 0, 1);
    player_income_under(&g, 0, GOV_CHIEFDOM, &less, &science);
    CHECK(gold == less + TRADE_GOLD);
    CHECK(!pact_allowed(&g, 0, 1));                         // not again at once
    for (int i = 0; i < PACT_REST; i++) pacts_take_turn(&g);
    CHECK(pact_allowed(&g, 0, 1));
}

static void nobody_trades_what_it_lost(void)
{
    ready();
    pact_trade(&g, 0, 1);
    g.deals[0].spare = 0;
    pacts_take_turn(&g);
    CHECK(pact_trading(&g, 0, 1));                          // one is enough to go on
    g.players[0].goods = 0;
    pacts_take_turn(&g);
    CHECK(!pact_trading(&g, 0, 1) && !player_holds(&g, 0, GOOD_IRON));
    g.players[1].goods = g.deals[1].spare = 1 << GOOD_OIL;
    CHECK(pact_trade_for(&g, 0, 1).gets == GOOD_NONE);       // of no use to those who do not know what it is
}

static void goods_are_counted(void)
{
    ready();
    int city = 0;
    int found = 0;
    for (int y = 0; y < MAP_SIZE && found < 2; y++) for (int x = 0; x < MAP_SIZE && found < 2; x++)
        if (g.tiles[y][x].city == city && !g.tiles[y][x].density) {
            g.tiles[y][x].good = GOOD_HORSES, g.tiles[y][x].worked = true, found++;
            players_count_land(&g);
            CHECK_MSG(g.players[0].goods >> GOOD_HORSES & 1 && (g.deals[0].spare >> GOOD_HORSES & 1) == (found > 1), "%d", found);
        }
    CHECK(found == 2);
}

static void those_who_distrust_you_do_not_deal(void)
{
    ready();
    ties_warm(&g, 1, 0, -3);
    g.players[1].techs |= 1u << BORDER_TECH;
    talk_to(1);
    CHECK(!p.menu.lines[line_with("Trade")].on && strstr(p.menu.lines[line_with("Trade")].text, "trust"));
    CHECK(!p.menu.lines[line_with("Open borders")].on);
}

static void open_borders_let_both_through(void)
{
    ready();
    talk_to(1);
    CHECK(line_with("Open borders") < 0);                   // they are open already
    g.players[1].techs |= 1u << BORDER_TECH;
    CHECK(border_closed(&g, 1, 0));
    talk_to(1);
    choose_line("Open borders");
    CHECK(!border_closed(&g, 1, 0) && pact_lets_in(&g, 0, 1) && pact_lets_in(&g, 1, 0));
    Point in = {20, 22};
    while (land_holder(&g, in.x, in.y) != 1 && in.y > 0) in.y--;
    while (g.tiles[in.y][in.x].density) in.x++;
    CHECK(land_holder(&g, in.x, in.y) == 1);
    int guest = put(U_SWORDSMAN, 0, in.x, in.y);
    units_leave_shut_land(&g);
    CHECK(g.units[guest].at.x == in.x && g.units[guest].at.y == in.y);
    war_declare(&g, 0, 1, CAUSE_NONE);                      // no war from inside
    CHECK(at_war(&g, 0, 1) && land_holder(&g, g.units[guest].at.x, g.units[guest].at.y) != 1);
}

static void between_people_each_opens_its_own(void)
{
    ready();
    g.players[1].human = 1;
    g.players[0].techs |= 1u << BORDER_TECH, g.players[1].techs |= 1u << BORDER_TECH;
    pact_borders(&g, 0, 1);
    CHECK(!border_closed(&g, 0, 1) && border_closed(&g, 1, 0));
    pact_borders_end(&g, 0, 1);
    CHECK(border_closed(&g, 0, 1));
}

static void everyone_resents_a_betrayal(void)
{
    for (int trust = 0; trust < 2; trust++) {
        ready();
        if (trust) pact_trade(&g, 0, 1);
        int before = ties_bond(&g, 2, 0);
        CHECK(ties_betrays(&g, 0, 1) == trust);
        talk_to(1);
        CHECK((strstr(p.menu.lines[line_with("Declare war")].text, "resent") != NULL) == trust);
        war_declare(&g, 0, 1, CAUSE_NONE);
        CHECK_MSG(ties_bond(&g, 2, 0) == before - trust * BETRAYAL_GRUDGE, "%d after %d", ties_bond(&g, 2, 0), before);
    }
    ready();
    pact_trade(&g, 0, 1);
    city_add(&g.cities[0], B_LAUNCH);
    CHECK(!ties_betrays(&g, 1, 0));                         // to stop a winner is no shame
}

// Whoever means to stop you says so first, and then you have some turns.
static void a_warning_comes_before_the_war(void)
{
    ready();
    for (int i = 0; i < 8; i++) put(U_SWORDSMAN, 1, 14 + i, 32);
    ties_warm(&g, 1, 0, -2);
    city_add(&g.cities[0], B_LAUNCH);
    g.players[0].techs |= 1u << K_INDUSTRY;
    int told = -1, war = -1;
    for (int turn = 0; turn < 12 && war < 0; turn++) {
        game_end_turn(&g);
        for (int i = 0; i < g.event_count; i++) if (g.events[i].kind == EVENT_WARNED && g.events[i].who == 1 && g.events[i].other == 0) { CHECK(told < 0); told = turn; }
        if (at_war(&g, 1, 0)) war = turn;
    }
    CHECK_MSG(told >= 0 && war >= told + WARN_TURNS, "told %d, war %d", told, war);
}

static void rivals_ask_for_what_they_want(void)
{
    for (int yes = 0; yes < 2; yes++) {
        ready();
        pact_ask(&g, 1, 0, ASK_TRADE);
        press((Input){0});
        CHECK_MSG(p.screen == SCREEN_LETTER && p.offer == 1 && strstr(p.menu.info[0], "iron for your horses"), "%s", p.menu.info[0]);
        press(yes ? (Input){.a = true} : (Input){.b = true});
        CHECK(pact_trading(&g, 0, 1) == yes && (g.players[1].patience > 0) == !yes && !pact_asked(&g, 1, 0));
    }
}

static uint8_t memory[SAVE_SPACE];
static void from_memory(void *to, uint32_t at, uint32_t n) { memcpy(to, memory + at, n); }
static void to_memory(const void *from, uint32_t at, uint32_t n) { memcpy(memory + at, from, n); }

static void saves_keep_them(void)
{
    static Slots s;
    static Game back;
    ready();
    pact_trade(&g, 0, 1);
    slots_open(&s, (SaveMemory){from_memory, to_memory}, &back);
    CHECK(slots_write(&s, 0, &g) && slots_read(&s, 0, &back));
    CHECK(!memcmp(g.deals, back.deals, sizeof g.deals) && player_holds(&back, 0, GOOD_IRON));
}

int main(void)
{
    RUN(both_have_what_they_swap); RUN(gold_makes_up_for_the_other); RUN(nobody_trades_what_it_lost); RUN(goods_are_counted); RUN(those_who_distrust_you_do_not_deal);
    RUN(open_borders_let_both_through); RUN(between_people_each_opens_its_own); RUN(everyone_resents_a_betrayal); RUN(a_warning_comes_before_the_war);
    RUN(rivals_ask_for_what_they_want); RUN(saves_keep_them);
    return FINISH();
}
