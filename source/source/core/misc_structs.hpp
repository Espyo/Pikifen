/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for the miscellaneous structures,
 * too simple to warrant their own files.
 */

#pragma once

#include <functional>
#include <map>
#include <vector>

#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_font.h>

#include "../content/animation/animation.hpp"
#include "../content/mob_category/mob_category.hpp"
#include "../content/mob/mob_enums.hpp"
#include "../content/other/hazard.hpp"
#include "../content/other/particle.hpp"
#include "../lib/data_file/data_file.hpp"
#include "../lib/imgui/imgui.h"
#include "../util/container_utils.hpp"
#include "../util/drawing_utils.hpp"
#include "../util/general_utils.hpp"
#include "../util/geometry_utils.hpp"
#include "../util/math_utils.hpp"
#include "controls_mediator.hpp"


class PikminType;

using std::map;
using std::size_t;
using std::string;
using std::vector;


#pragma region Constants


namespace CONSOLE {
extern const ALLEGRO_COLOR COLOR_BG;
extern const ALLEGRO_COLOR COLOR_DECOR_DARK;
extern const ALLEGRO_COLOR COLOR_DECOR_LIGHT;
extern const ALLEGRO_COLOR COLOR_ERROR;
extern const ALLEGRO_COLOR COLOR_MAIN;
extern const ALLEGRO_COLOR COLOR_MUTED;
extern const ALLEGRO_COLOR COLOR_WARNING;
extern const float INPUT_SIZE;
extern const int LINE_PADDING;
extern const size_t OUTPUT_INDENT;
extern const size_t OUTPUT_MAX_CHARS_PER_LINE;
extern const size_t OUTPUT_MAX_SIZE;
extern const size_t OUTPUT_MAX_VISIBLE_LINES;
extern const int PADDING;
extern const float VISIBILITY_CHANGE_SPEED;
}


namespace CUTSCENE_MSG_BOX {
extern const float ADVANCE_BUTTON_FADE_SPEED;
extern const float BUTTON_OFFSET_MULT;
extern const float BUTTON_OFFSET_TIME_MULT;
extern const float MARGIN;
extern const float PADDING;
extern const float MISINPUT_PROTECTION_DURATION;
extern const float TOKEN_ANIM_DURATION;
extern const float TOKEN_ANIM_X_AMOUNT;
extern const float TOKEN_ANIM_Y_AMOUNT;
extern const float TOKEN_SWIPE_DURATION;
extern const float TOKEN_SWIPE_X_AMOUNT;
extern const float TOKEN_SWIPE_Y_AMOUNT;
}


namespace MOUSE_CURSOR {
extern const float HIDE_DOWN_SPEED;
extern const float HIDE_TIMER_DURATION;
extern const float HIDE_UP_SPEED;
}


namespace LEADER_PROMPT {
extern const float ALPHA;
extern const float FADE_SPEED;
extern const float INPUT_SIZE;
extern const float PADDING;
}


namespace SYSTEM_NOTIFICATION {
extern const float DURATION_IMPORTANT;
extern const float DURATION_NORMAL;
extern const float DURATION_TRANSITION;
extern const float HEIGHT;
extern const float WIDTH;
}


namespace WHISTLE {
constexpr unsigned char N_RING_COLORS = 8;
constexpr unsigned char N_DOT_COLORS = 6;
extern const unsigned char DOT_COLORS[N_DOT_COLORS][3];
extern const float DOT_INTERVAL;
extern const float DOT_SPIN_SPEED;
extern const float FADE_TIME;
extern const unsigned char RING_COLORS[N_RING_COLORS][3];
extern const float RING_SPEED;
extern const float RINGS_INTERVAL;
}


//Ways to control the speed of a camera's coordinate.
enum CAMERA_SPEED_MODE {

    //Use the speed class members, linearly. Acceleration must be
    //controlled elsewhere.
    CAMERA_SPEED_MODE_LINEAR,
    
    //Exponentially smoothen the speed based on the distance to the target.
    CAMERA_SPEED_MODE_EXP_SMOOTH,
    
};


//Types of variables that a command-like parameter can use.
enum COMMAND_PARAM_TYPE {

    //Signed integer.
    COMMAND_PARAM_TYPE_INT,
    
    //Float.
    COMMAND_PARAM_TYPE_FLOAT,
    
    //Boolean.
    COMMAND_PARAM_TYPE_BOOL,
    
    //STL string.
    COMMAND_PARAM_TYPE_STRING,
    
    //STL string that gets turned into an int.
    COMMAND_PARAM_TYPE_ENUM,
    
};


//Flags for any command-like parameters.
enum COMMAND_PARAM_FLAG {

    //The argument has to be a constant, cannot be a variable.
    COMMAND_PARAM_FLAG_CONST = 1 << 0,
    
    //If the argument is not specified, a default value will be used.
    COMMAND_PARAM_FLAG_OPTIONAL = 1 << 1,
    
    //This argument and any other ones after are considered to belong to
    //this parameter.
    COMMAND_PARAM_FLAG_VECTOR = 1 << 2,
    
};


//Engine fonts.
enum ENGINE_FONT {

    //Area name.
    ENGINE_FONT_AREA_NAME,
    
    //Counter.
    ENGINE_FONT_COUNTER,
    
    //Leader cursor counter.
    ENGINE_FONT_LEADER_CURSOR_COUNTER,
    
    //Slim.
    ENGINE_FONT_SLIM,
    
    //Standard.
    ENGINE_FONT_STANDARD,
    
    //Value.
    ENGINE_FONT_VALUE,
    
};


//Engine font enum naming (internal names).
buildEnumNames(engineFontINames, ENGINE_FONT)({
    { ENGINE_FONT_AREA_NAME, "area_name" },
    { ENGINE_FONT_COUNTER, "counter" },
    { ENGINE_FONT_LEADER_CURSOR_COUNTER, "leader_cursor_counter" },
    { ENGINE_FONT_SLIM, "slim" },
    { ENGINE_FONT_STANDARD, "standard" },
    { ENGINE_FONT_VALUE, "value" },
});


//Types of severity for log messages.
enum LOG_LEVEL {

    //Something that is an unimportant and merely informational.
    LOG_LEVEL_INFO,
    
    //Something that should ideally be addressed,
    //even if everything still works.
    LOG_LEVEL_WARNING,
    
    //Something that went wrong.
    LOG_LEVEL_ERROR,
    
};


//Possible states for something that opens and closes gradually.
enum OPEN_CLOSE_STATE {

    //Closed.
    OPEN_CLOSE_STATE_CLOSED,
    
    //Open.
    OPEN_CLOSE_STATE_OPEN,
    
    //Closing.
    OPEN_CLOSE_STATE_CLOSING,
    
    //Opening.
    OPEN_CLOSE_STATE_OPENING,
    
};


//Types of string token.
enum STRING_TOKEN {

    //None.
    STRING_TOKEN_NONE,
    
    //A regular character.
    STRING_TOKEN_CHAR,
    
    //A line break.
    STRING_TOKEN_LINE_BREAK,
    
    //A control bind icon.
    STRING_TOKEN_BIND_INPUT,
    
};


#pragma endregion
#pragma region Classes


/**
 * @brief Info about the game camera. Where it is, where it wants
 * to go, etc.
 */
struct Camera {

    //--- Public members ---
    
    //Current center coordinates.
    Point center;
    
    //Current zoom.
    float zoom = 1.0f;
    
    //Speed control mode for the center.
    CAMERA_SPEED_MODE centerSpeedMode = CAMERA_SPEED_MODE_EXP_SMOOTH;
    
    //Speed control mode for the zoom.
    CAMERA_SPEED_MODE zoomSpeedMode = CAMERA_SPEED_MODE_EXP_SMOOTH;
    
