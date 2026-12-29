/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for the mob utility classes and functions.
 */

#pragma once

#include <unordered_set>
#include <vector>

#include <allegro5/allegro.h>

#include "../../core/misc_structs.hpp"
#include "../../core/pathing.hpp"
#include "../../util/general_utils.hpp"
#include "../../util/geometry_utils.hpp"
#include "../animation/animation.hpp"
#include "../area/sector.hpp"
#include "../mob_type/bouncer_type.hpp"
#include "../mob_type/bridge_type.hpp"
#include "../mob_type/converter_type.hpp"
#include "../mob_type/decoration_type.hpp"
#include "../mob_type/drop_type.hpp"
#include "../mob_type/enemy_type.hpp"
#include "../mob_type/group_task_type.hpp"
#include "../mob_type/interactable_type.hpp"
#include "../mob_type/leader_type.hpp"
#include "../mob_type/pellet_type.hpp"
#include "../mob_type/pikmin_type.hpp"
#include "../mob_type/pile_type.hpp"
#include "../mob_type/resource_type.hpp"
#include "../mob_type/scale_type.hpp"
#include "../mob_type/tool_type.hpp"
#include "../mob_type/track_type.hpp"
#include "../mob_type/treasure_type.hpp"
#include "mob_enums.hpp"


using std::size_t;
using std::vector;


class Mob;
class MobGen;

/**
 * @brief Info on a carrying spot around a mob's perimeter.
 */
class CarrierSpot {

public:

    //--- Public members ---
    
    //State.
    CARRY_SPOT_STATE state = CARRY_SPOT_STATE_FREE;
    
    //Relative coordinates of each spot. Cache for performance.
    Point pos;
    
    //Pikmin that is in this spot.
    Mob* pikPtr = nullptr;
    
    
    //--- Public function declarations ---
    
    explicit CarrierSpot(const Point& pos);
    
};


/**
 * @brief Info on how the mob should be carried.
 */
class CarryInfo {

public:

    //--- Public members ---
    
    //Mob that this info belongs to.
    Mob* m = nullptr;
    
    //Generic type of delivery destination.
    CARRY_DESTINATION destination = CARRY_DESTINATION_SHIP;
    
    //Information about each carrier spot.
    vector<CarrierSpot> spotInfo;
    
    //Current carrying strength. Cache for performance.
    float curCarryingStrength = 0.0f;
    
    //Number of carriers, including reserves. Cache for performance.
    size_t curNCarriers = 0;
    
    //Is the object moving at the moment?
    bool isMoving = false;
    
    //When the object begins moving, the idea is to carry it to this mob.
    Mob* intendedMob = nullptr;
    
    //When the object begins moving, the idea is to carry it to this point.
    Point intendedPoint;
    
    //When delivering to an Onion, this is the Pikmin type that will benefit.
    PikminType* intendedPikType = nullptr;
    
    //True if a destination does exist, false otherwise.
    bool destinationExists = false;
    
    //Does a new target need to be calculated?
    bool mustRecalculate = false;
    
    //ID of the mob to return to once it finishes carrying. 0 for none.
    size_t returnPointMobId = 0;
    
    //Distance from the return point to stop at.
    float returnDist = 0.0f;
    
    
    //--- Public function declarations ---
    
    CarryInfo(Mob* m, const CARRY_DESTINATION destination);
    bool isEmpty() const;
    bool isFull() const;
    vector<Hazard*> getCarrierInvulnerabilities() const;
    bool canFly() const;
    size_t getPlayerTeamIdx() const;
    float getSpeed() const;
    void rotatePoints(Angle angle);
    
};


/**
 * @brief Info on what point the mob is chasing after.
 */
class ChaseInfo {

public:

    //--- Public members ---
    
    //Current chasing state.
    CHASE_STATE state = CHASE_STATE_STOPPED;
    
    //Flags that control how to chase. Use CHASE_FLAG.
    Bitmask8 flags = 0;
    
    //Chase after these coordinates, relative to the "origin" coordinates.
    Point offset;
    
    //Same as above, but for the Z coordinate.
    float offsetZ = 0.0f;
    
    //Pointer to the origin of the coordinates, or nullptr for the world origin.
    Point* origCoords = nullptr;
    
