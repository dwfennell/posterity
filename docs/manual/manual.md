<!--
The words of the Posterity manual. Edit this file, then run: python3 docs/manual/make_manual.py

# Heading          starts a new page
{LAST_TURN}        a number from game/src/rules/rules.h (see tables.c for the names)
{table soldiers}   a table made from the rules: soldiers, helpers, boats, planes, buildings, buildings-modern,
                   wonders, techs-early, techs-late, techs-modern, peoples, traits, own-units, own-buildings, governments, land
{sprites a b c}    a row of pictures from game/assets; {afloat a b c} the same on water
{faces a:Name b}    the same, larger and with a frame, for the leaders
{contents}         the list of pages
{screen}           the picture of the screen with numbers on it
![words](x.png)    a picture from docs/demo/shots
> words            a tip
-->

# Welcome

It starts with a fire on a hill and two families of settlers. You lead them from their first huts to the age of flight. Cities spread over the land by themselves. You choose where they stand, what they make, what your people learn, and whom they trust.

{contents}

> The game saves by itself when your turn begins, in one of three slots. To stop sooner, press L and choose *Save and leave*. Z on the title screen deletes a saved game.

# How to win

Five ways to win. Rivals can win too. From turn {STANDINGS_FROM}, a note every {STANDINGS_EVERY} turns ranks all you have met by land. An {WELL_AHEAD}% lead often wins.

## Dominion
Hold enough of all the land: {DOM_LAND}% of one land and {DOM_CONTINENTS}% of continents, or {DOM_LAND_LARGE}% and {DOM_CONTINENTS_LARGE}% of large ones. Among islands it is {DOM_ISLANDS}%, or {DOM_ISLANDS_LARGE}% when they are large. All land inside your borders counts. Hold it for {DOMINION_TURNS} more turns in all to win. Others worry before that.

## Conquest
Hold every capital, yours too: the first city of each people.

## The space race
Learn {LAUNCH_TECH} and build a Launch Site. Then any of your cities can make the three parts of a ship: the Engine ({ENGINE_TECH}), Guidance ({GUIDANCE_TECH}) and Life Support ({LIFE_TECH}). Each takes {PART_COST} production, and nothing can hurry it. With the third part the ship leaves, and you win when it arrives {SHIP_TURNS} turns later. Lose the city with the Launch Site before that, and it is all lost. See *Stopping a winner*. All but your friends come to stop you.

## The Trade League
Have trade offices in most foreign cities, and at least one with every other people. See *The Trade League*.

## Score
If nobody has won by turn {LAST_TURN}, the best score wins: 2 points a person, 1 a tile, {TECH_SCORE} a technology. Z then shows the history.

# The controller

| Button | What it does |
|---|---|
| **Stick** | Moves the cursor. With a unit, each push adds a step. They can walk past your own people, but not stop on them |
| **D‑pad** | Up and down: closer or further. Left and right: your cities |
| **A** | Goes the way you pointed, or attacks. Otherwise selects, shows orders, or opens a city |
| **B** | Takes back the last step, lets go, or goes back. Hold it to hurry your rivals |
| **R** | Next idle city, then next unit that needs orders, then *Next turn?* Press again to end the turn |
| **Z** | Soldiers dig in, others wait. Nobody selected: brings the cursor |
| **C buttons** | Look around the map |
| **L** | Opens the menu: your realm, the world, cities, rivals, wonders and help |
| **START** | Ends the turn at once, at any time |

## In a city

| Button | What it does |
|---|---|
| **A**, **R** | A makes the thing you chose. R buys it with gold |
| **Z**, **L** | Z lets the city choose for itself. L wakes units that hold there |
| **C buttons** | Pick where the city grows |
| **Left**, **right** | Turn to what is **Built** there, and back |

> Not sure what to do? Press R.

A turn asks by itself: what to study, idle cities, units, then *Next turn?* L has settings for this, the map and the sound.

# The screen

{screen}

1. **The turn**, out of {LAST_TURN}.
2. **Your gold**, and how much comes in each turn.
3. **What you are learning**, and how long it will take.
4. **News** from the last turn. Someone about to win sends more than that: a letter.
5. **A city**, how many people live there, and what it makes in how many turns. A star marks a capital.
6. **The land under the cursor**: what it is, what it gives and how well it protects. In a city, its size and whose it is.
7. **What you can do now.** The buttons have the colors of the controller. Point at any unit, yours or not, to see its *attack* (sword), *defense* (shield), *moves* (boot) and *health* (heart).