    //Center coordinate target, in exponential smoothing mode.
    Point centerTarget;
    
    //Zoom target, in exponential smoothing mode.
    float zoomTarget = 1.0f;
    
    //Horizontal movement speed, in linear mode.
    Point centerSpeed;
    
    //Zoom change speed, in linear mode.
    float zoomSpeed = 0.0f;
    
    
    //--- Public function declarations ---
    
    void setPos(const Point& newPos);
    void setZoom(float newZoom);
    void tick(float deltaT);
    void updateCoordinate(
        float* coord, CAMERA_SPEED_MODE speedMode, float target, float speed,
        float deltaT
    );
    
};


/**
 * @brief A segment of the game window that shows a view into the game world.
 * For instance, regular gameplay, the radar, the area editor's canvas, etc.
 */
struct Viewport {

    //--- Public members ---
    
    //Center and size, in game window coordinates.
    Rect windowRect;
    
    //Allegro transformation for converting window to world coordinates.
    ALLEGRO_TRANSFORM windowToWorldTransform;
    
    //Allegro transformation for converting world to window coordinates.
    ALLEGRO_TRANSFORM worldToWindowTransform;
    
    //Camera.
    Camera cam;
    
    //Camera shakiness manager.
    Shaker shaker;
    
    //Corner world coordinates that this camera can see.
    //These also include the specified margin.
    RectCorners worldCorners;
    
    //Margin for the box coordinates.
    Point boxMargin;
    
    //Mouse cursor position, in world coordinates, if applicable.
    Point mouseCursorWorldPos;
    
    
    //--- Public function declarations ---
    
    Viewport();
    RectCorners getWindowCorners();
    void updateWorldCorners();
    void updateMouseCursor(const Point& windowPos);
    void updateTransformations();
    
};


/**
 * @brief Info about a parameter that a command-like thing
 * can receive.
 */
struct CommandParam {

    //--- Public members ---
    
    //Name of the parameter.
    string name;
    
    //Type of variable it's meant to hold.
    COMMAND_PARAM_TYPE type = COMMAND_PARAM_TYPE_STRING;
    
    //Flags. Use COMMAND_PARAM_FLAG.
    Bitmask8 flags = 0;
    
    //If this is optional, specify its default value here.
    string defValue;
    
    //If it's a number, this is the minimum value, inclusive.
    //-FLT_MAX for no limit.
    float minValue = -FLT_MAX;
    
    //If it's a number, this is the maximum value, inclusive.
    //FLT_MAX for no limit.
    float maxValue = FLT_MAX;
    
    //If it's an enum, this contains the list.
    vector<string> enumValues;
    
    //Description, if any.
    string description;
    
    
    //--- Public function declarations ---
    
    CommandParam(
        const string& name, const COMMAND_PARAM_TYPE type,
        Bitmask8 flags = 0, const string& defValue = ""
    );
    
};


/**
 * @brief Represents the interactive terminal portion of the maker toolkit
 * console. Users can use this to write commands and see previous outputs.
 */
struct MakerConsoleTerminal {

    //--- Public function declarations ---
    
    void clear();
    int draw(int y) const;
    void tick(float deltaT);
    void write(LOG_LEVEL level, const string& text);
    void open(bool instant = false);
    void close(bool instant = false);
    void toggle(bool instant = false);
    OPEN_CLOSE_STATE getVisibilityState() const;
    
    
    private:
    
    //--- Private members ---
    
    //Visibility state.
    OPEN_CLOSE_STATE visibilityState = OPEN_CLOSE_STATE_CLOSED;
    
    //How much of it is visible [0 - 1].
    //Used when scrolling it in and out of view.
    float visibility = 0.0f;
    
    //Text that had been written out, in chronological order.
    vector<string> output;
    
    //Timestamp for each output line.
    vector<float> outputTimestamps;
    
    //Log level of each output line.
    vector<LOG_LEVEL> outputLevels;
    
    //Currently written input text.
    string input;
    
};


/**
 * @brief Represents a small window at the top of the screen that shows
 * any important warnings, errors, or other outputs, informing the user
 * to open the terminal for more information.
 */
struct MakerConsoleNotifier {

    //--- Public function declarations ---
    
    void clear();
    int draw(int y) const;
    void tick(float deltaT);
    void write(LOG_LEVEL level, const string& text, float duration);
    void open(bool instant = false);
    void close(bool instant = false);
    
    
    private:
    
    //--- Private members ---
    
    //Visibility state.
    OPEN_CLOSE_STATE visibilityState = OPEN_CLOSE_STATE_CLOSED;
    
    //How much of it is visible [0 - 1].
    //Used when fading it in and out of view.
    float visibility = 0.0f;
    
    //Text that is currently being shown.
    string text;
    
    //Log level of the current text.
    LOG_LEVEL level = LOG_LEVEL_INFO;
    
    //How long until the notifier is closed automatically.
    float timeLeft = 0.0f;
    
};


/**
 * @brief Represents the interactive console that shows up at the top of
 * the screen, allowing makers to debug their content.
 */
struct MakerConsole {

    //--- Public function declarations ---
    
    void clear();
    int draw(int y) const;
    void tick(float deltaT);
    void write(
        LOG_LEVEL level, const string& text,
        float notificationDuration = 10.0f
    );
    void openTerminal(bool instant = false);
    void closeTerminal(bool instant = false);
    void toggleTerminal(bool instant = false);
    
    
    private:
    
    //--- Private members ---
    
    //The terminal.
    MakerConsoleTerminal terminal;
    
    //The notifier.
    MakerConsoleNotifier notifier;
    
};


/**
 * @brief Represents the non-interactive display that shows up at the top of
 * the screen, allowing makers to debug their content.
 */
struct MakerDisplay {

    //--- Public function declarations ---
    
    void clear();
    int draw(int y) const;
    void tick(float deltaT);
    void write(const string& text, float duration = 0.1f);
    void open(bool instant = false);
    void close(bool instant = false);
    
    
    private:
    
    //--- Private members ---
    
    //Visibility state.
    OPEN_CLOSE_STATE visibilityState = OPEN_CLOSE_STATE_CLOSED;
    
    //How much of it is visible [0 - 1].
    //Used when fading it in and out of view.
    float visibility = 0.0f;
    
    //Text that is currently being shown.
    string text;
    
    //How long until the display is closed automatically.
    float timeLeft = 0.0f;
    
};


/**
 * @brief Manages any important log messages that occur with the engine's
 * content or logic.
 */
struct LogManager {

    //--- Public function declarations ---
    
    void report(
        LOG_LEVEL level, const string& text,
        const string& filePath, size_t fileLineNr
    );
    void report(
        LOG_LEVEL level, const string& text,
        const DataNode* dataNode = nullptr
    );
    void startBundle();
    void stopAndReportBundle();
    bool getSessionHasMessages();
    
    
    private:
    
    //--- Private members ---
    
    //How many messages have been reported this application session.
    size_t nrSessionMessages = 0;
    
    //Number of warning messages reported in the bundle.
    size_t nrBundleWarnings = 0;
    
    //Number of error messages reported in the bundle.
    size_t nrBundleErrors = 0;
    
    //Are we currently in a bundle?
    bool inBundle = false;
    
    
    //--- Private function declarations ---
    
    void emitInConsole(LOG_LEVEL level, const string& message);
    void logToFile(LOG_LEVEL level, const string& message);
    void logToStdOut(LOG_LEVEL level, const string& message);
    string getLevelName(LOG_LEVEL level) const;
    
};


/**
 * @brief Info about a token in a string.
 */
struct StringToken {

    //--- Public members ---
    
