//-----------------------------------------------------------------------------
// draw.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_DRAW_H
#define TP_DRAW_H

#include "tp_types.h"

void draw11x11Expl_boom(int16_t X);
void draw13x13Expl_sblt(int16_t X);
void draw16x16Expl_wep(int16_t X);
void draw16x16Explosion(int16_t X);
void draw32x16Explosion(int16_t X);
void drawAstros0(int16_t X);
void drawAstros1(int16_t X);
void drawAstros2(int16_t X);
void drawBomber(int16_t X);
void drawClouds0(int16_t X);
void drawClouds1(int16_t X);
void drawClouds2(int16_t X);
void drawEnemyBombs(int16_t X);
void drawEnemyBoomerang(int16_t X);
void drawEnemyBullets(int16_t X);
void drawEnemy(int16_t X);
void drawEnemyRockets(int16_t X);
void drawEnemySpaceBullets(int16_t X);
void drawLevelBoss(int16_t X);
void drawParachute(int16_t X);
void drawPlayer(int16_t X);
void drawPlayerBullets(int16_t X);
void drawRts(int16_t X);
void drawScores(int16_t X);
void drawThing(int16_t X);

#endif
