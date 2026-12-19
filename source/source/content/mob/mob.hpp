/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for the mob class and mob-related functions.
 */

#pragma once

#include <float.h>
#include <map>
#include <vector>

#include <allegro5/allegro.h>

#include "../../content/script/action_types.hpp"
#include "../../content/script/script.hpp"
#include "../../core/misc_structs.hpp"
#include "../../game_state/gameplay/in_world_hud.hpp"
#include "../../util/general_utils.hpp"
#include "../animation/animation.hpp"
#include "../area/sector.hpp"
#include "../other/particle.hpp"
#include "../other/status.hpp"
#include "mob_utils.hpp"


using std::map;
using std::size_t;
using std::string;
using std::vector;


class MobType;
class PikminType;

namespace MOB {
extern const float CARRIED_MOB_ACCELERATION;
extern const float CARRY_STUCK_CIRCLING_RADIUS;
extern const float CARRY_STUCK_SPEED_MULTIPLIER;
extern const float CARRY_SWAY_ROTATION_AMOUNT;
extern const float CARRY_SWAY_TIME_MULT;
extern const float CARRY_SWAY_X_TRANSLATION_AMOUNT;
extern const float CARRY_SWAY_Y_TRANSLATION_AMOUNT;
extern const float DAMAGE_SQUASH_AMOUNT;
extern const float DAMAGE_SQUASH_DURATION;
extern const float DELIVERY_SUCK_SHAKING_MULT;
extern const float DELIVERY_SUCK_SHAKING_TIME_MULT;
extern const float DELIVERY_SUCK_TIME;
extern const float DELIVERY_TOSS_MULT;
extern const float DELIVERY_TOSS_TIME;
extern const float DELIVERY_TOSS_WINDUP_MULT;
extern const float DELIVERY_TOSS_X_OFFSET;
extern const float FREE_MOVE_THRESHOLD;
extern const float GRAVITY_ADDER;
extern const float GROUP_SHUFFLE_DIST;
extern const float GROUP_SPOT_INTERVAL;
extern const float GROUP_SPOT_MAX_DEVIATION;
extern const float HEIGHT_EFFECT_FACTOR;
extern const float KNOCKBACK_H_POWER;
extern const float KNOCKBACK_V_POWER;
extern const float MOB_SPEED_ANIM_MAX_MULT;
extern const float MOB_SPEED_ANIM_MIN_MULT;
extern const float OPPONENT_HIT_REGISTER_TIMEOUT;
extern const float PEEK_UNDERNEATH_FADE_SPEED;
extern const float PIKMIN_NEST_CALL_INTERVAL;
extern const float PUSH_EXTRA_AMOUNT;
extern const float PUSH_SOFTLY_AMOUNT;
extern const float PUSH_THROTTLE_FACTOR;
extern const float PUSH_THROTTLE_TIMEOUT;
extern const float SHADOW_STRETCH_MULT;
extern const float SHADOW_Y_MULT;
extern const float SMACK_PARTICLE_DUR;
extern const float STATUS_SHAKING_TIME_MULT;
extern const float SWARM_MARGIN;
extern const float SWARM_VERTICAL_SCALE;
};



/**
 * @brief A mob, short for "mobile object" or "map object",
 * or whatever tickles your fancy, is any instance of
 * an object in the game world. It can move, follow a point,
 * has health, and can be a variety of different sub-types,
 * like leader, Pikmin, enemy, Onion, etc.
 */
class Mob {

public:

    //--- Public members ---
    
    //-Basic information-
    
    //What type of (generic) mob it is. (e.g. Olimar, Red Bulborb, etc.)
    MobType* type = nullptr;
    
    //Schedule this mob to be deleted from memory at the end of the frame.
    bool toDelete = false;
    
    //-Position-
    
    //Center coordinates.
    Point center;
    
    //Z coordinate of its bottom. The higher the value, the higher in the sky.
    float bottomZ = 0.0f;
    
    //Current facing angle. 0 = right, PI / 2 = up, etc.
    Angle angle = 0.0f;
    
    //The highest ground below the entire mob.
    Sector* groundSector = nullptr;
    
    //Sector that the mob's center is on.
    Sector* centerSector = nullptr;
    