# Setup and the menu

Choose **New game**. Left and right change a line, and START begins.

- **Players** and **Rivals**: up to four in all.
- **You lead** and **Rival**: press A to see what each people is good at.
- **Difficulty**: Gentle, Fair or Hard. Rivals earn what you would. Easier ones choose worse. None attack you before turn {GRACE0} on Gentle, {GRACE1} on Fair and {GRACE2} on Hard.
- **Map type**, **size** and **number**: every number is a different world. Press A on it for a surprise.

**Hints** come up when something is new. Z turns them off, and Realm in the menu brings them back.

## The menu

Press L to open it. Left and right turn its pages. **Realm** has your research, trade, rule and *Save and leave*. **World** is a map of what you have seen. Z there shows your **history** as a chart. Of rivals it has only the land, until the end.

![Help: how near you are to each win](winning.png)

# Your first turns

1. **Found a city at once.** Select settlers, press A and choose *Found a city*. Beside a river or the sea is best. Small dots show what the land gives, and framed ones what your city would reach.
2. **Walk your other settlers a little way** and found a second one. City centers must be {CITY_SPACING} tiles apart, but more room is better.
3. **Choose what to learn.** Pottery and Bronze lead to a lot.
4. **Make a scout and some warriors.** The scout can explore by itself. The warriors stay home.
5. **Make workers.** Take them to marked land and press A.
6. **Make more settlers** as soon as a city has {SETTLER_CITY_MIN} people. They take {SETTLER_PEOPLE} of them along.
7. **Visit villages.** Each has a gift for the first to come.

> A city with no soldiers still defends itself, but not well. Keep at least one in each.

![The box tells what the land gives](land.png)

# The land

**A city's size**, beside its name, is how many people live there. Each works a tile and eats 1 food. They walk up to {FIELD_RANGE} tiles from the nearest house. All they can reach is yours, inside the colored lines. Point at a tile to see who works it.

{table land}

**A river** adds {RIVER_FOOD} food and {RIVER_TRADE} trade. With {RIVER_TECH}, it is as good as a road. **Water beside land** feeds people too: see *The sea*.

## Things worth finding

{sprites good0:Wheat good1:Horses good2:Iron good3:Saltpeter good4:Coal good5:Oil}

- **Wheat** gives 2 more food.
- **Horses** make all your riders {GOODS_SAVE}% cheaper.
- **Iron** does the same for swordsmen, pikemen and catapults.
- **Later ideas show more**, with the same saving: saltpeter ({SALTPETER_TECH}) for guns, coal ({COAL_TECH}) for factories and ironclads, oil ({OIL_TECH}) for tanks, planes and the newest ships.

Work the tile, or put a soldier in a fort on it, and it is yours.

# Workers

{sprites worker:Workers field0:Farm lumber0:Lumber mine0:Mine fishery:Fishery post:Post}

- **Improve the land.** {IMPROVE_TURNS} turns. A marker shows where people work.
- **Or build a trading post.** {POST_TRADE} trade instead of food or production, {POST_RIVER_TRADE} more on a river. Not on a beach.
- **Lay roads.** {ROAD_TURNS} turn a tile. Everyone goes twice as far, and a city earns {LINK_TRADE} trade for each city joined to it, up to {LINKS_MAX}. Rivers count as roads once you know {RIVER_TECH}.
- **Lay railroads** with Steam. {RAIL_TURNS} turns on a road, {RAIL_BARE_TURNS} elsewhere. You go {RAIL_TIMES} times as far on unbroken track. Others find only a road, until they take its city.
- **Build forts** with Masonry, castles with Feudalism. {FORT_TURNS} turns.
- **Help in town**: {HELP_PRODUCTION} production, from one team in each city.
- **Work by themselves**: they find jobs, and run from enemies.

![The orders for workers](orders.png)

# The sea

{afloat good6:Fish good7:Pearls galley:Galley}

A city by the sea has more to live on than its land. Its people **work the water beside land** like any other tile: {SEA_FOOD} food and {SEA_TRADE} trade, with nothing for workers to build.

- **Fish** give {FISH_FOOD} more food and **pearls** {PEARL_TRADE} more trade. With {FISHING_TECH} it is {FISHING_MORE} more again.
- **A Lighthouse** adds {LIGHTHOUSE_FOOD} food to every water tile that its city works. Only cities by the water can build one.
- **Enemy warships** stop the fishing where they lie, just as soldiers keep farmers off the fields.
- **Water is not land.** It does not count toward Dominion, and no houses stand on it. Once you know {PORT_TECH}, the water right beside your houses is closed to boats of strangers.

