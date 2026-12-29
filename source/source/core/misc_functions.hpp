/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Globally used functions.
 */

#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_native_dialog.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>

#include "../content/area/area.hpp"
#include "../content/area/sector.hpp"
#include "../content/mob/leader.hpp"
#include "../content/mob/onion.hpp"
#include "../content/mob/pikmin.hpp"
#include "../content/other/gui.hpp"
#include "../content/script/script.hpp"
#include "../core/game.hpp"
#include "../game_state/editor.hpp"
#include "../lib/data_file/data_file.hpp"
#include "controls_mediator.hpp"


//A custom-made assertion.
#define engineAssert(expr, message) \
    if(!(expr)) { \
        string info = "\"" #expr "\", in "; \
        info += __FUNCTION__; \
        info += " ("; \
        info += __FILE__; \
        info += ":"; \
        info += std::to_string((long long) (__LINE__)); \
        info += "). Extra info: "; \
        info += (message); \
        crash("Assert", info, 1); \
    }


/**
 * @brief Function that checks if an edge should use a given edge offset effect.
 *
 * The first parameter is the edge to check.
 * The second parameter is where the affected sector gets returned to.
 * The third parameter is where the unaffected sector gets returned to.
 * Returns whether it should receive the effect.
 */
typedef bool (*OffsetEffectChecker)(Edge*, Sector**, Sector**);

/**
 * @brief Function that returns an edge's edge offset effect color.
 *
 * The first parameter is the edge to check.
 * Returns the color.
 */
typedef ALLEGRO_COLOR (*OffsetEffectColorGetter)(Edge*);

/**
 * @brief Function that returns an edge's edge offset effect length.
 *
 * The first parameter is the edge to check.
 * Returns the length.
 */
typedef float (*OffsetEffectLengthGetter)(Edge*);



