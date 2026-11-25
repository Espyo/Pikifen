/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Gameplay state class and
 * gameplay state-related functions.
 */

#include <algorithm>

#include <allegro5/allegro_native_dialog.h>

#include "gameplay.hpp"

#include "../../content/mob/converter.hpp"
#include "../../content/mob/pile.hpp"
#include "../../content/mob/resource.hpp"
#include "../../core/drawing.hpp"
#include "../../core/game.hpp"
#include "../../core/load.hpp"
#include "../../core/misc_functions.hpp"
#include "../../core/misc_structs.hpp"
#include "../../lib/data_file/data_file.hpp"
#include "../../util/allegro_utils.hpp"
#include "../../util/string_utils.hpp"


namespace GAMEPLAY {

//How long the HUD moves for when the area is entered.
const float AREA_INTRO_HUD_MOVE_TIME = 3.0f;

//How long it takes for the area name to fade away, in-game.
const float AREA_TITLE_FADE_DURATION = 1.0f;

//How long it takes for the area name to fade away, in-game, with quick play.
const float AREA_TITLE_FADE_DURATION_FAST = 0.3f;

//How long the "Go!" big message lasts for.
const float BIG_MSG_GO_DUR = 1.5f;

//What text to show in the "Go!" big message.
const string BIG_MSG_GO_TEXT = "GO!";

//How long the "Mission clear!" big message lasts for.
const float BIG_MSG_MISSION_CLEAR_DUR = 4.5f;

//What text to show in the "Mission clear!" big message.
const string BIG_MSG_MISSION_CLEAR_TEXT = "MISSION CLEAR!";

//How long the "Mission failed..." big message lasts for.
const float BIG_MSG_MISSION_FAILED_DUR = 4.5f;

//What text to show in the "Mission failed..." big message.
const string BIG_MSG_MISSION_FAILED_TEXT = "MISSION FAILED...";

//How long the "Mission over!" big message lasts for.
const float BIG_MSG_MISSION_OVER_DUR = 4.5f;

//What text to show in the "Mission over!" big message.
const string BIG_MSG_MISSION_OVER_TEXT = "MISSION OVER!";

//How long the "1 minute left!" big message lasts for.
const float BIG_MSG_ONE_MIN_LEFT_DUR = 4.0f;

//What text to show in the "1 minute left!" big message.
const string BIG_MSG_ONE_MIN_LEFT_TEXT = "1 minute left!";

//How long the "Ready?" big message lasts for.
const float BIG_MSG_READY_DUR = 2.5f;

//What text to show in the "Ready?" big message.
const string BIG_MSG_READY_TEXT = "READY?";

//How long the "Time's up!" big message lasts for.
const float BIG_MSG_TIMES_UP_DUR = 4.5f;

//What text to show in the "Time's up!" big message.
const string BIG_MSG_TIMES_UP_TEXT = "TIME'S UP!";

//Distance between current leader and boss before the boss music kicks in.
const float BOSS_MUSIC_DISTANCE = 300.0f;

//Something is only considered off-camera if it's beyond this extra margin.
const float CAMERA_BOX_MARGIN = 128.0f;

//Smoothen the camera's movements by this factor.
const float CAMERA_SMOOTHNESS_FACTOR = 4.5f;

//Alpha of the collision bubbles in the maker tool [0 - 1].
const float COLLISION_ALPHA = 0.75f;

//Change in camera speed in control cam mode,
//in zoom pixels per second per second.
extern const float CONTROL_CAM_ACCELERATION = 1750.0f;

//Maximum speed the camera can move in control cam mode,
//in zoom pixels per second.
extern const float CONTROL_CAM_MAX_SPEED = 500.0f;

//If an enemy is this close to the active leader, turn on the song's enemy mix.
const float ENEMY_MIX_DISTANCE = 150.0f;

//Width and height of the fog bitmap.
const int FOG_BITMAP_SIZE = 128;

//When a leader lands, this is the maximum size of the particles.
extern const float LEADER_LAND_PART_MAX_SIZE = 64.0f;

//When a leader lands, scale the particles by the fall distance and this factor.
extern const float LEADER_LAND_PART_SIZE_MULT = 0.1f;

//How far an analog stick must be held before a leader starts moving.
extern const float LEADER_MOVEMENT_MAGNITUDE_THRESHOLD = 0.75f;

//Multiply a leader's speed by this, when the analog stick is at the threshold.
extern const float LEADER_MOVEMENT_MIN_SPEED_MULT = 0.50f;

//How long the HUD moves for when a menu is entered.
const float MENU_ENTRY_HUD_MOVE_TIME = 0.4f;

//How long the HUD moves for when a menu is exited.
const float MENU_EXIT_HUD_MOVE_TIME = 0.5f;

//Alpha of the throw preview [0 - 1].
const float PREVIEW_ALPHA = 0.66f;

//Scale of the throw preview's effect texture.
const float PREVIEW_TEXTURE_SCALE = 20.0f;

//Time multiplier for the throw preview's effect texture animation.
const float PREVIEW_TEXTURE_TIME_MULT = 20.0f;

//How frequently should a replay state be saved.
const float REPLAY_SAVE_FREQUENCY = 1.0f;

//Swarming arrows move these many units per second.
const float SWARM_ARROW_SPEED = 400.0f;

//Tree shadows sway this much away from their neutral position.
const float TREE_SHADOW_SWAY_AMOUNT = 8.0f;

//Tree shadows sway this much per second (TAU = full back-and-forth cycle).
const float TREE_SHADOW_SWAY_SPEED = TAU / 8;

}


#pragma region Big message


/**
 * @brief Gets the current big message's ID.
 *
 * @return The ID.
 */
BIG_MESSAGE BigMessageInfo::get() {
    return curId;
}


/**
 * @brief Gets the current big message's time spent.
 *
 * @return The time.
 */
float BigMessageInfo::getTime() {
    return curTime;
}


/**
 * @brief Overrides the time spent in the current big message to be
 * the specified amount.
 *
 * @param time The new time.
 */
void BigMessageInfo::overrideTime(float time) {
    curTime = time;
}


/**
 * @brief Sets the current big message to be this one.
 *
 * @param id ID of the new big message.
 */
void BigMessageInfo::set(BIG_MESSAGE id) {
    curId = id;
    curTime = 0.0f;
}


/**
 * @brief Ticks time by one frame of logic.
 *
 * @param deltaT How long the frame's tick is, in seconds.
 */
void BigMessageInfo::tick(float deltaT) {
    if(curId != BIG_MESSAGE_NONE) {
        curTime += deltaT;
    }
}


#pragma endregion
#pragma region Cutscene message box


/**
 * @brief Constructs a new cutscene message box info object.
 *
 * @param text Text to display.
 * @param speakerIcon If not nullptr, use this bitmap to represent who
 * is talking.
 */
CutsceneMessageBox::CutsceneMessageBox(
    const string& text, ALLEGRO_BITMAP* speakerIcon
):
    speakerIcon(speakerIcon) {
    
    string unescapedText = unescapeString(text);
    if(unescapedText.size() && unescapedText.back() == '\n') {
        unescapedText.pop_back();
    }
    vector<StringToken> tokens = tokenizeString(unescapedText);
    setStringTokenWidths(
        tokens, game.sysContent.fntStandard, game.sysContent.fntSlim,
        al_get_font_line_height(game.sysContent.fntStandard), true
    );
    
    vector<StringToken> line;
    forIdx(t, tokens) {
        if(tokens[t].type == STRING_TOKEN_LINE_BREAK) {
            tokensPerLine.push_back(line);
            line.clear();
        } else {
            line.push_back(tokens[t]);
        }
    }
    if(!line.empty()) {
        tokensPerLine.push_back(line);
    }
}


/**
 * @brief Handles the user having pressed the button to continue the message,
 * or to skip to showing everything in the current section.
 */
void CutsceneMessageBox::advance() {
    if(
        transitionTimer > 0.0f ||
        misinputProtectionTimer > 0.0f ||
        swipeTimer > 0.0f
    ) return;
    
    size_t lastToken = 0;
    for(size_t l = 0; l < 3; l++) {
        size_t lineIdx = curSection * 3 + l;
        if(lineIdx >= tokensPerLine.size()) break;
        lastToken += tokensPerLine[lineIdx].size();
    }
    
    if(curToken >= lastToken + 1) {
        if(curSection >= ceil(tokensPerLine.size() / 3.0f) - 1) {
            //End of the message. Start closing the message box.
            close();
        } else {
            //Start swiping to go to the next section.
            swipeTimer = CUTSCENE_MSG_BOX::TOKEN_SWIPE_DURATION;
        }
    } else {
        //Skip the text typing and show everything in this section.
        skippedAtToken = curToken;
        curToken = lastToken + 1;
    }
}