> Short of good land? Settle on the coast. Half of what the city reaches may be water, but nobody has to dig there.

# Crossing the sea

{afloat raft:A_raft caravan:Caravan worker:Workers war_galley:War_Galley}

Once you know {PORT_TECH}, **caravans and workers walk into the sea** and go on by raft, one tile for each move. Point at the water and press A, or send a caravan to a city abroad: it finds its own way. Workers cannot dig until they land.

Soldiers and settlers still need a boat.

> On a raft they cannot fight. An enemy ship takes them aboard if it has room, and sinks them if not. Send yours in peace, or with ships beside them.

![Caravans on their way over the sea](coast.png)

# How cities grow

{sprites huts0:Huts houses0:Houses dense0:Town brick_dense1:Industry modern_dense1:Radio}

Enough spare food brings one more person, and the city builds.

- **Out**: new houses on new land. More land to work and hold means more trade, and counts toward Dominion. **Best early on.**
- **Up**: taller houses on the land you have. **Best when** a river, a resource or a good farm is next in line.

Both cost the same food. People with no land make {CRAFT_PRODUCTION} production and {CRAFT_TRADE} trade in town.

On the city screen, **white outlines** show the land its people work, **gold plus signs** where new houses can go, and **gold arrows** houses that can go up: two of their sides must be built up. Pick one with C, and the city goes on that way.

**Rivers, resources and improved land** are built on last, unless you pick them.

## Room for people

A city has room for {CONTENT_BASE} people, and more with:

- each city joined to it by road or river: {CONTENT_LINK} more, for up to {LINKS_MAX} cities
- a temple: {CONTENT_TEMPLE} more
- walls or a monument: {CONTENT_LANDMARK} more each

Without an aqueduct it stops at {DRY_POPULATION}, whatever else it has. A full city stops growing, and says what would help. Its **Built** page adds it all up.

# What cities make

A city makes one thing at a time. Open it, choose, and it tells you how many turns that takes.

- **In a hurry?** Buy it: {BUY_FEE} gold, and {BUY_GOLD} more for each production still missing. For wonders it is {BUY_WONDER}.
- **Work left over** goes into the next thing, up to a turn of it.
- **Nothing to make?** Choose *Wealth*. Half of what the city makes becomes gold.
- **No land left to work?** People make things in town instead: {CRAFT_PRODUCTION} production and {CRAFT_TRADE} trade each.
- **Making settlers?** They wait until {SETTLER_CITY_MIN} people live there.
- **Too many cities?** Press Z, and a city chooses for itself.

![A city and what it can make](city.png)

> Cities that touch trade with each other: {TOUCHING_TRADE} more trade for each neighbor.

# Buildings

Each city can have one of each. Some cost gold every turn.

{table buildings}

- **Room** is for people: see *How cities grow*.
- **A power plant** needs coal or oil, held anywhere.
- **A hospital** lets a city grow with {HOSPITAL_GROWTH}% less food, and heals units at rest in it.
- **A stock exchange** needs a bank in its city, and **a research lab** a university.

Later ones are under *The modern age*. What is gray says what it still needs.

# Gold and learning

Trade becomes gold and science. Press L and change *Trade* to choose how much becomes gold: *balanced* is {GOLD0}%, *gold* is {GOLD1}% and *science* is {GOLD2}%. The rest is science. The numbers change at once, so you can compare.

## What costs gold

- Some buildings, each turn.
- Soldiers, scouts, boats and planes: 1 gold a turn for each one past {FREE_UNITS} for each city you have.

When the gold runs out, your cheapest soldiers leave. With none left, a building is sold.

## The technology tree

Choose anything you like, even far away. The game shows what to learn first. Some ideas have a prize for whoever is first.

![The tree shows what each idea gives](tree.png)

> Each player can have up to {UNIT_LIMIT} units.

# Technologies

{table techs-early}

# Later technologies

{table techs-late}

# The modern age

{table techs-modern}

# Modern buildings

{table buildings-modern}

**Flak Guns** protect their city from planes, and **Missile Shields** from nukes: see *Planes* and *Nukes*.

# Soldiers

{table soldiers}

**Range 2** units shoot from two tiles away and are not hurt when they do.

# Boats

{table boats}

**Frigates, ironclads and battleships shell the shore** from two tiles away: cities, and soldiers even in forts. They wear a city down for the soldiers who land. Rivals do this to you, too.