    //Mob this mob is standing on top of, if any.
    Mob* standingOnMob = nullptr;
    
    //-Basic movement-
    
    //X/Y speed at which external movement is applied (i.e. not walking).
    Point speed;
    
    //Same as speed, but for the Z coordinate.
    float speedZ = 0.0f;
    
    //Due to framerate imperfections, thrown Pikmin/leaders can reach higher
    //than intended. z_cap forces a cap. FLT_MAX = no cap.
    float zCap = FLT_MAX;
    
    //Multiply the mob's gravity by this.
    float gravityMult = 1.0f;
    
    //How much it's being pushed by another mob.
    float pushAmount = 0.0f;
    
    //Angle that another mob is pushing it to.
    Angle pushAngle = 0.0f;
    
    //How much the mob moved this frame, if it's walkable.
    Point walkableMoved;
    
    //Highest value of the Z coordinate since the last time it was grounded.
    //FLT_MAX = not midair.
    float highestMidairZ = FLT_MAX;
    
    //-Complex states-
    
    //Information about what it is chasing after.
    ChaseInfo chaseInfo;
    
    //Information about the path it is following, if any.
    Path* pathInfo = nullptr;
    
    //Information about the mob/point it's circling, if any.
    CirclingInfo* circlingInfo = nullptr;
    
    //Riding a track. If nullptr, the mob is not riding on any track.
    TrackRideInfo* trackInfo = nullptr;
    
    //Info on how this mob should be carried. Uncarriable if nullptr.
    CarryInfo* carryInfo = nullptr;
    
    //Onion delivery info. If nullptr, the mob is not being delivered.
    DeliveryInfo* deliveryInfo = nullptr;
    
    //-Physical space-
    
    //Current radius.
    float radius = 0.0f;
    
    //Current height.
    float height = 0.0f;
    
    //Current rectangular dimensions.
    Point rectangularDim;
    
    //-Brain and behavior-
    
    //Script virtual machine.
    ScriptVM scriptVM;
    
    //Angle the mob wants to be facing.
    Angle intendedTurnAngle;
    
    //Variable that holds the position the mob wants to be facing.
    Point* intendedTurnPos = nullptr;
    
    //Starting coordinates; what the mob calls "home".
    Point home;
    
    //Index of the reach to use for "X in reach" events. INVALID for none.
    size_t farReach = INVALID;
    
    //Index or the reach to use for "focused mob out of reach" events.
    //INVALID for none.
    size_t nearReach = INVALID;
    
    //How long it's been alive for.
    float timeAlive = 0.0f;
    
    //Numeric ID. 0 cannot be assigned.
    size_t id = 1;
    
    //-General state-
    
    //Current health.
    float health = 0.0f;
    
    //Maximum health.
    float maxHealth = 0.0f;
    
    //Health regeneration lockout period.
    float healthRegenLockout = 0.0f;
    
    //During this period, the mob cannot be attacked.
    Timer invulnPeriod;
    
    //Mobs that it just hit. Used to stop hitboxes from hitting every frame.
    vector<std::pair<float, Mob*> > hitOpponents;
    
    //How much damage did it take since the last time the itch event triggered?
    float itchDamage = 0.0f;
    
    //How much time has passed the last time the itch event triggered?
    float itchTime = 0.0f;
    
    //Status effect states.
    StatusManager statuses;
    
    //Hazard of the sector the mob is currently on.
    Hazard* onHazard = nullptr;
    
    //If this mob is a sub-mob, this points to the parent mob.
    Parent* parent = nullptr;
    
    //Miscellaneous flags. Use MOB_FLAG.
    Bitmask16 flags = 0;
    
    //-Interactions with other mobs-
    
    //Mobs it is linked to.
    vector<Mob*> links;
    
    //If it's being held by another mob, the information is kept here.
    HoldInfo holder;
    
    //List of mobs it is holding.
    vector<Mob*> holding;
    
    //If it's stored inside another mob, this indicates which mob it is.
    Mob* storedInside = nullptr;
    
    //List of body parts that will chomp Pikmin.
    vector<int> chompBodyParts;
    
    //List of mobs currently in its mouth, i.e., chomped.
    vector<Mob*> chompingMobs;
    
