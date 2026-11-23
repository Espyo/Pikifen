/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Global game-related functions.
 */

#undef _CMATH_

#include <algorithm>
#include <iostream>

#include <allegro5/allegro_native_dialog.h>

#include "game.hpp"

#include "../lib/imgui/imgui_impl_allegro5.h"
#include "../util/allegro_utils.hpp"
#include "../util/general_utils.hpp"
#include "drawing.hpp"
#include "init.hpp"
#include "load.hpp"
#include "misc_functions.hpp"


namespace GAME {

//Maximum alpha [0 - 1] of the cursor's trail -- the alpha near the cursor.
const float CURSOR_TRAIL_MAX_ALPHA = 0.30f;

//Maximum width of the cursor's trail -- the width near the cursor.
const float CURSOR_TRAIL_MAX_WIDTH = 30.0f;

//How far the cursor must move from its current spot before the next spot.
const float CURSOR_TRAIL_MIN_SPOT_DIFF = 4.0f;

//Every X seconds, the cursor's position is saved, to create the trail effect.
const float CURSOR_TRAIL_SAVE_INTERVAL = 0.016f;

//Number of positions of the cursor to keep track of.
const unsigned char CURSOR_TRAIL_SAVE_N_SPOTS = 16;

//Duration of full-window fades.
const float FADE_DURATION = 0.15f;

//Duration of slow full-window fades.
const float FADE_SLOW_DURATION = 0.5f;

//When getting a framerate average, use a sample of this size.
const size_t FRAMERATE_AVG_SAMPLE_SIZE = 60;

//Only save the latest N FPS samples.
const size_t FRAMERATE_HISTORY_SIZE = 300;

//Maximum number of consecutive script actions allowed. Any more and it is
//likely an infinite loop.
const size_t MAX_CONSECUTIVE_SCRIPT_ACTIONS = 1000;

}


/**
 * @brief Changes to a different game state.
 *
 * @param newState State to change to.
 * @param unloadCurrent If true, the current state is unloaded from memory.
 * If you try to change to that state when it is not loaded,
 * things will go wrong.
 */
void Game::changeState(
    GameState* newState, bool unloadCurrent
) {
    if(curState && unloadCurrent) {
        curState->unload();
        curState->loaded = false;
    }
    
    curState = newState;
    
    //Because during the loading screens there is no activity, on the
    //next frame, the game will assume the time between that and the last
    //non-loading frame is normal. This could be something like 2 seconds.
    //Let's reset the deltaT, then.
    resetDeltaT = true;
}


/**
 * @brief Draws the framerate chart for the system information visualizer.
 *
 * @param y Y coordinate to draw at.
 */
void Game::drawFramerateChart(int y) const {
    const ALLEGRO_COLOR CHART_BG_COLOR = al_map_rgba(0, 0, 0, 192);
    const ALLEGRO_COLOR CHART_FRAME_COLOR = al_map_rgba(24, 96, 192, 192);
    const ALLEGRO_COLOR TARGET_FPS_COLOR = al_map_rgba(128, 224, 128, 48);
    
    int startX = winW - GAME::FRAMERATE_HISTORY_SIZE - CONSOLE::PADDING * 2;
    int startY = y + CONSOLE::PADDING;
    if(showSystemInfo && !framerateHistory.empty()) {
        //Draw the framerate chart.
        al_draw_filled_rectangle(
            startX, startY,
            startX + GAME::FRAMERATE_HISTORY_SIZE, startY + 100,
            CHART_BG_COLOR
        );
        double chartMin = 1.0f; //1 FPS.
        double chartMax =
            options.advanced.targetFps +
            options.advanced.targetFps * 0.05f;
        forIdx(f, framerateHistory) {
            float fps =
                std::min(
                    (float) (1.0f / framerateHistory[f]),
                    (float) options.advanced.targetFps
                );
            float fpsY = interpolateNumber(fps, chartMin, chartMax, 0, 100);
            al_draw_line(
                startX + f + 0.5, startY,
                startX + f + 0.5, startY + fpsY,
                CHART_FRAME_COLOR, 1
            );
        }
        float targetFpsY =
            interpolateNumber(
                options.advanced.targetFps,
                chartMin, chartMax,
                0, 100
            );
        al_draw_line(
            startX, startY + targetFpsY,
            startX + GAME::FRAMERATE_HISTORY_SIZE, startY + targetFpsY,
            TARGET_FPS_COLOR, 1
        );
    }
}