/**
 * @brief Closes the message box, even if it is still writing something.
 */
void CutsceneMessageBox::close() {
    if(!transitionIn && transitionTimer > 0.0f) return;
    transitionIn = false;
    transitionTimer = GAMEPLAY::MENU_EXIT_HUD_MOVE_TIME;
}


/**
 * @brief Ticks time by one frame of logic.
 *
 * @param deltaT How long the frame's tick is, in seconds.
 */
void CutsceneMessageBox::tick(float deltaT) {
    size_t tokensInSection = 0;
    for(size_t l = 0; l < 3; l++) {
        size_t lineIdx = curSection * 3 + l;
        if(lineIdx >= tokensPerLine.size()) break;
        tokensInSection += tokensPerLine[lineIdx].size();
    }
    
    //Animate the swipe animation.
    if(swipeTimer > 0.0f) {
        swipeTimer -= deltaT;
        if(swipeTimer <= 0.0f) {
            //Go to the next section.
            swipeTimer = 0.0f;
            curSection++;
            totalTokenAnimTime = 0.0f;
            totalSkipAnimTime = 0.0f;
            skippedAtToken = INVALID;
        }
    }
    
    if(!transitionIn || transitionTimer == 0.0f) {
        //Animate the text.
        if(game.config.aestheticGen.cutsceneMsgChInterval == 0.0f) {
            skippedAtToken = 0;
            curToken = tokensInSection + 1;
        } else {
            totalTokenAnimTime += deltaT;
            if(skippedAtToken == INVALID) {
                size_t prevToken = curToken;
                curToken =
                    totalTokenAnimTime /
                    game.config.aestheticGen.cutsceneMsgChInterval;
                curToken =
                    std::min(curToken, tokensInSection + 1);
                if(prevToken != curToken) {
                    game.audio.addNewUiSoundSource(
                    game.sysContent.sndCutsceneMsgChar, {
                        .stackMinPos = 0.05f,
                        .volume = 0.5f,
                        .volumeDeviation = 0.1f,
                        .speedDeviation = 0.1f,
                    }
                    );
                    if(curToken == tokensInSection + 1) {
                        //We've reached the last token organically.
                        //Start a misinput protection timer, so the player
                        //doesn't accidentally go to the next section when they
                        //were just trying to skip the text.
                        misinputProtectionTimer =
                            CUTSCENE_MSG_BOX::MISINPUT_PROTECTION_DURATION;
                    }
                }
            } else {
                totalSkipAnimTime += deltaT;
            }
        }
        
    }
    
    //Animate the transition.
    transitionTimer -= deltaT;
    transitionTimer = std::max(0.0f, transitionTimer);
    if(!transitionIn && transitionTimer == 0.0f) {
        toDelete = true;
    }
    
    //Misinput protection logic.
    misinputProtectionTimer -= deltaT;
    misinputProtectionTimer = std::max(0.0f, misinputProtectionTimer);
    
    //Button alpha logic.
    if(
        transitionTimer == 0.0f &&
        misinputProtectionTimer == 0.0f &&
        swipeTimer == 0.0f &&
        curToken >= tokensInSection + 1
    ) {
        advanceButtonAlpha =
            std::min(
                advanceButtonAlpha +
                CUTSCENE_MSG_BOX::ADVANCE_BUTTON_FADE_SPEED * deltaT,
                1.0f
            );
    } else {
        advanceButtonAlpha =
            std::max(
                0.0f,
                advanceButtonAlpha -
                CUTSCENE_MSG_BOX::ADVANCE_BUTTON_FADE_SPEED * deltaT
            );
    }
}


#pragma endregion
#pragma region Gameplay state


/**
 * @brief Changes the amount of sprays of a certain type the player owns.
 * It also animates the correct HUD item, if any.
 *
 * @param team Which team's spray counts to change.
 * @param typeIdx Index number of the spray type.
 * @param amount Amount to change by.
 */
void GameplayState::changeSprayCount(
    PlayerTeam* team, size_t typeIdx, signed int amount
) {
    team->sprayStats[typeIdx].nrSprays =
        std::max(
            (signed int) team->sprayStats[typeIdx].nrSprays + amount,
            (signed int) 0
        );
}


/**
 * @brief Draws the gameplay.
 */
void GameplayState::doDrawing() {
    doGameDrawing();
    
    if(game.perfMon) {
        game.perfMon->leaveState();
    }
}


/**
 * @brief Tick the gameplay logic by one frame.
 */
void GameplayState::doLogic() {
    if(game.perfMon) {
        if(isInputAllowed) {
            //The first frame will have its speed all broken,
            //because of the long loading time that came before it.
            game.perfMon->setPaused(false);
            game.perfMon->enterState(PERF_MON_STATE_FRAME);
        } else {
            game.perfMon->setPaused(true);
        }
    }
    
    float regularDeltaT = game.deltaT;
    
    if(game.makerTools.changingSpeed) {
        game.deltaT *= game.makerTools.changedSpeedMultiplier;
    } else if(game.makerTools.inFrameAdvanceMode) {
        if(game.makerTools.mustAdvanceOneFrame) {
            game.makerTools.mustAdvanceOneFrame = false;
            game.deltaT = 1.0f / game.options.advanced.targetFps;
        } else {
            //Let's not make it exactly 0 otherwise we'll get divisions-by-zero.
            game.deltaT = FLT_MIN;
        }
    }
    
    forIdx(p, players) {
        players[p].view.updateMouseCursor(game.mouseCursor.winPos);
    }
    
    //Controls.
    forIdx(a, game.controls.actionQueue) {
        handlePlayerAction(game.controls.actionQueue[a]);
        if(onionMenu) {
            onionMenu->handlePlayerAction(game.controls.actionQueue[a]);
        }
        if(pauseMenu) {
            pauseMenu->handlePlayerAction(game.controls.actionQueue[a]);
        }
        if(game.modal.responsive) {
            game.modal.handlePlayerAction(game.controls.actionQueue[a]);
        }
        game.makerTools.handleGameplayPlayerAction(
            game.controls.actionQueue[a]
        );
    }
    
    //Game logic.
    if(!paused && !game.modal.responsive) {
        game.statistics.gameplayTime += regularDeltaT;
        doGameplayLogic(game.deltaT * deltaTMult);
        doAestheticLogic(game.deltaT * deltaTMult);
    }
    doMenuLogic();
    
    //Script.
    doScriptLogic();
}


/**
 * @brief Ends the currently ongoing mission.
 *
 * @param clear Is it a clear or a failure?
 * @param zeroTime Consider the time left as 0?
 * @param neutralMood Whether to use neutral mood big messages and jingles,
 * or to pick based on the clear status.
 * @param showTimesUpMsg Whether to show a "Time's up!" big message, or one of
 * the normal mission end messages.
 * @param cond Mission end condition responsible for this end, if any.
 * @param silent Whether it can play a jingle and such.
 * @return Whether it was able to end the mission.
 */