    //Type of token.
    STRING_TOKEN type = STRING_TOKEN_CHAR;
    
    //Its content.
    string content;
    
    //Width that it takes up, in pixels.
    int width = 0;
    
};


/**
 * @brief Info about the operative system's mouse cursor.
 */
struct MouseCursor {

    //--- Public members ---
    
    //Position, in window coordinates.
    Point winPos;
    
    //Whether it was moved this frame.
    bool movedThisFrame = false;
    
    //Whether it is on the game window.
    bool onWindow = true;
    
    //Current alpha [0 - 1].
    float alpha = 1.0f;
    
    //Intended alpha [0 - 1].
    float intendedAlpha = 1.0f;
    
    //Timer that keeps track of how long the cursor's been stopped for.
    float stoppedTimer = MOUSE_CURSOR::HIDE_TIMER_DURATION;
    
    //Is the cursor's alpha being purposely set to 0?
    bool purposely0Alpha = false;
    
    //Spots the cursor has been through, in window coordinates.
    //Used for the faint trail left behind.
    vector<Point> history;
    
    //Time left until the position of the cursor is saved on the history.
    Timer saveTimer;
    
    
    //--- Public function declarations ---
    
    void hideInOS() const;
    void init();
    void reset();
    void showInOS() const;
    void updatePos(const ALLEGRO_EVENT& ev);
    
};



struct Player;


/**
 * @brief Represents a possible inventory item.
 */
struct InventoryItem {

    //--- Public members ---
    
    //Internal name.
    string iName;
    
    //Icon.
    ALLEGRO_BITMAP* icon = nullptr;
    
    //Proper name.
    string name;
    
    //Callback for when we need its current amount. nullptr if it doesn't use
    //amounts.
    std::function<size_t(Player*)> onGetAmount = nullptr;
    
    //Callback for when we need to use the item.
    std::function<void(Player*)> onUse = nullptr;
    
    //Callback for when we need to get some text representing extra information.
    std::function<string(Player*)> onGetExtraInfo = nullptr;
};



/**
 * @brief Holds all of the possible inventory items; their names, icons,
 * what they do when used, etc.
 */
struct InventoryItemDatabase {

    //--- Public function declarations ---
    
    void init();
    void clear();
    size_t getAmount() const;
    InventoryItem* getByIndex(size_t index);
    InventoryItem* getByIName(const string& iName);
    
    
    private:
    
    //--- Private members ---
    
    //All items.
    vector<InventoryItem> items;
};



/**
 * @brief Manages random number generation.
 */
struct RngManager {

    //--- Public members ---
    
    //The current randomness generator's state.
    int32_t state = 0;
    
    
    //--- Public function declarations ---
    
    void init();
    void init(int32_t initialSeed);
    int32_t i(int32_t minimum, int32_t maximum);
    float f(float minimum, float maximum);
    
    
    private:
    
    //--- Private function declarations ---
    
    int32_t generateGoodInt();
};



/**
 * @brief This structure makes getting values in variables and
 * writing them in data files much easier.
 * On the get functions, specify the name of the child and the variable.
 */
struct GetterWriter {

    //--- Public members ---
    
    //Node that this getter-writer pertains to.
    DataNode* node = nullptr;
    
    
    //--- Public function declarations ---
    
    explicit GetterWriter(DataNode* dn = nullptr);
    void write(
        const string& childName, const string& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const char* var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const int8_t& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const uint8_t& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const signed int& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const unsigned int& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const signed long& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const unsigned long& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const signed long long& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const unsigned long long& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const bool& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const float& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const double& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const ALLEGRO_COLOR& var,
        DataNode** outChildNode = nullptr
    );
    void write(
        const string& childName, const Point& var,
        DataNode** outChildNode = nullptr
    );
    
};



/**
 * @brief This structure makes reading values in data files
 * and setting them to variables much easier.
 * On the set functions, specify the name of the child and the variable.
 * If the child is empty, the variable will not be set.
 */
struct ReaderSetter {

    //--- Public members ---
    
    //Node that this reader-setter pertains to.
    DataNode* node = nullptr;
    
    
    //--- Public function declarations ---
    
    explicit ReaderSetter(DataNode* dn = nullptr);
    void set(
        const string& childName, string& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, int8_t& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, uint8_t& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, signed int& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, unsigned int& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, signed long& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, unsigned long& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, signed long long& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, unsigned long long& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, bool& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, float& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, double& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, ALLEGRO_COLOR& var,
        DataNode** outChildNode = nullptr
    );
    void set(
        const string& childName, Point& var,
        DataNode** outChildNode = nullptr
    );
    
};


/**
 * @brief Manages a collection of script vars and their values.
 */
struct ScriptVarManager {

    //--- Public functions ---
    
    ScriptVarManager() = default;
    ScriptVarManager(const string& str);
    
    bool fromString(const string& str);
    string toString() const;
    const map<string, string>& toMap() const;
    bool getValue(const string& name, string& dest) const;
    bool getValue(const string& name, size_t& dest) const;
    bool getValue(const string& name, int& dest) const;
    bool getValue(const string& name, unsigned char& dest) const;
    bool getValue(const string& name, bool& dest) const;
    bool getValue(const string& name, float& dest) const;
    bool getValue(const string& name, ALLEGRO_COLOR& dest) const;
    bool getValue(const string& name, Point& dest) const;
    void setValue(const string& name, const string& value);
    void setValue(const string& name, size_t value);
    void setValue(const string& name, int value);
    void setValue(const string& name, unsigned char value);
    void setValue(const string& name, bool value);
    void setValue(const string& name, float value);
    void setValue(const string& name, const ALLEGRO_COLOR& value);
    void setValue(const string& name, const Point& value);
    bool contains(const string& name) const;
    void erase(const string& name);
    void clear();
    bool empty() const;
    
    //--- Private members ---
    
    //The list proper.
    map<string, string> varsMap;
    
};



/**
 * @brief List of content that is needed system-wide.
 */
struct SystemContentList {

    //--- Public members ---
    
    //Graphics.
    
    //Down arrow.
    ALLEGRO_BITMAP* bmpArrowDown = nullptr;
    
    //Left arrow.
    ALLEGRO_BITMAP* bmpArrowLeft = nullptr;
    
    //Right arrow.
    ALLEGRO_BITMAP* bmpArrowRight = nullptr;
    
    //Up arrow.
    ALLEGRO_BITMAP* bmpArrowUp = nullptr;
    
    //Bright circle.
    ALLEGRO_BITMAP* bmpBrightCircle = nullptr;
    
    //Bright ring.
    ALLEGRO_BITMAP* bmpBrightRing = nullptr;
    
    //Bubble 9-slice texture.
    ALLEGRO_BITMAP* bmpBubbleBox = nullptr;
    
    //9-slice texture for player input buttons.
    ALLEGRO_BITMAP* bmpButtonBox = nullptr;
    
    //Checkbox with a checkmark.
    ALLEGRO_BITMAP* bmpCheckboxCheck = nullptr;
    
    //Checkbox without a checkmark.
    ALLEGRO_BITMAP* bmpCheckboxNoCheck = nullptr;
    
    //Chill icon.
    ALLEGRO_BITMAP* bmpChill = nullptr;
    
    //Mission HUD clock.
    ALLEGRO_BITMAP* bmpClock = nullptr;
    
    //Mission HUD clock hand.
    ALLEGRO_BITMAP* bmpClockHand = nullptr;
    
    //Mission difficulty.
    ALLEGRO_BITMAP* bmpDifficulty = nullptr;
    
    //Discord icon.
    ALLEGRO_BITMAP* bmpDiscordIcon = nullptr;
    
    //Enemy soul.
    ALLEGRO_BITMAP* bmpEnemySoul = nullptr;
    