    //Same as above, but for the Z coordinate.
    float* origZ = nullptr;
    
    //Distance from the target in which the mob is considered as being there.
    float targetDist = 0.0f;
    
    //Acceleration to apply, in units per second per second.
    float acceleration = 0.0f;
    
    //Current speed to move towards the target at.
    float curSpeed = 0.0f;
    
    //Maximum speed.
    float maxSpeed = -1.0f;
    
    //Multiply the vertical speed by this much, if it can fly.
    float verticalSpeedMult = 1.0f;
    
};


/**
 * @brief Info about what mob or point that this mob is circling around,
 * if any.
 */
class CirclingInfo {

public:

    //--- Public members ---
    
    //Mob that this info belongs to.
    Mob* m = nullptr;
    
    //Mob that it is circling.
    Mob* circlingMob = nullptr;
    
    //Point that it is circling, if it's not circling a mob.
    Point circlingPoint;
    
    //Radius at which to circle around.
    float radius = 0.0f;
    
    //Is it circling clockwise?
    bool clockwise = true;
    
    //Speed at which to move.
    float speed = 0.0f;
    
    //Can the mob move freely, or only forward?
    bool canFreeMove = false;
    
    //Angle of the circle to go to.
    Angle curAngle = 0.0f;
    
    
    //--- Public function declarations ---
    
    explicit CirclingInfo(Mob* m);
    
};


/**
 * @brief Info on a mob that's being delivered to an Onion, ship, etc.
 */
class DeliveryInfo {

public:

    //--- Public members ---
    
    //Animation type.
    DELIVERY_ANIM animType = DELIVERY_ANIM_SUCK;
    
    //Ratio of time left in the animation.
    float animTimeRatioLeft = 1.0f;
    
    //Color to colorize the mob with.
    ALLEGRO_COLOR color;
    
    //Intended delivery Pikmin type, in the case of Onions.
    PikminType* intendedPikType = nullptr;
    
    //Index of the player team in charge, or INVALID if none.
    size_t playerTeamIdx = INVALID;
    
    //Coordinates of the final delivery point.
    Point finalPoint;
    
    //--- Public function declarations ---
    
    DeliveryInfo();
    
};


/**
 * @brief Info on a mob's group.
 *
 * This includes a list of its members,
 * and the location and info of the spots in the
 * circle, when the members are following the mob.
 */
class Group {

public:

    //--- Public misc. declarations ---
    
    //Ways for Pikmin to follow the leader.
    enum MODE {
    
        //Follow the leader's back.
        MODE_FOLLOW_BACK,
        
        //Casually shuffle with the leader, if needed.
        MODE_SHUFFLE,
        
        //Swarming.
        MODE_SWARM,
        
    };
    
    /**
     * @brief A spot in the group.
     */
    struct GroupSpot {

    public:
    
        //--- Public members ---
        
        //Position relative to the anchor.
        Point pos;
        
        //Mob in this spot.
        Mob* mobPtr = nullptr;
        
        
        //--- Public function declarations ---
        
        explicit GroupSpot(const Point& p = Point(), Mob* m = nullptr) :
            pos(p), mobPtr(m) {}
            
    };
    
    
    //--- Public members ---
    
    //All group members.
    vector<Mob*> members;
    
    //Information about each spot.
    vector<GroupSpot> spots;
    
    //Radius of the group.
    float radius = 0.0f;
    
    //Absolute position of element 0 of the group (frontmost member).
    Point anchor;
    
    //Angle from the leader to the anchor.
    Angle anchorAngle = TAU / 2.0f;
    
    //Transformation to apply to the group, like from swarming.
    ALLEGRO_TRANSFORM transform;
    
    //Currently selected standby type.
    SubgroupType* curStandbyType = nullptr;
    
    //Mode of operation.
    MODE mode = MODE_SHUFFLE;
    
    
    //--- Public function declarations ---
    