/**
 * @brief Returns the name of the current state.
 *
 * @return The name.
 */
string Game::getCurStateName() const {
    if(!curState) return "none";
    return curState->getName();
}


/**
 * @brief Performs some global drawings to run every frame.
 */
void Game::globalDrawing() {
    //Dear ImGui.
    if(debug.showDearImGuiDemo) {
        ImGui::ShowDemoWindow();
    }
    ImGui::Render();
    if(!skipDearImGuiFrame) {
        ImGui_ImplAllegro5_RenderDrawData(ImGui::GetDrawData());
    } else {
        skipDearImGuiFrame = false;
    }
    
    //Console.
    int consoleHeight = console.draw(0);
    makerDisplay.draw(consoleHeight + CONSOLE::PADDING);
    drawFramerateChart(consoleHeight + CONSOLE::PADDING);
    
    //Fade manager.
    if(!debug.showDearImGuiDemo) {
        fadeMgr.draw();
    }
    
    //System notifications.
    systemNotifications.draw();
}


/**
 * @brief Handles an Allegro event related to user input.
 *
 * @param ev Event to handle.
 */
void Game::globalHandleAllegroInputEvent(const ALLEGRO_EVENT& ev) {
    if(
        ev.type == ALLEGRO_EVENT_MOUSE_AXES ||
        ev.type == ALLEGRO_EVENT_MOUSE_WARPED ||
        ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN ||
        ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP
    ) {
        //Mouse cursor movement.
        mouseCursor.updatePos(ev);
        mouseCursor.movedThisFrame = true;
        
    } else if(ev.type == ALLEGRO_EVENT_MOUSE_LEAVE_DISPLAY) {
        //Mouse cursor left window.
        mouseCursor.onWindow = false;
        
    } else if(ev.type == ALLEGRO_EVENT_MOUSE_ENTER_DISPLAY) {
        //Mouse cursor entered window.
        mouseCursor.onWindow = true;
        
    }
    
    //Controller event debugging.
    if(debug.showControllerEvents) {
        string line;
        
        if(ev.type == ALLEGRO_EVENT_JOYSTICK_AXIS) {
            line =
                "Controller event: stick " + i2s(ev.joystick.stick) + " "
                " axis " + i2s(ev.joystick.axis) + " "
                " pos " + f2s(ev.joystick.pos);
        } else if(ev.type == ALLEGRO_EVENT_JOYSTICK_BUTTON_DOWN) {
            line =
                "Controller event: button down " + i2s(ev.joystick.button);
        } else if(ev.type == ALLEGRO_EVENT_JOYSTICK_BUTTON_UP) {
            line =
                "Controller event: button up " + i2s(ev.joystick.button);
        }
        
        if(!line.empty()) {
            console.write(LOG_LEVEL_INFO, line, 5.0f);
        }
    }
    
    //Hardware mediator.
    hardware.handleAllegroInputEvent(ev);
    
    //Maker console.
    if(console.handleAllegroInputEvent(ev)) {
        skipEventForControlMediator = true;
    }
    
    //Dear ImGui.
    ImGui_ImplAllegro5_ProcessEvent((ALLEGRO_EVENT*) &ev);
}


/**
 * @brief Handles an Allegro event not related to user input.
 *
 * @param ev Event to handle.
 */
void Game::globalHandleAllegroOtherEvent(const ALLEGRO_EVENT& ev) {
    if(ev.type == ALLEGRO_EVENT_AUDIO_STREAM_FINISHED) {
        //Audio stream finished.
        audio.handleStreamFinished(
            (ALLEGRO_AUDIO_STREAM*) (ev.any.source)
        );
        
    } else if(ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
        //Hitting the X on the game window.
        isGameRunning = false;
        
    } else if(ev.type == ALLEGRO_EVENT_DISPLAY_SWITCH_OUT) {
        //Switching to another window.
        controls.releaseEverything();
        
    } else if(ev.type == ALLEGRO_EVENT_DISPLAY_SWITCH_IN) {
        //On Windows, when you tab out then back in, sometimes you'd see
        //weird artifacts. This workaround fixes it.
        al_resize_display(display, winW, winH);
        
    }
    
    //Dear ImGui.
    ImGui_ImplAllegro5_ProcessEvent((ALLEGRO_EVENT*) &ev);
}