bool GameplayState::endMission(
    bool clear, bool zeroTime, bool neutralMood,
    bool showTimesUpMsg, MissionEndCond* cond, bool silent
) {
    if(interlude.get() != INTERLUDE_NONE) return false;
    
    interlude.set(INTERLUDE_MISSION_END, false);
    deltaTMult = 0.5f;
    stopAllLeaders();
    forIdx(p, players) {
        players[p].inventory->close();
    }
    
    if(!silent) {
        //Zoom in on the reason, if possible.
        forIdx(p, players) {
            Player& player = players[p];
            Point newCamPos = player.view.cam.centerTarget;
            float newCamZoom = player.view.cam.zoomTarget;
            
            if(cond) {
                MissionEndCondType* condTypePtr =
                    game.missionEndCondTypes[cond->type];
                if(
                    condTypePtr->getZoomData(
                        cond, &newCamPos, &newCamZoom
                    )
                ) {
                    player.view.cam.centerTarget = newCamPos;
                    player.view.cam.zoomTarget = newCamZoom;
                }
            }
        }
        
        BIG_MESSAGE bigMsgToShow;
        
        if(showTimesUpMsg) {
            bigMsgToShow = BIG_MESSAGE_TIMES_UP;
        } else if(neutralMood) {
            bigMsgToShow = BIG_MESSAGE_MISSION_OVER;
        } else if(clear) {
            bigMsgToShow = BIG_MESSAGE_MISSION_CLEAR;
        } else {
            bigMsgToShow = BIG_MESSAGE_MISSION_FAILED;
        }
        
        ALLEGRO_SAMPLE* sndToPlay;
        if(neutralMood) {
            sndToPlay = game.sysContent.sndMissionOver;
        } else if(clear) {
            sndToPlay = game.sysContent.sndMissionClear;
        } else {
            sndToPlay = game.sysContent.sndMissionFailed;
        }
        
        forIdx(p, players) {
            Player& player = players[p];
            player.hud->gui.startAnimation(
                GUI_MANAGER_ANIM_IN_TO_OUT,
                GAMEPLAY::MENU_ENTRY_HUD_MOVE_TIME
            );
        }
        
        bigMsg.set(bigMsgToShow);
        game.audio.addNewUiSoundSource(sndToPlay);
        game.audio.setCurrentSong("");
    }
    
    missionEndCondIdx = INVALID;
    forIdx(e, game.curArea->mission.endConds) {
        if(cond == &game.curArea->mission.endConds[e]) {
            missionEndCondIdx = e;
        }
    }
    game.states.gameplay->missionWasCleared = clear;
    game.states.gameplay->missionConsiderZeroTime = zeroTime;
    
    return true;
}


/**
 * @brief Code to run when the state is entered, be it from the area menu, be it
 * from the result menu's "keep playing" option.
 */
void GameplayState::enter() {
    particles.viewports.clear();
    
    forIdx(p, players) {
        Player& player = players[p];
        player.view.windowRect.size.x = game.winW;
        player.view.windowRect.size.y = game.winH;
        player.view.windowRect.center.x = game.winW / 2.0f;
        player.view.windowRect.center.y = game.winH / 2.0f;
        player.view.boxMargin.x = GAMEPLAY::CAMERA_BOX_MARGIN;
        player.view.boxMargin.y = GAMEPLAY::CAMERA_BOX_MARGIN;
        player.view.updateTransformations();
    }
    
    float zoomReaches[3] = {
        game.config.rules.zoomClosestReach,
        game.options.advanced.zoomMediumReach,
        game.config.rules.zoomFarthestReach
    };
    float viewportReach =
        sqrt(
            players[0].view.windowRect.size.x *
            players[0].view.windowRect.size.y
        );
    for(int z = 0; z < 3; z++) {
        zoomLevels[z] = viewportReach / zoomReaches[z];
    }
    
    forIdx(p, players) {
        Player& player = players[p];
        if(player.leaderPtr) {
            player.view.cam.setPos(player.leaderPtr->center);
        } else {
            player.view.cam.setPos(Point());
        }
        player.view.cam.setZoom(zoomLevels[1]);
        player.view.updateTransformations();
        player.view.updateMouseCursor(game.mouseCursor.winPos);
        particles.viewports.push_back(&player.view);
        player.radarZoom = zoomLevels[1] * 0.4f;
    }
    
    lastMobClearedPos = Point(LARGE_FLOAT);
    lastHurtLeaderPos = Point(LARGE_FLOAT);
    lastPikminBornPos = Point(LARGE_FLOAT);
    lastPikminDeathPos = Point(LARGE_FLOAT);
    lastCollectedTreasurePos = Point(LARGE_FLOAT);
    lastCollectedEnemyPos = Point(LARGE_FLOAT);
    
    missionEndCondIdx = INVALID;
    goalIndicatorRatio = 0.0f;
    fail1IndicatorRatio = 0.0f;
    fail2IndicatorRatio = 0.0f;
    scoreFlapper = 0.0f;
    
    paused = false;
    interlude.set(INTERLUDE_READY, true);
    bigMsg.set(BIG_MESSAGE_READY);
    deltaTMult = 0.5f;
    bossMusicState = BOSS_MUSIC_STATE_NEVER_PLAYED;
    bool skipReadyInterlude = false;
    
    if(!game.quickPlay.areaPath.empty()) {
        //If this is an editor quick play, skip the "Ready..." interlude.
        skipReadyInterlude = true;
    }
    
    if(wentToResults) {
        game.fadeMgr.startFade(true, nullptr);
        if(pauseMenu) {
            pauseMenu->toDelete = true;
        }
    }
    
    readyForInput = false;
    game.mouseCursor.reset();
    
    forIdx(p, players) {
        Player& player = players[p];
        player.hud->gui.responsive = false;
        player.hud->gui.visible = false;
        player.inventory->close();
        player.leaderPrompt.reset();
        if(game.mouseCursor.onWindow) {
            player.leaderCursorWorld = player.view.mouseCursorWorldPos;
            player.leaderCursorWin = game.mouseCursor.winPos;
        } else if(player.leaderPtr) {
            player.leaderCursorWorld =
                player.leaderPtr->center +
                angleToCoordinates(
                    player.leaderPtr->angle,
                    game.config.rules.leaderCursorMaxDist / 2.0f
                );
            player.leaderCursorWin = player.leaderCursorWorld;
            al_transform_coordinates(
                &player.view.worldToWindowTransform,
                &player.leaderCursorWin.x, &player.leaderCursorWin.y
            );
        }
        if(player.leaderPtr) {
            player.leaderPtr->stopWhistling();
        }
        updateClosestGroupMembers(&player);
        
        player.whistle.nextDotTimer.onEnd = [&player] () {
            player.whistle.nextDotTimer.start();
            unsigned char dot = 255;
            for(unsigned char d = 0; d < 6; d++) { //Find WHAT dot to create.
                if(player.whistle.dotRadius[d] == -1) {
                    dot = d;
                    break;
                }
            }
            
            if(dot != 255) player.whistle.dotRadius[dot] = 0;
        };
        
        player.whistle.nextRingTimer.onEnd = [&player] () {
            player.whistle.nextRingTimer.start();
            player.whistle.rings.push_back(0);
            player.whistle.ringColors.push_back(player.whistle.ringPrevColor);
            player.whistle.ringPrevColor =
                sumAndWrap(
                    player.whistle.ringPrevColor, 1, WHISTLE::N_RING_COLORS
                );
        };
    }
    
    if(skipReadyInterlude) {
        interlude.overrideTime(GAMEPLAY::BIG_MSG_READY_DUR);
        bigMsg.overrideTime(GAMEPLAY::BIG_MSG_READY_DUR);
    } else {
        game.audio.addNewUiSoundSource(game.sysContent.sndReady);
    }
}


/**
 * @brief Generates the bitmap that'll draw the fog fade effect.
 *
 * @param nearRadius Until this radius, the fog is not present.
 * @param farRadius From this radius on, the fog is fully dense.
 * @return The bitmap.
 */
ALLEGRO_BITMAP* GameplayState::generateFogBitmap(
    float nearRadius, float farRadius
) {
    if(farRadius == 0) return nullptr;
    
    ALLEGRO_BITMAP* bmp =
        al_create_bitmap(GAMEPLAY::FOG_BITMAP_SIZE, GAMEPLAY::FOG_BITMAP_SIZE);
        
    ALLEGRO_LOCKED_REGION* region =
        al_lock_bitmap(
            bmp, ALLEGRO_PIXEL_FORMAT_ABGR_8888_LE, ALLEGRO_LOCK_WRITEONLY
        );
    unsigned char* row = (unsigned char*) region->data;
    unsigned char curA = 0;
    
    //We need to draw a radial gradient to represent the fog.
    //Between the center and the "near" radius, the alpha is 0%.
    //From there to the edge, the alpha fades to 100%.
    //Because the every quadrant of the image is the same, just mirrored,
    //we only need to process the pixels on the top-left quadrant and then
    //apply them to the respective pixels on the other quadrants as well.
    
    //This is where the "near" section of the fog is.
    float nearRatio = nearRadius / farRadius;
    
    auto fillPixel = [&curA] (int x, unsigned char* row) {
        row[(x) * 4 + 0] = 255;
        row[(x) * 4 + 1] = 255;
        row[(x) * 4 + 2] = 255;
        row[(x) * 4 + 3] = curA;
    };
    
    for(int y = 0; y < ceil(GAMEPLAY::FOG_BITMAP_SIZE / 2.0); y++) {
        for(int x = 0; x < ceil(GAMEPLAY::FOG_BITMAP_SIZE / 2.0); x++) {
            //First, get how far this pixel is from the center.
            //Center = 0, radius or beyond = 1.
            float curRatio =
                Distance(
                    Point(x, y),
                    Point(
                        GAMEPLAY::FOG_BITMAP_SIZE / 2.0,
                        GAMEPLAY::FOG_BITMAP_SIZE / 2.0
                    )
                ).toFloat() / (GAMEPLAY::FOG_BITMAP_SIZE / 2.0);
            curRatio = std::min(curRatio, 1.0f);
            //Then, map that ratio to a different ratio that considers
            //the start of the "near" section as 0.
            curRatio =
                interpolateNumber(curRatio, nearRatio, 1.0f, 0.0f, 1.0f);
            //Finally, clamp the value and get the alpha.
            curRatio = std::clamp(curRatio, 0.0f, 1.0f);
            curA = 255 * curRatio;
            
            //Save the memory location of the opposite row's pixels.
            unsigned char* oppositeRow =
                row + region->pitch * (GAMEPLAY::FOG_BITMAP_SIZE - y - y - 1);
            fillPixel(x, row);
            fillPixel(GAMEPLAY::FOG_BITMAP_SIZE - x - 1, row);
            fillPixel(x, oppositeRow);
            fillPixel(GAMEPLAY::FOG_BITMAP_SIZE - x - 1, oppositeRow);
        }
        row += region->pitch;
    }
    
    al_unlock_bitmap(bmp);
    bmp = recreateBitmap(bmp); //Refresh mipmaps.
    return bmp;
}


