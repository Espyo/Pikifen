/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for the gameplay state class and
 * gameplay state-related functions.
 */

#pragma once

#include "../../content/area/mission.hpp"
#include "../../content/mob/interactable.hpp"
#include "../../content/mob/onion.hpp"
#include "../../content/mob/pikmin.hpp"
#include "../../content/mob/ship.hpp"
#include "../../content/other/gui.hpp"
#include "../../core/controls_mediator.hpp"
#include "../../core/maker_toolkit/tools.hpp"
#include "../../core/player.hpp"
#include "../../core/replay.hpp"
#include "../../util/general_utils.hpp"
#include "../game_state.hpp"
#include "gameplay_utils.hpp"
#include "hud.hpp"
#include "onion_menu.hpp"
#include "pause_menu.hpp"


#pragma region Constants


namespace GAMEPLAY {
extern const float AREA_INTRO_HUD_MOVE_TIME;
extern const float AREA_TITLE_FADE_DURATION;
extern const float AREA_TITLE_FADE_DURATION_FAST;
extern const float BIG_MSG_GO_DUR;
extern const string BIG_MSG_GO_TEXT;
extern const float BIG_MSG_MISSION_CLEAR_DUR;
extern const string BIG_MSG_MISSION_CLEAR_TEXT;
extern const float BIG_MSG_MISSION_FAILED_DUR;
extern const string BIG_MSG_MISSION_FAILED_TEXT;
extern const float BIG_MSG_MISSION_OVER_DUR;
extern const string BIG_MSG_MISSION_OVER_TEXT;
extern const float BIG_MSG_ONE_MIN_LEFT_DUR;
extern const string BIG_MSG_ONE_MIN_LEFT_TEXT;
extern const float BIG_MSG_READY_DUR;
extern const string BIG_MSG_READY_TEXT;
extern const float BIG_MSG_TIMES_UP_DUR;
extern const string BIG_MSG_TIMES_UP_TEXT;
extern const float BOSS_MUSIC_DISTANCE;
extern const float CAMERA_BOX_MARGIN;
extern const float CAMERA_SMOOTHNESS_FACTOR;
extern const float COLLISION_ALPHA;
extern const float CONTROL_CAM_ACCELERATION;
extern const float CONTROL_CAM_MAX_SPEED;
extern const float ENEMY_MIX_DISTANCE;
extern const int FOG_BITMAP_SIZE;
extern const float LEADER_LAND_PART_MAX_SIZE;
extern const float LEADER_LAND_PART_SIZE_MULT;
extern const float LEADER_MOVEMENT_MAGNITUDE_THRESHOLD;
extern const float LEADER_MOVEMENT_MIN_SPEED_MULT;
extern const float MENU_ENTRY_HUD_MOVE_TIME;
extern const float MENU_EXIT_HUD_MOVE_TIME;
extern const float PREVIEW_ALPHA;
extern const float PREVIEW_TEXTURE_SCALE;
extern const float PREVIEW_TEXTURE_TIME_MULT;
extern const float REPLAY_SAVE_FREQUENCY;
extern const float TREE_SHADOW_SWAY_AMOUNT;
extern const float TREE_SHADOW_SWAY_SPEED;
extern const float MENU_ENTRY_HUD_MOVE_TIME;
extern const float MENU_EXIT_HUD_MOVE_TIME;
extern const float SWARM_ARROW_SPEED;
}


//Types of interludes -- stuff before or after gameplay proper in the area.
enum INTERLUDE {

    //None.
    INTERLUDE_NONE,
    
    //Ready?
    INTERLUDE_READY,
    
    //Mission end, be it due to a clear or a fail.
    INTERLUDE_MISSION_END,
    
};


//Types of big messages -- text that appears in large letters on the HUD.
enum BIG_MESSAGE {

    //None.
    BIG_MESSAGE_NONE,
    
    //Ready?
    BIG_MESSAGE_READY,
    
    //Go!
    BIG_MESSAGE_GO,
    
    //1 minute left!
    BIG_MESSAGE_ONE_MIN_LEFT,
    
    //Time's up!
    BIG_MESSAGE_TIMES_UP,
    
    //Mission clear!
    BIG_MESSAGE_MISSION_CLEAR,
    
    //Mission failed...
    BIG_MESSAGE_MISSION_FAILED,
    
    //Mission over!
    BIG_MESSAGE_MISSION_OVER,
    
};


