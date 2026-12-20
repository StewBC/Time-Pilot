//-----------------------------------------------------------------------------
// ui.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include "next.h"
#include "globals.h"

#include "audio.h"
#include "data.h"
#include "game.h"
#include "input.h"
#include "print.h"
#include "screen.h"
#include "resids.h"
#include "sprite.h"
#include "text.h"
#include "ui.h"

#include <string.h>

//-----------------------------------------------------------------------------
// Mac scores occupy eight cells, with one or two trailing zeroes.
static void formatScore(char *text, uint16_t score, int zeroes) {
    int i = 8;
    text[i] = 0;
    while(zeroes--) text[--i] = '0';
    do {
        text[--i] = '0' + score % 10;
        score /= 10;
    } while(score);
    while(i) text[--i] = ' ';
}

void uiErasePreGameLabels(void) {
    screenClearSection(10, 12, 8, 1, TP_COLOR_BLACK);
    if(!stageIntroState) {
        screenClearSection(10, 17, 9, 1, TP_COLOR_BLACK);
        screenClearSection(10, 20, 7, 1, TP_COLOR_BLACK);
        stageIntroState = 1;
    } else {
        screenClearSection(11, 17, 5, 1, TP_COLOR_BLACK);
    }
}

//-----------------------------------------------------------------------------
void uiGameOver(void) {
    printXY(10, 13, 0, TP_COLOR_WHITE, TEXT_PLAYER);
    printXY(10, 16, 0, TP_COLOR_RED, TEXT_GAME_OVER);
    uiTimer = UI_GAME_OVER_TIMER;
}

int uiInsertScore(void) {
    int x = 4;
    while(x >= 0 && playerScore >= highScore[x]) --x;
    if(x == 4) return 0;
    uiInsertRow = x + 1;
    for(x = 4; x > uiInsertRow; --x) {
        strcpy(TEXT_HIGHSCORES[x], TEXT_HIGHSCORES[x - 1]);
        strcpy(TEXT_INITIALS[x], TEXT_INITIALS[x - 1]);
        highScore[x] = highScore[x - 1];
    }
    highScore[x] = playerScore;
    formatScore(TEXT_HIGHSCORES[x], playerScore, 2);
    strcpy(TEXT_INITIALS[x], "A  ");
    return 1;
}

void uiInitials(void) {
    uiShowCommonLabels();
    uiShowHighScoreTable();
    printXY(5, 0, 0, TP_COLOR_BLUE, TEXT_ENTER_INITIALS);
    uiLetterIndex = 0;
    uiTimer = HIGHSCORE_ENTRY_TIME * UI_COLORCYCLE_TIMER;
    uiLetter = 'A';
    uiInitialsColor = TP_COLOR_WHITE;
    inputReset();
    audioPlaySource(AUDIO_HIGHSCORE);
}

int uiInitialsTick(void) {
    char *row = TEXT_INITIALS[uiInsertRow];
    int y = highScoreInitialsY[uiInsertRow];
    int key = rawKey;
    int done;
    rawKey = 0;
    inputInUI();
    if(key >= 'a' && key <= 'z') key -= 32;
    if(key == '.' || (key >= 'A' && key <= 'Z')) {
        row[uiLetterIndex++] = uiLetter = key;
    } else if(inputMaskDebounced & INPUT_FIRE) {
        ++uiLetterIndex;
    } else if(inputMaskRepeat & (INPUT_LEFT | INPUT_ROTATE_LEFT)) {
        uiLetter = uiLetter == '.' ? 'Z' : uiLetter == 'A' ? '.' : uiLetter - 1;
    } else if(inputMaskRepeat & (INPUT_RIGHT | INPUT_ROTATE_RIGHT)) {
        uiLetter = uiLetter == 'Z' ? '.' : uiLetter == '.' ? 'A' : uiLetter + 1;
    }
    --uiTimer;
    done = !uiTimer || uiLetterIndex == 3;
    if(uiLetterIndex < 3) row[uiLetterIndex] = uiLetter;
    if(!(uiTimer % UI_COLORCYCLE_TIMER))
        uiInitialsColor = (TP_COLOR_WHITE ^ uiInitialsColor) | 1;
    screenClearSection(20, y, 3, 1, TP_COLOR_BLACK);
    printXY(20, y, 0, highScoreColorIndex[uiInsertRow], row);
    if(done) {
        audioStopSource(AUDIO_HIGHSCORE);
        screenClearSection(5, 0, 19, 1, TP_COLOR_BLACK);
    } else {
        printXY(20 + uiLetterIndex, y, 0, uiInitialsColor, row + uiLetterIndex);
    }
    return !done;
}