    //9-slice texture for the focused GUI item.
    ALLEGRO_BITMAP* bmpFocusBox = nullptr;
    
    //9-slice texture for GUI frames.
    ALLEGRO_BITMAP* bmpFrameBox = nullptr;
    
    //Texture used for frozen liquid sectors.
    ALLEGRO_BITMAP* bmpFrozenLiquid = nullptr;
    
    //Texture used for frozen liquid sectors with cracks, about to thaw.
    ALLEGRO_BITMAP* bmpFrozenLiquidCracked = nullptr;
    
    //GitHub icon.
    ALLEGRO_BITMAP* bmpGithubIcon = nullptr;
    
    //A hard bubble.
    ALLEGRO_BITMAP* bmpHardBubble = nullptr;
    
    //Health wheel glow.
    ALLEGRO_BITMAP* bmpHealthGlow = nullptr;
    
    //Pikifen or game icon.
    ALLEGRO_BITMAP* bmpIcon = nullptr;
    
    //Idle glow.
    ALLEGRO_BITMAP* bmpIdleGlow = nullptr;
    
    //9-slice texture for player input keys.
    ALLEGRO_BITMAP* bmpKeyBox = nullptr;
    
    //Leader cursor.
    ALLEGRO_BITMAP* bmpLeaderCursor = nullptr;
    
    //Leader prompt.
    ALLEGRO_BITMAP* bmpLeaderPrompt = nullptr;
    
    //Leader silhouette from the side.
    ALLEGRO_BITMAP* bmpLeaderSilhouetteSide = nullptr;
    
    //Leader silhouette from the top.
    ALLEGRO_BITMAP* bmpLeaderSilhouetteTop = nullptr;
    
    //Leader low health ring.
    ALLEGRO_BITMAP* bmpLowHealthRing = nullptr;
    
    //Bronze mission medal.
    ALLEGRO_BITMAP* bmpMedalBronze = nullptr;
    
    //Gold mission medal.
    ALLEGRO_BITMAP* bmpMedalGold = nullptr;
    
    //"Got it!" blurb for mission medals.
    ALLEGRO_BITMAP* bmpMedalGotIt = nullptr;
    
    //No mission medal.
    ALLEGRO_BITMAP* bmpMedalNone = nullptr;
    
    //Platinum mission medal.
    ALLEGRO_BITMAP* bmpMedalPlatinum = nullptr;
    
    //Silver mission medal.
    ALLEGRO_BITMAP* bmpMedalSilver = nullptr;
    
    //Icons for menu buttons.
    ALLEGRO_BITMAP* bmpMenuIconsParent = nullptr;

    vector<ALLEGRO_BITMAP*> bmpMenuIcons;
    
    //Mission mob marker.
    ALLEGRO_BITMAP* bmpMissionMob = nullptr;
    
    //"More..." icon.
    ALLEGRO_BITMAP* bmpMore = nullptr;
    
    //Mouse cursor.
    ALLEGRO_BITMAP* bmpMouseCursor = nullptr;
    
    //Napsack icon.
    ALLEGRO_BITMAP* bmpNapsack = nullptr;
    
    //Onion menu change 1 icon.
    ALLEGRO_BITMAP* bmpOnionMenu1 = nullptr;
    
    //Onion menu change 10 icon.
    ALLEGRO_BITMAP* bmpOnionMenu10 = nullptr;
    
    //Onion menu all types icon.
    ALLEGRO_BITMAP* bmpOnionMenuAll = nullptr;
    
    //Onion menu single type icon.
    ALLEGRO_BITMAP* bmpOnionMenuSingle = nullptr;
    
    //Pikmin soul.
    ALLEGRO_BITMAP* bmpPikminSoul = nullptr;
    
    //Misc. specific player input icons.
    ALLEGRO_BITMAP* bmpPlayerInputIcons = nullptr;
    
    //Randomness symbol.
    ALLEGRO_BITMAP* bmpRandom = nullptr;
    
    //A rock.
    ALLEGRO_BITMAP* bmpRock = nullptr;
    
    //Editor rubber band selection texture.
    ALLEGRO_BITMAP* bmpRubberBandSel = nullptr;
    
    //Mob shadow.
    ALLEGRO_BITMAP* bmpShadow = nullptr;
    
    //Rectangular mob shadow.
    ALLEGRO_BITMAP* bmpShadowSquare = nullptr;
    
    //Smack effect.
    ALLEGRO_BITMAP* bmpSmack = nullptr;
    
    //Smoke.
    ALLEGRO_BITMAP* bmpSmoke = nullptr;
    
    //Sparkle effect.
    ALLEGRO_BITMAP* bmpSparkle = nullptr;
    
    //Spotlight for blackout.
    ALLEGRO_BITMAP* bmpSpotlight = nullptr;
    
    //Swarm arrow.
    ALLEGRO_BITMAP* bmpSwarmArrow = nullptr;
    
    //Invalid throw marker.
    ALLEGRO_BITMAP* bmpThrowInvalid = nullptr;
    
    //Throw preview texture.
    ALLEGRO_BITMAP* bmpThrowPreview = nullptr;
    
    //Dashed throw preview texture.
    ALLEGRO_BITMAP* bmpThrowPreviewDashed = nullptr;
    
    //Vignette, used for menus.
    ALLEGRO_BITMAP* bmpVignette = nullptr;
    
    //Warning.
    ALLEGRO_BITMAP* bmpWarning = nullptr;
    
    //Wave ring.
    ALLEGRO_BITMAP* bmpWaveRing = nullptr;
    
    //Pikifen or game wordmark.
    ALLEGRO_BITMAP* bmpWordmark = nullptr;
    
    //Fonts.
    
    //Font for area names.
    ALLEGRO_FONT* fntAreaName = nullptr;
    
    //Allegro's built-in font.
    ALLEGRO_FONT* fntBuiltin = nullptr;
    
    //Font for HUD counters.
    ALLEGRO_FONT* fntCounter = nullptr;
    
    //Counter displayed next to the leader cursor.
    ALLEGRO_FONT* fntLeaderCursorCounter = nullptr;
    
    //Font for slim text.
    ALLEGRO_FONT* fntSlim = nullptr;
    
    //Font for standard text.
    ALLEGRO_FONT* fntStandard = nullptr;
    
    //Font for the carrying / money values.
    ALLEGRO_FONT* fntValue = nullptr;
    
    //Specifically Dear ImGui fonts.
    
    //Header editor font for Dear ImGui.
    ImFont* fntDearImGuiHeader = nullptr;
    
    //Monospace editor font for Dear ImGui.
    ImFont* fntDearImGuiMonospace = nullptr;
    
    //Standard editor font for Dear ImGui.
    ImFont* fntDearImGuiStandard = nullptr;
    
    //Sound effects.
    
    //Attack.
    ALLEGRO_SAMPLE* sndAttack = nullptr;
    
    //Camera zoom level.
    ALLEGRO_SAMPLE* sndCamera = nullptr;
    
    //10 second countdown second tick.
    ALLEGRO_SAMPLE* sndCountdownTick = nullptr;
    
    //Cutscene message character being typed out.
    ALLEGRO_SAMPLE* sndCutsceneMsgChar = nullptr;
    
    //Useless attack ding.
    ALLEGRO_SAMPLE* sndDing = nullptr;
    
    //Enemy soul.
    ALLEGRO_SAMPLE* sndEnemySoul = nullptr;
    
    //Liquid becomes frozen.
    ALLEGRO_SAMPLE* sndFrozenLiquid = nullptr;
    
    //Frozen liquid cracks.
    ALLEGRO_SAMPLE* sndFrozenLiquidCrack = nullptr;
    
