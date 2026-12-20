//-----------------------------------------------------------------------------
// game.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include "next.h"
#include "globals.h"

#include "ai.h"
#include "audio.h"
#include "data.h"
#include "draw.h"
#include "erase.h"
#include "game.h"
#include "input.h"
#include "resids.h"
#include "screen.h"
#include "text.h"
#include "things.h"
#include "ui.h"
#ifdef CACHE_2X
#include "scene.h"
#endif

//-----------------------------------------------------------------------------
// Check
void gameAddBonus(int16_t X, int16_t A) {
    gameAddScoreInternal(bonusScores[A]);
    spawnX = activeMinX[X] - 16;
    spawnY = activeMinY[X];
    X = thingsAdd(LAYER_SCORES);
    activeFrame[X] = A;
    activeTimer[X] = 60;
}

//-----------------------------------------------------------------------------
// Check
void gameAddScore(void) {
    if(scoreTimer >= SCORE_MULT_TIMER) {
        enemyScore = 1;
    }
    scoreTimer = 0;
    gameAddScoreInternal(enemyScore);
    enemyScore++;
}

//-----------------------------------------------------------------------------
// Check
void gameAddScoreInternal(int16_t A) {
    playerScore += A;
    if(playerScore > highScoresDisplay) {
        highScoresDisplay = playerScore;
        uiShowHighScore();
    }
    gameScoreCheckExtra(A);
    if(activePlayer) {
        uiShowP2Score();
    } else {
        uiShowP1Score();
    }
}

//-----------------------------------------------------------------------------
// Check
void gameInit(void) {
    // Init some variables, incl. the player structures
    globalsGameInit();
    audioStopSource(AUDIO_COINDROP);
    audioStopSource(AUDIO_HIGHSCORE);
    audioPlaySource(AUDIO_GAME_START);

    // Set up a player
    gameRestorePlayer();

    // Clear P1 Score area
    screenClearSection(28, 7, 9, 1, TP_COLOR_BLACK);
    if(numberOfPlayers) {
        uiShowP2Playing();
    } else {
        // Clear P2 area
        screenClearSection(28, 9, 12, 2, TP_COLOR_BLACK);
    }
}

//-----------------------------------------------------------------------------
// Check
static int nextPlayer(void) {
    /* The Mac counter holds the number of other players still in play. */
    if(!numberOfPlayersAlive) return !gameOver;
    gameSavePlayer();
    activePlayer ^= 1;
    gameRestorePlayer();
    if(gameOver) numberOfPlayersAlive--;
    return 1;
}

static void gamePostFrame(int paint) {
    if(prePlayTimer) {
        if(!stageIntroState && --introColorTimer < 0) {
            introColorTimer = INTRO_COLOR_CYCLE_TIME;
            if(--introColorOffset < 0) introColorOffset = 2;
        }
        if(--prePlayTimer == 0) {
            uiErasePreGameLabels();
        } else if(paint) {
            uiShowPreGameLabels();
        }
    } else {
        aiSpawnTimer++;
        aiEndFrame();
    }

    thingsSortAndCollide();
    invPlayerAngle = playerAngle ^ (32 / 2); // 32/2 not-16-bit
}

static void gameProcessThings(int paint) {
    int16_t X, index = 0;
    if(paint) eraseSprites();
#ifdef CACHE_2X
    if(paint && !prePlayTimer) sceneBegin();
#endif
    while(index < numSortedThingIDs) {
        X = sortedThingIDs[index];
        aiThing(X);
        if(!(activeFlags[X] & ACTIVEFLAGS_REMOVE)) {
            if(paint) drawThing(X);
            else {
                /* aiNonWrapping reads the previous tick's clip flags. */
                activeFlags[X] &= ~ACTIVEFLAGS_CLIPMASK;
                activeFlags[X] |= screenClips(X);
            }
        } else {
            activeFlags[X] = 0;
            insertThings = X;
            sortedThingIDs[index] = -1;
        }
        index++;
    }
}

