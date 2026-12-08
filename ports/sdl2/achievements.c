/**
 *    Name:        achievements.c
 *    Description: the achievements (achievements.h)
 *    Version:     0.1.0 (draft)
 *    Created:     08-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "achievements.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

const achievement achievements[ACH_COUNT] = {
	{ "area1", "AREA 1 CLEAR", "CLEAR AREA 1" },
	{ "area2", "AREA 2 CLEAR", "CLEAR AREA 2" },
	{ "area3", "AREA 3 CLEAR", "CLEAR AREA 3" },
	{ "area4", "AREA 4 CLEAR", "CLEAR AREA 4" },
	{ "area5", "AREA 5 CLEAR", "CLEAR AREA 5" },
	{ "area6", "AREA 6 CLEAR", "CLEAR AREA 6 WITH THE CROSS" },
	{ "loop1", "AN ILLUSION", "BEAT ASTAROTH IN THE 1ST LOOP" },
	{ "true_end", "THE TRUE END", "BEAT ASTAROTH IN THE 2ND LOOP" },
	{ "cross", "THE SECRET WEAPON", "TAKE THE CROSS" },
	{ "no_effect", "HAS NOT EFFECT", "END AREA 6 WITHOUT THE CROSS" },
	{ "one_credit", "ONE CREDIT", "1ST LOOP WITHOUT CONTINUES" },
	{ "one_credit_all", "ONE CREDIT CLEAR", "BOTH LOOPS WITHOUT CONTINUES" },
	{ "untouchable", "UNTOUCHABLE", "CLEAR AN AREA WITHOUT DYING" },
	{ "perfect_loop", "PERFECT LOOP", "1ST LOOP WITHOUT DYING" },
	{ "boxers", "IN HIS BOXERS", "CLEAR AN AREA WITHOUT ARMOUR" },
	{ "frog", "CROAK!", "BE TURNED INTO A FROG" },
	{ "lance_only", "TRUE KNIGHT", "AREAS 1 TO 5 WITH THE LANCE ONLY" },
	{ "armoury", "ARMOURY", "HOLD ALL 5 WEAPONS IN A GAME" },
	{ "red_arremer", "RED DEVIL", "BEAT A RED ARREMER" },
	{ "hard", "VERY DIFFICULT", "1ST LOOP AT THE HARDEST DIP" },
	{ "extend", "EXTRA LIFE", "EARN AN EXTRA LIFE" },
	{ "score100k", "100,000", "SCORE 100,000 POINTS" },
	{ "score500k", "500,000", "SCORE 500,000 POINTS" },
	{ "score1m", "1,000,000", "SCORE 1,000,000 POINTS" },
};

/* the objects' records (symbols.txt: 40 of 0x30 bytes from 0880; +3 the state, 2 dying; +0x15 the type) */
#define OBJECTS 40u
#define OBJECT_FIRST 0x0880u
#define OBJECT_BYTES 0x30u
#define TYPE_RED_ARREMER 0x05u   /* object_red_arremer (object_handlers' entry 5) */
#define TYPE_ASTAROTH 0x0Du
#define STATE_DYING 2u

#define WEAPON_LANCE 1u
#define WEAPON_CROSS 3u
#define WEAPONS 5u

/* what a player did since the game began (a two players' game: each its own, by <$27) */
typedef struct run
{
	int continued;
	int died;                /* in the game */
	int died_in_area;        /* since the last area cleared */
	unsigned weapons;        /* the weapons held, a bit each (<$73) */
} run;

static char file_path[1300];
static char dates[ACH_COUNT][11];
static int queue[ACH_COUNT * 2];
static int queue_in, queue_out;
static int check_mode;
static int tainted;              /* the game on (or the next) earns nothing */
static int game_was_on;
static run runs[2];
/* the last VBLANK's, to see what changed (valid: same game, same player, played) */
static int last_valid;
static unsigned last_player, last_phase, last_lives, last_player_state, last_astaroth;
static uint8_t last_object_state[OBJECTS];