bool areWallsBetween(
    const Point& p1, const Point& p2,
    float ignoreWallsBelowZ = -FLT_MAX, bool* outImpassableWalls = nullptr
);
ALLEGRO_TRANSFORM buildTransform2d(const Transform2d& data);
void clearAreaTextures();
bool compileCommandArgs(
    const vector<CommandParam>& params, const vector<string>& inputArgs,
    const string& context, bool allowVars,
    vector<string>* outArgs, vector<bool>* outArgIsVar,
    DataNode* node = nullptr
);
void crash(const string& reason, const string& info, int exitStatus);
bool doesEdgeHaveLedgeSmoothing(
    Edge* ePtr, Sector** outAffectedSector, Sector** outUnaffectedSector
);
bool doesEdgeHaveLiquidLimit(
    Edge* ePtr, Sector** outAffectedSector, Sector** outUnaffectedSector
);
bool doesEdgeHaveWallShadow(
    Edge* ePtr, Sector** outAffectedSector, Sector** outUnaffectedSector
);
void drawEdgeOffsetOnBuffer(
    const vector<EdgeOffsetCache>& caches, size_t eIdx, const Viewport& view
);
ALLEGRO_BITMAP* getBackBufferOpaqueCopy();
Mob* getClosestMobToMouseCursor(
    const Viewport& view, bool mustHaveHealth = false
);
int getDefaultBitmapFlags();
void getEdgeOffsetEdgeInfo(
    Edge* ePtr, Vertex* endVertex, unsigned char endIdx,
    Angle edgeProcessAngle,
    OffsetEffectChecker checker,
    OffsetEffectLengthGetter lengthGetter,
    OffsetEffectColorGetter colorGetter,
    Angle* outAngle, float* outLength, ALLEGRO_COLOR* outColor,
    Angle* outElbowAngle, float* outElbowLength
);
void getEdgeOffsetIntersection(
    const Edge* e1, const Edge* e2, const Vertex* commonVertex,
    Angle baseShadowAngle1, Angle baseShadowAngle2,
    float shadowLength,
    Angle* outAngle, float* outLength
);
string getEngineVersionString(
    bool includeInDev = false, bool includeDate = false
);
ALLEGRO_COLOR getLedgeSmoothingColor(Edge* ePtr);
ALLEGRO_COLOR getLiquidLimitColor(Edge* ePtr);
float getLedgeSmoothingLength(Edge* ePtr);
float getLiquidLimitLength(Edge* ePtr);
void getNextEdge(
    Vertex* vPtr, Angle pivotAngle, bool clockwise,
    const Edge* ignore, Edge** outEdge, Angle* outAngle, float* outDiff
);
Mob* getNextMobNearCursor(
    const Viewport& view, Mob* pivot, bool mustHaveHealth = false
);
void getNextOffsetEffectEdge(
    Vertex* vPtr, Angle pivotAngle, bool clockwise,
    const Edge* ignore, OffsetEffectChecker edgeChecker,
    Edge** outEdge, Angle* outAngle, float* outDiff,
    Angle* outBaseShadowAngle,
    bool* outShadowCw
);
unsigned char getThrowPreviewVertexes(
    ALLEGRO_VERTEX* vertexes,
    float start, float end,
    const Point& leaderPos, const Point& leaderCursorPos,
    const ALLEGRO_COLOR& color,
    float uOffset, float uScale,
    bool varyThickness
);
void getPikminSpitData(
    uint32_t spitNr, float baseHorizontalSpeed,
    float maxHorizontalSpeedDeviation, Angle* outAngle,
    Point* outHorizontalSpeed
);
ALLEGRO_COLOR getWallShadowColor(Edge* ePtr);
float getWallShadowLength(Edge* ePtr);
vector<std::pair<int, string> > getWeatherTable(DataNode* node);
void guiCreateBackInputIcon(
    GuiManager* gui, const string& itemName = "back_input",
    bool mandatory = false
);
bool isPlayerWritingText();
bool monoCombo(
    const string& label, int* currentItem, const vector<string>& items,
    int popupMaxHeightInItems = -1
);
bool monoCombo(
    const string& label, string* currentItem, const vector<string>& items,
    int popupMaxHeightInItems = -1
);
bool monoCombo(
    const string& label, string* currentItem,
    const vector<string>& itemInternalValues,
    const vector<string>& itemDisplayNames,
    int popupMaxHeightInItems = -1
);
bool monoButton(
    const char* label, const ImVec2& size = ImVec2(0, 0)
);
bool monoInputText(
    const char* label, string* str, ImGuiInputTextFlags flags = 0,
    ImGuiInputTextCallback callback = nullptr, void* userData = nullptr
);
bool monoInputTextWithHint(
    const char* label, const char* hint, string* str,
    ImGuiInputTextFlags flags = 0, ImGuiInputTextCallback callback = nullptr,
    void* userData = nullptr
);
bool monoListBox(
    const string& label, int* currentItem, const vector<string>& items,
    int heightInItems = -1
);
bool monoSelectable(
    const char* label, bool selected = false, ImGuiSelectableFlags flags = 0,
    const ImVec2& size = ImVec2(0, 0)
);
bool monoSelectable(
    const char* label, bool* pSelected, ImGuiSelectableFlags flags = 0,
    const ImVec2& size = ImVec2(0, 0)
);
bool openManual(const string& page);
void reportFatalError(const string& s, const DataNode* dn = nullptr);
void saveMakerTools();
bool saveMissionRecords(DataNode* fileNode);
void saveOptions(bool showNotification = false);
void saveScreenshot();
void saveStatistics();
void setStringTokenWidths(
    vector<StringToken>& tokens,
    const ALLEGRO_FONT* textFont, const ALLEGRO_FONT* controlFont,
    float maxControlBitmapHeight = 0, bool controlCondensed = false
);
void signalHandler(int signum);
void spitPikminSeed(
    const Point pos, float z, PikminType* pikType,
    uint32_t spitNr, float baseHorizontalSpeed,
    float maxHorizontalSpeedDeviation, float verticalSpeed
);
vector<vector<StringToken> > splitLongStringWithTokens(
    const vector<StringToken>& tokens, int maxWidth
);
ParticleGenerator standardParticleGenSetup(
    const string& internalName, Mob* targetMob
);
void startCutsceneMessage(const string& text, ALLEGRO_BITMAP* speakerBmp);
vector<StringToken> tokenizeString(const string& s);
void transitionGuis(
    GuiManager& from, GuiManager& to, GUI_MANAGER_ANIM anim1, float duration
);
string unescapeString(const string& s);
void updateOffsetEffectBuffer(
    const RectCorners& camera,
    const vector<EdgeOffsetCache>& caches, ALLEGRO_BITMAP* buffer,
    bool clearFirst, const Viewport& view
);
void updateOffsetEffectCaches (
    vector<EdgeOffsetCache>& caches,
    const unordered_set<Vertex*>& vertexesToUpdate,
    OffsetEffectChecker checker,
    OffsetEffectLengthGetter lengthGetter,
    OffsetEffectColorGetter colorGetter
);
bool validateCommandParams(
    const vector<CommandParam>& params, const string& context
);
Point v2p(const Vertex* v);