    //Max number of mobs it can chomp in the current attack.
    size_t chompMax = 0;
    
    //Mob's team (who it can damage).
    MOB_TEAM team = MOB_TEAM_NONE;
    
    //-Group-
    
    //The current mob is following this mob's group.
    Mob* followingGroup = nullptr;
    
    //Index of this mob's spot in the leader's group spots.
    size_t groupSpotIdx = INVALID;
    
    //The current subgroup type.
    SubgroupType* subgroupTypePtr = nullptr;
    
    //Info on the group this mob is a leader of, if any.
    Group* group = nullptr;
    
    //-Animation-
    
    //Current animation instance.
    AnimationInstance anim;
    
    //Force the usage of this specific sprite.
    Sprite* forcedSprite = nullptr;
    
    //If not 0, speed up or slow down the current animation based on the
    //mob's speed, using this value as a baseline (1.0x speed).
    float mobSpeedAnimBaseline = 0.0f;
    
    //-Aesthetic-
    
    //If not LARGE_FLOAT, compare the Z with this to shrink/grow the sprite.
    float heightEffectPivot = LARGE_FLOAT;
    
    //Time left in the current damage squash and stretch animation.
    float damageSquashTime = 0.0f;
    
    //Particle generators attached to it.
    vector<ParticleGenerator> particleGenerators;
    
    //Data about its in-world health wheel, if any.
    InWorldHealthWheel* healthWheel = nullptr;
    
    //Data about its in-world fraction numbers, if any.
    InWorldFraction* fraction = nullptr;
    
    //Current alpha, for peeking underneath [0 - 1].
    float peekUnderneathAlpha = 1.0f;
    
    //Color of light to cast in darkened sectors. COLOR_BLACK to disable.
    ALLEGRO_COLOR lightColor = COLOR_BLACK;
    
    //Radius of the light cast in darkened sectors. < 0 to use the mob's radius.
    float lightRadius = -1.0f;
    
    //-Caches-
    
    //Cached value of the angle's cosine. Cache for performance.
    float angleCos = 0.0f;
    
    //Cached value of the angle's sine. Cache for performance.
    float angleSin = 0.0f;
    
    //How far its radius or hitboxes reach from the center.
    //Cache for performance.
    float physicalSpan = 0.0f;
    
    //How far it can interact with another mob, from the center.
    //This includes the physical span and the span of the reaches.
    //Cache for performance.
    float interactionSpan;
    
    //It's invisible due to a status effect. Cache for performance.
    bool hasInvisibilityStatus = false;
    
    //Whether it's active this frame. Cache for performance.
    bool isActive = false;
    
    
    //--- Public function declarations ---
    
    Mob(const Point& pos, MobType* type, Angle angle);
    virtual ~Mob();
    
    void tick(float deltaT);
    void drawLimb();
    virtual void drawMob();
    
    void setAnimation(
        size_t idx,
        const START_ANIM_OPTION options = START_ANIM_OPTION_NORMAL,
        bool preNamed = true,
        float mobSpeedBaseline = 0.0f
    );
    void setAnimation(
        const string& name,
        const START_ANIM_OPTION options = START_ANIM_OPTION_NORMAL,
        float mobSpeedBaseline = 0.0f
    );
    void setHealth(bool add, bool ratio, float amount);
    void setTeam(MOB_TEAM team);
    void setRadius(float radius);
    void setRectangularDim(const Point& rectangularDim);
    void setCanBlockPaths(bool blocks);
    
    void becomeCarriable(const CARRY_DESTINATION destination);
    void becomeUncarriable();
    
