/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for the area class and related functions.
 */

#pragma once

#include <memory>

#include "../../content/script/script.hpp"
#include "../../core/pathing.hpp"
#include "../../util/drawing_utils.hpp"
#include "../../util/general_utils.hpp"
#include "../content.hpp"
#include "../other/weather.hpp"
#include "mission.hpp"
#include "sector.hpp"


//Types of areas that can be played.
enum AREA_TYPE {

    //A simple area with no goal.
    AREA_TYPE_SIMPLE,
    
    //An area that likely has a goal, constraints, and/or scoring.
    AREA_TYPE_MISSION,
    
    //Total number of area types.
    N_AREA_TYPES,
    
};


//Types of area regions.
enum AREA_REGION_TYPE {

    //Something used for the mission, highlighted in the radar.
    AREA_REGION_TYPE_MISSION,
    
    //Something used for the script only.
    AREA_REGION_TYPE_SCRIPT,
    
};


//Area region type enum naming.
buildEnumNames(areaRegionTypeNames, AREA_REGION_TYPE)({
    { AREA_REGION_TYPE_MISSION, "Mission region" },
    { AREA_REGION_TYPE_SCRIPT, "Script usage" },
});


namespace AREA {
extern const float DEF_DAY_TIME_SPEED;
extern const size_t DEF_DAY_TIME_START;
extern const unsigned char DEF_DIFFICULTY;
};


/**
 * @brief Info about dividing the area in a grid.
 *
 * The blockmap divides the entire area
 * in a grid, so that collision detections only
 * happen between stuff in the same grid cell.
 * This is to avoid having, for instance, a Pikmin
 * on the lake part of TIS check for collisions with
 * a wall on the landing site part of TIS.
 * It's also used when checking sectors in a certain spot.
 */
class Blockmap {

public:

    //--- Public members ---
    
    //Top-left corner of the blockmap.
    Point topLeftCorner;
    
    //Specifies a list of edges in each block.
    vector<vector<vector<Edge*> > > edges;
    
    //Specifies a list of sectors in each block.
    vector<vector<unordered_set<Sector*> > >  sectors;
    
    //Number of columns.
    size_t nCols = 0;
    
    //Number of rows.
    size_t nRows = 0;
    
    
    //--- Public function declarations ---
    
    size_t getCol(float x) const;
    size_t getRow(float y) const;
    Point getBottomRightCorner() const;
    bool getEdgesInRect(const RectCorners& corners, set<Edge*>& edges) const;
    Point getCellTopLeftCorner(size_t col, size_t row) const;
    void clear();
    
};


/**
 * @brief Info for a mob's generation.
 *
 * It is a mob's representation on the editor and in the area file,
 * but it doesn't have the data of a LIVING mob. This only holds its
 * position and type data, plus some other tiny things.
 */
class MobGen {

public:

    //--- Public members ---
    
    //Mob type.
    MobType* type = nullptr;
    
    //Center.
    Point center;
    
    //Angle.
    Angle angle = 0.0f;
    
    //String representation of the script vars.
    string varsStr;
    
    //Indexes of linked objects.
    vector<size_t> linkIdxs;
    
    //Index to the mob storing this one inside, if any.
    size_t storedInside = INVALID;
    
    //Linked objects. Cache for performance.
    vector<MobGen*> links;
    
    
    //--- Public function declarations ---
    
    explicit MobGen(
        const Point& center = Point(),
        MobType* type = nullptr, Angle angle = 0, const string& vars = ""
    );
    void clone(MobGen* destination, bool includePosition = true) const;
    
};


/**
 * @brief Represents a texture imprinted onto the floor.
 */
class Decal {

public:

    //--- Public members ---
    
    //Internal name of the decal texture.
    string bmpName;
    
    //Decal texture.
    ALLEGRO_BITMAP* bitmap = nullptr;
    
    //Positional data.
    Pose2d pose;
    
    //Tint color.
    ALLEGRO_COLOR tint = COLOR_WHITE;
    
    //Bounding box. Cache for performance.
    RectCorners bbox;
    