Walk onto a galley or galleon to board it. To land, point the boat at the shore and press A. Boarding and landing take the rest of the turn. A galley has room for {GALLEY_ROOM} units, a galleon for {GALLEON_ROOM} and a transport for {TRANSPORT_ROOM}. If it sinks, everyone aboard is lost. **Beside one of your cities**, boats can become newer ones for gold: galleys become galleons, then transports. War galleys become frigates, ironclads and at last battleships.

# Planes

{table planes}

Planes live in your cities, up to {CITY_PLANES} in each, and on carriers, up to {CARRIER_ROOM}. They fly once a turn. Point with the stick and press A:

- **At an enemy** to strike and come home. A bomber can wear a city down, but only soldiers can take it.
- **At another city or carrier of yours** to move there.
- **Anywhere else** to look around.

**They shoot back.** Fighters rise against planes within {FIGHTER_GUARDS} tiles of their base, even when they hold. Flak guns protect {FLAK_REACH} tiles around a city's center. Riflemen, tanks and modern warships shoot at planes that strike them. If a city falls or a carrier sinks, its planes are lost.

**Stealth bombers** fear only fighters: no gun can hit them. Each hit on a Launch Site delays a ship on its way by {SHIP_SET_BACK} turn.

# Nukes

{sprites nuke stealth armor}

Learn {LAUNCH_TECH} to build one. It takes {NUKE_COST} production, and gold cannot hurry it. It waits in a city like a plane, and flies once.

## Where it falls

- Everyone within a tile dies, yours too, and farms, roads and forts are gone.
- A city loses half its people, its Walls and many buildings. It is open to attack, but a soldier must still walk in.
- A ship on its way is delayed {NUKE_SET_BACK} turns, if that is where its Launch Site stands.

## What it costs you

All your alliances end, and everybody will hate you, even if the nuke is stopped.

## Missile Shields

A Missile Shield stops {SHIELD_PERCENT}% of the nukes that fall within {FLAK_REACH} tiles of its city's center. For whoever holds the wonder *Sky Command*, it is {COMMAND_PERCENT}%. Point at a place, and the bar below shows the chance before you press A.

> Rivals use nukes only to stop a ship on its way. If you send one, build a shield first.

# Helpers

{table helpers}

> **Capture** enemy helpers: in a war, walk a soldier onto them. Settlers become workers. Yours can be captured, too.

# Fighting

Point at an enemy, and the bar below shows your chance to win. Press A to attack, or B to think again. Whoever comes from further away stops beside the enemy first.

Everyone has {HEALTH} health. The two sides trade blows until one is gone. A hurt soldier is weaker: {HURT_PERCENT}% for each point lost. An attack ends that unit's turn.

## What helps

| | |
|---|---|
| Forest or hills | +{COVER_PERCENT}% defense |
| River | +{RIVER_PERCENT}% defense |
| Houses of your own city | +{HOUSES_PERCENT}% defense |
| Digging in (Z) | +{FORTIFY_PERCENT}% defense |
| Fort, or castle | +{FORT_PERCENT}%, or +{CASTLE_PERCENT}% defense |
| City walls, at the center | +{WALLS_PERCENT}% defense |
| Spearmen and pikemen against riders | +{SPEAR_PERCENT}% defense |
| Siege weapons against a city center or fort | +{SIEGE_PERCENT}% attack |
| Veterans, or the elite | +{VETERAN_PERCENT}%, or +{ELITE_PERCENT}% both ways |

**Experience.** Soldiers learn from each fight they win, attacking or defending. {VETERAN_WINS} wins make a veteran, with one gold chevron on the map, and {ELITE_WINS} make an elite, with two. Barracks train veterans from the start.

**Older soldiers** can become newer ones for gold, in one of your cities. They keep their experience.

**To heal**, stay still: {HEAL_CITY} health a turn in your city or a fort, {HEAL_FIELD} anywhere else. A hospital heals you fully in one turn.

# Squads, sieges and raiders

**Three soldiers of a kind side by side can form a squad** once you know Feudalism. It fights {SQUAD_PERCENT}% better, shots hurt it half as much, and it takes up one tile. It costs as much as three.

**To take a city**, beat the soldier at its center, then the townsfolk, who fight better the more their people know. Catapults, cannon and artillery wear them down. Someone has to walk in. The city loses its walls, a quarter of its people and perhaps some buildings.

**Soldiers on enemy houses burn them down.** They bring home {PLUNDER_GOLD} gold for each. Meet them outside the town.

![War at the gates](war.png)

## Villages and camps

