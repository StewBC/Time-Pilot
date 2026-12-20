//-----------------------------------------------------------------------------
// game.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_GAME_H
#define TP_GAME_H

#include "tp_types.h"

void gameAddBonus(int16_t X, int16_t A);
void gameAddScore(void);
void gameAddScoreInternal(int16_t A);
void gameInit(void);
void gameRestorePlayer(void);
void gameSavePlayer(void);
void gameScoreCheckExtra(int16_t score);
void gameStageInit(void);
enum GamePhase { MENU, WIPE, PLAY, PAUSED, GAME_OVER, INITIALS, WARP };
extern enum GamePhase gamePhase;
void gameStart(void);
int gameTick(int paint);

#endif