    //Floor sector. Cache for performance.
    Sector* floorSector = nullptr;
    
    
    //--- Public function declarations ---
    
    ~Decal();
    void draw(float alphaMultiplier = 1.0f) const;
    void compile();
    
};


/**
 * @brief Info about the shadows cast onto the area by a tree
 * (or whatever the area maker desires).
 */
class TreeShadow {

public:

    //--- Public members ---
    
    //Internal name of the tree shadow texture.
    string bmpName;
    
    //Tree shadow texture.
    ALLEGRO_BITMAP* bitmap = nullptr;
    
    //Positional data.
    Pose2d pose;
    
    //Tint color.
    ALLEGRO_COLOR tint = COLOR_WHITE;
    
    //Swaying is multiplied by this.
    Point sway;
    
    
    //--- Public function declarations ---
    
    explicit TreeShadow(
        const Point& center = Point(), const Point& size = Point(100.0f),
        Angle angle = 0, const ALLEGRO_COLOR& tint = COLOR_WHITE,
        const string& bmpName = "", const Point& sway = Point(1.0f)
    );
    ~TreeShadow();
    
};


/**
 * @brief A rectangular region within the area. Used for all sorts of purposes.
 */
class AreaRegion {

public:

    //--- Public members ---
    
    //Type.
    AREA_REGION_TYPE type = AREA_REGION_TYPE_MISSION;
    
    //Pose data.
    Pose2d pose;
    
};


/**
 * @brief A reminder that the area maker jotted down in the area.
 */
class AreaMakerReminder {

public:

    //--- Public members ---
    
    //Center coordinates.
    Point center;
    
    //Text.
    string text;
    
};


/**
 * @brief Info about an area.
 *
 * This structure is so that the sectors know how to communicate with
 * the edges, the edges with the vertexes, etc.
 */
class Area : public Content {

public:

    //--- Public members ---
    
    //Type of area.
    AREA_TYPE type = AREA_TYPE_SIMPLE;
    
    //Blockmap.
    Blockmap bmap;
    
    //List of vertexes.
    vector<Vertex*> vertexes;
    
    //List of edges.
    vector<Edge*> edges;
    
    //List of sectors.
    vector<Sector*> sectors;
    
    //List of mob generators.
    vector<MobGen*> mobGenerators;
    
    //List of path stops.
    vector<PathStop*> pathStops;
    
    //List of path links for use in the area editor.
    vector<EditorPathLink> editorPathLinks;
    
    //List of decals.
    vector<Decal*> decals;
    
    //List of tree shadows.
    vector<TreeShadow*> treeShadows;
    
    //List of regions.
    vector<AreaRegion*> regions;
    
    //Bitmap of the background.
    ALLEGRO_BITMAP* bgBmp = nullptr;
    
    //Internal name of the background bitmap.
    string bgBmpName;
    
    //Background texture transformation.
    Transform2d bgBmpTrans;
    
    //Tint color of the background texture.
    ALLEGRO_COLOR bgBmpTint = COLOR_WHITE;
    
    //How far away the background texture is. Used for parallax scrolling.
    float bgBmpDist = 2.0f;
    
    //Solid color for the void in the background.
    ALLEGRO_COLOR bgVoidColor = COLOR_BLACK;
    
    //Area subtitle, if any.
    string subtitle;
    
    //Thumbnail, if any.
    std::shared_ptr<ALLEGRO_BITMAP> thumbnail = nullptr;
    
    //Area difficulty, if applicable. [1 - 5], or 0 for undefined.
    unsigned char difficulty = AREA::DEF_DIFFICULTY;
    
    //String representing the starting amounts of each spray.
    string sprayAmounts;
    
    //Name of the song to play.
    string songName;
    
    //If not empty, override the boss battle theme with this.
    string bossSongOverrideName;
    
    //If not empty, override the boss defeat fanfare with this.
    string bossVictoryOverrideSongName;
    
    //Weather condition to use.
    Weather weatherCondition;
    
    //Name of the weather condition to use.
    string weatherName;
    