static void save(void)
{
	if (check_mode || !file_path[0])
		return;
	FILE *file = fopen(file_path, "w");
	if (!file)
		return;
	fputs("; Makaimura Recomp's achievements: when each was earned\n[achievements]\n", file);
	for (int i = 0; i < ACH_COUNT; i++)
		if (dates[i][0])
			fprintf(file, "%s = %s\n", achievements[i].id, dates[i]);
	fclose(file);
}

void achievements_open(const char *path)
{
	snprintf(file_path, sizeof(file_path), "%s", path);
	memset(dates, 0, sizeof(dates));
	FILE *file = check_mode ? NULL : fopen(path, "r");    /* (a check's run starts with none: the same each time) */
	if (!file)
		return;
	char line[256];
	while (fgets(line, sizeof(line), file))
	{
		char id[64], date[32];
		if (line[0] == ';' || line[0] == '[' || sscanf(line, " %63[^ =] = %31s", id, date) != 2)
			continue;
		for (int i = 0; i < ACH_COUNT; i++)
			if (!strcmp(id, achievements[i].id))
				snprintf(dates[i], sizeof(dates[i]), "%s", date);
	}
	fclose(file);
}

void achievements_check_mode(void)
{
	check_mode = 1;
}

void achievements_taint(void)
{
	tainted = 1;
}

void achievements_reset(void)
{
	game_was_on = 0;
	last_valid = 0;
	tainted = 0;
}

int achievements_next_earned(void)
{
	if (queue_out == queue_in)
		return -1;
	const int id = queue[queue_out];
	queue_out = (queue_out + 1) % (int)(sizeof(queue) / sizeof(queue[0]));
	return id;
}

const char *achievements_date(int id)
{
	return id >= 0 && id < ACH_COUNT && dates[id][0] ? dates[id] : NULL;
}

int achievements_earned_count(void)
{
	int count = 0;
	for (int i = 0; i < ACH_COUNT; i++)
		count += dates[i][0] != 0;
	return count;
}

static void earn(int id)
{
	if ((tainted && !check_mode) || dates[id][0])
		return;
	const time_t now = time(NULL);
	const struct tm *local = localtime(&now);
	if (!local || !strftime(dates[id], sizeof(dates[id]), "%Y-%m-%d", local))
		snprintf(dates[id], sizeof(dates[id]), "%s", "?");
	queue[queue_in] = id;
	queue_in = (queue_in + 1) % (int)(sizeof(queue) / sizeof(queue[0]));
	save();
}

/* the hit that kills Astaroth (speedrun.c's): his record (<$A5 - 0x10, while <$A4 says he is on) dying */
static unsigned astaroth_beaten(const uint8_t *ram)
{
	if (!ram[0xA4])
		return 0;
	const unsigned record = (unsigned)(ram[0xA5] << 8 | ram[0xA6]) - 0x10;
	if (record < 0x0500 || record + 0x30 > 0x1E00)
		return 0;
	return ram[record + 0x15] == TYPE_ASTAROTH && ram[record + 3] == STATE_DYING;
}

/* the score, its 4 BCD bytes */
static unsigned long score(const uint8_t *ram)
{
	unsigned long value = 0;
	for (unsigned i = 0; i < 4; i++)
		value = value * 100 + (ram[0x68 + i] >> 4) * 10 + (ram[0x68 + i] & 15);
	return value;
}

/* an area's end (stage_phase 2, or Astaroth's death in the last room) */
static void area_cleared(const uint8_t *ram, run *r)
{
	if (!r->died_in_area)
		earn(ACH_UNTOUCHABLE);
	if (ram[0xAC])
		earn(ACH_BOXERS);
	r->died_in_area = 0;
}

static void remember(const uint8_t *ram)
{
	last_player = ram[0x27] & 1;
	last_phase = ram[0x08];
	last_lives = ram[0x60];
	last_player_state = ram[0x503];
	last_astaroth = astaroth_beaten(ram);
	for (unsigned i = 0; i < OBJECTS; i++)
		last_object_state[i] = ram[OBJECT_FIRST + i * OBJECT_BYTES + 3];
	last_valid = 1;
}