/**
 * @brief Handles loading the current state.
 *
 * @return Whether gameplay logic can run this frame.
 */
bool Game::handleStateLoading() {
    //We need to load the current state. Start the loading thread.
    if(!curState->loading && !curState->loaded) {
        curState->loading = true;
        loadingThread = al_create_thread(loadStateThreaded, curState);
        al_start_thread(loadingThread);
    }

    //We have finished loading. Destroy the loading thread.
    if(curState->loaded && curState->loading) {
        curState->loading = false;
        al_join_thread(loadingThread, NULL);
        al_convert_memory_bitmaps();
        al_destroy_thread(loadingThread);
    }

    //Currently loading. Draw a loading screen.
    if(curState->loading) {
        if(game.curArea == nullptr) {
            drawLoadingScreen("", "", "", 1.0);
        } else {
            drawLoadingScreen(game.curArea->name, game.curArea->subtitle, game.curArea->maker, 1.0);
        }
        al_flip_display();
        return false;
    }
    return true;
}


/**
 * @brief Handles a system player action, if possible.
 *
 * @param action The action.
 * @return Whether it got handled.
 */
bool Game::globalHandleSystemPlayerAction(const Inpution::Action& action) {
    bool isSystemAction =
        controls.getActionTypeById(
            (PLAYER_ACTION_TYPE) action.actionTypeId
        ).category ==
        PLAYER_ACTION_CAT_SYSTEM;
    if(!isSystemAction) return false;
    if(action.value < 0.5f) return false;
    
    switch(action.actionTypeId) {
    case PLAYER_ACTION_TYPE_SYSTEM_INFO: {
        showSystemInfo = !showSystemInfo;
        break;
        
    } case PLAYER_ACTION_TYPE_SCREENSHOT: {
        saveScreenshot();
        break;
    }
    }
    
    return true;
}


/**
 * @brief Performs some global logic to run every frame,
 * after the state's logic.
 */
void Game::globalLogicPost() {
    if(
        mouseCursor.movedThisFrame ||
        !game.options.advanced.hideStoppedMouseCursor
    ) {
        mouseCursor.stoppedTimer = MOUSE_CURSOR::HIDE_TIMER_DURATION;
        mouseCursor.intendedAlpha = 1.0f;
    } else {
        mouseCursor.stoppedTimer -= deltaT;
        if(mouseCursor.stoppedTimer <= 0.0f) {
            mouseCursor.intendedAlpha = 0.0f;
        }
    }
    if(mouseCursor.purposely0Alpha) {
        mouseCursor.alpha = 0.0f;
        mouseCursor.intendedAlpha = 0.0f;
    }
    
    mouseCursor.alpha =
        inchTowards(
            mouseCursor.alpha, mouseCursor.intendedAlpha,
            mouseCursor.intendedAlpha > mouseCursor.alpha ?
            (MOUSE_CURSOR::HIDE_UP_SPEED * deltaT) :
            (MOUSE_CURSOR::HIDE_DOWN_SPEED * deltaT)
        );
    mouseCursor.movedThisFrame = false;
}


/**
 * @brief Performs some global logic to run every frame, before the state's
 * logic.
 */
void Game::globalLogicPre() {
    //Debug printing.
    vector<Inpution::Action> actions = controls.getActionQueue();
    if(debug.showPlayerActions && !actions.empty()) {
        string str = "Actions: ";
        forIdx(a, actions) {
            string actionName =
                controls.getActionTypeById(
                    (PLAYER_ACTION_TYPE) actions[a].actionTypeId
                ).name;
            str += resizeString(actionName, 15);
            str += " ";
            str += resizeString(f2s(actions[a].value), 3);
            str += " F" + i2s(actions[a].flags);
            if(a < actions.size() - 1) {
                str += " | ";
            }
        }
        console.write(LOG_LEVEL_INFO, str, 5.0f);
    }
    
    //Player action handling.
    for(size_t a = 0; a < actions.size();) {
        if(makerTools.handleGeneralPlayerAction(actions[a])) {
            eraseInVector(actions, a);
        } else if(globalHandleSystemPlayerAction(actions[a])) {
            eraseInVector(actions, a);
        } else {
            a++;
        }
    }
    
    //Cursor trail.
    if(options.advanced.drawCursorTrail) {
        mouseCursor.saveTimer.tick(deltaT);
    }
    
    //Audio.
    audio.tick(deltaT);
    
    //Maker tools.
    makerTools.tick(deltaT);
    
    //Console.
    console.tick(deltaT);
    makerDisplay.tick(deltaT);
    
    //System things.
    processSystemInfo();
    systemNotifications.tick(deltaT);
    
    //Dear ImGui.
    ImGui_ImplAllegro5_NewFrame();
    ImGui::NewFrame();
}