/**
 * @brief Returns how many Pikmin are on the field in the current area.
 * This also checks inside converters.
 *
 * @param filter If not nullptr, only return Pikmin matching this type.
 * @param aliveOnly If true, only Pikmin whose health is above 0 will count.
 * @return The amount.
 */
size_t GameplayState::getAmountOfFieldPikmin(
    const PikminType* filter, bool aliveOnly
) {
    size_t total = 0;
    
    //Check the Pikmin mobs.
    forIdx(p, mobs.pikmin) {
        Pikmin* pPtr = mobs.pikmin[p];
        if(filter && pPtr->pikType != filter) continue;
        if(aliveOnly && pPtr->health <= 0.0f) continue;
        total++;
    }
    
    //Check Pikmin inside converters.
    forIdx(c, mobs.converters) {
        Converter* cPtr = mobs.converters[c];
        if(filter && cPtr->currentType != filter) continue;
        total += cPtr->amountInBuffer;
    }
    
    return total;
}


/**
 * @brief Returns how many Pikmin are in the group.
 *
 * @param player The player responsible.
 * @param filter If not nullptr, only return Pikmin matching this type.
 * @return The amount.
 */
size_t GameplayState::getAmountOfGroupPikmin(
    Player* player, const PikminType* filter
) {
    if(!player->leaderPtr) return 0;
    
    size_t total = 0;
    
    forIdx(m, player->leaderPtr->group->members) {
        Mob* mPtr = player->leaderPtr->group->members[m];
        if(mPtr->type->category->id != MOB_CATEGORY_PIKMIN) continue;
        if(filter && mPtr->type != filter) continue;
        total++;
    }
    
    return total;
}


/**
 * @brief Returns how many Pikmin are idling in the area.
 *
 * @param filter If not nullptr, only return Pikmin matching this type.
 * @return The amount.
 */
size_t GameplayState::getAmountOfIdlePikmin(const PikminType* filter) {
    size_t total = 0;
    
    forIdx(p, mobs.pikmin) {
        Pikmin* pPtr = mobs.pikmin[p];
        if(filter && pPtr->type != filter) continue;
        if(
            pPtr->scriptVM.fsm.curState->id == PIKMIN_STATE_IDLING ||
            pPtr->scriptVM.fsm.curState->id == PIKMIN_STATE_IDLING_H
        ) {
            total++;
        }
    }
    
    return total;
}


/**
 * @brief Returns how many Pikmin are inside of Onions in the current area.
 * This also checks ships.
 *
 * @param filter If not nullptr, only return Pikmin matching this type.
 * @return The amount.
 */
long GameplayState::getAmountOfOnionPikmin(const PikminType* filter) {
    long total = 0;
    
    //Check Onions proper.
    forIdx(o, mobs.onions) {
        Onion* oPtr = mobs.onions[o];
        forIdx(t, oPtr->oniType->nest->pikTypes) {
            if(filter && oPtr->oniType->nest->pikTypes[t] != filter) {
                continue;
            }
            total +=
                (long)
                oPtr->nest->getAmountByType(oPtr->oniType->nest->pikTypes[t]);
        }
    }
    
    //Check ships.
    forIdx(s, mobs.ships) {
        Ship* sPtr = mobs.ships[s];
        if(!sPtr->nest) continue;
        forIdx(t, sPtr->shiType->nest->pikTypes) {
            if(filter && sPtr->shiType->nest->pikTypes[t] != filter) {
                continue;
            }
            total +=
                (long)
                sPtr->nest->getAmountByType(sPtr->shiType->nest->pikTypes[t]);
        }
    }
    return total;
}


/**
 * @brief Returns the total amount of Pikmin the player has.
 * This includes Pikmin on the field as well as the Onions, and also
 * Pikmin inside converters.
 *
 * @param filter If not nullptr, only return Pikmin matching this type.
 * @param aliveOnly If true, only Pikmin whose health is above 0 will count.
 * @return The amount.
 */
long GameplayState::getAmountOfTotalPikmin(
    const PikminType* filter, bool aliveOnly
) {
    long total = 0;
    
    //Check Pikmin on the field and inside converters.
    total += (long) getAmountOfFieldPikmin(filter, aliveOnly);
    
    //Check Pikmin inside Onions and ships.
    total += getAmountOfOnionPikmin(filter);
    
    //Return the final sum.
    return total;
}


/**
 * @brief Returns the closest group member of a given standby subgroup.
 * In the case all candidate members are out of reach,
 * this returns the closest. Otherwise, it returns the closest
 * and more mature one.
 *
 * @param player The player responsible.
 * @param type Type to search for.
 * @param distant If not nullptr, whether all members are unreachable is
 * returned here.
 * @return The closest member, or nullptr if there is no member
 * of that subgroup available to grab.
 */
Mob* GameplayState::getClosestGroupMember(
    Player* player, const SubgroupType* type, bool* distant
) {
    if(!player->leaderPtr) return nullptr;
    
    Mob* result = nullptr;
    
    //Closest members so far for each maturity.
    Distance closestDists[N_MATURITIES];
    Mob* closestPtrs[N_MATURITIES];
    bool canGrabClosest[N_MATURITIES];
    for(unsigned char m = 0; m < N_MATURITIES; m++) {
        closestPtrs[m] = nullptr;
        canGrabClosest[m] = false;
    }
    
    //Fetch the closest, for each maturity.
    size_t nMembers = player->leaderPtr->group->members.size();
    for(size_t m = 0; m < nMembers; m++) {
        Mob* memberPtr = player->leaderPtr->group->members[m];
        if(memberPtr->subgroupTypePtr != type) {
            continue;
        }
        
        MATURITY maturity = MATURITY_LEAF;
        if(memberPtr->type->category->id == MOB_CATEGORY_PIKMIN) {
            maturity = ((Pikmin*) memberPtr)->maturity;
        }
        bool canGrab = player->leaderPtr->canGrabGroupMember(memberPtr);
        
        if(!canGrab && canGrabClosest[maturity]) {
            //Skip if we'd replace a grabbable Pikmin with a non-grabbable one.
            continue;
        }
        
        Distance d(player->leaderPtr->center, memberPtr->center);
        
        if(
            (canGrab && !canGrabClosest[maturity]) ||
            !closestPtrs[maturity] ||
            d < closestDists[maturity]
        ) {
            closestDists[maturity] = d;
            closestPtrs[maturity] = memberPtr;
            canGrabClosest[maturity] = canGrab;
            
        }
    }
    
    //Now, try to get the one with the highest maturity within reach.
    Distance closestDist;
    for(unsigned char m = 0; m < N_MATURITIES; m++) {
        if(!closestPtrs[2 - m]) continue;
        if(!canGrabClosest[2 - m]) continue;
        result = closestPtrs[2 - m];
        closestDist = closestDists[2 - m];
        break;
    }
    
    if(distant) *distant = !result;
    
    if(!result) {
        //Couldn't find any within reach? Then just set it to the closest one.
        //Maturity is irrelevant for this case.
        for(unsigned char m = 0; m < N_MATURITIES; m++) {
            if(!closestPtrs[m]) continue;
            
            if(!result || closestDists[m] < closestDist) {
                result = closestPtrs[m];
                closestDist = closestDists[m];
            }
        }
    }
    
    return result;
}


