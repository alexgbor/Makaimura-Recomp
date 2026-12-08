/**
 *    Name:        achievements.h
 *    Description: the achievements: what a game of the arcade's reached, read from the board's work RAM at each
 *                 VBLANK, kept in makaimura.achievements beside the settings (each one's date)
 *    Version:     0.1.0 (draft)
 *    Created:     08-12-2026
 *
 *    license:BSD-3-Clause
 *    After DonPachi Recomp's (ports/sdl2/achievements.c): the RAM read from outside the program, which runs as it
 *    does on the board whatever is earned. Only a game played as the arcade's counts: one that a state was loaded
 *    into (a slot's, a practice's), a replay or an input script earns nothing (achievements_taint). The game's
 *    DIP switches are the player's: they count (one achievement asks for the hardest difficulty).
 *    The game's work RAM, read only (symbols.txt): <$28 a game on, <$02 / <$05 the game's state and step (2 / 4:
 *    the continue), <$08 stage_phase (1 played, 2 cleared, 3 after a death), <$72 the stage, <$7F the loop, <$73
 *    the weapon, <$60 the lives, <$AC player_naked, <$68 the score (BCD), <$57 the DIP's difficulty, <$27 the
 *    player whose turn it is, 0503 the player's state (4: transformed), the objects' records (0880-107F: +3 the
 *    state, +0x15 the type), Astaroth's (<$A5).
 */
#ifndef MAKAIMURA_ACHIEVEMENTS_H
#define MAKAIMURA_ACHIEVEMENTS_H

#include <stdint.h>

enum
{
	ACH_AREA1, ACH_AREA2, ACH_AREA3, ACH_AREA4, ACH_AREA5, ACH_AREA6,
	ACH_LOOP1,              /* Astaroth beaten in the first loop: the illusion */
	ACH_TRUE_END,           /* and in the second */
	ACH_CROSS,              /* the cross taken */
	ACH_NO_EFFECT,          /* the sixth area's end without the cross: "THIS WEAPON HAS NOT EFFECT" */
	ACH_ONE_CREDIT,         /* the first loop without a continue */
	ACH_ONE_CREDIT_ALL,     /* the second's end without one */
	ACH_UNTOUCHABLE,        /* an area cleared without dying */
	ACH_PERFECT_LOOP,       /* the first loop without dying */
	ACH_BOXERS,             /* an area cleared without the armour */
	ACH_FROG,               /* turned into a frog by the magician */
	ACH_LANCE_ONLY,         /* the first loop's areas 1-5 with the lance alone (the cross ends the 6th) */
	ACH_ARMOURY,            /* the 5 weapons held in one game */
	ACH_RED_ARREMER,        /* a Red Arremer beaten */
	ACH_HARD,               /* the first loop at the DIP's hardest difficulty */
	ACH_EXTEND,             /* an extra life earned by the score */
	ACH_SCORE_100K, ACH_SCORE_500K, ACH_SCORE_1M,
	ACH_COUNT
};

typedef struct achievement
{
	const char *id;         /* its name in the file (never changed once released) */
	const char *name;       /* shown: the game's font (capitals, digits, a few signs) */
	const char *goal;
} achievement;

extern const achievement achievements[ACH_COUNT];

/* The file: read (none earned if it is missing), then written each time one is earned */
void achievements_open(const char *path);

/* At each VBLANK, the RAM as the program left it */
void achievements_vblank(const uint8_t *ram, uint64_t frame);

/* The game on (or the next one, if none is on) earns nothing: a state loaded, a replay, an input script */
void achievements_taint(void);

/* The board reset: the game it had is over */
void achievements_reset(void);

/* An achievement earned since the last call (-1 if none): for the notice, the checks' output */
int achievements_next_earned(void);

/* Its date ("YYYY-MM-DD"), or NULL if not earned */
const char *achievements_date(int id);
int achievements_earned_count(void);

/* Checks: nothing tainted by the input scripts, nothing written */
void achievements_check_mode(void);

#endif