/**
 * @brief The main loop of the program. Processes events,
 * ticks frames of gameplay, etc.
 */
void Game::mainLoop() {
    ALLEGRO_EVENT ev;
    
    prevFrameStartTime = 0.0;
    al_start_timer(mainTimer);
    
    while(isGameRunning) {
        al_wait_for_event(eventQueue, &ev);
        
        if(isAllegroEventUserInput(ev)) {
            globalHandleAllegroInputEvent(ev);
            curState->handleAllegroInputEvent(ev);
            if(!skipEventForControlMediator) {
                controls.handleAllegroInputEvent(ev);
            }
            skipEventForControlMediator = false;
            
        } else {
            globalHandleAllegroOtherEvent(ev);
            curState->handleAllegroOtherEvent(ev);
            
        }
        
        if(ev.type == ALLEGRO_EVENT_TIMER) {
            processFrame();
        }
    }
}


/**
 * @brief Processes one frame of gameplay.
 */
void Game::processFrame() {
    if(!al_is_event_queue_empty(eventQueue)) return;
    
    double curFrameStartTime = al_get_time();
    if(resetDeltaT) {
        //Failsafe.
        prevFrameStartTime =
            curFrameStartTime -
            1.0f / options.advanced.targetFps;
        resetDeltaT = false;
    }
    
    float realDeltaT =
        curFrameStartTime - prevFrameStartTime;
    statistics.runtime += realDeltaT;
    
    //Anti speed-burst cap.
    deltaT = std::min(realDeltaT, 0.2f);
    
    timePassed += deltaT;
    GameState* prevState = curState;
    
    if(handleStateLoading()) {
        controls.newFrame(deltaT);
        globalLogicPre();
        curState->doLogic();
        globalLogicPost();
                    
        if(curState == prevState && curState->loaded) {
            //Only draw if we didn't change states in the meantime.
            curState->doDrawing();
            globalDrawing();
            al_flip_display();
        } else {
            ImGui::EndFrame();
        }
    }
    
    if(curState == prevState) {
        //Only draw if we didn't change states in the meantime.
        curState->doDrawing();
        globalDrawing();
        al_flip_display();
    } else {
        ImGui::EndFrame();
    }
    
    double curFrameEndTime = al_get_time();
    curFrameProcessTime =
        curFrameEndTime - curFrameStartTime;
        
    prevFrameStartTime = curFrameStartTime;
}


/**
 * @brief Processes the system information visualizer for this frame.
 */