//States for the area's boss music.
enum BOSS_MUSIC_STATE {

    //Hasn't played yet.
    BOSS_MUSIC_STATE_NEVER_PLAYED,
    
    //Is playing.
    BOSS_MUSIC_STATE_PLAYING,
    
    //Is not playing right now, but has played before.
    BOSS_MUSIC_STATE_PAUSED,
    
    //Playing the victory theme.
    BOSS_MUSIC_STATE_VICTORY,
};


#pragma endregion
#pragma region Classes


class CutsceneMessageBox;


/**
 * @brief Basic information about the current interlude.
 */
class InterludeInfo {

public:

    //--- Public function declarations ---
    
    void set(INTERLUDE id, bool instantVolumeChange);
    INTERLUDE get();
    float getTime();
    void overrideTime(float time);
    void tick(float delta_t);
    
    
    private:
    
    //--- Private members ---
    
    //ID of the current interlude, if any.
    INTERLUDE curId = INTERLUDE_NONE;
    
    //Time passed in the current interlude.
    float curTime = 0.0f;
    
};


/**
 * @brief Basic information about the current big message.
 */
class BigMessageInfo {

public:

    //--- Public function declarations ---
    
    void set(BIG_MESSAGE id);
    BIG_MESSAGE get();
    float getTime();
    void overrideTime(float time);
    void tick(float delta_t);
    
    
    private:
    
    //--- Private members ---
    
    //ID of the current big message, if any.
    BIG_MESSAGE curId = BIG_MESSAGE_NONE;
    
    //Time passed in the current big message.
    float curTime = 0.0f;
    
};


/**
 * @brief Information about how an area region is doing.
 */
class AreaRegionStatus {

public:

    //--- Public members ---
    
    //Which leaders are currently in it.
    vector<Leader*> leadersInside;
    
};


/**
 * @brief Information about how a mission mob group is doing.
 */
class MissionMobGroupStatus {

public:

    //--- Public members ---
    
    //Which mobs remain.
    unordered_set<Mob*> remaining;
    
    //The list's starting amount.
    size_t startingAmount = 0;
    
    
    //--- Public function declarations ---
    
    size_t getNrCleared() const;
    float getCombinedHealth() const;
    bool remove(Mob* m);
    
};


/**
 * @brief Standard gameplay state. This is where the action happens.
 */
class GameplayState : public GameState {

public:

    //--- Public members ---
    
    //Is the player playing after hours?
    bool afterHours = false;
    
    //Divides the area into cells, and lists whether a given cell is
    //active for this frame or not.
    vector<vector<bool> > areaActiveCells;
    
    //How many seconds since area load. Doesn't count when things are paused.
    float areaTimePassed = 0.0f;
    
    //Timer used to fade out the area's title when the area is entered.
    Timer areaTitleFadeTimer;
    
    //Leaders available to control.
    vector<Leader*> availableLeaders;
    
    //Fog effect buffer.
    ALLEGRO_BITMAP* bmpFog = nullptr;
    
    //What day it is, in-game.
    size_t day = 1;
    
    //What time of the day is it in-game? In minutes.
    float dayMinutes = 0.0f;
    
    //Multiply the deltaT by this much. Only affects gameplay stuff, not menus.
    float deltaTMult = 1.0f;
    
    //Replay of the gameplay.
    Replay gameplayReplay;
    
    //How many seconds of actual playtime. Only counts on player control.
    float gameplayTimePassed = 0.0f;
    
    //Position of the last mob that got cleared. LARGE_FLOAT for none.
    Point lastMobClearedPos;
    
    //Position of the last leader to get hurt. LARGE_FLOAT for none.
    Point lastHurtLeaderPos;
    
    //Position of the last Pikmin born. LARGE_FLOAT for none.
    Point lastPikminBornPos;
    
    //Position of the last Pikmin that died. LARGE_FLOAT for none.
    Point lastPikminDeathPos;
    
    //Position of the last collected treasure. LARGE_FLOAT for none.
    Point lastCollectedTreasurePos;
    
    //Position of the last collected enemy. LARGE_FLOAT for none.
    Point lastCollectedEnemyPos;
    
    //List of all mobs in the area.
    MobLists mobs;
    
    //Information about the currently active cutscene message box, if any.
    CutsceneMessageBox* cutsceneMsgBox = nullptr;
    
    //Numeric ID of the next mob to be created. 0 cannot be assigned.
    size_t nextMobId = 1;
    
