#include "world.h"
#include "../src/rules/government.h"
#include "../src/rules/players.h"
#include "../src/view/book_pages.h"

static int home;
static void start(void)
{
    world();
    home = settle_at(0, 12, 12);
    settle_at(1, 30, 30);
    g.now = 0;
    g.cities[home].trade = 200;
}

// What the page promises is what comes.
static void the_forecast_comes_true(void)
{
    static RulePage page;
    for (int kind = GOV_CHIEFDOM; kind < GOVERNMENTS; kind++) {
        start();
        for (int i = 0; i < 9; i++) put(U_WARRIOR, 0, 5 + i, 20);
        g.cities[home].trade = 200;
        player_count_income(&g, 0);
        int gold = g.players[0].gold_rate, science = g.players[0].science_rate;
        rule_page(&g, kind, &page);
        CHECK(page.gold[0] == gold && page.science[0] == science && page.same == (kind == GOV_CHIEFDOM));
        g.players[0].government = kind;
        player_count_income(&g, 0);
        CHECK_MSG(page.gold[1] == g.players[0].gold_rate && page.science[1] == g.players[0].science_rate, "%s: %d gold and %d science, not %d and %d", GOVERNMENT[kind].name,
                  g.players[0].gold_rate, g.players[0].science_rate, page.gold[1], page.science[1]);
        if (kind == GOV_DEMOCRACY) CHECK(page.science[1] > science);
    }
}

static void each_government_says_where_it_stands(void)
{
    static RulePage page;
    start();
    g.players[0].techs = 1u << GOVERNMENT[GOV_REPUBLIC].tech;
    rule_page(&g, GOV_REPUBLIC, &page);
    CHECK(page.rows[GOV_CHIEFDOM].state == RULE_NOW && page.rows[GOV_REPUBLIC].state == RULE_OPEN && page.rows[GOV_MONARCHY].state == RULE_LOCKED);
    CHECK(!strcmp(page.rows[GOV_MONARCHY].tag, TECHNOLOGIES[GOVERNMENT[GOV_MONARCHY].tech].name));
    CHECK(government_change(&g, 0, GOV_REPUBLIC));
    rule_page(&g, GOV_REPUBLIC, &page);
    CHECK(page.rows[GOV_REPUBLIC].state == RULE_COMING);
}

// Nobody learns here about those they have not met.
static void strangers_are_not_on_the_bars(void)
{
    WinBar ways[WAYS_TO_WIN];
    start();
    g.land = 1000, g.players[0].land = 100, g.players[1].land = 400;
    g.players[0].relation[1] = g.players[1].relation[0] = UNMET;
    win_bars(&g, ways);
    CHECK(ways[0].rival == NOBODY && ways[0].best == 0 && ways[0].percent == 1000 / players_dominion(&g));
    g.players[0].relation[1] = g.players[1].relation[0] = PEACE;
    win_bars(&g, ways);
    CHECK(ways[0].rival == 1 && ways[0].best == 4000 / players_dominion(&g));
}

static void a_wonder_says_whose_it_is(void)
{
    WonderCard card;
    start();
    wonder_card(&g, W_WALL, &card);
    CHECK(card.holder == NOBODY && !card.open && strstr(card.state, "Needs"));
    g.wonders[W_WALL] = 1 + home;
    wonder_card(&g, W_WALL, &card);
    CHECK(card.holder == 0 && !strcmp(card.state, "Yours"));
}

int main(void)
{
    RUN(the_forecast_comes_true); RUN(each_government_says_where_it_stands); RUN(strangers_are_not_on_the_bars); RUN(a_wonder_says_whose_it_is);
    return FINISH();
}