void Game::processSystemInfo() {
    if(!showSystemInfo) {
        framerateLastAvgPoint = 0;
        framerateHistory.clear();
        return;
    }
    
    //Make sure that speed changes don't affect the FPS calculation.
    double realDeltaT = deltaT;
    if(makerTools.changingSpeed) {
        realDeltaT /= makerTools.changedSpeedMultiplier;
    }
    
    framerateHistory.push_back(curFrameProcessTime);
    if(framerateHistory.size() > GAME::FRAMERATE_HISTORY_SIZE) {
        framerateHistory.erase(framerateHistory.begin());
    }
    
    framerateLastAvgPoint++;
    
    double sampleAvg;
    double sampleAvgCapped;
    
    if(framerateLastAvgPoint >= GAME::FRAMERATE_AVG_SAMPLE_SIZE) {
        //Let's get an average, using FRAMERATE_AVG_SAMPLE_SIZE frames.
        //If we can fit a sample of this size using the most recent
        //unsampled frames, then use those. Otherwise, keep using the last
        //block, which starts at framerateLastAvgPoint.
        //This makes it so the average stays the same for a bit of time,
        //so the player can actually read it.
        if(
            framerateLastAvgPoint >
            GAME::FRAMERATE_AVG_SAMPLE_SIZE * 2
        ) {
            framerateLastAvgPoint =
                GAME::FRAMERATE_AVG_SAMPLE_SIZE;
        }
        double sampleAvgSum = 0;
        double sampleAvgCappedSum = 0;
        size_t sampleAvgPointCount = 0;
        size_t sampleSize =
            std::min(
                (size_t) GAME::FRAMERATE_AVG_SAMPLE_SIZE,
                framerateHistory.size()
            );
            
        for(size_t f = 0; f < sampleSize; f++) {
            size_t idx =
                framerateHistory.size() -
                framerateLastAvgPoint + f;
            sampleAvgSum += framerateHistory[idx];
            sampleAvgCappedSum +=
                std::max(
                    framerateHistory[idx],
                    (double) (1.0f / options.advanced.targetFps)
                );
            sampleAvgPointCount++;
        }
        
        sampleAvg =
            sampleAvgSum / (float) sampleAvgPointCount;
        sampleAvgCapped =
            sampleAvgCappedSum / (float) sampleAvgPointCount;
            
    } else {
        //If there are fewer than FRAMERATE_AVG_SAMPLE_SIZE frames in
        //the history, the average will change every frame until we get
        //that. This defeats the purpose of a smoothly-updating number,
        //so until that requirement is filled, let's stick to the oldest
        //record.
        sampleAvg = framerateHistory[0];
        sampleAvgCapped =
            std::max(
                framerateHistory[0],
                (double) (1.0f / options.advanced.targetFps)
            );
            
    }
    
    string headerStr =
        resizeString("", 12) +
        resizeString("Now", 12) +
        resizeString("Average", 12) +
        resizeString("Target", 12);
    string fpsStr =
        resizeString("FPS:", 12) +
        resizeString(std::to_string(1.0f / realDeltaT), 12) +
        resizeString(std::to_string(1.0f / sampleAvgCapped), 12) +
        resizeString(i2s(options.advanced.targetFps), 12);
    string fpsUncappedStr =
        resizeString("FPS uncap.:", 12) +
        resizeString(std::to_string(1.0f / curFrameProcessTime), 12) +
        resizeString(std::to_string(1.0f / sampleAvg), 12) +
        resizeString("-", 12);
    string frameTimeStr =
        resizeString("Frame time:", 12) +
        resizeString(std::to_string(curFrameProcessTime), 12) +
        resizeString(std::to_string(sampleAvg), 12) +
        resizeString(
            std::to_string(1.0f / options.advanced.targetFps), 12
        );
    string nMobsStr = "-";
    string nActiveMobs = "-";
    string nParticlesStr = "-";
    string nBitmapsLoaded = i2s(content.bitmaps.list.getListSize());
    string nBitmapUses = i2s(content.bitmaps.list.getTotalUses());
    string nSoundsLoaded = i2s(content.sounds.list.getListSize());
    string nSoundUses = i2s(content.sounds.list.getTotalUses());
    string nSoundSources = i2s(game.audio.getSourceCount());
    string resolutionStr = i2s(winW) + "x" + i2s(winH);
    string areaVersionStr = "-";
    string areaMakerStr = "-";
    string gameVersionStr =
        config.general.version.empty() ? "-" : config.general.version;
    uint32_t allegroVersion = al_get_allegro_version();
    int allegroMajor = allegroVersion >> 24;
    int allegroMinor = (allegroVersion >> 16) & 255;
    int allegroRevision = (allegroVersion >> 8) & 255;
    int allegroRelease = allegroVersion & 255;
    string allegroVersionStr =
        i2s(allegroMajor) + "." + i2s(allegroMinor) + "." +
        i2s(allegroRevision) + "." + i2s(allegroRelease);
    string dearImGuiVersionStr(ImGui::GetVersion());
    
    if(states.gameplay->loaded) {
        nMobsStr =
            resizeString(i2s(states.gameplay->mobs.all.size()), 7);
        nParticlesStr =
            resizeString(i2s(states.gameplay->particles.getCount()), 7);
        areaVersionStr =
            curArea->version.empty() ? "-" : curArea->version;
        areaMakerStr =
            curArea->maker.empty() ? "-" : curArea->maker;
            
        size_t activeMobCount = 0;
        forIdx(m, states.gameplay->mobs.all) {
            if(states.gameplay->mobs.all[m]->isActive) {
                activeMobCount++;
            }
        }
        nActiveMobs = i2s(activeMobCount);
    }
    
    makerDisplay.write(
        headerStr +
        "\n" +
        fpsStr +
        "\n" +
        fpsUncappedStr +
        "\n" +
        frameTimeStr +
        "\n"
        "\n"
        "Area version " + areaVersionStr + ", by " + areaMakerStr +
        "\n"
        "Mobs: " + nMobsStr + " (" + nActiveMobs + " active) | "
        "Particles: " + nParticlesStr +
        "\n"
        "\n"
        "Bitmaps: " + nBitmapsLoaded + " (" + nBitmapUses + " uses) | " +
        "Sounds: " + nSoundsLoaded + " (" + nSoundUses + " uses) | " +
        "Sound sources: " + nSoundSources +
        "\n"
        "\n"
        "Resolution: " + resolutionStr +
        "\n"
        "Pikifen version " + getEngineVersionString(true, true) + " | "
        "Game version " + gameVersionStr +
        "\n"
        "Allegro version " + allegroVersionStr + " | "
        "Dear ImGui version " + dearImGuiVersionStr
    );
}