//-----------------------------------------------------------------------------
// Check
void gameRestorePlayer(void) {
    playerLives = playersLives[activePlayer];
    playerScore = playersScore[activePlayer];
    playerExtraLife = playersExtraLife[activePlayer];
    playerNextExtraLife = playersNextExtraLife[activePlayer];
    activeStage = playersActiveStage[activePlayer];
    enemiesKilled = playersEnemiesKilled[activePlayer];
    levelBossHealth = playersLevelBossHealth[activePlayer];
    stageIntroState = playersStageIntroState[activePlayer];
}

//-----------------------------------------------------------------------------
// Check
void gameSavePlayer(void) {
    playersLives[activePlayer] = playerLives;
    playersScore[activePlayer] = playerScore;
    playersExtraLife[activePlayer] = playerExtraLife;
    playersNextExtraLife[activePlayer] = playerNextExtraLife;
    playersActiveStage[activePlayer] = activeStage;
    playersEnemiesKilled[activePlayer] = enemiesKilled;
    playersLevelBossHealth[activePlayer] = levelBossHealth;
    playersStageIntroState[activePlayer] = stageIntroState;
}

//-----------------------------------------------------------------------------
// Check
void gameScoreCheckExtra(int16_t score) {
    playerExtraLife += score;
    if(playerExtraLife >= playerNextExtraLife) {
        audioPlaySource(AUDIO_EXTRA_LIFE);
        playerExtraLife -= playerNextExtraLife;
        playerNextExtraLife = 500;
        playerLives++;
        uiShowPlayerShips();
    }
}

//-----------------------------------------------------------------------------
// Check
void gameStageInit(void) {
    int16_t x;

    if(demoAttractMode) {
        activeStage = TIME_PERIOD1_1940;
        randomSeed = -1;
    }

    if(activeStage != activeSky) {
        activeSky = activeStage;
        if(activeStage && !(exitGameMask & EXIT_PLAYER_DIED) && !demoAttractMode) {
            audioPlaySource(AUDIO_NEXT_LEVEL);
        }
    } else {
        drawBackgroundColor = TP_COLOR_BLACK;
        screenClearSection(0, 0, PLAYFIELDW, PLAYFIELDH, drawBackgroundColor);
    }

    // Init the variables
    globalsStageInit();

    // 1st time stageIntroState == 0, re-intro to stage (after death) stageIntroState <> 0
    if(stageIntroState == 0) {
        levelBossHealth = LEVELBOSS_HEALTH;
        prePlayTimer = STAGE_ANNOUNCE_TIMER;
        parachuteTimer = STAGE_ANNOUNCE_TIMER + PARACHUTE_TIMER;
        enemiesKilled = 0;
        if(activeStage == TIME_PERIOD1_1940) {
            bomberTimer = STAGE_ANNOUNCE_TIMER + BOMBER_TIMER;
        }
    }
    // Overwrite the values for demo mode
    if(stageIntroState || demoAttractMode) {
        prePlayTimer = PLAYER_ANNOUNCE_TIMER;
        parachuteTimer = PLAYER_ANNOUNCE_TIMER + PARACHUTE_TIMER;
        if(activeStage == TIME_PERIOD1_1940) {
            bomberTimer = PLAYER_ANNOUNCE_TIMER + BOMBER_TIMER;
        }
    }
    // Update the screen
    uiShowStageIcon();
    uiShowPlayerShips();
    uiShowStageProgress();

    // Spawn clouds (or asteroids) & player
    for(x = NUM_SPAWN_LAYERS - 1; x >= 0; x--) {
        spawnX = spawnMinX[x];
        spawnY = spawnMinY[x];
        if(activeStage != TIME_PERIOD4_2001) {
            thingsAdd(spawnLayer[x]);
        } else {
            thingsAdd(spawnSpaceLayer[x]);
        }
    }

    // Do a pass over the spaned things to sort them (player is not sorted so it can be in pos 0)
    thingsSortAndCollide();
}

//-----------------------------------------------------------------------------
/* AppKit owns the event loop. Even a wipe or an initials entry advances
 * by just one 60 Hz tick, and only the last tick in a batch paints sprites. */
enum GamePhase gamePhase;
static enum GamePhase afterWipe;
static int effectTick;