    //Frozen liquid thaws completely.
    ALLEGRO_SAMPLE* sndFrozenLiquidThaw = nullptr;
    
    //"Go!" big message.
    ALLEGRO_SAMPLE* sndGo = nullptr;
    
    //Healing at a ship.
    ALLEGRO_SAMPLE* sndHeal = nullptr;
    
    //"Got it!" medal blurb.
    ALLEGRO_SAMPLE* sndMedalGotIt = nullptr;
    
    //Menu item activation.
    ALLEGRO_SAMPLE* sndMenuActivate = nullptr;
    
    //Menu item back.
    ALLEGRO_SAMPLE* sndMenuBack = nullptr;
    
    //Menu item activation fail.
    ALLEGRO_SAMPLE* sndMenuFail = nullptr;
    
    //Menu item focus.
    ALLEGRO_SAMPLE* sndMenuFocus = nullptr;
    
    //"Mission clear!" big message.
    ALLEGRO_SAMPLE* sndMissionClear = nullptr;
    
    //"Mission failed..." big message.
    ALLEGRO_SAMPLE* sndMissionFailed = nullptr;
    
    //"Mission over!" big message.
    ALLEGRO_SAMPLE* sndMissionOver = nullptr;
    
    //"1 minute left!" big message.
    ALLEGRO_SAMPLE* sndOneMinuteLeft = nullptr;
    
    //"Ready..." big message.
    ALLEGRO_SAMPLE* sndReady = nullptr;
    
    //Switching standby Pikmin type.
    ALLEGRO_SAMPLE* sndSwitchPikmin = nullptr;
    
    //Leader damage spark.
    AnimationInstance anmSparks;
    
};


/**
 * @brief List of internal names of content that is needed by the system.
 */
struct SystemContentNames {

    //--- Public members ---
    
    //Graphics.
    
    //Down arrow.
    string bmpArrowDown = "gui/arrow_down";
    
    //Left arrow.
    string bmpArrowLeft = "gui/arrow_left";
    
    //Right arrow.
    string bmpArrowRight = "gui/arrow_right";
    
    //Up arrow.
    string bmpArrowUp = "gui/arrow_up";
    
    //Bright circle.
    string bmpBrightCircle = "effects/bright_circle";
    
    //Bright ring.
    string bmpBrightRing = "effects/bright_ring";
    
    //Bubble box.
    string bmpBubbleBox = "gui/bubble_box";
    
    //9-slice texture for player input buttons.
    string bmpButtonBox = "gui/button_box";
    
    //Checkbox with a checkmark.
    string bmpCheckboxCheck = "gui/checkbox_check";
    
    //Checkbox without a checkmark.
    string bmpCheckboxNoCheck = "gui/checkbox_no_check";
    
    //Chill icon.
    string bmpChill = "gui/chill";
    
    //Mission HUD clock.
    string bmpClock = "gui/clock";
    
    //Mission HUD clock hand.
    string bmpClockHand = "gui/clock_hand";
    
    //Mission difficulty.
    string bmpDifficulty = "gui/difficulty";
    
    //Discord icon.
    string bmpDiscordIcon = "gui/discord_icon";
    
    //Editor icons.
    string bmpEditorIcons = "gui/editor_icons";
    
    //Enemy soul.
    string bmpEnemySoul = "effects/enemy_soul";
    
    //GUI focus box.
    string bmpFocusBox = "gui/focus_box";
    
    //9-slice texture for GUI frames.
    string bmpFrameBox = "gui/frame_box";
    
    //Texture used for frozen liquid sectors.
    string bmpFrozenLiquid = "textures/ice";
    
    //Texture used for frozen liquid sectors with cracks, about to thaw.
    string bmpFrozenLiquidCracked = "textures/ice_cracked";
    
    //GitHub icon.
    string bmpGithubIcon = "gui/github_icon";
    
    //A hard bubble.
    string bmpHardBubble = "gui/hard_bubble";
    
    //Health wheel glow.
    string bmpHealthGlow = "gui/health_glow";

    //Pikifen or game icon.
    string bmpIcon = "gui/icon";
    
    //Idle glow.
    string bmpIdleGlow = "effects/idle_glow";
    
    //9-slice texture for player input keys.
    string bmpKeyBox = "gui/key_box";
    
    //Leader cursor.
    string bmpLeaderCursor = "gui/leader_cursor";
    
    //Leader prompt.
    string bmpLeaderPrompt = "gui/leader_prompt";
    
    //Leader silhouette from the side.
    string bmpLeaderSilhouetteSide = "gui/leader_silhouette_side";
    
    //Leader silhouette from the top.
    string bmpLeaderSilhouetteTop = "gui/leader_silhouette_top";
    
    //Leader low health ring.
    string bmpLowHealthRing = "gui/low_health_ring";
    
    //Bronze medal.
    string bmpMedalBronze = "gui/medal_bronze";
    
    //Gold medal.
    string bmpMedalGold = "gui/medal_gold";
    
    //"Got it!" blurb for mission medals.
    string bmpMedalGotIt = "gui/medal_got_it";
    
    //No medal.
    string bmpMedalNone = "gui/medal_none";
    
    //Platinum medal.
    string bmpMedalPlatinum = "gui/medal_platinum";
    
    //Silver medal.
    string bmpMedalSilver = "gui/medal_silver";
    
    //Icons for menu buttons.
    string bmpMenuIcons = "gui/menu_icons";
    
    //Mission mob marker.
    string bmpMissionMob = "gui/mission_mob";
    
    //"More..." icon.
    string bmpMore = "gui/more";
    
    //Mouse cursor.
    string bmpMouseCursor = "gui/mouse_cursor";
    
    //Napsack icon.
    string bmpNapsack = "gui/napsack";
    
    //Onion menu change 1 icon.
    string bmpOnionMenu1 = "gui/onion_menu_1";
    
    //Onion menu change 10 icon.
    string bmpOnionMenu10 = "gui/onion_menu_10";
    
    //Onion menu all types icon.
    string bmpOnionMenuAll = "gui/onion_menu_all";
    
    //Onion menu single type icon.
    string bmpOnionMenuSingle = "gui/onion_menu_single";
    
    //Pikmin soul.
    string bmpPikminSoul = "effects/pikmin_soul";
    
    //Misc. specific player input icons.
    string bmpPlayerInputIcons = "gui/player_input_icons";
    
    //Randomness symbol.
    string bmpRandom = "gui/random";
    
    //A rock.
    string bmpRock = "effects/rock";
    
    //Editor rubber band selection texture.
    string bmpRubberBandSel = "gui/rubber_band_selection";
    
    //Mob shadow.
    string bmpShadow = "effects/shadow";
    
    //Rectangular mob shadow.
    string bmpShadowSquare = "effects/shadow_square";
    
    //Smack effect.
    string bmpSmack = "effects/smack";
    
    //Smoke.
    string bmpSmoke = "effects/smoke";
    
    //Sparkle effect.
    string bmpSparkle = "effects/sparkle";
    
    //Spotlight for blackout.
    string bmpSpotlight = "effects/spotlight";
    
    //Swarm arrow.
    string bmpSwarmArrow = "gui/swarm_arrow";
    
    //Invalid throw marker.
    string bmpThrowInvalid = "gui/throw_invalid";
    
    //Throw preview texture.
    string bmpThrowPreview = "gui/throw_preview";
    
    //Dashed throw preview texture.
    string bmpThrowPreviewDashed = "gui/throw_preview_dashed";
    
    //Title screen background.
    string bmpTitleScreenBg = "gui/title_screen_bg";
    
    //Vignette, used for menus.
    string bmpVignette = "gui/vignette";
    
    //Warning.
    string bmpWarning = "gui/warning";
    