/**
 * @brief Goes through all mobs and returns the mob has the given ID number.
 *
 * @param id The ID.
 * @return The mob.
 */
Mob* GameplayState::getMobById(size_t id) const {
    if(id == 0) return nullptr;
    
    forIdx(m, mobs.all) {
        if(mobs.all[m]->id == id) return mobs.all[m];
    }
    
    return nullptr;
}


/**
 * @brief Returns the name of this state.
 *
 * @return The name.
 */
string GameplayState::getName() const {
    return "gameplay";
}


/**
 * @brief Returns a mob on the leader cursor that either has enemy
 * or treasure points.
 *
 * @param player The player responsible.
 * @return The mob, or nullptr if none.
 */
Mob* GameplayState::getPointMobOnLeaderCursor(Player* player) const {
    if(!player || !player->leaderPtr) return nullptr;
    
    Mob* closest = nullptr;
    Distance closestDist;
    forIdx(m, mobs.all) {
        Mob* mPtr = mobs.all[m];
        
        if(!mPtr->isGenerallyAvailable()) continue;
        
        Distance d(player->leaderCursorWorld, mPtr->center);
        if(d > mPtr->radius) continue;
        if(closest && d > closestDist) continue;
        
        if(
            mPtr->type->category->id != MOB_CATEGORY_ENEMIES &&
            mPtr->type->category->id != MOB_CATEGORY_TREASURES &&
            mPtr->type->category->id != MOB_CATEGORY_PILES &&
            mPtr->type->category->id != MOB_CATEGORY_RESOURCES
        ) continue;
        
        closest = mPtr;
        closestDist = d;
    }
    
    return closest;
}


/**
 * @brief Handles an Allegro event related to user input.
 *
 * @param ev Event to handle.
 */
void GameplayState::handleAllegroInputEvent(ALLEGRO_EVENT& ev) {
    //Handle the Onion menu first so events don't bleed from gameplay to it.
    if(onionMenu) {
        onionMenu->handleAllegroInputEvent(ev);
    } else if(pauseMenu) {
        pauseMenu->handleAllegroInputEvent(ev);
    }
    game.modal.handleAllegroInputEvent(ev);
    
    //Finally, let the HUD handle events.
    forIdx(p, players) {
        Player& player = players[p];
        player.hud->gui.handleAllegroInputEvent(ev);
        player.inventory->gui.handleAllegroInputEvent(ev);
    }
}


/**
 * @brief Handles an Allegro event not related to user input.
 *
 * @param ev Event to handle.
 */
void GameplayState::handleAllegroOtherEvent(ALLEGRO_EVENT& ev) {
    if(ev.type == ALLEGRO_EVENT_DISPLAY_SWITCH_OUT) {
        if(game.options.advanced.pauseOnFocusLost) {
            tryPause();
        }
    }
    
    game.modal.handleAllegroOtherEvent(ev);
    
    //Finally, let the HUD handle events.
    forIdx(p, players) {
        Player& player = players[p];
        player.hud->gui.handleAllegroOtherEvent(ev);
        player.inventory->gui.handleAllegroOtherEvent(ev);
    }
    
}


/**
 * @brief Leaves the gameplay state and enters the title screen,
 * or annex screen, or etc.
 *
 * @param target Where to leave to.
 */
void GameplayState::leave(const GAMEPLAY_LEAVE_TARGET target) {
    if(unloading) return;
    
    if(game.perfMon) {
        //Don't register the final frame, since it won't draw anything.
        game.perfMon->setPaused(true);
    }
    
    game.audio.stopAllPlaybacks();
    game.audio.setCurrentSong("");
    game.controls.setGameState(CONTROLS_GAME_STATE_MENUS);
    bossMusicState = BOSS_MUSIC_STATE_NEVER_PLAYED;
    saveStatistics();
    
    switch(target) {
    case GAMEPLAY_LEAVE_TARGET_RETRY: {
        game.changeState(game.states.gameplay);
        break;
    } case GAMEPLAY_LEAVE_TARGET_END_EARLY: {
        wentToResults = true;
        //Change state, but don't unload this one, since the player
        //may pick the "keep playing" option in the results screen.
        game.changeState(game.states.results, false);
        break;
    } case GAMEPLAY_LEAVE_TARGET_AREA_SELECT: {
        if(game.quickPlay.areaPath.empty()) {
            game.states.annexScreen->areaMenuAreaType =
                game.curArea ?
                game.curArea->type :
                AREA_TYPE_SIMPLE;
            game.states.annexScreen->menuToLoad =
                ANNEX_SCREEN_MENU_AREA_SELECTION;
            game.changeState(game.states.annexScreen);
        } else {
            game.changeState(game.quickPlay.editor);
        }
        break;
    }
    }
}


/**
 * @brief Loads the "gameplay" state into memory.
 */