void uiInit(void) {
    screenClearSection(0, 0, SCOL, SROW, TP_COLOR_BLACK);
    printXY(29, 3, 0, TP_COLOR_RED, TEXT_HIGH);
    printXY(35, 6, 0, TP_COLOR_RED, TEXT_1UP);
    printXY(31, 4, 0, TP_COLOR_WHITE, TEXT_HIGHSCORES[0]);
    printXY(37, 7, 0, TP_COLOR_WHITE, TEXT_SCORE00);
    uiShowP2Playing();
    audioPlaySource(AUDIO_COINDROP);
}

//-----------------------------------------------------------------------------
void uiMenu(void) {
    uiState = 0;
    if(demoAttractMode) {
        playerScore = demoAttractScore;
        if(playerScore) uiShowP1Score();
        else {
            screenClearSection(30, 7, 8, 1, TP_COLOR_BLACK);
            printXY(37, 7, 0, TP_COLOR_WHITE, TEXT_SCORE00);
        }
        demoAttractMode = 0;
    }
    uiShowCommonLabels();
    inputReset();
    uiShowTitle();
    uiTimer = UI_STATE_TIMER;
}

int uiMenuTick(uint16_t presses) {
    if(presses & INPUT_QUIT) return -1;
    if(presses & INPUT_FIRE) return uiPlay(0);
    if(presses & INPUT_2P) return uiPlay(1);
    if(--uiTimer == 0) {
        if(++uiState == 6) {
            demoAttractScore = activePlayer ? playersScore[0] : playerScore;
            demoAttractMode = 1;
            return uiPlay(0);
        }
        screenClearSection(5, 6, 20, 11, TP_COLOR_BLACK);
        if(uiState & 1) uiShowHighScoreTable();
        else uiShowTitle();
        uiTimer = UI_STATE_TIMER;
    }
    return 0;
}

void uiPause(int paused) {
    if(paused) printXY(11, 10, 0, TP_COLOR_RED, TEXT_PAUSE);
    else screenClearSection(11, 10, 6, 1, drawBackgroundColor);
}

int16_t uiPlay(uint16_t numPlayers) {
    numberOfPlayers = numPlayers;
    numberOfPlayersAlive = numPlayers;
    activePlayer = 0;
    return 1;
}

//-----------------------------------------------------------------------------
void uiShowCommonLabels(void) {

    screenClearSection(PLAYFIELDW, 0, SCOL-PLAYFIELDW, 2, TP_COLOR_BLACK);
    spritePos.v = 2 * SROWH;
    spritePos.h = 4 * SCOLW;
    spriteDraw(&sprites[SID_TIMEPILOT], spritePos);

    printXY(8, 19, 0, TP_COLOR_WHITE, TEXT_KONAMI);
    printXY(7, 22, 0, TP_COLOR_BLUE, TEXT_VERSION);
    printXY(5, 24, 0, TP_COLOR_BLUE, TEXT_STEFAN);
    printXY(5, 26, 0, TP_COLOR_RED, TEXT_VER_UPDATE);
}