    //Wave ring.
    string bmpWaveRing = "effects/wave_ring";
    
    //Pikifen or game wordmark.
    string bmpWordmark = "gui/wordmark";
    
    //Fonts.
    
    //Font for area names.
    string fntAreaName = "fonts/area_name";
    
    //Font for HUD counters.
    string fntCounter = "fonts/counter";
    
    //Font displayed next to the leader cursor.
    string fntLeaderCursorCounter = "fonts/leader_cursor_counter";
    
    //TTF Dear ImGui header font for editors.
    string fntEditorHeader = "fonts/editor_header";
    
    //TTF Dear ImGui monospace font for editors.
    string fntEditorMonospace = "fonts/editor_monospace";
    
    //TTF Dear Imgui standard font for editors.
    string fntEditorStandard = "fonts/editor_standard";
    
    //Font for slim text.
    string fntSlim = "fonts/slim";
    
    //Font for standard text.
    string fntStandard = "fonts/standard";
    
    //Font for the carrying / money values.
    string fntValue = "fonts/value";
    
    //Sound effects.
    
    //Attack.
    string sndAttack = "effects/attack";
    
    //Camera zoom level.
    string sndCamera = "gui/camera";
    
    //10 second countdown second tick.
    string sndCountdownTick = "gui/countdown_tick";
    
    //Cutscene message character being typed out.
    string sndCutsceneMsgChar = "gui/cutscene_message_char";
    
    //Useless attack ding.
    string sndDing = "effects/ding";
    
    //Enemy soul.
    string sndEnemySoul = "effects/enemy_soul";
    
    //Liquid becomes frozen.
    string sndFrozenLiquid = "nature/frozen_liquid";
    
    //Frozen liquid cracks.
    string sndFrozenLiquidCrack = "nature/frozen_liquid_crack";
    
    //Frozen liquid thaws completely.
    string sndFrozenLiquidThaw = "nature/frozen_liquid_thaw";
    
    //"Go!" big message.
    string sndGo = "gui/go";
    
    //Healing at a ship.
    string sndHeal = "effects/heal";
    
    //"Got it!" medal blurb.
    string sndMedalGotIt = "gui/medal_got_it";
    
    //Menu item activation.
    string sndMenuActivate = "gui/menu_activate";
    
    //Menu item back.
    string sndMenuBack = "gui/menu_back";
    
    //Menu item fail.
    string sndMenuFail = "gui/menu_fail";
    
    //Menu item focus.
    string sndMenuFocus = "gui/menu_focus";
    
    //"Mission clear!" big message.
    string sndMissionClear = "gui/mission_clear";
    
    //"Mission failed..." big message.
    string sndMissionFailed = "gui/mission_failed";
    
    //"Mission over!" big message.
    string sndMissionOver = "gui/mission_over";
    
    //"1 minute left!" big message.
    string sndOneMinuteLeft = "gui/one_minute_left";
    
    //"Ready..." big message.
    string sndReady = "gui/ready";
    
    //Switching standby Pikmin type.
    string sndSwitchPikmin = "gui/switch_pikmin";
    
    //Songs.
    
    //Default boss theme.
    string sngBoss = "others/boss";
    
    //Default boss victory theme.
    string sngBossVictory = "others/boss_victory";
    
    //Editors.
    string sngEditors = "others/editors";
    
    //Menus.
    string sngMenus = "others/menus";
    
    //Results menu.
    string sngResults = "others/results";
    
    //Global animations.
    
    //Leader damage spark.
    string anmSparks = "sparks";
    
    //Particle generators.
    
    //Pikmin inserted in converter.
    string parConverterInsertion = "converter_insertion";
    
    //Useless attack ding.
    string parDing = "ding";
    
    //Enemy defeat sparkles.
    string parEnemyDefeat = "enemy_defeat";
    
    //Leader being healed at a ship.
    string parLeaderHeal = "leader_heal";
    
    //Leader landed on the floor after some height.
    string parLeaderLand = "leader_land";
    
    //Onion generating inside.
    string parOnionGenInside = "onion_generating_inside";
    
    //Onion object insertion.
    string parOnionInsertion = "onion_insertion";
    
    //Dirt that comes out of the floor when a Pikmin gets plucked.
    string parPikminPluckDirt = "pikmin_pluck_dirt";
    
    //Sparkles for a Pikmin seed in the air.
    string parPikminSeed = "pikmin_seed";
    
    //Dirt that comes out of the floor when a Pikmin seed lands.
    string parPikminSeedLanded = "pikmin_seed_landed";
    
    //Successful attack smack.
    string parSmack = "smack";
    
    //Leader spray.
    string parSpray = "spray";
    
    //Pikmin sprout maturity evolution.
    string parSproutEvolution = "sprout_evolution";
    
    //Pikmin sprout maturity regression.
    string parSproutRegression = "sprout_regression";
    
    //Throw trail.
    string parThrowTrail = "throw_trail";
    
    //Sparkles on top of treasures.
    string parTreasure = "treasure";
    
    //Wave ring as a ripple around mobs on water.
    string parWaveRing = "wave_ring";
    
    
    //--- Public function declarations ---
    
    void load(DataNode* file);
    
};


/**
 * @brief Manages fade ins/outs for transitions.
 */
struct FadeManager {

    public:
    
    //--- Public function declarations ---
    
    FadeManager(float duration);
    void setNextFadeDuration(float duration);
    void startFade(bool fadeIn, const std::function<void()>& onEnd);
    bool isFadeIn() const;
    bool isFading() const;
    float getRatioLeft() const;
    void tick(float deltaT);
    void draw();
    
    private:
    
    //--- Private members ---
    
    //Standard duration of a fade in/out.
    float duration = 0.0f;
    
    //Override the next fade in/out's duration with this. 0 for no override.
    float durationOverride = 0.0f;
    
    //Time left in the current fade in/out.
    float timeLeft = 0.0f;
    
    //True if fading in, false if fading out.
    bool fadeIn = false;
    
    //Code to run when the fade in/out finishes.
    std::function<void()> onEnd = nullptr;
    
};



/**
 * @brief Manages system notifications, drawing them, queuing them, etc.
 */
struct SystemNotificationManager {

    //--- Public function declarations ---
    
    bool add(const string& text, bool important = false, bool canRepeat = true);
    void draw() const;
    void tick(float deltaT);
    
    
    private:
    
    //--- Private misc. declarations ---
    
    //Current notification's state.
    enum NOTIF_STATE {
    
        //Showing.
        NOTIF_STATE_SHOWING,
        
        //Staying in place.
        NOTIF_STATE_STAYING,
        
        //Hiding.
        NOTIF_STATE_HIDING,
        
    };
    
    //Represents a notification.
    struct Notification {
    
        //--- Public members ---
        
        //Text.
        string text;
        
        //Whether it's important or informative.
        bool important = false;
        
    };
    
    
    //--- Private members ---
    
    //Current notification's state.
    NOTIF_STATE curNotifState = NOTIF_STATE_SHOWING;
    
    //How long the current notification has been in this state for,
    //in timer ratio.
    float curNotifTimer = 0.0f;
    
    //Queue of notifications.
    vector<Notification> notifications;
    
};


/**
 * @brief Information about any sort of GUI text input field,
 * with support for Allegro events.
 */
struct TextInput {

    public:
    
    //--- Public members ---
    
    //Maximum size.
    size_t maxSize = 256;
    
    
    //--- Public function declarations ---
    
    void reset();
    string getString() const;
    size_t getCaretPos() const;
    bool handleAllegroEvent(const ALLEGRO_EVENT& ev);
    
    
    private:
    
    //--- Private members ---
    
    //Current text.
    string text;
    