    //Manager of all particles.
    ParticleManager particles;
    
    //Path manager.
    PathManager pathMgr;
    
    //Liquids in the area.
    vector<Liquid*> liquids;
    
    //Path of the folder of the area to be loaded.
    string pathOfAreaToLoad;
    
    //Possible teams for the players.
    PlayerTeam playerTeams[MAX_PLAYER_TEAMS];
    
    //Players that are actively participating.
    vector<Player> players;
    
    //All droplets of precipitation.
    vector<Point> precipitation;
    
    //Time until the next drop of precipitation.
    Timer precipitationTimer;
    
    //All types of subgroups.
    SubgroupTypeManager subgroupTypes;
    
    //Are we currently loading the gameplay state?
    bool loading = false;
    
    //Are we currently unloading the gameplay state?
    bool unloading = false;
    
    //Have we went to the results screen yet?
    bool wentToResults = false;
    
    //Status of each area region.
    vector<AreaRegionStatus> areaRegions;
    
    //Status of each mission mob group.
    vector<MissionMobGroupStatus> missionMobGroups;
    
    //Values for mission metrics decided by the script.
    map<size_t, int> missionMetricScriptSlots;
    
    //How many Pikmin were born so far.
    size_t pikminBorn = 0;
    
    //How many Pikmin deaths so far.
    size_t pikminDeaths = 0;
    
    //How many treasures collected so far.
    size_t treasuresCollected = 0;
    
    //How many treasures exist in total. Cache for performance.
    size_t treasuresTotal = 0;
    
    //How many treasure points collected so far.
    size_t treasurePointsObtained = 0;
    
    //How many treasure points exist in total. Cache for performance.
    size_t treasurePointsTotal = 0;
    
    //How many enemy defeats so far.
    size_t enemyDefeats = 0;
    
    //How many enemies exist in total. Cache for performance.
    size_t enemiesTotal = 0;
    
    //How many enemy defeat points collected so far.
    size_t enemyDefeatPointsObtained = 0;
    
    //How many enemy collection points collected so far.
    size_t enemyCollectionPointsObtained = 0;
    
    //How many enemy defeat/collection points exist in total.
    //Cache for performance.
    size_t enemyPointsTotal = 0;
    
    //Whether the mission ended in a clear or a failure.
    bool missionWasCleared = false;
    
    //Whether to consider the time remaining as 0, for mission scoring.
    bool missionConsiderZeroTime = false;
    
    //End condition that triggered the mission to end. INVALID for none.
    size_t missionEndCondIdx = INVALID;
    
    //Whether the mission ended early from the pause menu.
    bool missionEndFromPauseMenu = false;
    
    //Current mission score, for use in the HUD.
    int missionScore = 0;
    
    //Mission score in the previous frame.
    int oldMissionScore = 0;
    
    //Value shown on the first slot on the previous frame, for each mission
    //HUD item. Used for juice.
    map<MISSION_HUD_ITEM_ID, int> missionHudItemOldAmt1;
    
    //Value shown on the second slot on the previous frame, for each mission
    //HUD item. Used for juice.
    map<MISSION_HUD_ITEM_ID, int> missionHudItemOldAmt2;
    
    //Current number of living leaders. Cache for convenience.
    size_t nrLivingLeaders = 0;
    
    //How many leaders have been lost so far. Cache for convenience.
    size_t leadersKod = 0;
    
    //Starting number of leader mobs.
    size_t startingNrOfLeaders = 0;
    
    //Ratio of the mission goal HUD item's indicator.
    float goalIndicatorRatio = 0.0f;
    
    //Ratio of the mission primary fail condition HUD item's indicator.
    float fail1IndicatorRatio = 0.0f;
    
    //Ratio of the mission secondary fail condition HUD item's indicator.
    float fail2IndicatorRatio = 0.0f;
    
    //Position of the mission score HUD item's indicator.
    float scoreFlapper = 0.0f;
    
    //Animation timer for the "Got it!" medal text on the mission score ruler.
    float medalGotItJuiceTimer = 0.0f;
    
    //Script definition for the area.
    ScriptDef scriptDef;
    
    //Script VM for the area.
    ScriptVM scriptVM;
    
    //Current interlude info.
    InterludeInfo interlude;
    
    //Current big message info.
    BigMessageInfo bigMsg;
    