    void applyAttackDamage(
        Mob* attacker, Hitbox* attackH, Hitbox* victimH, float damage
    );
    bool addToGroup(Mob* newMember);
    void applyKnockback(float knockback, Angle knockbackAngle);
    bool calculateAttackBasics(
        Mob* victim, Hitbox* attackH, const Hitbox* victimH,
        float* outOffenseMultiplier, float* outDefenseMultiplier
    );
    bool calculateCarryingDestination(
        PikminType** targetType, Mob** targetMob, Point* targetPoint
    );
    Onion* calculateCarryingOnion(PikminType** outTargetType);
    Ship* calculateCarryingShip();
    Mob* calculateCarryingMob(const vector<Mob*>& potentialMobs);
    bool calculateAttackDamage(
        Mob* victim, Hitbox* attackH, const Hitbox* victimH,
        float offenseMultiplier, float defenseMultiplier,
        float* outDamage
    ) const;
    void calculateAttackKnockback(
        const Mob* victim, const Hitbox* attackH, Hitbox* victimH,
        float offenseMultiplier, float defenseMultiplier,
        bool* outKbExists, float* outKbStrength, Angle* outKbAngle
    ) const;
    void causeSpikeDamage(Mob* victim, bool isIngestion);
    void chomp(Mob* m, const Hitbox* hitboxInfo);
    Mob* getMobHeldInHand() const;
    void getSpriteData(
        Sprite** outCurSpritePtr, Sprite** outNextSpritePtr,
        float* outInterpolationFactor
    ) const;
    void getHitboxHoldPoint(
        const Mob* mobToHold, const Hitbox* hPtr,
        float* offsetDist, Angle* offsetAngle, float* verticalDist
    ) const;
    size_t getLatchedPikminAmount() const;
    float getLatchedPikminWeight() const;
    size_t getPlayerTeamIdx() const;
    void doAttackEffects(
        const Mob* attacker, const Hitbox* attackH, const Hitbox* victimH,
        float damage, float knockback
    );
    bool isGenerallyAvailable() const;
    bool isGenerallyVisible() const;
    bool isMobOrParentStoredInside() const;
    bool isPointOn(const Point& p) const;
    bool isViableLeader(Mob* whom) const;
    void leaveGroup();
    void hold(
        Mob* m, HOLD_TYPE type, size_t hitboxIdx,
        float offsetDist, Angle offsetAngle,
        float verticalDist,
        bool forceAboveHolder, const HOLD_ROTATION_METHOD rotationMethod
    );
    void release(Mob* m);
    bool canHurt(Mob* m) const;
    bool canHunt(Mob* m) const;
    MobType::Vulnerability getHazardVulnerability(Hazard* hPtr) const;
    bool isResistantToHazards(const vector<Hazard*>& hazards) const;
    size_t playSound(size_t soundDataIdx);
    void swallowChompedPikmin(size_t amount);
    void swallowChompedPikmin(Mob* mPtr);
    float getDrawingHeight() const;
    void startHeightEffect();
    void stopHeightEffect();
    void storeMobInside(Mob* m);
    void releaseChompedPikmin();
    void releaseStoredMobs();
    void stopBeingStored();
    Mob* spawn(const MobType::SpawnInfo* info, MobType* typePtr = nullptr);
    void startDying();
    void finishDying();
    void respawn();
    Distance getDistanceBetween(
        const Mob* m2Ptr, const Distance* regularDistanceCache = nullptr
    ) const;
    Hitbox* getHitbox(size_t idx) const;
    Hitbox* getClosestHitbox(
        const Point& p, size_t hType = INVALID, Distance* d = nullptr
    ) const;
    bool hasClearLine(const Mob* targetMob) const;
    
    void chase(
        Point* origCoords, float* origZ,
        const Point& offset = Point(), float offsetZ = 0.0f,
        Bitmask8 flags = 0,
        float targetDistance = PATHS::DEF_CHASE_TARGET_DISTANCE,
        float speed = LARGE_FLOAT, float acceleration = LARGE_FLOAT
    );
    void chase(
        const Point& coords, float coordsZ,
        Bitmask8 flags = 0,
        float targetDistance = PATHS::DEF_CHASE_TARGET_DISTANCE,
        float speed = LARGE_FLOAT, float acceleration = LARGE_FLOAT
    );
    void stopChasing();
    void stopTurning();
    bool followPath(
        const PathFollowSettings& settings,
        float speed, float acceleration
    );
    void stopFollowingPath();
    void circleAround(
        Mob* m, const Point& p, float radius, bool clockwise,
        float speed, bool canFreeMove
    );
    void stopCircling();
    void face(
        Angle newAngle, Point* newPos, bool instantly = false
    );
    Point getChaseTarget(float* outZ = nullptr) const;
    virtual float getBaseSpeed() const;
    float getSpeedMultiplier() const;
    