**A village** gives the first to come {VILLAGE_GOLD} gold, {VILLAGE_SCIENCE} science, a map of the land around it, or soldiers.

**A camp** sends raiders, from turn {QUIET0} on Gentle, {QUIET1} on Fair and {QUIET2} on Hard. Beat its guard and walk in: that ends the camp, and earns {CAMP_GOLD} gold.

# Peoples

Every people has two traits. The first is what they are best known for, and it decides how they treat others as rivals. But both show in a rival's land and army: farms, trading posts, forts or riders.

{table peoples}

Nobody has to play the way their people do. But a trait used early goes a long way.

# Their leaders

{faces face0:Warchief_Brenna face1:Captain_Oru face2:Elder_Elmsworth}

{faces face3:Master_Durn face4:Queen_Maris face5:Lady_Ysolde}

{faces face6:Mother_Selu face7:Marshal_Corvin face8:Keeper_Ilan}

{faces face9:Rider_Saiva face10:Maker_Odile face11:Steward_Liro}

They stand in the order of the table before this page, from the Ashfolk to the Highterrace.

# Traits

Every people has two of these. A trait does the same for everyone who has it, whoever plays them.

{table traits}

## Only theirs

Every people also makes **one unit** and **one building** in a way of its own. It takes the place of the common kind, needs the same or less, and does everything that one does.

Take a city and its building becomes the common kind again. So do workers that you seize.

# Units of their own

{table own-units}

# Buildings of their own

{table own-buildings}

# Governments

Everyone starts as a Chiefdom. Change on the **Rule** page of the menu, once you know how. It shows what each would do for your gold and science now.

{table governments}

Each change brings {UNREST_TURNS} turns of unrest, when nothing is made or learned.

Soldiers beyond the free ones cost gold every turn. Each city keeps {FREE_UNITS} for nothing, or {LARGE_ARMY} under Communism and Fascism. A Republic and a Democracy pay for every one.

> The last three belong to the modern age. Pick the one that fits how you mean to win: Democracy to learn and earn, Communism to build, Fascism to conquer.

# Wonders

There is one of each in the world, and one to a city. They work for whoever holds it. If someone else is first, what you made becomes gold.

{table wonders}

# Great people and borders

Temples, monuments, libraries and universities each earn 1 renown a turn, and wonders {WONDER_RENOWN}. At {GREAT_FIRST} renown a great person is born. Each one after that needs {GREAT_STEP} more than the last.

Bring them to one of your cities. They can do one great thing, once: **study**, **build** or **trade**. The later in the game, the more it is worth. They cannot work on the parts of a ship.

## Closed borders

Your land is all that your cities can reach, and colored lines show where it ends. Nobody else can found a city there. At first anyone at peace may cross it. Once a people knows {BORDER_TECH}, its land is closed: strangers are sent out, and nobody comes in.

- **Friends and allies** may walk through, and so may those you agreed on **open borders** with.
- **Caravans** always may.
- **At sea**, the water right beside a people's houses is theirs too, once they also know {PORT_TECH}. Boats of strangers stay out of it.
- **In a war** no border holds.

It works both ways. Learn {BORDER_TECH}, and nobody can walk an army up to your cities in peace, or settlers past them.

## Why there are wars

Rivals fight for a reason, and the letter that declares the war says which: cities too close together, room to grow, an old grudge, your weakness, your success, or gold from someone who wants help against you. Leaders remember the worst and the best that you did to them, and tell you when you talk.

# Caravans

Learn Currency, make a caravan and choose a city.

- **Trade** pays {TRADE_BASE} gold and {TRADE_STEP} more for each tile from home, up to {TRADE_FAR} tiles. Cities of other peoples pay {TRADE_ABROAD}% more, but only in peace.
- **Trade offices** open with the first caravan to a foreign city. Each turn of peace, one pays you {OFFICE_GOLD} gold and the city's owner {OFFICE_HOST_GOLD}. From then on caravans bring only half there. Whoever takes the city shuts all its offices. The **World** page names one that you have no office in yet.
- **Over the sea** they go by themselves once you know {PORT_TECH}. Keep them away from enemy warships.
- **Repeat trips** keeps a caravan going. It comes home, waits, and sets out again every {TRIP_EVERY} turns, for {TRIP_PAYS}% of the gold. *Wake up* ends that.
- **Help a wonder**, and it adds {CARAVAN_COST} production to one that your city is building.

![A caravan and where it could go](caravan.png)

# The Trade League

Learn {LEAGUE_TECH}, and lead the trade of the whole world:

- open trade offices in **{LEAGUE_PERCENT}% of all foreign cities**, and at least {LEAGUE_LEAST}
- **one or more with every other people** still in the game

Lead for {LEAGUE_TURNS} turns in all, and you win. They need not be in a row.

![Rivals in the menu shows how you stand](league.png)

**War shuts offices** until there is peace. So one people at war with you holds you up, and the menu says who is missing. If you lose the lead, you lose a turn of it every {LEAGUE_FADES}.

**Others worry** when you take the lead. After {LEAGUE_NEAR} turns, all but friends may attack. Good friends, swaps and open borders keep your offices open longer than any army.

# Rivals and friends

You are at peace with everyone you meet. For {TRUCE_TURNS} turns after that, or after a war, a treaty holds.

**Rivals** in the menu tells who is stronger, how they feel and, from turn {AIM_SHOWS}, how each hopes to win. Press A to talk to one:

- **Give a gift.** They like you more for a while, up to a point. Tidewardens may send you one.
- **Alliance.** Someone friendly may agree. They fight whoever attacks you, until you are about to win. One ally each, and never one you left. Leaving starts a treaty.
- **Make peace.** Those tired of the war ask nothing. Others name a price, which falls as the war goes on.
- **Ask to join a war.** They may, if you are strong together.
- **Declare war.** On anyone, once the treaty has run out.

**Feelings** differ in every game. Gifts and a shared enemy help. Attacks, refusals, an army near their cities, or a new city less than {CROWD_TILES} tiles from theirs hurt. *Someone friendly never attacks you,* even when you are about to win. Others will.

**A demand for gold** often comes before war. Pay for a new treaty, or risk it. They may not dare if you look strong. Ashfolk never ask.

![Talking to a friendly rival](talk-close.png)

# Agreements

Talk to a people at peace with you to agree on these. Rivals ask you too, and agree among themselves. War ends all of it.

## Trading goods
Whoever holds the same resource twice can spare one. Swap yours for one that you lack, and both of you have both. With nothing to swap, {TRADE_GOLD} gold a turn makes up for it. It lasts as long as both sides want it and still hold what they give. Those who trade like each other better, and think twice about a war.

## Open borders
You walk through their land and they through yours, whatever {BORDER_TECH} says. They agree if they trust you and no army of yours stands near their cities. Before a war, all guests go home.

After either of these ends, there is no new one for {PACT_REST} turns.

## Your good name
Attack a people that trades with you, opened its borders to you or counts you a friend, and **everyone else likes you less**. So does leaving an ally. The menu says so before you choose. Nobody minds if it stops a winner.

## Warnings
A rival that will not let you win says so first. You have {WARN_TURNS} turns or more before it comes. Win it over, or get your walls ready.

> Between two players, resources and alliances are not in the menu. Open borders are: each opens their own.

# Stopping a winner

Everyone hears when somebody is close to winning. You still have some turns.

## They hold the land
Take a city or two. Below {DOM_LAND}% of one land, or what your kind of world needs, their count stops.

## Their ship is on its way
Take the city with the Launch Site, and the ship is lost. To win time, bomb it: {SHIP_SET_BACK} turn for each hit of a stealth bomber, {NUKE_SET_BACK} for a nuke, but {SHIP_LOSES_MOST} at most for one ship.

## They lead the Trade League
Declare war, and ask your friends to. That shuts the trade offices they have in your cities.

## They hold the capitals
Keep your own well guarded, or take one back.

> Before the end, see who is ahead: the note every {STANDINGS_EVERY} turns tells you.

# Good advice

- **Settle early.** Good land goes fast, and land is what most games are about.
- **Join your cities by road or river.** They hold more people, and soldiers arrive in time.
- **Mix your army.** Spearmen to stand, catapults to break walls, swordsmen to walk in.
- **Hold a pass.** A fort on a hill with one good soldier in it can hold up an army.
- **Keep some gold.** It buys walls on the day you need them.
- **Look at the Rivals screen** between the notes on how the world stands. Someone may be close to winning.

## Playing together

Up to four people can play on one console, with rivals in the seats left over. Share one controller, or use one each.

You take turns. In between, the screen hides the map until the next player presses A. You get all the news you missed.

> Peace between two players needs a yes from both.

{sprites huts0 warrior galley houses0 knight castle ironclad}

## About this game

Posterity is an independent homebrew game, made with libdragon. It is not made, licensed or endorsed by Nintendo. Nintendo 64 is a trademark of Nintendo.