//-----------------------------------------------------------------------------
void uiShowHighScore(void) {
    // Clear the whole 658[16] score.
    screenClearSection(32, 4, 8, 1, TP_COLOR_BLACK);
    formatScore(TEXT_HIGHSCOREDISPLAY, highScoresDisplay, 2);
    printXY(31, 4, 0, TP_COLOR_WHITE, TEXT_HIGHSCOREDISPLAY);
}

//-----------------------------------------------------------------------------
void uiShowHighScoreTable(void) {
    printXY(5, 6, 0, TP_COLOR_MAGENTA, TEXT_RANKING);
    printXY(5, 8, 0, highScoreColorIndex[0], TEXT_1ST);
    printXY(9, 8, 0, highScoreColorIndex[0], TEXT_HIGHSCORES[0]);
    printXY(20, 8, 0, highScoreColorIndex[0], TEXT_INITIALS[0]);
    printXY(5, 10, 0, highScoreColorIndex[1], TEXT_2ND);
    printXY(9, 10, 0, highScoreColorIndex[1], TEXT_HIGHSCORES[1]);
    printXY(20, 10, 0, highScoreColorIndex[1], TEXT_INITIALS[1]);
    printXY(5, 12, 0, highScoreColorIndex[2], TEXT_3RD);
    printXY(9, 12, 0, highScoreColorIndex[2], TEXT_HIGHSCORES[2]);
    printXY(20, 12, 0, highScoreColorIndex[2], TEXT_INITIALS[2]);
    printXY(5, 14, 0, highScoreColorIndex[3], TEXT_4TH);
    printXY(9, 14, 0, highScoreColorIndex[3], TEXT_HIGHSCORES[3]);
    printXY(20, 14, 0, highScoreColorIndex[3], TEXT_INITIALS[3]);
    printXY(5, 16, 0, highScoreColorIndex[4], TEXT_5TH);
    printXY(9, 16, 0, highScoreColorIndex[4], TEXT_HIGHSCORES[4]);
    printXY(20, 16, 0, highScoreColorIndex[4], TEXT_INITIALS[4]);
}

//-----------------------------------------------------------------------------
void uiShowP1Score(void) {
    screenClearSection(30, 7, 7, 1, TP_COLOR_BLACK);
    formatScore(TEXT_P1SCORE, playerScore, 1);
    printXY(30, 7, 0, TP_COLOR_WHITE, TEXT_P1SCORE);
}

//-----------------------------------------------------------------------------
void uiShowP2Playing(void) {
    printXY(35, 9, 0, TP_COLOR_RED, TEXT_2UP);
    screenClearSection(28, 10, 9, 1, TP_COLOR_BLACK);
    printXY(37, 10, 0, TP_COLOR_WHITE, TEXT_SCORE00);
}

//-----------------------------------------------------------------------------
void uiShowP2Score(void) {
    screenClearSection(30, 10, 7, 1, TP_COLOR_BLACK);
    formatScore(TEXT_P2SCORE, playerScore, 1);
    printXY(30, 10, 0, TP_COLOR_WHITE, TEXT_P2SCORE);
}

//-----------------------------------------------------------------------------
void uiShowPlayerShips(void) {
    int16_t x;
    Rect shipRect;
    screenClearSection(PLAYFIELDW, 19, SCOL - PLAYFIELDW, 2, TP_COLOR_BLACK);
    x = playerLives < (SCOL - PLAYFIELDW) / 2 ? playerLives : (SCOL - PLAYFIELDW) / 2;
    for(; x > 0; x--) {
        shipRect = sprites[SID_PLAYER0 + PLAYER_FRAME_UP].spriteRect;
        nextOffsetRect(&shipRect, (SCOL - (x * 2)) * SCOLW, 19 * SROWH);
        spriteDrawUnclipped(&sprites[SID_PLAYER24], &shipRect);
    }
}