    explicit Group(Mob* leaderPtr);
    void initSpots(Mob* affectedMobPtr = nullptr);
    void sort(SubgroupType* leadingType);
    void changeStandbyTypeIfNeeded();
    size_t getAmountByType(const MobType* type) const;
    size_t getAmountByType(const string& typeIName) const;
    Point getAverageMemberPos() const;
    vector<Hazard*> getGroupInvulnerabilities(
        Mob* includeLeader = nullptr
    ) const;
    bool getNextStandbyType(
        bool moveBackwards, SubgroupType** newType
    );
    Point getSpotOffset(size_t spotIdx) const;
    void reassignSpots();
    bool changeStandbyType(bool moveBackwards);
};


/**
 * @brief Info about how two hitboxes interacted.
 */
class HitboxInteraction {

public:

    //--- Public members ---
    
    //Mob that touched our mob.
    Mob* mob2 = nullptr;
    
    //Hitbox of our mob that got touched.
    Hitbox* h1 = nullptr;
    
    //Hitbox of the other mob.
    Hitbox* h2 = nullptr;
    
    
    //--- Public function declarations ---
    
    explicit HitboxInteraction(
        Mob* mob2 = nullptr,
        Hitbox* h1 = nullptr, Hitbox* h2 = nullptr
    );
    
};


/**
 * @brief Info about how this mob is currently being held by
 * another, if it is.
 */
class HoldInfo {

public:

    //--- Public members ---
    
    //Points to the mob holding the current one, if any.
    Mob* m = nullptr;
    
    //Type of hold.
    HOLD_TYPE type = HOLD_TYPE_PURPOSE_GENERAL;
    
    //Index of the hitbox the mob is attached to.
    //If INVALID, it's attached to the mob center.
    size_t hitboxIdx = INVALID;
    
    //Ratio of distance from the hitbox/body center. 1 is the full radius.
    float offsetDist = 0.0f;
    
    //Angle the mob makes with the center of the hitbox/body.
    Angle offsetAngle = 0.0f;
    
    //Ratio of distance from the hitbox/body's bottom. 1 is the very top.
    float verticalDist = 0.0f;
    
    //If true, force the mob to be drawn above the holder?
    bool forceAboveHolder = false;
    
    //How should the held object rotate?
    HOLD_ROTATION_METHOD rotationMethod = HOLD_ROTATION_METHOD_NEVER;
    
    
    //--- Public function declarations ---
    
    void clear();
    Point getFinalPos(float* outZ) const;
    
};


class Bouncer;
class Bridge;
class Converter;
class Decoration;
class Drop;
class Enemy;
class GroupTask;
class Interactable;
class Leader;
class Onion;
class Pellet;
class Pikmin;
class Pile;
class Resource;
class Scale;
class Ship;
class Tool;
class Track;
class Treasure;

class OnionType;
class ShipType;

/**
 * @brief Lists of all mobs in the area.
 */
class MobLists {

public:

    //--- Public members ---
    
    //All mobs in the area.
    vector<Mob*> all;
    
    //Bouncers.
    vector<Bouncer*> bouncers;
    
    //Bridges.
    vector<Bridge*> bridges;
    
    //Converters.
    vector<Converter*> converters;
    
    //Decorations.
    vector<Decoration*> decorations;
    
    //Drops.
    vector<Drop*> drops;
    
    //Enemies.
    vector<Enemy*> enemies;
    
    //Group tasks.
    vector<GroupTask*> groupTasks;
    
    //Interactables.
    vector<Interactable*> interactables;
    
    //Leaders.
    vector<Leader*> leaders;
    
    //Onions.
    vector<Onion*> onions;
    
    //Pellets.
    vector<Pellet*> pellets;
    
    //Pikmin.
    vector<Pikmin*> pikmin;
    
    //Piles.
    vector<Pile*> piles;
    
    //Resources.
    vector<Resource*> resources;
    
    //Mobs that can be walked on top of. Cache for performance.
    vector<Mob*> walkables;
    
    //Scales.
    vector<Scale*> scales;
    
    //Ships.
    vector<Ship*> ships;
    
    //Tools.
    vector<Tool*> tools;
    
    //Tracks.
    vector<Track*> tracks;
    
    //Treasures.
    vector<Treasure*> treasures;
    
};


/**
 * @brief Lists of all mob types.
 */
class MobTypeLists {

public:

    //--- Public members ---
    