/**
 * @brief Registers an Allegro audio stream's event source into the event
 * queue.
 *
 * @param stream The audio stream.
 */
void Game::registerAudioStreamSource(ALLEGRO_AUDIO_STREAM* stream) {
    al_register_event_source(
        eventQueue,
        al_get_audio_stream_event_source(stream)
    );
}


/**
 * @brief Shuts down the program, cleanly freeing everything.
 */
void Game::shutdown() {
    if(perfMon) {
        perfMon->saveLog();
    }
    
    if(curState) {
        curState->unload();
    }
    
    modal.destroy();
    inventoryItems.clear();
    
    content.unloadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_MISC,
        CONTENT_TYPE_BITMAP,
        CONTENT_TYPE_SOUND,
        CONTENT_TYPE_SONG_TRACK,
        CONTENT_TYPE_SONG,
    }
    );
    
    delete dummyFsmState;
    
    unloadMiscResources();
    destroyMobCategories();
    states.destroy();
    destroyMisc();
    destroyEventThings(mainTimer, eventQueue);
    destroyAllegro();
}


/**
 * @brief Starts up the program, setting up everything that's necessary.
 *
 * @return 0 if everything is okay, otherwise a return code to quit the
 * program with.
 */
int Game::start() {
    //Allegro initializations.
    initAllegro();
    
    //Panic check: is there a game_data folder?
    if(folderToVector(FOLDER_PATHS_FROM_ROOT::GAME_DATA, true).empty()) {
        string header =
            FOLDER_NAMES::GAME_DATA + " folder not found!";
        string text =
            "Could not find the \"" + FOLDER_NAMES::GAME_DATA + "\" folder! "
            "If you are running the engine from a zip file, "
            "you have to unpack it first.";
        showOSMessageBox(
            nullptr, header.c_str(), header.c_str(), text.c_str(),
            nullptr, ALLEGRO_MESSAGEBOX_ERROR
        );
        return -1;
    }
    
    //Essentials.
    initEssentials();
    states.init();
    
    //Controls and options.
    initControls();
    loadOptions();
    saveOptions(); //This creates the file if it did not exist.
    loadStatistics();
    statistics.startups++;
    saveStatistics();
    
    //Event stuff.
    initEventThings(mainTimer, eventQueue);
    
    //Other fundamental initializations and loadings.
    initMisc();
    initDebugConfig();
    initErrorBitmap();
    content.reloadPacks();
    content.loadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_MISC,
        CONTENT_TYPE_BITMAP,
        CONTENT_TYPE_SOUND,
        CONTENT_TYPE_SONG_TRACK,
        CONTENT_TYPE_SONG,
    },
    CONTENT_LOAD_LEVEL_FULL
    );
    loadFonts();
    loadMiscGraphics();
    loadMiscSounds();
    
    //Init Dear ImGui.
    initDearImGui();
    
    //Init and load some engine things.
    initFsmEventTypes();
    initScriptActionTypes();
    initMobCategories();
    initMiscDatabases();
    initInventoryItems();
    initMakerToolTypes();
    loadMakerTools();
    saveMakerTools();
    
    dummyFsmState = new FsmStateDef("dummy");
    
    if(makerTools.usePerfMon) {
        perfMon = new PerformanceMonitor();
    }
    
    //Auto-start in some state.
    if(
        makerTools.enabled &&
        makerTools.autoStartState == "play" &&
        !makerTools.autoStartOption.empty()
    ) {
        states.gameplay->pathOfAreaToLoad =
            makerTools.autoStartOption;
        changeState(states.gameplay);
        
    } else if(
        makerTools.enabled &&
        makerTools.autoStartState == "animation_editor"
    ) {
        states.animationEd->autoLoadFile =
            makerTools.autoStartOption;
        changeState(states.animationEd);
        
    } else if(
        makerTools.enabled &&
        makerTools.autoStartState == "area_editor"
    ) {
        states.areaEd->autoLoadFolder =
            makerTools.autoStartOption;
        changeState(states.areaEd);
        
    } else if(
        makerTools.enabled &&
        makerTools.autoStartState == "gui_editor"
    ) {
        states.guiEd->autoLoadFile =
            makerTools.autoStartOption;
        changeState(states.guiEd);
    } else if(
        makerTools.enabled &&
        makerTools.autoStartState == "particle_editor"
    ) {
        states.particleEd->autoLoadFile =
            makerTools.autoStartOption;
        changeState(states.particleEd);
    } else {
        changeState(states.titleScreen);
    }
    
    return 0;
}