    //Area day time at the start of gameplay. This is in minutes.
    size_t dayTimeStart = AREA::DEF_DAY_TIME_START;
    
    //Area day time speed, in game-minutes per real-minutes.
    float dayTimeSpeed = AREA::DEF_DAY_TIME_SPEED;
    
    //Maximum number of Pikmin that can be out on the field at once.
    //INVALID = use game config's limit.
    size_t maxPikminInField = INVALID;
    
    //If true, Onions automatically eject whenever there is space in the field.
    bool onionsAutoEject = false;
    
    //If true, Onions eject fully-grown Pikmin instead of seeds.
    bool onionsEjectGrownPikmin = false;
    
    //Script FSM database.
    ScriptDef fsm;
    
    //Known geometry problems.
    GeometryProblems problems;
    
    //Mission data.
    MissionData mission;
    
    //Reminders for the area's maker.
    vector<AreaMakerReminder> reminders;
    
    //Path to the user data folder for this area. Cache for convenience.
    string userDataPath;
    
    
    //--- Public function declarations ---
    
    void checkStability();
    void cleanup(bool* outdeleted_sectors = nullptr);
    void clone(Area& other);
    void connectEdgeToSector(Edge* ePtr, Sector* sPtr, size_t side);
    void connectEdgeToVertex(Edge* ePtr, Vertex* vPtr, size_t endpoint);
    void connectSectorEdges(Sector* sPtr);
    void connectVertexEdges(Vertex* vPtr);
    size_t findDecalIdx(const Decal* dPtr) const;
    size_t findEdgeIdx(const Edge* ePtr) const;
    size_t findMobGenIdx(const MobGen* mPtr) const;
    size_t findEditorPathLinkIdx(const EditorPathLink* elPtr) const;
    size_t findPathStopIdx(const PathStop* sPtr) const;
    size_t findSectorIdx(const Sector* sPtr) const;
    size_t findVertexIdx(const Vertex* vPtr) const;
    size_t findTreeShadowIdx(const TreeShadow* sPtr) const;
    void fixEdgeIdxs(Edge* ePtr);
    void fixEdgePointers(Edge* ePtr);
    void fixPathStopIdxs(PathStop* sPtr);
    void fixPathStopPointers(PathStop* sPtr);
    void fixSectorIdxs(Sector* sPtr);
    void fixSectorPointers(Sector* sPtr);
    void fixVertexIdxs(Vertex* vPtr);
    void fixVertexPointers(Vertex* vPtr);
    void generateBlockmap();
    void generateEdgesBlockmap(const vector<Edge*>& edges);
    size_t getMaxPikminInField() const;
    size_t getNrPathLinks();
    void getTotalTreasureInfo(size_t* outAmount, size_t* outPoints) const;
    void getTotalEnemyInfo(size_t* outAmount, size_t* outPoints) const;
    void loadMainDataFromDataNode(
        DataNode* node, CONTENT_LOAD_LEVEL level
    );
    void loadMissionDataFromDataNode(DataNode* node);
    void loadGeometryFromDataNode(
        DataNode* node, CONTENT_LOAD_LEVEL level
    );
    void loadRemindersFromDataNode(DataNode* node);
    void loadThumbnail(const string& thumbnailPath);
    Edge* addNewEdge();
    Sector* addNewSector();
    Vertex* addNewVertex();
    void deleteVertex(size_t vIdx);
    void deleteVertex(const Vertex* vPtr);
    void deleteEdge(size_t eIdx);
    void deleteEdge(const Edge* ePtr);
    void deleteSector(size_t sIdx);
    void deleteSector(const Sector* sPtr);
    void saveGeometryToDataNode(DataNode* node);
    void saveMainDataToDataNode(DataNode* node);
    void saveMissionDataToDataNode(DataNode* node);
    void saveRemindersToDataNode(DataNode* node);
    void saveThumbnail(bool toBackup);
    void clear();
    void setupEditorPathLinks();
    
    
protected:

    //--- Protected function declarations ---
    
    void loadOldMissionSystem(DataNode* node);
    
};