void GameplayState::load() {
    if(game.perfMon) {
        game.perfMon->reset();
        game.perfMon->enterState(PERF_MON_STATE_LOADING);
        game.perfMon->setPaused(false);
    }
    
    loading = true;
    game.log.startBundle();
    wentToResults = false;
    
    drawLoadingScreen("", "", "", 1.0f);
    al_flip_display();
    
    game.statistics.areaEntries++;
    
    //Game content.
    loadGameContent();
    
    //Initialize some important things.
    for(size_t t = 0; t < MAX_PLAYER_TEAMS; t++) {
        forIdx(s, game.content.sprayTypes.list) {
            playerTeams[t].sprayStats.push_back(SprayStats());
        }
    }
    players[0].team = &playerTeams[0];
    playerTeams[0].players = { &players[0] };
    
    areaTitleFadeTimer.start(
        game.quickPlay.areaPath.empty() ?
        GAMEPLAY::AREA_TITLE_FADE_DURATION :
        GAMEPLAY::AREA_TITLE_FADE_DURATION_FAST
    );
    areaTimePassed = 0.0f;
    gameplayTimePassed = 0.0f;
    game.makerTools.resetForGameplay();
    game.makerTools.update();
    //Set the interlude early so that mobs spawning don't emit sounds.
    interlude.set(INTERLUDE_READY, true);
    
    afterHours = false;
    pikminBorn = 0;
    pikminDeaths = 0;
    treasuresCollected = 0;
    treasuresTotal = 0;
    treasurePointsObtained = 0;
    treasurePointsTotal = 0;
    enemyDefeats = 0;
    enemiesTotal = 0;
    enemyDefeatPointsObtained = 0;
    enemyCollectionPointsObtained = 0;
    enemyPointsTotal = 0;
    missionConsiderZeroTime = false;
    missionEndCondIdx = INVALID;
    missionEndFromPauseMenu = false;
    missionWasCleared = false;
    missionHudItemOldAmt1.clear();
    missionHudItemOldAmt2.clear();
    nrLivingLeaders = 0;
    leadersKod = 0;
    medalGotItJuiceTimer = 0.0f;
    lastCarryingTieBreaker = nullptr;
    pikminBornPerType.clear();
    pikminDeathsPerType.clear();
    
    game.framerateLastAvgPoint = 0;
    game.framerateHistory.clear();
    
    bossMusicState = BOSS_MUSIC_STATE_NEVER_PLAYED;
    game.audio.setCurrentSong("");
    game.audio.onSongFinished = [this] (const string& name) {
        string bossVictorySongName = game.curArea->bossVictoryOverrideSongName;
        if(bossVictorySongName.empty()) {
            bossVictorySongName = game.sysContentNames.sngBossVictory;
        }
        if(name == bossVictorySongName) {
            switch(bossMusicState) {
            case BOSS_MUSIC_STATE_VICTORY: {
                game.audio.setCurrentSong(game.curArea->songName, false);
                bossMusicState = BOSS_MUSIC_STATE_PAUSED;
            } default: {
                break;
            }
            }
        }
    };
    
    auto sparkAnimDbIt =
        game.content.globalAnimDbs.list.find(
            game.sysContentNames.anmSparks
        );
    if(sparkAnimDbIt == game.content.globalAnimDbs.list.end()) {
        game.log.write(
            LOG_LEVEL_ERROR,
            "Unknown global animation \"" + game.sysContentNames.anmSparks +
            "\" when trying to load the leader damage sparks!"
        );
    } else {
        game.sysContent.anmSparks.initToFirstAnim(
            &sparkAnimDbIt->second
        );
    }
    
    //Load the area.
    string scriptFilePath;
    if(
        !game.content.loadAreaAsCurrent(
            pathOfAreaToLoad, nullptr,
            CONTENT_LOAD_LEVEL_FULL, false, &scriptFilePath
        )
    ) {
        leave(GAMEPLAY_LEAVE_TARGET_AREA_SELECT);
        return;
    }
    
    if(!game.curArea->weatherCondition.blackoutStrength.empty()) {
        lightmapBmp = al_create_bitmap(game.winW, game.winH);
    }
    if(!game.curArea->weatherCondition.fogColor.empty()) {
        bmpFog =
            generateFogBitmap(
                game.curArea->weatherCondition.fogNear,
                game.curArea->weatherCondition.fogFar
            );
    }
    
    //Generate mobs.
    nextMobId = 1;
    if(game.perfMon) {
        game.perfMon->startMeasurement("Object generation");
    }
    
    vector<Mob*> mobsPerGen;
    
    forIdx(m, game.curArea->mobGenerators) {
        MobGen* mPtr = game.curArea->mobGenerators[m];
        bool valid = true;
        
        if(!mPtr->type) {
            valid = false;
        } else if(
            mPtr->type->category->id == MOB_CATEGORY_PIKMIN &&
            game.states.gameplay->mobs.pikmin.size() >=
            game.curArea->getMaxPikminInField()
        ) {
            valid = false;
        }
        
        if(valid) {
            Mob* newMob = createMob(mPtr);
            mobsPerGen.push_back(newMob);
        } else {
            mobsPerGen.push_back(nullptr);
        }
    }
    
    //Mob links.
    //Because mobs can create other mobs when loaded, mob gen index X
    //does not necessarily correspond to mob index X. Hence, we need
    //to keep the pointers to the created mobs in a vector, and use this
    //to link the mobs by (generator) index.
    forIdx(m, game.curArea->mobGenerators) {
        MobGen* genPtr = game.curArea->mobGenerators[m];
        Mob* mobPtr = mobsPerGen[m];
        if(!mobPtr) continue;
        
        forIdx(l, genPtr->linkIdxs) {
            size_t linkTargetGenIdx = genPtr->linkIdxs[l];
            Mob* linkTargetMobPtr = mobsPerGen[linkTargetGenIdx];
            mobPtr->links.push_back(linkTargetMobPtr);
        }
    }
    
    //Mobs stored inside other. Same logic as mob links.
    forIdx(m, game.curArea->mobGenerators) {
        MobGen* holdeeGenPtr = game.curArea->mobGenerators[m];
        if(holdeeGenPtr->storedInside == INVALID) continue;
        Mob* holdeePtr = mobsPerGen[m];
        Mob* holderMobPtr = mobsPerGen[holdeeGenPtr->storedInside];
        holderMobPtr->storeMobInside(holdeePtr);
    }
    
    //Save each path stop's sector.
    forIdx(s, game.curArea->pathStops) {
        game.curArea->pathStops[s]->sectorPtr =
            getSector(game.curArea->pathStops[s]->center, nullptr, true);
    }
    
    //Create liquids.
    forIdx(s, game.curArea->sectors) {
        Sector* sPtr = game.curArea->sectors[s];
        if(!sPtr->hazard) continue;
        if(!sPtr->hazard->associatedLiquid) continue;
        if(sPtr->liquid) continue;
        
        vector<Sector*> liquidSectors;
        
        sPtr->getNeighborSectorsConditionally(
        [sPtr] (Sector * s2) -> bool {
            return
            s2->hazard &&
            s2->hazard->associatedLiquid == sPtr->hazard->associatedLiquid;
        },
        liquidSectors
        );
        
        liquids.push_back(new Liquid(sPtr->hazard, liquidSectors));
        forIdx(s, liquidSectors) {
            liquidSectors[s]->liquid = liquids.back();
        }
    }
    
    //Sort leaders.
    sort(
        mobs.leaders.begin(), mobs.leaders.end(),
    [] (Leader * l1, Leader * l2) -> bool {
        size_t priorityL1 =
        find(
            game.config.leaders.order.begin(),
            game.config.leaders.order.end(), l1->leaType
        ) -
        game.config.leaders.order.begin();
        size_t priorityL2 =
        find(
            game.config.leaders.order.begin(),
            game.config.leaders.order.end(), l2->leaType
        ) -
        game.config.leaders.order.begin();
        return priorityL1 < priorityL2;
    }
    );
    
    if(game.perfMon) {
        game.perfMon->finishMeasurement();
    }
    
    //In case a leader is stored in another mob,
    //update the available list.
    updateAvailableLeaders();
    startingNrOfLeaders = mobs.leaders.size();
    
    forIdx(p, players) {
        Player& player = players[p];
        player.leaderIdx = INVALID;
        player.leaderPtr = nullptr;
        
        if(!mobs.leaders.empty()) {
            changeToNextLeader(&player, true, false, false, true);
        }
        
        player.whistle.nextDotTimer.start();
        player.whistle.nextRingTimer.start();
    }
    
    if(game.curArea->type == AREA_TYPE_MISSION) {
        //Organize mob groups.
        missionMobGroups.clear();
        forIdx(c, game.curArea->mission.mobGroups) {
            missionMobGroups.push_back(MissionMobGroupStatus());
            vector<size_t> idxs =
                game.curArea->mission.mobGroups[c].calculateList();
            missionMobGroups.back().remaining.reserve(idxs.size());
            forIdx(i, idxs) {
                missionMobGroups.back().remaining.insert(
                    mobsPerGen[idxs[i]]
                );
            }
            missionMobGroups.back().startingAmount =
                missionMobGroups.back().remaining.size();
        }
    }
    
    //Figure out the total amount of treasures and enemies, and their points.
    game.curArea->getTotalTreasureInfo(&treasuresTotal, &treasurePointsTotal);
    game.curArea->getTotalEnemyInfo(&enemiesTotal, &enemyPointsTotal);
    
    //Initialize the area's active cells.
    float areaWidth =
        game.curArea->bmap.nCols * GEOMETRY::BLOCKMAP_BLOCK_SIZE;
    float areaHeight =
        game.curArea->bmap.nRows * GEOMETRY::BLOCKMAP_BLOCK_SIZE;
    size_t nrAreaCellCols =
        ceil(areaWidth / GEOMETRY::AREA_CELL_SIZE) + 1;
    size_t nrAreaCellRows =
        ceil(areaHeight / GEOMETRY::AREA_CELL_SIZE) + 1;
        
    areaActiveCells.clear();
    areaActiveCells.assign(
        nrAreaCellCols, vector<bool>(nrAreaCellRows, false)
    );
    
    //Initialize some other things.
    areaRegions.clear();
    areaRegions.insert(
        areaRegions.begin(),
        game.curArea->regions.size(), AreaRegionStatus()
    );
    forIdx(d, game.curArea->decals) {
        game.curArea->decals[d]->compile();
    }
    
    pathMgr.handleAreaLoad();
    
    forIdx(p, players) {
        Player& player = players[p];
        player.hud = new Hud();
        player.hud->player = &player;
        player.inventory = new Inventory(&player);
    }
    
    dayMinutes = game.curArea->dayTimeStart;
    
    ScriptVarManager sprayVars(game.curArea->sprayAmounts);
    const map<string, string>& sprayVarMap = sprayVars.toMap();
    
    for(const auto& s : sprayVarMap) {
        size_t sprayIdx = 0;
        for(; sprayIdx < game.config.misc.sprayOrder.size(); sprayIdx++) {
            if(
                game.config.misc.sprayOrder[sprayIdx]->manifest->internalName ==
                s.first
            ) {
                break;
            }
        }
        if(sprayIdx == game.content.sprayTypes.list.size()) {
            game.log.write(
                LOG_LEVEL_ERROR,
                "Unknown spray type \"" + s.first + "\", "
                "while trying to set the starting number of sprays for "
                "area \"" + game.curArea->name + "\"!", nullptr
            );
            continue;
        }
        
        for(size_t t = 0; t < MAX_PLAYER_TEAMS; t++) {
            playerTeams[t].sprayStats[sprayIdx].nrSprays = s2i(s.second);
        }
    }
    
    //Load the area's script.
    scriptVM.fsm.curState = game.dummyFsmState;
    if(!scriptFilePath.empty()) {
        DataNode scriptFile;
        bool scriptFileExists = false;
        scriptFile.loadFile(
            scriptFilePath, &scriptFileExists, true, true
        );
        
        if(scriptFileExists) {
            scriptDef.unload();
            scriptDef.loadFromDataNode(&scriptFile);
            scriptVM.clear();
            scriptVM.init(&scriptDef);
            scriptVM.initFsm();
        }
    }
    
    //Effect caches.
    game.liquidLimitEffectCaches.clear();
    game.liquidLimitEffectCaches.insert(
        game.liquidLimitEffectCaches.begin(),
        game.curArea->edges.size(),
        EdgeOffsetCache()
    );
    updateOffsetEffectCaches(
        game.liquidLimitEffectCaches,
        unordered_set<Vertex*>(
            game.curArea->vertexes.begin(),
            game.curArea->vertexes.end()
        ),
        doesEdgeHaveLiquidLimit,
        getLiquidLimitLength,
        getLiquidLimitColor
    );
    game.wallSmoothingEffectCaches.clear();
    game.wallSmoothingEffectCaches.insert(
        game.wallSmoothingEffectCaches.begin(),
        game.curArea->edges.size(),
        EdgeOffsetCache()
    );
    updateOffsetEffectCaches(
        game.wallSmoothingEffectCaches,
        unordered_set<Vertex*>(
            game.curArea->vertexes.begin(),
            game.curArea->vertexes.end()
        ),
        doesEdgeHaveLedgeSmoothing,
        getLedgeSmoothingLength,
        getLedgeSmoothingColor
    );
    game.wallShadowEffectCaches.clear();
    game.wallShadowEffectCaches.insert(
        game.wallShadowEffectCaches.begin(),
        game.curArea->edges.size(),
        EdgeOffsetCache()
    );
    updateOffsetEffectCaches(
        game.wallShadowEffectCaches,
        unordered_set<Vertex*>(
            game.curArea->vertexes.begin(),
            game.curArea->vertexes.end()
        ),
        doesEdgeHaveWallShadow,
        getWallShadowLength,
        getWallShadowColor
    );
    
    //TODO Uncomment this when replays are implemented.
    /*
    replayTimer = timer(
        GAMEPLAY::REPLAY_SAVE_FREQUENCY,
    [this] () {
        this->replayTimer.start();
        vector<mob*> obstacles; //TODO
        gameplayReplay.addNewState(
            leaders, pikminList, enemies, treasures, onions, obstacles,
            curLeaderIdx
        );
    }
    );
    replayTimer.start();
    gameplayReplay.clear();*/
    
    //Report any errors or warnings with the loading process.
    game.log.stopAndReportBundle();
    
    if(game.perfMon) {
        game.perfMon->setAreaName(game.curArea->name);
        game.perfMon->leaveState();
        game.console.write(
            LOG_LEVEL_INFO,
            "Note: the performance monitor maker tool is running."
        );
    }
    
    enter();
    
    loading = false;
}