    //Current state of the boss music.
    BOSS_MUSIC_STATE bossMusicState = BOSS_MUSIC_STATE_NEVER_PLAYED;
    
    //Number of Pikmin born so far, per type.
    map<PikminType*, long> pikminBornPerType;
    
    //Number of Pikmin lost so far, per type.
    map<PikminType*, long> pikminDeathsPerType;
    
    //Last Pikmin type chosen to resolve a carrying tie, if any.
    PikminType* lastCarryingTieBreaker = nullptr;
    
    //Closest, middle, and farthest zoom levels. Cache for convenience.
    float zoomLevels[3] = { 0.0f, 0.0f, 0.0f };
    
    
    //--- Public function declarations ---
    
    ALLEGRO_BITMAP* drawToBitmap(int size, int padding, bool drawLighting);
    void enter();
    void leave(const GAMEPLAY_LEAVE_TARGET target);
    void startLeaving(const GAMEPLAY_LEAVE_TARGET target);
    int calculateMissionScore(bool forHud);
    void changeSprayCount(PlayerTeam* team, size_t typeIdx, signed int amount);
    bool endMission(
        bool clear, bool zeroTime, bool neutralMood = false,
        bool showTimesUpMsg = false, MissionEndCond* cond = nullptr,
        bool silent = false
    );
    size_t getAmountOfFieldPikmin(
        const PikminType* filter = nullptr, bool aliveOnly = false
    );
    size_t getAmountOfGroupPikmin(
        Player* player, const PikminType* filter = nullptr
    );
    size_t getAmountOfIdlePikmin(const PikminType* filter = nullptr);
    long getAmountOfOnionPikmin(const PikminType* filter = nullptr);
    long getAmountOfTotalPikmin(
        const PikminType* filter = nullptr, bool aliveOnly = false
    );
    Mob* getMobById(size_t id) const;
    void isNearEnemyAndBoss(bool* nearEnemy, bool* nearBoss);
    bool isPaused() const;
    void tryPause();
    void updateAvailableLeaders();
    void updateClosestGroupMembers(Player* player);
    void sendScriptMessage(Mob* sender, Mob* receiver, string& msg) const;
    void sendScriptMessage(Mob* sender, ScriptVM* receiver, string& msg) const;
    void showInventoryUpdateDisplay(
        PlayerTeam* team, const string& itemIName, int change
    );
    void showInventoryUpdateDisplay(
        Player* player, const string& itemIName, int change
    );
    void stopAllLeaders();
    void load() override;
    void unload() override;
    void handleAllegroInputEvent(ALLEGRO_EVENT& ev) override;
    void handleAllegroOtherEvent(ALLEGRO_EVENT& ev) override;
    void doLogic() override;
    void doDrawing() override;
    string getName() const override;
    
private:

    //--- Private members ---
    
    //Is input enabled, for reasons outside the readyForInput variable?
    bool isInputAllowed = false;
    
    //Pre-allocated bitmap for drawing lighting effects onto.
    ALLEGRO_BITMAP* lightmapBmp = nullptr;
    
    //Information about the current Onion menu, if any.
    OnionMenu* onionMenu = nullptr;
    
    //Information about the current pause menu, if any.
    PauseMenu* pauseMenu = nullptr;
    
    //Is the gameplay paused?
    bool paused = false;
    
    //The first frame shouldn't allow for input just yet, because
    //some things are still being set up within the first logic loop.
    //So forbid input until the second frame.
    bool readyForInput = false;
    
    //Timer for the next replay state save.
    Timer replayTimer;
    
    
    //--- Private function declarations ---
    