    //Position of the caret.
    size_t caretPos = 0;
    
};



/**
 * @brief Info about the currently visible prompt that appears above a
 * leader, telling the player what button to press to do something,
 * like plucking.
 */
struct LeaderPrompt {

    public:
    
    //--- Public function declarations ---
    
    void draw(const Viewport& view) const;
    float getVisibility() const;
    void reset();
    void setContents(
        PLAYER_ACTION_TYPE actionType,
        const string& text, const Point& pos
    );
    void setEnabled(bool enabled);
    void tick(float deltaT);
    
    private:
    
    //--- Private members ---
    
    //Is it meant to exist?
    bool enabled = true;
    
    //What player action input source icon to show.
    PLAYER_ACTION_TYPE actionType;
    
    //What text to write.
    string text;
    
    //Coordinates of the focal point.
    Point focusPos;
    
    //Visibility. 0 is hidden, 1 is fully visible. Mid values for transitioning.
    float visibility = 0.0f;
    
};



/**
 * @brief Info on how a bitmap should be drawn, in regards to
 * translation, rotation, coloring, etc.
 */
struct BitmapEffect {

    //--- Public members ---
    
    //Transformation data.
    Transform2d tf;
    
    //Tint the bitmap by this color. Also makes it transparent.
    ALLEGRO_COLOR tintColor = COLOR_WHITE;
    
    //Colorize the bitmap by this color. Alpha indicates strength.
    ALLEGRO_COLOR colorize = COLOR_EMPTY;
    
};


//Performance monitor states.
enum PERF_MON_STATE {

    //Measuring loading times.
    PERF_MON_STATE_LOADING,
    
    //Measuring gameplay frame performance.
    PERF_MON_STATE_FRAME,
    
};


/**
 * @brief Info about how long certain things took. Useful for makers
 * to monitor performance with.
 */
struct PerformanceMonitor {

    public:
    
    //--- Public function declarations ---
    
    PerformanceMonitor();
    void setAreaName(const string& name);
    void setPaused(bool paused);
    void enterState(const PERF_MON_STATE mode);
    void leaveState();
    void startMeasurement(const string& name);
    void finishMeasurement();
    void saveLog();
    void reset();
    
    private:
    
    //--- Private misc. declarations ---
    
    /**
     * @brief A page in the report.
     */
    struct Page {
    
        public:
        
        //--- Public members ---
        
        //How long it lasted for in total.
        double duration = 0.0f;
        
        //Measurements took, and how long each one took.
        vector<std::pair<string, double> > measurements;
        
        
        //--- Public function declarations ---
        
        void write(string& s);
        
        private:
        
        //--- Private function declarations ---
        
        void writeMeasurement(
            string& str, const string& name,
            double time, float total
        );
    };
    
    
    //--- Private members ---
    
    //Name of the area being monitored.
    string areaName;
    
    //Current state.
    PERF_MON_STATE curState = PERF_MON_STATE_LOADING;
    
    //Is the monitoring currently paused?
    bool paused = false;
    
    //When the current state began.
    double curStateStartTime = 0.0f;
    
    //When the current measurement began.
    double curMeasurementStartTime = 0.0f;
    
    //Name of the current measurement.
    string curMeasurementName;
    
    //Page of information about the current working info.
    PerformanceMonitor::Page curPage;
    
    //How many frames of gameplay have been sampled.
    size_t frameSamples = 0;
    
    //Page of information about the loading process.
    PerformanceMonitor::Page loadingPage;
    
    //Page of information about the average frame.
    PerformanceMonitor::Page frameAvgPage;
    
    //Page of information about the fastest frame.
    PerformanceMonitor::Page frameFastestPage;
    
    //Page of information about the slowest frame.
    PerformanceMonitor::Page frameSlowestPage;
    
};


struct SubgroupTypeManager;


/**
 * @brief Represents a leader subgroup type;
 * a Red Pikmin, a Yellow Pikmin, a leader, etc.
 */
struct SubgroupType {

    public:
    
    //--- Public function declarations ---
    
    SUBGROUP_TYPE_CATEGORY getCategory() const { return category; }
    ALLEGRO_BITMAP* getIcon() const { return icon; }
    
private:

    friend SubgroupTypeManager;
    
    //--- Private members ---
    
    //Category this subgroup type belongs to.
    SUBGROUP_TYPE_CATEGORY category = SUBGROUP_TYPE_CATEGORY_LEADER;
    
    //Specific mob type it refers to.
    MobType* specificType = nullptr;
    
    //Icon used to represent this subgroup type.
    ALLEGRO_BITMAP* icon = nullptr;
    
};


/**
 * @brief Manages what types of subgroups exist.
 */
struct SubgroupTypeManager {

    public:
    
    //--- Public function declarations ---
    
    void registerType(
        const SUBGROUP_TYPE_CATEGORY category,
        MobType* specificType = nullptr,
        ALLEGRO_BITMAP* icon = nullptr
    );
    SubgroupType* getType(
        const SUBGROUP_TYPE_CATEGORY category,
        const MobType* specificType = nullptr
    ) const;
    SubgroupType* getFirstType() const;
    SubgroupType* getPrevType(const SubgroupType* sgt) const;
    SubgroupType* getNextType(const SubgroupType* sgt) const;
    void clear();
    
    private:
    
    //--- Private members ---
    
    //Known types.
    vector<SubgroupType*> types;
    
};


/**
 * @brief Info about the engine's lifetime statistics.
 */
struct Statistics {

    //--- Public members ---
    
    //Times Pikifen was started.
    uint32_t startups = 0;
    
    //Time Pikifen was running for, in seconds.
    double runtime = 0.0f;
    
    //Time gameplay happened for, in seconds.
    double gameplayTime = 0.0f;
    
    //Times areas were entered.
    uint32_t areaEntries = 0;
    
    //Times Pikmin were born from an Onion.
    uint64_t pikminBirths = 0;
    
    //Times Pikmin died for other reasons.
    uint64_t pikminDeaths = 0;
    
    //Times Pikmin died by being eaten.
    uint64_t pikminEaten = 0;
    
    //Times Pikmin died from a hazard.
    uint64_t pikminHazardDeaths = 0;
    
    //Times Pikmin bloomed (leaf to bud, leaf to flower, or bud to flower).
    uint64_t pikminBlooms = 0;
    
    //Times Pikmin were saved from a hazard by being whistled.
    uint64_t pikminSaved = 0;
    
    //Times enemies were defeated.
    uint64_t enemyDefeats = 0;
    
    //Times Pikmin were thrown. Leaders thrown don't count.
    uint64_t pikminThrown = 0;
    
    //Times the whistle was used.
    uint64_t whistleUses = 0;
    
    //Distance walked by an active leader, in pixels.
    double distanceWalked = 0.0f;
    
    //Damage suffered by leaders.
    double leaderDamageSuffered = 0.0f;
    
    //Damage caused by punches.
    double punchDamageCaused = 0.0f;
    
    //Times leaders were KO'd.
    uint64_t leaderKos = 0;
    
    //Times sprays were used.
    uint64_t spraysUsed = 0;
    
};


/**
 * @brief Cached information about how an edge should draw its offset effects.
 */
struct EdgeOffsetCache {

    //--- Public members ---
    
    //Length of the effect's "rectangle", per end vertex. 0 for none.
    float lengths[2] = {0.0f, 0.0f};
    
    //Angle of the effect's "rectangle", per end vertex.
    float angles[2] = {0.0f, 0.0f};
    
    //Color of the effect, per end vertex.
    ALLEGRO_COLOR colors[2] = {COLOR_EMPTY, COLOR_EMPTY};
    
    //Length of the effect's "elbow", per end vertex. 0 for none.
    float elbowLengths[2] = {0.0f, 0.0f};
    