/**
 * @brief Loads all of the game's content.
 */
void GameplayState::loadGameContent() {
    game.content.reloadPacks();
    game.content.loadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_GUI,
        CONTENT_TYPE_PARTICLE_GEN,
        CONTENT_TYPE_GLOBAL_ANIMATION,
        CONTENT_TYPE_STATUS_TYPE,
        CONTENT_TYPE_LIQUID,
        CONTENT_TYPE_SPRAY_TYPE,
        CONTENT_TYPE_HAZARD,
        CONTENT_TYPE_WEATHER_CONDITION,
        CONTENT_TYPE_SPIKE_DAMAGE_TYPE,
    },
    CONTENT_LOAD_LEVEL_FULL
    );
    
    //Area manifests.
    game.content.loadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_AREA,
    },
    CONTENT_LOAD_LEVEL_BASIC
    );
    
    //Mob types.
    game.content.loadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_MOB_ANIMATION,
        CONTENT_TYPE_MOB_TYPE,
    },
    CONTENT_LOAD_LEVEL_FULL
    );
    
    //Register leader sub-group types.
    forIdx(p, game.config.pikmin.order) {
        subgroupTypes.registerType(
            SUBGROUP_TYPE_CATEGORY_PIKMIN, game.config.pikmin.order[p],
            game.config.pikmin.order[p]->bmpIcon
        );
    }
    
    vector<string> toolTypesVector;
    for(auto& t : game.content.mobTypes.list.tool) {
        toolTypesVector.push_back(t.first);
    }
    sort(toolTypesVector.begin(), toolTypesVector.end());
    forIdx(t, toolTypesVector) {
        ToolType* ttPtr = game.content.mobTypes.list.tool[toolTypesVector[t]];
        subgroupTypes.registerType(
            SUBGROUP_TYPE_CATEGORY_TOOL, ttPtr, ttPtr->bmpIcon
        );
    }
    
    subgroupTypes.registerType(SUBGROUP_TYPE_CATEGORY_LEADER);
}


/**
 * @brief Sends a script message to a mob. This calls the mob's
 * "message received" event, with the message as data.
 *
 * @param sender Mob that sent the message, if any.
 * @param receiver Mob that will receive the message.
 * @param msg The message.
 */
void GameplayState::sendScriptMessage(
    Mob* sender, Mob* receiver, string& msg
) const {
    sendScriptMessage(sender, &receiver->scriptVM, msg);
}


/**
 * @brief Sends a script message to a script VM. This calls the script VM's
 * "message received" event, with the message as data.
 *
 * @param sender Mob that sent the message, if any.
 * @param receiver Script VM that will receive the message.
 * @param msg The message.
 */
void GameplayState::sendScriptMessage(
    Mob* sender, ScriptVM* receiver, string& msg
) const {
    FsmEventDef* ev =
        receiver->fsm.getEvent(FSM_EV_RECEIVE_SCRIPT_MESSAGE);
    if(!ev) return;
    ev->run(receiver, (void*) &msg, (void*) sender);
}


/**
 * @brief Shows the pop-up about an inventory item update or usage to every
 * player in a team.
 *
 * @param team The team.
 * @param itemIName Internal name of the inventory item.
 * @param change Amount change, or 0 if not applicable.
 */
void GameplayState::showInventoryUpdateDisplay(
    PlayerTeam* team, const string& itemIName, int change
) {
    forIdx(p, team->players) {
        showInventoryUpdateDisplay(team->players[p], itemIName, change);
    }
}


/**
 * @brief Shows the pop-up about an inventory item update or usage to a
 * player.
 *
 * @param player The player.
 * @param itemIName Internal name of the inventory item.
 * @param change Amount change, or 0 if not applicable.
 */
void GameplayState::showInventoryUpdateDisplay(
    Player* player, const string& itemIName, int change
) {
    player->inventoryUpdateDisplayIName = itemIName;
    player->inventoryUpdateDisplayTimer =
        DRAWING::INVENTORY_SHORTCUT_DISPLAY_DURATION;
    player->inventoryUpdateDisplayChange = change;
}


/**
 * @brief Starts the fade out to leave the gameplay state.
 *
 * @param target Where to leave to.
 */
void GameplayState::startLeaving(const GAMEPLAY_LEAVE_TARGET target) {
    game.fadeMgr.startFade( false, [this, target] () { leave(target); });
}


/**
 * @brief Stops all leaders in their tracks, as far as player controls
 * are concerned.
 */
void GameplayState::stopAllLeaders() {
    forIdx(p, players) {
        Player& player = players[p];
        player.leaderMovement.reset();
        player.swarmMovement.reset();
        player.leaderCursorMov.reset();
    }
}


/**
 * @brief Tries to pause the game.
 */
void GameplayState::tryPause() {
    if(!loaded) return;
    if(pauseMenu) return;
    if(paused) return;
    if(cutsceneMsgBox) return;
    if(onionMenu) return;
    if(players.empty()) return;
    if(game.modal.responsive) return;
    doPlayerActionPause(&players[0], true, false);
}


/**
 * @brief Unloads the "gameplay" state from memory.
 */