    void doAestheticLeaderLogic(Player* player, float deltaT);
    void doAestheticLogic(float deltaT);
    void doGameDrawing(
        ALLEGRO_BITMAP* bmpOutput = nullptr,
        const Viewport* bmpView = nullptr,
        bool drawLighting = true
    );
    void doGameplayLeaderLogic(Player* player, float deltaT);
    void doGameplayLogic(float deltaT);
    void doMenuLogic();
    void doScriptLogic();
    void doPlayerActionDismiss(Player* player, bool isDown);
    void doPlayerActionInventory(Player* player, bool isDown);
    void doPlayerActionInventoryShortcut(
        Player* player, bool isDown, unsigned char shortcutIdx
    );
    void doPlayerActionLieDown(Player* player, bool isDown);
    void doPlayerActionPause(Player* player, bool isDown, bool radar);
    void doPlayerActionSwitchLeader(Player* player, bool isDown, bool isNext);
    void doPlayerActionSwitchMaturity(Player* player, bool isDown, bool isNext);
    void doPlayerActionSwitchType(Player* player, bool isDown, bool isNext);
    bool doPlayerActionThrow(Player* player, bool isDown);
    void doPlayerActionToggleZoom(Player* player, bool isDown);
    void doPlayerActionWhistle(Player* player, bool isDown);
    void doPlayerActionZoom(Player* player, float inputValue, bool zoomIn);
    void drawDebugTools(Player* player);
    void drawLeaderCursor(Player* player, const ALLEGRO_COLOR& color);
    void drawInGameText(Player* player);
    void drawBigMsg();
    void drawLightingFilter(const Viewport& view, ALLEGRO_BITMAP* lightingBuffer);
    void drawCutsceneMessageBox();
    void drawOnionMenu();
    void drawPauseMenu();
    void drawPrecipitation();
    void drawReach(
        const Point& center, Angle angle, float radius,
        Angle reachAngle, float reachRadius,
        const ALLEGRO_COLOR& color
    );
    void drawThrowPreview(Player* player);
    void drawTreeShadows();
    void drawWorldComponents(const Viewport& view, ALLEGRO_BITMAP* bmpOutput);
    ALLEGRO_BITMAP* generateFogBitmap(
        float nearRadius, float farRadius
    );
    Mob* getClosestGroupMember(
        Player* player, const SubgroupType* type, bool* distant = nullptr
    );
    Mob* getPointMobOnLeaderCursor(Player* player) const;
    void handlePlayerAction(const Inpution::Action& action);
    void loadGameContent();
    void markAreaCellsActive(const RectCorners& corners);
    void markAreaCellsActive(
        int fromX, int toX, int fromY, int toY
    );
    void processLeaderCursor(Player* player, float deltaT);
    void processMobInteractions(Mob* mPtr, size_t m);
    void processMobMiscInteractions(
        Mob* mPtr, Mob* m2Ptr, size_t m, size_t m2,
        const Distance& d, const Distance& dBetween,
        vector<PendingInterMobEvent>& pendingInterMobEvents
    );
    void processMobReaches(
        Mob* mPtr, Mob* m2Ptr, size_t m, size_t m2, const Distance& dBetween,
        vector<PendingInterMobEvent>& pendingInterMobEvents
    );
    void processMobTouches(
        Mob* mPtr, Mob* m2Ptr, size_t m, size_t m2, Distance& d
    );
    bool shouldIgnorePlayerAction(const Inpution::Action& action);
    void tickAreaScript(float deltaT);
    void unloadGameContent();
    void updateAreaActiveCells();
    void updateMobIsActiveFlag();
    
};


/**
 * @brief Info about the current cutscene message box, if any.
 */
class CutsceneMessageBox {

public:

    //--- Public members ---
    
    //Full list of message tokens, per line.
    vector<vector<StringToken> > tokensPerLine;
    
    //Icon that represents the speaker, if any.
    ALLEGRO_BITMAP* speakerIcon = nullptr;
    
    //What section of the message are we in?
    size_t curSection = 0;
    
    //What token of the section are we in, for the typing animation?
    size_t curToken = 0;
    
    //From what token did the player perform a typing skip? INVALID = none.
    size_t skippedAtToken = INVALID;
    
    //How long have we been animating tokens for.
    float totalTokenAnimTime = 0.0f;
    
    //How long have we been animating the skipped tokens for.
    float totalSkipAnimTime = 0.0f;
    
    //Timer where the player can't advance. Stops accidental misinputs.
    float misinputProtectionTimer = 0.0f;
    
    //Alpha of the advance button icon [0 - 1].
    float advanceButtonAlpha = 0.0f;
    
    //Time left to swipe the current section away with.
    float swipeTimer = 0.0f;
    
    //Time left in the current transition.
    float transitionTimer = GAMEPLAY::MENU_ENTRY_HUD_MOVE_TIME;
    
    //Is it transitioning into view, or out of view?
    bool transitionIn = true;
    
    //Is the message box meant to be deleted?
    bool toDelete = false;
    
    
    //--- Public function declarations ---
    
    CutsceneMessageBox(const string& text, ALLEGRO_BITMAP* speakerIcon);
    void advance();
    void close();
    void tick(float deltaT);
    
};


#pragma endregion
