/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for the class that holds everything about the game.
 */

#pragma once

#define ALLEGRO_UNSTABLE
#include <allegro5/allegro.h>

#include "../game_state/game_state.hpp"

#include "../content/area/area.hpp"
#include "../content/content_manager.hpp"
#include "../content/script/action_types.hpp"
#include "../game_state/animation_editor/editor.hpp"
#include "../game_state/annex_screen.hpp"
#include "../game_state/area_editor/editor.hpp"
#include "../game_state/gameplay/gameplay.hpp"
#include "../game_state/gui_editor/editor.hpp"
#include "../game_state/particle_editor/editor.hpp"
#include "../game_state/results.hpp"
#include "../game_state/title_screen.hpp"
#include "../lib/inpution/inpution.hpp"
#include "audio.hpp"
#include "game_config.hpp"
#include "hardware_mediator.hpp"
#include "maker_toolkit/console.hpp"
#include "maker_toolkit/display.hpp"
#include "maker_toolkit/tools.hpp"
#include "misc_structs.hpp"
#include "modal_gui.hpp"
#include "options.hpp"
#include "shaders.hpp"


namespace GAME {
extern const float CURSOR_TRAIL_MAX_ALPHA;
extern const float CURSOR_TRAIL_MAX_WIDTH;
extern const float CURSOR_TRAIL_MIN_SPOT_DIFF;
extern const float CURSOR_TRAIL_SAVE_INTERVAL;
extern const unsigned char CURSOR_TRAIL_SAVE_N_SPOTS;
extern const float FADE_DURATION;
extern const float FADE_SLOW_DURATION;
extern const size_t FRAMERATE_AVG_SAMPLE_SIZE;
extern const size_t FRAMERATE_HISTORY_SIZE;
extern const size_t MAX_CONSECUTIVE_SCRIPT_ACTIONS;
}


/**
 * @brief List of all game states.
 */
class GameStateList {

public:

    //--- Public members ---
    
    //Animation editor.
    AnimationEditor* animationEd = nullptr;
    
    //Area editor.
    AreaEditor* areaEd = nullptr;
    
    //Annex screen for misc. menus.
    AnnexScreen* annexScreen = nullptr;
    
    //Gameplay state.
    GameplayState* gameplay = nullptr;
    
    //GUI editor state.
    GuiEditor* guiEd = nullptr;
    
    //GUI editor state.
    ParticleEditor* particleEd = nullptr;
    
    //Title screen.
    TitleScreen* titleScreen = nullptr;
    
    //Area results screen.
    Results* results = nullptr;
    
    
    //--- Public function declarations ---
    
    void init();
    void destroy();
    
};


/**
 * @brief Info about the whole game.
 */
class Game {

public:

    //--- Public members ---
    
    //Audio.
    AudioManager audio;
    
    //The error bitmap used to represent bitmaps that were not loaded.
    ALLEGRO_BITMAP* bmpError = nullptr;
    
    //Game's configuration.
    GameConfig config;
    
    //Player controls mediator.
    ControlsMediator controls;
    
    //Hardware mediator.
    HardwareMediator hardware;
    
    //Maker console.
    MakerConsole console;
    
    //Maker display.
    MakerDisplay makerDisplay;
    
    //Total amount of time the current frame took to process, in seconds.
    double curFrameProcessTime = 0.0f;
    
    //Info about the maker tools.
    MakerTools makerTools;
    
    //Game content.
    ContentManager content;
    
    //Data about the area that's currently being used.
    Area* curArea = nullptr;
    
    //Time between the previous frame and the current.
    double deltaT = 0.0f;
    
    //Allegro display that represents the program window.
    ALLEGRO_DISPLAY* display = nullptr;
    
    //A dummy FSM state for FSMs with no state to use.
    FsmStateDef* dummyFsmState = nullptr;
    
    //Auxiliary data used by the current script that is running.
    ScriptExecutionAuxData scriptExecAuxData;
    
    //Log manager.
    LogManager log;
    
    //Shader manager.
    ShaderManager shaders;
    
    //Manager for all full-window fade-ins and fade-outs.
    FadeManager fadeMgr = FadeManager(GAME::FADE_DURATION);
    
    //Manager for the system notifications.
    SystemNotificationManager systemNotifications;
    
    //Duration of the last few frames.
    vector<double> framerateHistory;
    
    //Last framerate average started at this point in the history.
    size_t framerateLastAvgPoint = 0.0f;
    
    //Identity matrix transformation. Cache for convenience.
    ALLEGRO_TRANSFORM identityTransform;
    
    //Default Dear ImGui style.
    ImVec4 dearImGuiDefaultStyle[ImGuiCol_COUNT];
    
    //Set to false to stop program execution next frame.
    bool isGameRunning = true;
    
    //Auto-repeater settings for leader auto-throws.
    AutoRepeaterSettings autoThrowSettings{
        LEADER::AUTO_THROW_SLOWEST_INTERVAL,
        LEADER::AUTO_THROW_FASTEST_INTERVAL,
        LEADER::AUTO_THROW_RAMP_TIME
    };
    
    //Buffer with the liquid limit effect.
    ALLEGRO_BITMAP* liquidLimitEffectBuffer = nullptr;
    
    //Info on every edge's liquid limit offset effect. Cache for performance.
    vector<EdgeOffsetCache> liquidLimitEffectCaches;
    
