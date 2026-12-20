//-----------------------------------------------------------------------------
// ui.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_UI_H
#define TP_UI_H

#include "tp_types.h"

void uiErasePreGameLabels(void);
void uiGameOver(void);
void uiInit(void);                          // Only in "C" version returns a value
void uiMenu(void);
int uiMenuTick(uint16_t presses);
void uiPause(int paused);
int uiInsertScore(void);
void uiInitials(void);
int uiInitialsTick(void);
int16_t uiPlay(uint16_t numPlayers);
void uiShowCommonLabels(void);
void uiShowHighScore(void);
void uiShowHighScoreTable(void);
void uiShowP1Score(void);
void uiShowP2Playing(void);
void uiShowP2Score(void);
void uiShowPlayerShips(void);
void uiShowPreGameLabels(void);
void uiShowStageIcon(void);
void uiShowStageProgress(void);
void uiShowTitle(void);
void uiUpdateStageProgress(void);

#endif