/**
 * @brief Loads a state using multithreading
 *
 * @param thread Thread object to run on.
 * @param arg the state to load.
 */
void* Game::loadStateThreaded(ALLEGRO_THREAD *thread, void *arg) {
    //Since we're on a new thread, we need to reset the bitmap flags
    int newBitmapFlags = ALLEGRO_NO_PREMULTIPLIED_ALPHA;
    if(game.options.advanced.smoothScaling) {
        enableFlag(newBitmapFlags, ALLEGRO_MAG_LINEAR);
        enableFlag(newBitmapFlags, ALLEGRO_MIN_LINEAR);
    }
    if(game.options.advanced.mipmapsEnabled) {
        enableFlag(newBitmapFlags, ALLEGRO_MIPMAP);
    }
    al_add_new_bitmap_flag(newBitmapFlags);
    
    GameState* curState = (GameState*)arg;
    curState->load(); //Loads the state 
    curState->loaded = true;

    return NULL;
}


/**
 * @brief Unloads a loaded state that never got to be unloaded. This should only
 * be the case if changeState was called with instructions to not
 * unload the previous one.
 *
 * @param loadedState Loaded state to unload.
 */
void Game::unloadLoadedState(GameState* loadedState) {
    loadedState->unload();
    loadedState->loaded = false;
}


/**
 * @brief Unregisters an Allegro audio stream's event source from the event
 * queue.
 *
 * @param stream The audio stream.
 */
void Game::unregisterAudioStreamSource(ALLEGRO_AUDIO_STREAM* stream) {
    al_unregister_event_source(
        eventQueue,
        al_get_audio_stream_event_source(stream)
    );
}


/**
 * @brief Destroys the states in the list.
 */
void GameStateList::destroy() {
    delete animationEd;
    delete areaEd;
    delete annexScreen;
    delete gameplay;
    delete guiEd;
    delete particleEd;
    delete titleScreen;
    delete results;
    
    animationEd = nullptr;
    areaEd = nullptr;
    gameplay = nullptr;
    guiEd = nullptr;
    particleEd = nullptr;
    titleScreen = nullptr;
    results = nullptr;
}


/**
 * @brief Initializes the states in the list.
 */
void GameStateList::init() {
    animationEd = new AnimationEditor();
    areaEd = new AreaEditor();
    annexScreen = new AnnexScreen();
    gameplay = new GameplayState();
    guiEd = new GuiEditor();
    particleEd = new ParticleEditor();
    titleScreen = new TitleScreen();
    results = new Results();
}


Game game;