    //Bouncer types.
    map<string, BouncerType*> bouncer;
    
    //Bridge types.
    map<string, BridgeType*> bridge;
    
    //Converter types.
    map<string, ConverterType*> converter;
    
    //Custom mob types.
    map<string, MobType*> custom;
    
    //Decoration types.
    map<string, DecorationType*> decoration;
    
    //Drop types.
    map<string, DropType*> drop;
    
    //Enemy types.
    map<string, EnemyType*> enemy;
    
    //Group task types.
    map<string, GroupTaskType*> groupTask;
    
    //Interactable types.
    map<string, InteractableType*> interactable;
    
    //Leader types.
    map<string, LeaderType*> leader;
    
    //Onion types.
    map<string, OnionType*> onion;
    
    //Pellet types.
    map<string, PelletType*> pellet;
    
    //Pikmin types.
    map<string, PikminType*> pikmin;
    
    //Pile types.
    map<string, PileType*> pile;
    
    //Resource types.
    map<string, ResourceType*> resource;
    
    //Scale types.
    map<string, ScaleType*> scale;
    
    //Ship types.
    map<string, ShipType*> ship;
    
    //Tool types.
    map<string, ToolType*> tool;
    
    //Track types.
    map<string, TrackType*> track;
    
    //Treasure types.
    map<string, TreasureType*> treasure;
    
};


/**
 * @brief Info about this mob's parent, if any.
 */
class Parent {

public:

    //--- Public members ---
    
    //Mob serving as the parent.
    Mob* m = nullptr;
    
    //Should the child handle damage?
    bool handleDamage = false;
    
    //Should the child relay damage to the parent?
    bool relayDamage = false;
    
    //Should the child handle status effects?
    bool handleStatuses = false;
    
    //Should the child relay status effects to the parent?
    bool relayStatuses = false;
    
    //Should the child handle FSM events?
    bool handleEvents = false;
    
    //Should the child relay FSM events to the parent?
    bool relayEvents = false;
    
    //Animation used for the limb connecting child and parent.
    AnimationInstance limbAnim;
    
    //Thickness of the limb.
    float limbThickness = 32.0f;
    
    //Body part of the parent to link the limb to.
    size_t limbParentBodyPart = INVALID;
    
    //Offset from the parent body part to link the limb at.
    float limbParentOffset = 0.0f;
    
    //Body part of the child to link the limb to.
    size_t limbChildBodyPart = INVALID;
    
    //Offset from the child body part to link the limb at.
    float limbChildOffset = 0.0f;
    
    //Method by which the limb should be drawn.
    LIMB_DRAW_METHOD limbDrawMethod = LIMB_DRAW_METHOD_ABOVE_CHILD;
    
    
    //--- Public function declarations ---
    
    explicit Parent(Mob* m);
    
};


/**
 * @brief Info on how to travel through the path graph that
 * the mob currently intends to travel.
 */
class Path {

public:

    //--- Public members ---
    
    //Mob that this info belongs to.
    Mob* m = nullptr;
    
    //Path to take the mob to while being carried.
    vector<PathStop*> path;
    
    //Index of the current stop in the projected carrying path.
    size_t curPathStopIdx = 0;
    
    //Result of the path calculation.
    PATH_RESULT result = PATH_RESULT_NOT_CALCULATED;
    
    //Is the way forward currently blocked? If so, why?
    PATH_BLOCK_REASON blockReason = PATH_BLOCK_REASON_NONE;
    
    //Settings about how the path should be followed.
    PathFollowSettings settings;
    
    //Total distance traveled through this path.
    float totalDistance = FLT_MAX;
    
    
    //--- Public function declarations ---
    
    Path(
        Mob* m,
        const PathFollowSettings& settings
    );
    bool checkBlockage(PATH_BLOCK_REASON* outReason = nullptr);
    bool isDirect() const;
};


/**
 * @brief Info that a mob type may have about how to nest Pikmin inside,
 * like an Onion or a ship.
 */
class PikminNestType {

public:

    //--- Public members ---
    
    //Pikmin types it can manage.
    vector<PikminType*> pikTypes;
    
    //Body parts that represent legs -- pairs of hole + foot.
    vector<string> legBodyParts;
    