    //Loading screen subtext buffer.
    ALLEGRO_BITMAP* loadingSubtextBmp = nullptr;
    
    //Loading screen main text buffer.
    ALLEGRO_BITMAP* loadingTextBmp = nullptr;
    
    //List of FSM event types.
    vector<FsmEventType> fsmEventTypes;
    
    //List of script actions types.
    vector<ScriptActionType> scriptActionTypes;
    
    //List of mob categories.
    CategoryManager mobCategories;
    
    //Current modal dialog, if any.
    ModalGuiManager modal;
    
    //Mouse cursor information.
    MouseCursor mouseCursor;
    
    //Database of all mission metric types.
    vector<MissionMetricType*> missionMetricTypes;
    
    //Database of all mission end condition types.
    vector<MissionEndCondType*> missionEndCondTypes;
    
    //User options.
    Options options;
    
    //Performance monitor.
    PerformanceMonitor* perfMon = nullptr;
    
    //List of all possible inventory items.
    InventoryItemDatabase inventoryItems;
    
    //Randomness manager.
    RngManager rng;
    
    //Should we be showing system info? (Framerate, version, etc.)
    bool showSystemInfo = false;
    
    //Skip rendering the scene with Dear ImGui for this frame.
    //It's a bit of a hack that fixes some corner cases.
    bool skipDearImGuiFrame = false;
    
    //List of game states.
    GameStateList states;
    
    //List of lifetime statistics.
    Statistics statistics;
    
    //List of internal names of content that is needed by the system.
    SystemContentNames sysContentNames;
    
    //List of content that is needed system-wide.
    SystemContentList sysContent;
    
    //How much time has passed since the program booted.
    float timePassed = 0.0f;
    
    //Viewport for the editor canvases.
    Viewport editorsView;
    
    //Buffer with the wall shadows and ledge smoothing effects.
    ALLEGRO_BITMAP* wallOffsetEffectBuffer = nullptr;
    
    //Info on every edge's wall shadow offset effect. Cache for performance.
    vector<EdgeOffsetCache> wallShadowEffectCaches;
    
    //Info on every edge's wall smoothing offset effect. Cache for performance.
    vector<EdgeOffsetCache> wallSmoothingEffectCaches;
    
    //Current fullscreen state.
    bool winFullscreen = OPTIONS::GRAPHICS_D::WIN_FULLSCREEN;
    
    //Current window height.
    unsigned int winH = OPTIONS::GRAPHICS_D::WIN_H;
    
    //Current window width.
    unsigned int winW = OPTIONS::GRAPHICS_D::WIN_W;
    
    //Data for when the quick play feature is used in an editor.
    struct {

    public:
    
        //--- Public members ---
        
        //Path of the folder of the area to quick play.
        string areaPath;
        
        //Editor to return to from the area.
        GameState* editor = nullptr;
        
        //Path of the content that was being edited in the editor.
        string content;
        
        //Editor camera position before quick play.
        Point camPos;
        
        //Editor camera zoom before quick play.
        float camZ = 1.0f;
        
    } quickPlay;
    
    //Engine debugging tools.
    struct {

    public:
    
        //--- Public members ---
        
        //Show which area cells are active in the radar.
        bool showAreaActiveCells = false;
        
        //Show all Allegro game controller events on the maker console.
        bool showControllerEvents = false;
        
        //Show and operate on a Dear ImGui demo window.
        bool showDearImGuiDemo = false;
        
        //Show visual information about the leader's group.
        bool showGroupInfo = false;
        
        //Show each frame's player actions on the maker console.
        bool showPlayerActions = false;
        
    } debug;
    
    
    //--- Public function declarations ---
    
    void changeState(
        GameState* newState,
        bool unloadCurrent = true
    );
    string getCurStateName() const;
    void unloadLoadedState(GameState* loadedState);
    void registerAudioStreamSource(ALLEGRO_AUDIO_STREAM* stream);
    void unregisterAudioStreamSource(ALLEGRO_AUDIO_STREAM* stream);
    int start();
    void mainLoop();
    void shutdown();
    
private:

    //--- Private members ---
    
    //Current game state: title screen, gameplay, etc.
    GameState* curState = nullptr;
    
    //Queue of Allegro events.
    ALLEGRO_EVENT_QUEUE* eventQueue = nullptr;
    
    //Thread for loading states asynchronously
    ALLEGRO_THREAD* loadingThread = nullptr;

    //Timer for the main frame logic.
    ALLEGRO_TIMER* mainTimer = nullptr;
    
    //Is deltaT meant to be reset for the next frame?
    bool resetDeltaT = true;

    //Used to calculate the time difference between the current and last frames.
    double prevFrameStartTime = 0.0;
    
    //Is the control mediator meant to ignore the next Allegro event?
    bool skipEventForControlMediator = false;
    
    
    //--- Private function declarations ---
    
    void drawFramerateChart(int y) const;
    void globalDrawing();
    void globalLogicPost();
    void globalLogicPre();
    void globalHandleAllegroInputEvent(const ALLEGRO_EVENT& ev);
    void globalHandleAllegroOtherEvent(const ALLEGRO_EVENT& ev);
    bool globalHandleSystemPlayerAction(const Inpution::Action& action);
    void processFrame();
    void processSystemInfo();
    bool handleStateLoading();
    static void *loadStateThreaded(ALLEGRO_THREAD *thread, void *arg);
};


extern Game game;