void GameplayState::unload() {
    unloading = true;
    
    forIdx(p, players) {
        Player& player = players[p];
        if(player.hud) {
            player.hud->gui.destroy();
            delete player.hud;
            player.hud = nullptr;
            player.inventory->gui.destroy();
            delete player.inventory;
            player.inventory = nullptr;
        }
        
        player.leaderIdx = INVALID;
        player.leaderPtr = nullptr;
        
        player.closeToInteractableToUse = nullptr;
        player.closeToNestToOpen = nullptr;
        player.closeToPikminToPluck = nullptr;
        player.closeToShipToHeal = nullptr;
        
        player.view.cam.setPos(Point());
        player.view.cam.setZoom(1.0f);
        
        stopAllLeaders();
    }
    
    scriptVM.clear();
    scriptDef.unload();
    
    while(!mobs.all.empty()) {
        deleteMob(*mobs.all.begin(), true);
    }
    
    if(lightmapBmp) {
        al_destroy_bitmap(lightmapBmp);
        lightmapBmp = nullptr;
    }
    
    missionMobGroups.clear();
    pathMgr.clear();
    particles.clear();
    
    forIdx(l, liquids) {
        delete liquids[l];
    }
    liquids.clear();
    
    for(size_t t = 0; t < MAX_PLAYER_TEAMS; t++) {
        playerTeams[t].sprayStats.clear();
    }
    
    game.sysContent.anmSparks.clear();
    unloadGameContent();
    game.content.unloadCurrentArea(CONTENT_LOAD_LEVEL_FULL);
    
    if(bmpFog) {
        al_destroy_bitmap(bmpFog);
        bmpFog = nullptr;
    }
    
    if(cutsceneMsgBox) {
        delete cutsceneMsgBox;
        cutsceneMsgBox = nullptr;
    }
    if(onionMenu) {
        delete onionMenu;
        onionMenu = nullptr;
    }
    if(pauseMenu) {
        delete pauseMenu;
        pauseMenu = nullptr;
    }
    game.console.reset();
    game.makerDisplay.reset();
    
    unloading = false;
}


/**
 * @brief Unloads loaded game content.
 */
void GameplayState::unloadGameContent() {
    subgroupTypes.clear();
    
    game.content.unloadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_AREA,
        CONTENT_TYPE_WEATHER_CONDITION,
        CONTENT_TYPE_MOB_TYPE,
        CONTENT_TYPE_MOB_ANIMATION,
        CONTENT_TYPE_SPIKE_DAMAGE_TYPE,
        CONTENT_TYPE_HAZARD,
        CONTENT_TYPE_SPRAY_TYPE,
        CONTENT_TYPE_LIQUID,
        CONTENT_TYPE_STATUS_TYPE,
        CONTENT_TYPE_GLOBAL_ANIMATION,
        CONTENT_TYPE_PARTICLE_GEN,
        CONTENT_TYPE_GUI,
    }
    );
}


/**
 * @brief Updates the list of leaders available to be controlled.
 */
void GameplayState::updateAvailableLeaders() {
    //Build the list.
    availableLeaders.clear();
    forIdx(l, mobs.leaders) {
        if(mobs.leaders[l]->health <= 0.0f) continue;
        if(!mobs.leaders[l]->isGenerallyAvailable()) continue;
        availableLeaders.push_back(mobs.leaders[l]);
    }
    
    if(availableLeaders.empty()) {
        return;
    }
    
    //Sort it so that it follows the expected leader order.
    //If there are multiple leaders of the same type, leaders with a lower
    //mob index number come first.
    std::sort(
        availableLeaders.begin(), availableLeaders.end(),
    [] (const Leader * l1, const Leader * l2) -> bool {
        size_t l1OrderIdx = INVALID;
        size_t l2OrderIdx = INVALID;
        forIdx(t, game.config.leaders.order) {
            if(game.config.leaders.order[t] == l1->type) l1OrderIdx = t;
            if(game.config.leaders.order[t] == l2->type) l2OrderIdx = t;
        }
        if(l1OrderIdx == l2OrderIdx) {
            return l1->id < l2->id;
        }
        return l1OrderIdx < l2OrderIdx;
    }
    );
    
    //Update the current leader's index, which could've changed.
    forIdx(p, players) {
        Player& player = players[p];
        forIdx(l, availableLeaders) {
            if(availableLeaders[l] == player.leaderPtr) {
                player.leaderIdx = l;
                break;
            }
        }
    }
}


/**
 * @brief Updates the variables that indicate what the closest
 * group member of the standby subgroup is, for the current
 * standby subgroup, the previous, and the next.
 *
 * In the case all candidate members are out of reach,
 * this gets set to the closest. Otherwise, it gets set to the closest
 * and more mature one.
 * Sets to nullptr if there is no member of that subgroup available.
 *
 * @param player The player responsible.
 */
void GameplayState::updateClosestGroupMembers(Player* player) {
    player->closestGroupMember[BUBBLE_RELATION_PREVIOUS] = nullptr;
    player->closestGroupMember[BUBBLE_RELATION_CURRENT] = nullptr;
    player->closestGroupMember[BUBBLE_RELATION_NEXT] = nullptr;
    player->closestGroupMemberDistant = false;
    
    if(!player->leaderPtr) return;
    if(player->leaderPtr->group->members.empty()) {
        player->leaderPtr->updateThrowVariables();
        return;
    }
    
    //Get the closest group members for the three relevant subgroup types.
    SubgroupType* prevType;
    player->leaderPtr->group->getNextStandbyType(true, &prevType);
    
    if(prevType) {
        player->closestGroupMember[BUBBLE_RELATION_PREVIOUS] =
            getClosestGroupMember(player, prevType);
    }
    
    if(player->leaderPtr->group->curStandbyType) {
        player->closestGroupMember[BUBBLE_RELATION_CURRENT] =
            getClosestGroupMember(
                player,
                player->leaderPtr->group->curStandbyType,
                &player->closestGroupMemberDistant
            );
    }
    
    SubgroupType* nextType;
    player->leaderPtr->group->getNextStandbyType(false, &nextType);
    
    if(nextType) {
        player->closestGroupMember[BUBBLE_RELATION_NEXT] =
            getClosestGroupMember(player, nextType);
    }
    
    if(player->closestGroupMember[BUBBLE_RELATION_CURRENT]) {
        player->leaderPtr->updateThrowVariables();
    }
}


#pragma endregion
#pragma region Interlude info


/**
 * @brief Gets the current interlude's ID.
 *
 * @return The ID.
 */
INTERLUDE InterludeInfo::get() {
    return curId;
}


/**
 * @brief Gets the current interlude's time spent.
 *
 * @return The time.
 */
float InterludeInfo::getTime() {
    return curTime;
}


/**
 * @brief Overrides the time spent in the current interlude to be
 * the specified amount.
 *
 * @param time The new time.
 */
void InterludeInfo::overrideTime(float time) {
    curTime = time;
}


/**
 * @brief Sets the current interlude to be this one.
 *
 * @param id ID of the new interlude.
 * @param instantVolumeChange Whether the volume of sound effects should
 * change instantly or gradually.
 */
void InterludeInfo::set(INTERLUDE id, bool instantVolumeChange) {
    bool wasInInterlude = curId != INTERLUDE_NONE;
    
    curId = id;
    curTime = 0.0f;
    
    bool isInInterlude = curId != INTERLUDE_NONE;
    
    if(!wasInInterlude && isInInterlude) {
        game.audio.handleInterludeStart(instantVolumeChange);
        game.controls.setGameState(CONTROLS_GAME_STATE_INTERLUDE);
    } else if(wasInInterlude && !isInInterlude) {
        game.audio.handleInterludeEnd(instantVolumeChange);
        game.controls.setGameState(CONTROLS_GAME_STATE_GAMEPLAY);
    }
}


/**
 * @brief Ticks time by one frame of logic.
 *
 * @param deltaT How long the frame's tick is, in seconds.
 */
void InterludeInfo::tick(float deltaT) {
    if(curId != INTERLUDE_NONE) {
        curTime += deltaT;
    }
}


#pragma endregion
#pragma region Mission mob group status


/**
 * @brief Returns the total combined health of the remaining mobs.
 *
 * @return The total.
 */
float MissionMobGroupStatus::getCombinedHealth() const {
    float total = 0.0f;
    for(Mob* m : remaining) {
        total += m->health;
    }
    return total;
}


/**
 * @brief Returns how many mobs have been cleared.
 *
 * @return The amount.
 */
size_t MissionMobGroupStatus::getNrCleared() const {
    return startingAmount - remaining.size();
}


/**
 * @brief Marks a mob as cleared by removing it from the list, if it's there.
 *
 * @param m The mob.
 * @return Whether the mob is in the list.
 */
bool MissionMobGroupStatus::remove(Mob* m) {
    auto it = findInContainer(remaining, m);
    if(it == remaining.end()) {
        return false;
    }
    game.states.gameplay->lastMobClearedPos = m->center;
    remaining.erase(it);
    return true;
}


#pragma endregion