/**
 * @brief Goes through all keyframes in a keyframe interpolator, and lets you
 * adjust the value in each one, by running the "predicate" function for each.
 *
 * @tparam ValueT Value type for the interpolator.
 * @param interpolator Interpolator to adjust.
 * @param predicate Function whose argument is the original value at that
 * keyframe, and whose return value is the new value.
 * @return Whether the operation succeeded.
 */
template<typename ValueT>
bool adjustKeyframeInterpolatorValues(
    KeyframeInterpolator<ValueT>& interpolator,
    std::function<ValueT(const ValueT&)> predicate
) {
    bool result = false;
    size_t nKeyframes = interpolator.getKeyframeCount();
    for(size_t k = 0; k < nKeyframes; k++) {
        const auto& origKeyframe = interpolator.getKeyframe(k);
        interpolator.setKeyframeValue(k, predicate(origKeyframe.second));
        result = true;
    }
    return result;
}


/**
 * @brief Processes a Dear ImGui text widget, but sets the font to be
 * monospaced.
 *
 * @tparam ArgsT Function argument type.
 * @param args Function arguments to pass to ImGui::Text().
 */
template <typename ...Args_t>
void monoText(Args_t && ...args) {
    ImGui::PushFont(
        game.sysContent.fntDearImGuiMonospace,
        game.sysContent.fntDearImGuiMonospace->LegacySize
    );
    ImGui::Text(std::forward<Args_t>(args)...);
    ImGui::PopFont();
}


/**
 * @brief Given a string name from a property in a data file, checks to see
 * if it matches any of the possible names of an enum. If so, returns the
 * enum value. If not, it outputs an error.
 *
 * @tparam MapT Type of the object containing the enum mappings.
 * @param mapObj Object containing the enum mappings.
 * @param name Property value, i.e. enum value name, in the data file.
 * @param outVar The variable that will receive the enum value. If the name is
 * not found, the variable will remain unchanged.
 * @param errorThing What kind of thing this is. This is written to the log.
 * @param errorNode Data node this name was read from, if any. Used when
 * reporting an error.
 * @return Whether the name matched any of the possible names.
 */
template<class MapT, class EnumT>
bool readEnumProp(
    const MapT& mapObj, const string& name, EnumT* outVar,
    const string& errorThing, DataNode* errorNode
) {
    if(name.empty()) return false;
    
    bool found;
    EnumT value = enumGetValue(mapObj, name, &found);
    
    if(found) {
        *outVar = value;
        return true;
    }
    
    game.log.write(
        LOG_LEVEL_ERROR, "Unknown " + errorThing + " \"" + name + "\"!",
        errorNode
    );
    return false;
}


/**
 * @brief Calls a reader setter's "set" function, but throws a warning
 * if the property actually exists, since the property is deprecated.
 *
 * @tparam DataT Data type for the reader setter to read.
 * @param rs The reader setter.
 * @param childName Name of the child node.
 * @param replacement Description of what the maker should use instead.
 * @param var The var to set.
 * @param outChildNode If not nullptr, the node from whence the value came
 * is placed here. nullptr is placed if the property does not exist or has
 * no value.
 */
template<class DataT>
void deprecatedReaderSetter(
    ReaderSetter& rs, const string& childName, const string& replacement,
    DataT& var, DataNode** outChildNode = nullptr
) {
    DataNode* childNode = nullptr;
    rs.set(childName, var, &childNode);
    if(childNode) {
        game.log.write(
            LOG_LEVEL_WARNING,
            "The property \"" + childName + "\" is deprecated and may be "
            "removed in the future! Please " + replacement + " instead.",
            childNode
        );
    }
    if(outChildNode) *outChildNode = childNode;
}