void gameStart(void) {
    globalsInit();
    uiInit();
    uiMenu();
    gamePhase = MENU;
}

static void wipeTo(enum GamePhase phase) {
    drawBackgroundColor = TP_COLOR_BLACK;
    afterWipe = phase;
    gamePhase = WIPE;
    effectTick = 0;
}

static void returnToMenu(void) {
    screenClearSection(PLAYFIELDW, 16, SCOL - PLAYFIELDW, SROW - 16, TP_COLOR_BLACK);
    wipeTo(MENU);
}

static void startLife(void) {
    eraseSprites();
    gameStageInit();
    gamePhase = PLAY;
}

static void finishLife(void) {
    if(!nextPlayer()) returnToMenu();
    else if(activeStage != activeSky || gamePhase == INITIALS) wipeTo(PLAY);
    else startLife();
}

static void endStage(void) {
    audioStopSource(AUDIO_GAME_START);
    audioStopSource(stageBossAudio[activeStage]);
    audioStopSource(AUDIO_ROCKET_FLY);
    if(demoAttractMode || (exitGameMask & EXIT_USER_QUIT)) {
#ifdef CACHE_2X
        sceneRestore();
#endif
        returnToMenu();
        return;
    }
#ifdef CACHE_2X
    sceneDiscard();
#endif
    eraseSprites();
    screenClearSection(0, 0, PLAYFIELDW, PLAYFIELDH, TP_COLOR_BLACK);
    if(exitGameMask & EXIT_STAGE_CLEAR) {
        if(!(exitGameMask & EXIT_PLAYER_DIED)) {
            gamePhase = WARP;
            effectTick = 0;
            return;
        }
        activeStage = (activeStage + 1) % NUM_PERIODS;
    }
    gameOver = --playerLives < 0;
    if(gameOver) {
        uiGameOver();
        gamePhase = GAME_OVER;
    } else finishLife();
}

int gameTick(int paint) {
    uint16_t presses = inputPresses();
    int result;
    switch(gamePhase) {
    case MENU:
        result = uiMenuTick(presses);
        if(result < 0) return 0;
        if(result) {
            gameInit();
            wipeTo(PLAY);
        }
        break;
    case WIPE:
        if(!screenWipeTick(effectTick++)) {
            gamePhase = afterWipe;
            if(gamePhase == PLAY) startLife();
            else if(gamePhase == INITIALS) uiInitials();
            else uiMenu();
        }
        break;
    case WARP:
        if(!screenTimeWarpTick(effectTick++)) {
            activeStage = (activeStage + 1) % NUM_PERIODS;
            wipeTo(PLAY);
        }
        break;
    case GAME_OVER:
        if(!--uiTimer || (uiTimer < UI_GAME_OVER_TIMER - 60 &&
                          (presses & ~INPUT_MASK_MOVEMENT))) {
            if(uiInsertScore()) wipeTo(INITIALS);
            else finishLife();
        }
        break;
    case INITIALS:
        if(!uiInitialsTick()) finishLife();
        break;
    case PAUSED:
    case PLAY:
        if((presses & INPUT_QUIT) || (demoAttractMode && presses)) {
            exitGameMask |= EXIT_USER_QUIT;
            endStage();
            break;
        }
        if(presses & INPUT_PAUSE) {
#ifdef CACHE_2X
            sceneRestore();
#endif
            gamePhase = gamePhase == PLAY ? PAUSED : PLAY;
            uiPause(gamePhase == PAUSED);
        }
        if(gamePhase == PAUSED) break;
        frameCounter++;
        gameProcessThings(paint);
        gamePostFrame(paint);
        if(playerExitTimer < 0 || (exitGameMask & EXIT_USER_QUIT)) endStage();
        else if(playerExitTimer == 60 && (exitGameMask & EXIT_STAGE_CLEAR) &&
                !(exitGameMask & EXIT_PLAYER_DIED)) {
            audioStopSource(AUDIO_GAME_START);
            audioPlaySource(AUDIO_TIMEWARP);
        }
        break;
    }
    return 1;
}