    //Speed at which Pikmin enter the nest.
    float pikminEnterSpeed = 0.7f;
    
    //Speed at which Pikmin exit the nest.
    float pikminExitSpeed = 2.0f;
    
    //Are exiting Pikmin spat out, or do they slide down a leg?
    bool pikminExitSpat = false;
    
    //Whether it has a menu that can be interacted with by leaders.
    bool hasMenu = true;
    
    //Icon.
    ALLEGRO_BITMAP* bmpIcon = nullptr;
    
    //Sound data index for the Pikmin entry sound. Cache for performance.
    size_t soundPikminEntryIdx = INVALID;
    
    //Sound data index for the Pikmin exit sound. Cache for performance.
    size_t soundPikminExitIdx = INVALID;
    
    //Color data for menu background rendering. Cache for performance.
    ALLEGRO_BITMAP* menuColormap = nullptr;
    
    
    //--- Public function declarations ---
    
    ~PikminNestType();
    
    void loadProperties(DataNode* file, MobType* mobType);
    void createColormap();
};


/**
 * @brief Info that a mob may have about how to nest Pikmin inside,
 * like an Onion or a ship.
 */
class PikminNest {

public:

    //--- Public members ---
    
    //Pointer to the nest mob responsible.
    Mob* mPtr = nullptr;
    
    //Pointer to the type of nest.
    PikminNestType* nestType = nullptr;
    
    //How many Pikmin are inside, per type, per maturity.
    vector<vector<size_t> > pikminInside;
    
    //How many Pikmin are queued up to be called out, of each type.
    vector<size_t> callQueue;
    
    //Which leader is calling the Pikmin over?
    Leader* callingLeader = nullptr;
    
    //Time left until it can eject the next Pikmin in the call queue.
    float nextCallTime = 0.0f;
    
    //Pointer to the number of spits so far.
    unsigned int* nSpitsPtr = nullptr;
    
    
    //--- Public function declarations ---
    
    PikminNest(Mob* mPtr, PikminNestType* type);
    bool callPikmin(Mob* mPtr, size_t typeIdx);
    size_t getAmountByType(const PikminType* type);
    bool hasPikminInside(size_t typeIdx);
    void readScriptVars(const ScriptVarManager& varsMgr);
    void requestPikmin(
        size_t typeIdx, size_t amount, Leader* lPtr
    );
    void storePikmin(Pikmin* pPtr);
    void tick(float deltaT);
    
};


/**
 * @brief Info about the track mob that a mob is currently
 * riding. Includes things like current progress.
 */
class TrackRideInfo {

public:

    //--- Public members ---
    
    //Pointer to the track mob.
    Mob* m = nullptr;
    
    //List of checkpoints (body part indexes) to cross.
    vector<size_t> checkpoints;
    
    //Current checkpoint of the track. This is the last checkpoint crossed.
    size_t curCpIdx = 0;
    
    //Progress within the current checkpoint. 0 means at the checkpoint.
    //1 means it's at the next checkpoint.
    float curCpProgress = 0.0f;
    
    //Speed to ride at, in ratio per second.
    float rideSpeed = 0.0f;
    
    
    //--- Public function declarations ---
    
    TrackRideInfo(
        Mob* m, const vector<size_t>& checkpoints, float speed
    );
    
};


float calculateMobPhysicalSpan(
    float radius, float animHitboxSpan,
    const Point& rectangularDim
);
Mob* createMob(
    MobCategory* category, const Point& pos, MobType* type,
    Angle angle, const string& varsStr,
    std::function<void(Mob*)> codeAfterCreation = nullptr,
    size_t firstStateOverride = INVALID, const float z = LARGE_FLOAT
);
Mob* createMob(MobGen* gen);
void deleteMob(Mob* m, bool completeDestruction = false);
string getErrorMessageMobInfo(Mob* m);
vector<Hazard*> getMobTypeListInvulnerabilities(
    const unordered_set<MobType*>& types
);
MobType::SpawnInfo* getSpawnInfoFromChildInfo(
    MobType* type, const MobType::Child* childInfo
);
bool isMobInReach(
    MobType::Reach* reachTPtr, const Distance& distBetween, Angle angleDiff
);