    //Angle of the effect's "elbow", per end vertex.
    float elbowAngles[2] = {0.0f, 0.0f};
    
    //Index of the vertex that should be processed first.
    unsigned char firstEndVertexIdx = 0;
    
};


/**
 * @brief Info about the current whistle usage.
 */
struct Whistle {

    //--- Public members ---
    
    //Current center.
    Point center;
    
    //Current radius of the whistle.
    float radius = 0.0f;
    
    //Radius of every 6th dot.
    float dotRadius[6] = {-1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f};
    
    //Radius the whistle was at pre-fade.
    float fadeRadius = 0.0f;
    
    //Time left for the whistle's fading animations.
    Timer fadeTimer = Timer(WHISTLE::FADE_TIME);
    
    //Time left until the next series of dots begins.
    Timer nextDotTimer = Timer(WHISTLE::DOT_INTERVAL);
    
    //Time left until the next ring is spat out.
    Timer nextRingTimer = Timer(WHISTLE::RINGS_INTERVAL);
    
    //Color index of each ring.
    vector<unsigned char> ringColors;
    
    //Color index of the previous ring.
    unsigned char ringPrevColor = 0;
    
    //Distance of each ring.
    vector<float> rings;
    
    //Is the whistle currently being blown?
    bool whistling = false;
    
    
    //--- Public function declarations ---
    
    Whistle();
    void startWhistling();
    void stopWhistling();
    void tick(
        float deltaT, const Point& center,
        float whistleRange, float leaderToCursorDist
    );
    
};


/**
 * @brief Asset manager.
 *
 * When you have the likes of an animation, every
 * frame in it is normally a sub-bitmap of the same
 * parent bitmap.
 * Naturally, loading from the disk and storing
 * in memory the same parent bitmap for every single
 * frame would be unbelievable catastrophical, so
 * that is why the asset manager was created.
 *
 * Whenever a frame of animation is being loaded,
 * it asks the asset manager to retrieve the
 * parent bitmap from memory. If the parent bitmap
 * has never been loaded, it gets loaded now.
 * When the next frame comes, and requests the
 * parent bitmap, the manager just returns the one already
 * loaded.
 * All the while, the manager is keeping track
 * of how many frames are referencing this parent bitmap.
 * When one of them doesn't need it any more, it sends
 * a free request (e.g.: when a frame is changed
 * in the animation editor, the entire bitmap
 * is destroyed and another is created).
 * This decreases the counter by one.
 * When the counter reaches 0, that means no frame
 * is needing the parent bitmap, so it gets destroyed.
 * If some other frame needs it, it'll be loaded from
 * the disk again.
 * This manager can also handle other types of asset, like audio samples.
 *
 * @tparam AssetT Asset type.
 */
template<typename AssetT>
class AssetManager {

public:

    //--- Public function definitions ---
    
    virtual ~AssetManager() = default;
    
    /**
     * @brief Returns the specified asset, by name.
     *
     * @param name Name of the asset to get.
     * @param node If not nullptr, blame this data node if the file
     * doesn't exist.
     * @param reportErrors Only issues errors if this is true.
     * @return The asset.
     */
    AssetT get(
        const string& name, DataNode* node = nullptr,
        bool reportErrors = true
    ) {
        if(name.empty()) return doLoad("", node, reportErrors);
        
        if(!isInMap(list, name)) {
            AssetT assetPtr =
                doLoad(name, node, reportErrors);
            list[name] = AssetUse(assetPtr);
            totalUses++;
            return assetPtr;
        } else {
            list[name].uses++;
            totalUses++;
            return list[name].ptr;
        }
    }
    
    /**
     * @brief Gets an existing asset, essentially increasing its uses by one.
     *
     * @param asset Asset to get.
     * @return The asset, or default-constructed on error.
     */
    AssetT get(AssetT asset) {
        for(auto& a : list) {
            if(a.second.ptr == asset) {
                a.second.uses++;
                totalUses++;
                return asset;
            }
        }
        return {};
    }
    
    /**
     * @brief Frees one use of the asset. If the asset has no more calls,
     * it's automatically cleared.
     *
     * @param ptr Asset to free.
     */
    void free(const AssetT ptr) {
        if(!ptr) return;
        auto it = list.begin();
        for(; it != list.end(); ++it) {
            if(it->second.ptr == ptr) break;
        }
        free(it);
    }
    
    /**
     * @brief Frees one use of the asset. If the asset has no more calls,
     * it's automatically cleared.
     *
     * @param ptr Name of the asset to free.
     */
    void free(const string& name) {
        if(name.empty()) return;
        free(list.find(name));
    }
    
    /**
     * @brief Unloads all assets loaded and clears the list.
     */
    void clear() {
        for(auto& asset : list) {
            doUnload(asset.second.ptr);
        }
        list.clear();
        totalUses = 0;
    }
    
    /**
     * @brief Returns the total number of uses. Used for debugging.
     *
     * @return The amount.
     */
    long getTotalUses() const {
        return totalUses;
    }
    
    /**
     * @brief Returns the size of the list. Used for debugging.
     *
     * @return The size.
     */
    size_t getListSize() const {
        return list.size();
    }
    
protected:

    //--- Protected misc. declarations ---
    
    virtual AssetT doLoad(
        const string& path, DataNode* node, bool reportErrors
    ) = 0;
    virtual void doUnload(AssetT asset) = 0;
    
    /**
     * @brief Info about an asset.
     */
    struct AssetUse {
    
        //--- Public members ---
        
        //Asset pointer.
        AssetT ptr = nullptr;
        
        //How many uses it has.
        size_t uses = 1;
        
        
        //--- Public function declarations ---
        
        explicit AssetUse(AssetT ptr = nullptr) : ptr(ptr) {}
    };
    
    
    //--- Protected members ---
    
    //List of loaded assets.
    map<string, AssetUse> list;
    
    //Total sum of uses. Useful for debugging.
    long totalUses = 0;
    
    
    //--- Protected function definitions ---
    
    /**
     * @brief Frees one use of the asset. If the asset has no more calls,
     * it's automatically cleared.
     *
     * @param it Iterator of the asset from the list.
     */
    void free(typename map<string, AssetUse>::iterator it) {
        if(it == list.end()) return;
        it->second.uses--;
        totalUses--;
        if(it->second.uses == 0) {
            doUnload(it->second.ptr);
            list.erase(it);
        }
    }
    
};


/**
 * @brief Audio stream manager. See AssetManager.
 */
class AudioStreamManager : public AssetManager<ALLEGRO_AUDIO_STREAM*> {

protected:

    //--- Protected function declarations ---
    
    ALLEGRO_AUDIO_STREAM* doLoad(
        const string& name, DataNode* node, bool reportErrors
    ) override;
    void doUnload(ALLEGRO_AUDIO_STREAM* asset) override;
    
};


/**
 * @brief Bitmap manager. See AssetManager.
 */
class BitmapManager : public AssetManager<ALLEGRO_BITMAP*> {

protected:

    //--- Protected function declarations ---
    
    ALLEGRO_BITMAP* doLoad(
        const string& name, DataNode* node, bool reportErrors
    ) override;
    void doUnload(ALLEGRO_BITMAP* asset) override;
    
};


/**
 * @brief Sound effect sample manager. See AssetManager.
 */
class SampleManager : public AssetManager<ALLEGRO_SAMPLE*> {

protected:

    //--- Protected function declarations ---
    
    ALLEGRO_SAMPLE* doLoad(
        const string& name, DataNode* node, bool reportErrors
    ) override;
    void doUnload(ALLEGRO_SAMPLE* asset) override;
    
};


#pragma endregion