    void arachnorbHeadTurnLogic();
    void arachnorbPlanLogic(SCRIPT_ACTION_ARACHNORB_PLAN_LOGIC_TYPE goal);
    void arachnorbFootMoveLogic();
    
    void handleStatusSource(
        StatusType* type, bool givenByParent, bool fromHazard,
        Mob* fromMob = nullptr, float overrideBuildup = FLT_MAX,
        bool forceReapplyResetTime = false
    );
    void applyStatusParticles(const Status* sPtr, ParticleGenerator* pg);
    ALLEGRO_BITMAP* getStatusBitmap(float* bmpScale) const;
    virtual bool canReceiveStatus(StatusType* s) const;
    void deleteParticleGenerator(const MOB_PARTICLE_GENERATOR_ID id);
    virtual void getGroupSpotInfo(
        Point* outSpot, float* outDist
    ) const;
    virtual FRACTION_NR_VISIBILITY getFractionNumbersInfo(
        float* outValueNr, float* outReqNr, ALLEGRO_COLOR* outColor
    ) const;
    virtual int getMissionPoints(bool* applicableInThisMission) const;
    virtual void handleStatusActivation(StatusType* staType);
    virtual void handleStatusDeactivation(StatusType* staType);
    virtual bool isOffCamera(const Viewport& viewport) const;
    virtual void readScriptVars(const ScriptVarManager& varsMgr);
    virtual void startDyingClassSpecifics();
    virtual void finishDyingClassSpecifics();
    bool tickTrackRide();
    void stopTrackRide();
    void updateInteractionSpan();
    
    //Drawing tools.
    void getSpriteBitmapEffects(
        Sprite* sPtr, Sprite* nextSPtr, float interpolationFactor,
        BitmapEffect* info, Bitmask16 effects
    ) const;
    
protected:

    //--- Protected members ---
    
    //Is it currently capable of blocking paths?
    bool canBlockPaths = false;
    
    
    //--- Protected function declarations ---
    
    void applyActivatedStatusEffects(Status* newStatus, Mob* fromMob);
    void deleteDeactivatedStatusEffects();
    bool handleStatusSourceParentLogic(
        StatusType* s, bool givenByParent, bool fromHazard,
        Mob* fromMob = nullptr
    );
    void chaseNextPathStop(float speed, float acceleration = LARGE_FLOAT);
    PikminType* decideCarryPikminType(
        const unordered_set<PikminType*>& availableTypes
    ) const;
    Mob* getMobToWalkOn() const;
    HORIZ_MOVE_RESULT getMovementEdgeIntersections(
        const Point& newPos, vector<Edge*>* intersectingEdges
    ) const;
    HORIZ_MOVE_RESULT getPhysicsHorizontalMovement(
        float deltaT, float moveSpeedMult, Point* moveSpeed
    );
    float getCollisionReach() const;
    float getSpriteVisibilityReach() const;
    HORIZ_MOVE_RESULT getWallSlideAngle(
        const Edge* ePtr, unsigned char wallSector, Angle moveAngle,
        Angle* slideAngle
    ) const;
    void moveToPathEnd(float speed, float acceleration);
    void tickAnimation(float deltaT);
    void tickBrain(float deltaT);
    void tickHorizontalMovementPhysics(
        float deltaT, const Point& attemptedMoveSpeed,
        bool* touchedWall
    );
    void tickMiscLogic(float deltaT);
    void tickPhysics(float deltaT);
    void tickRotationPhysics(
        float deltaT, float moveSpeedMult
    );
    void tickScript(float deltaT);
    void tickVerticalMovementPhysics(
        float deltaT, float preMoveGroundZ,
        bool wasTeleport = false
    );
    void tickWalkableRidingPhysics(float deltaT);
    virtual void tickClassSpecifics(float deltaT);
    
};


/**
 * @brief See MobTypeWithAnimGroups.
 */
class MobWithAnimGroups {

public:

    //--- Public members ---
    
    //Index of its current base animation.
    size_t curBaseAnimIdx = INVALID;
    
    
    //--- Public function declarations ---
    
    size_t getAnimationIdxFromBaseAndGroup(
        size_t baseAnimIdx, size_t groupIdx,
        size_t baseAnimTotal
    ) const;
    
};