void achievements_vblank(const uint8_t *ram, uint64_t frame)
{
	(void)frame;
	const int game_on = ram[0x28] != 0 && ram[0x02] == 2;
	if (!game_on)
	{
		if (game_was_on)
			tainted = 0;    /* (the game over: the next one counts, unless it is tainted too) */
		game_was_on = 0;
		last_valid = 0;
		return;
	}
	if (!game_was_on)
		memset(runs, 0, sizeof(runs));
	game_was_on = 1;
	const unsigned player = ram[0x27] & 1;
	run *r = &runs[player];
	const unsigned step = ram[0x05];
	if (step == 4)
		r->continued = 1;    /* play_continue: "CONTINUE PLAY ?", its credit spent or the game over */
	/* the stage played (game_step 1), the same player's as the last VBLANK's (players_swap exchanges 0060-008F) */
	if (step != 1 || !last_valid || player != last_player)
	{
		if (step == 1)
			remember(ram);
		else
			last_valid = 0;
		return;
	}
	const unsigned phase = ram[0x08], stage = ram[0x72], loop = ram[0x7F];
	const unsigned weapon = ram[0x73], lives = ram[0x60];
	if (phase == 1 && weapon < WEAPONS)
	{
		r->weapons |= 1u << weapon;
		if (weapon == WEAPON_CROSS)
			earn(ACH_CROSS);
		if (r->weapons == (1u << WEAPONS) - 1)
			earn(ACH_ARMOURY);
	}
	if (lives < last_lives)
		r->died = r->died_in_area = 1;    /* player_died_count's DEC */
	else if (lives == last_lives + 1 && phase == 1 && last_phase == 1)
		earn(ACH_EXTEND);                 /* (a continue's lives come in step 4, a game's start in step 0) */
	if (phase == 2 && last_phase != 2 && stage < 6)
	{
		/* stage_cleared: the sixth area's end sends the player back without the cross (7129) */
		if (stage < 5)
			earn(ACH_AREA1 + (int)stage);
		else
			earn(weapon == WEAPON_CROSS ? ACH_AREA6 : ACH_NO_EFFECT);
		/* (the lance alone can go no further: only the cross ends the sixth area and hurts Astaroth, EE91) */
		if (stage == 4 && loop == 0 && r->weapons == 1u << WEAPON_LANCE)
			earn(ACH_LANCE_ONLY);
		area_cleared(ram, r);
	}
	const unsigned beaten = astaroth_beaten(ram);
	if (beaten && !last_astaroth && stage == 6)
	{
		area_cleared(ram, r);
		if (loop == 0)
		{
			earn(ACH_LOOP1);
			if (!r->continued)
				earn(ACH_ONE_CREDIT);
			if (!r->died)
				earn(ACH_PERFECT_LOOP);
			if ((ram[0x41] & 0x60) == 0x60)
				earn(ACH_HARD);    /* <$41 DSW2 inverted: bits 5-6 both on, "very difficult" (MAME's gng.cpp) */
		}
		else if (loop == 1)
		{
			earn(ACH_TRUE_END);
			if (!r->continued)
				earn(ACH_ONE_CREDIT_ALL);
		}
	}
	if (phase == 1 && ram[0x503] == 4 && last_player_state != 4)
		earn(ACH_FROG);    /* player_transformed: the player's state 4 in a stage played (the ending's Arthur has it too) */
	for (unsigned i = 0; i < OBJECTS; i++)
	{
		const uint8_t *object = ram + OBJECT_FIRST + i * OBJECT_BYTES;
		if (object[0x15] == TYPE_RED_ARREMER && object[3] == STATE_DYING && last_object_state[i] != STATE_DYING)
			earn(ACH_RED_ARREMER);
	}
	const unsigned long points = score(ram);
	if (points >= 100000)
		earn(ACH_SCORE_100K);
	if (points >= 500000)
		earn(ACH_SCORE_500K);
	if (points >= 1000000)
		earn(ACH_SCORE_1M);
	remember(ram);
}