//-----------------------------------------------------------------------------
void uiShowPreGameLabels(void) {
    Rect tpsRect = sprites[SID_TPSMALL].spriteRect;
    nextOffsetRect(&tpsRect, 28 * SCOLW, 0);
    spriteDrawUnclipped(&sprites[SID_TPSMALL], &tpsRect);
    TEXT_PLAYER[7] = '1' + activePlayer;
    TEXT_STAGE[6] = '1' + activeStage;
    if(!demoAttractMode) {
        printXY(10, 12, 0, TP_COLOR_WHITE, TEXT_PLAYER);
    }
    if(!stageIntroState) {
        printXY(10, 17, 0, stageLabelColor[introColorOffset], *stageLabelText[activeStage]);
        printXY(10, 20, 0, TP_COLOR_WHITE, TEXT_STAGE);
    } else {
        printXY(11, 17, 0, TP_COLOR_WHITE, TEXT_READY);
    }
}

//-----------------------------------------------------------------------------
void uiShowStageIcon(void) {
    int16_t x;
    Rect iconRect;
    // -1 is 1 short but there's always at least 1 stage icon
    screenClearSection(PLAYFIELDW, 16, SCOL - PLAYFIELDW - 1, 1, TP_COLOR_BLACK);
    for(x = activeStage + 1; x > 0; x--) {
        iconRect = sprites[SID_STAGE].spriteRect;
        nextOffsetRect(&iconRect, SCREENW - (x * SCOLW), 16 * SROWH);
        spriteDrawUnclipped(&sprites[SID_STAGE], &iconRect);
    }
}

//-----------------------------------------------------------------------------
void uiShowStageProgress(void) {
    int16_t x;
    Rect progressRect;
    for(x = NUM_PROGRESS_PLANES; x > 0; x--) {
        if(activeStage != TIME_PERIOD4_2001) {
            progressRect = sprites[SID_PROGRESS].spriteRect;
            nextOffsetRect(&progressRect, (SCOL - (x * 2)) * SCOLW, SCREENH - SROWH);
            spriteDrawUnclipped(&sprites[SID_PROGRESS], &progressRect);
        } else {
            progressRect = sprites[SID_L4ENEMY0].spriteRect;
            nextOffsetRect(&progressRect, (SCOL - (x * 2)) * SCOLW, SCREENH - SROWH);
            spriteDrawUnclipped(&sprites[SID_L4ENEMY0], &progressRect);
        }
    }
    if(enemiesKilled) {
        uiUpdateStageProgress();
    }
}

//-----------------------------------------------------------------------------
void uiShowTitle(void) {
    printXY(12, 0, 0, TP_COLOR_CYAN, TEXT_PLAY);
    printXY(5, 6, 0, TP_COLOR_CYAN, TEXT_DEPOSIT);
    printXY(5, 14, 0, TP_COLOR_CYAN, TEXT_BONUS1);
    printXY(5, 16, 0, TP_COLOR_CYAN, TEXT_BONUS2);
    printXY(6, 8, 0, TP_COLOR_RED, TEXT_TRY_GAME);
    printXY(5, 10, 0, TP_COLOR_YELLOW, TEXT_CONTROLSK);
    if(inputUsingJoystick < 0) {
        printXY(6, 12, 0, TP_COLOR_ORANGE, TEXT_CONTROLSNJ);
    } else {
        printXY(8, 12, 0, TP_COLOR_YELLOW, TEXT_CONTROLSJ);
        printXY(21, 12, 0, TP_COLOR_GREEN, TEXT_CONTROLSN);
        printXY(9, 12, 0, TP_COLOR_GREEN, TEXT_J);
    }
}

//-----------------------------------------------------------------------------
void uiUpdateStageProgress(void) {
    int16_t clearSection = enemiesKilled;
    if(clearSection > ENEMIES_TO_KILL_TO_CLEAR) {
        clearSection = ENEMIES_TO_KILL_TO_CLEAR;
    }
    nextFill(PLAYFIELDW * SCOLW, SCREENH - SROWH,
            ((SCOL - PLAYFIELDW) * SCOLW) * clearSection / ENEMIES_TO_KILL_TO_CLEAR, SROWH, TP_COLOR_BLACK);
}
