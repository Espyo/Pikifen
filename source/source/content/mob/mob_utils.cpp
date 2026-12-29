/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Mob utility classes and functions.
 */

#include <algorithm>
#include <unordered_set>

#include "mob_utils.hpp"

#include "../../content/script/action_types.hpp"
#include "../../core/game.hpp"
#include "../../core/misc_functions.hpp"
#include "../../util/general_utils.hpp"
#include "../../util/string_utils.hpp"
#include "mob.hpp"


using std::unordered_set;
using std::size_t;


#pragma region Carrier spot


/**
 * @brief Constructs a new carrier spot class object.
 *
 * @param pos The spot's relative coordinates.
 */
CarrierSpot::CarrierSpot(const Point& pos) :
    pos(pos) {
    
}


#pragma endregion
#pragma region Carry info


/**
 * @brief Constructs a new carry info class object.
 *
 * @param m The mob this info belongs to.
 * @param destination Where to deliver the mob.
 */
CarryInfo::CarryInfo(
    Mob* m, const CARRY_DESTINATION destination
) :
    m(m),
    destination(destination) {
    
    for(size_t c = 0; c < m->type->maxCarriers; c++) {
        Point p;
        if(m->type->customCarrySpots.empty()) {
            Angle angle = TAU / m->type->maxCarriers * c;
            p =
                Point(
                    cos(angle) *
                    (m->radius + game.config.pikmin.standardRadius),
                    sin(angle) *
                    (m->radius + game.config.pikmin.standardRadius)
                );
        } else {
            p = m->type->customCarrySpots[c];
        }
        spotInfo.push_back(CarrierSpot(p));
    }
}


/**
 * @brief Returns true if the carriers can all fly, and thus, the object can
 * be carried through the air.
 *
 * @return Whether it can fly.
 */
bool CarryInfo::canFly() const {
    forIdx(c, spotInfo) {
        if(spotInfo[c].state != CARRY_SPOT_STATE_USED) continue;
        Mob* carrierPtr = spotInfo[c].pikPtr;
        if(!carrierPtr) continue;
        if(!hasFlag(spotInfo[c].pikPtr->flags, MOB_FLAG_CAN_MOVE_MIDAIR)) {
            return false;
        }
    }
    return true;
}


/**
 * @brief Returns a list of hazards to which all carrier Pikmin
 * are invulnerable.
 *
 * @return The invulnerabilities.
 */
vector<Hazard*> CarryInfo::getCarrierInvulnerabilities() const {
    //Get all types to save on the amount of hazard checks.
    unordered_set<MobType*> carrierTypes;
    forIdx(c, spotInfo) {
        if(spotInfo[c].state != CARRY_SPOT_STATE_USED) continue;
        Mob* carrierPtr = spotInfo[c].pikPtr;
        if(!carrierPtr) continue;
        carrierTypes.insert(carrierPtr->type);
    }
    
    return getMobTypeListInvulnerabilities(carrierTypes);
}


/**
 * @brief Returns the player team index number
 * (0 for team 1, 1 for team 2, etc.) of the Pikmin carrying this.
 * If none, it returns INVALID.
 *
 * @return The player team index, or INVALID.
 */
size_t CarryInfo::getPlayerTeamIdx() const {
    forIdx(s, spotInfo) {
        if(!spotInfo[s].pikPtr) continue;
        return spotInfo[s].pikPtr->getPlayerTeamIdx();
    }
    return INVALID;
}


/**
 * @brief Returns the speed at which the object should move,
 * given the carrier Pikmin.
 *
 * @return The speed.
 */
float CarryInfo::getSpeed() const {
    if(curNCarriers == 0) {
        return 0;
    }
    
    float maxSpeed = 0;
    
    //Begin by obtaining the average walking speed of the carriers.
    forIdx(s, spotInfo) {
        const CarrierSpot* sPtr = &spotInfo[s];
        
        if(sPtr->state != CARRY_SPOT_STATE_USED) continue;
        
        Pikmin* pPtr = (Pikmin*) sPtr->pikPtr;
        maxSpeed += pPtr->getBaseSpeed() * pPtr->getSpeedMultiplier();
    }
    maxSpeed /= curNCarriers;
    
    //If the object has all carriers, the Pikmin move as fast
    //as possible, which looks bad, since they're not jogging,
    //they're carrying. Let's add a penalty for the weight...
    maxSpeed *= (1 - game.config.carrying.speedWeightMult * m->type->weight);
    //...and a global carrying speed penalty.
    maxSpeed *= game.config.carrying.speedMaxMult;
    
    //The closer the mob is to having full carriers,
    //the closer to the max speed we get.
    //The speed goes from carrying.speedBaseMult (0 carriers)
    //to maxSpeed (all carriers).
    return
        maxSpeed * (
            game.config.carrying.speedBaseMult +
            (curNCarriers / (float) spotInfo.size()) *
            (1 - game.config.carrying.speedBaseMult)
        );
}


/**
 * @brief Returns true if no spot is reserved or used. False otherwise.
 *
 * @return Whether it is empty.
 */
bool CarryInfo::isEmpty() const {
    forIdx(s, spotInfo) {
        if(spotInfo[s].state != CARRY_SPOT_STATE_FREE) return false;
    }
    return true;
}


/**
 * @brief Returns true if all spots are reserved. False otherwise.
 *
 * @return Whether it is full.
 */
bool CarryInfo::isFull() const {
    forIdx(s, spotInfo) {
        if(spotInfo[s].state == CARRY_SPOT_STATE_FREE) return false;
    }
    return true;
}


/**
 * @brief Rotates all points in the struct, making it so spot 0 faces
 * the specified angle away from the mob.
 * This is useful when the first Pikmin is coming, to make the first carry
 * spot be closer to that Pikmin.
 *
 * @param angle Angle to rotate to.
 */
void CarryInfo::rotatePoints(Angle angle) {
    forIdx(s, spotInfo) {
        Angle sAngle = angle + (TAU / m->type->maxCarriers * s);
        Point p(
            cos(sAngle) *
            (m->radius + game.config.pikmin.standardRadius),
            sin(sAngle) *
            (m->radius + game.config.pikmin.standardRadius)
        );
        spotInfo[s].pos = p;
    }
}


#pragma endregion
#pragma region Circling info


/**
 * @brief Constructs a new circling info object.
 *
 * @param m Mob this circling info belongs to.
 */
CirclingInfo::CirclingInfo(Mob* m) :
    m(m) {
    
}


#pragma endregion
#pragma region Delivery info


/**
 * @brief Constructs a new delivery info object.
 */
DeliveryInfo::DeliveryInfo() :
    color(game.config.aestheticGen.carryingColorMove) {
}


#pragma endregion
#pragma region Group


/**
 * @brief Constructs a new group info object.
 *
 * @param leaderPtr Mob this group info belongs to.
 */
Group::Group(Mob* leaderPtr) :
    anchor(leaderPtr->center),
    transform(game.identityTransform) {
}


/**
 * @brief Sets the standby group member type to the next available one,
 * or nullptr if none.
 *
 * @param moveBackwards If true, go through the list backwards.
 * @return Whether it succeeded.
 */
bool Group::changeStandbyType(bool moveBackwards) {
    return getNextStandbyType(moveBackwards, &curStandbyType);
}


/**
 * @brief Changes to a different standby subgroup type in case there are no more
 * Pikmin of the current one. Or to no type.
 */
void Group::changeStandbyTypeIfNeeded() {
    forIdx(m, members) {
        if(members[m]->subgroupTypePtr == curStandbyType) {
            //Never mind, there is a member of this subgroup type.
            return;
        }
    }
    //No members of the current type? Switch to the next.
    changeStandbyType(false);
}


/**
 * @brief Returns how many members of the given type exist in the group.
 *
 * @param type Type to check.
 * @return The amount.
 */
size_t Group::getAmountByType(const MobType* type) const {
    size_t amount = 0;
    forIdx(m, members) {
        if(members[m]->type == type) {
            amount++;
        }
    }
    return amount;
}


/**
 * @brief Returns how many members of the given type exist in the group.
 *
 * @param typeIName Internal name of the type to check.
 * @return The amount.
 */
size_t Group::getAmountByType(const string& typeIName) const {
    size_t amount = 0;
    forIdx(m, members) {
        if(members[m]->type->manifest->internalName == typeIName) {
            amount++;
        }
    }
    return amount;
}


/**
 * @brief Returns the average position of the members.
 *
 * @return The average position.
 */
Point Group::getAverageMemberPos() const {
    Point avg;
    forIdx(m, members) {
        avg += members[m]->center;
    }
    return avg / members.size();
}


/**
 * @brief Returns a list of hazards to which all of a leader's group mobs
 * are invulnerable.
 *
 * @param includeLeader If not nullptr, include the group leader mob.
 * @return The list of invulnerabilities.
 */
vector<Hazard*> Group::getGroupInvulnerabilities(
    Mob* includeLeader
) const {
    //Get all types to save on the amount of hazard checks.
    unordered_set<MobType*> memberTypes;
    forIdx(m, members) {
        Mob* memberPtr = members[m];
        if(!memberPtr) continue;
        memberTypes.insert(memberPtr->type);
    }
    
    if(includeLeader) memberTypes.insert(includeLeader->type);
    
    return getMobTypeListInvulnerabilities(memberTypes);
}


/**
 * @brief Returns the next available standby group member type, or
 * nullptr if none.
 *
 * @param moveBackwards If true, go through the list backwards.
 * @param newType The new type is returned here.
 * @return Whether it succeeded.
 */
bool Group::getNextStandbyType(
    bool moveBackwards, SubgroupType** newType
) {
    if(members.empty()) {
        *newType = nullptr;
        return true;
    }
    
    bool success = false;
    SubgroupType* startingType = curStandbyType;
    SubgroupType* finalType = curStandbyType;
    if(!startingType) {
        startingType =
            game.states.gameplay->subgroupTypes.getFirstType();
    }
    SubgroupType* scanningType = startingType;
    SubgroupType* leaderSubgroupType =
        game.states.gameplay->subgroupTypes.getType(
            SUBGROUP_TYPE_CATEGORY_LEADER
        );
        
    if(moveBackwards) {
        scanningType =
            game.states.gameplay->subgroupTypes.getPrevType(
                scanningType
            );
    } else {
        scanningType =
            game.states.gameplay->subgroupTypes.getNextType(
                scanningType
            );
    }
    while(scanningType != startingType && !success) {
        //For each type, let's check if there's any group member that matches.
        if(
            scanningType == leaderSubgroupType &&
            !game.config.rules.canThrowLeaders
        ) {
            //If this is a leader, and leaders cannot be thrown, skip.
        } else {
            forIdx(m, members) {
                if(members[m]->subgroupTypePtr == scanningType) {
                    finalType = scanningType;
                    success = true;
                    break;
                }
            }
        }
        
        if(moveBackwards) {
            scanningType =
                game.states.gameplay->subgroupTypes.getPrevType(
                    scanningType
                );
        } else {
            scanningType =
                game.states.gameplay->subgroupTypes.getNextType(
                    scanningType
                );
        }
    }
    
    *newType = finalType;
    return success;
}


/**
 * @brief Returns a point's offset from the anchor,
 * given the current group transformation.
 *
 * @param spotIdx Index of the spot to check.
 * @return The offset.
 */
Point Group::getSpotOffset(size_t spotIdx) const {
    Point res = spots[spotIdx].pos;
    al_transform_coordinates(&transform, &res.x, &res.y);
    return res;
}


/**
 * @brief (Re-)Initializes the group spots. This resizes it to the current
 * number of group members. Any old group members are moved to the appropriate
 * new spot.
 *
 * @param affectedMobPtr If this initialization is because a new mob entered
 * or left the group, this should point to said mob.
 */
void Group::initSpots(Mob* affectedMobPtr) {
    if(members.empty()) {
        spots.clear();
        radius = 0;
        return;
    }
    
    //First, backup the old mob indexes.
    vector<Mob*> oldMobs;
    oldMobs.resize(spots.size());
    forIdx(m, spots) {
        oldMobs[m] = spots[m].mobPtr;
    }
    
    //Now, rebuild the spots. Let's draw wheels from the center, for now.
    
    /**
     * @brief Initial spot.
     */
    struct AlphaSpot {

    public:
    
        //--- Public members ---
        
        //Position of the spot.
        Point pos;
        
        //How far away it is from the rightmost spot.
        Distance distanceToRightmost;
        
        
        //--- Public function definitions ---
        
        /**
         * @brief Constructs a new alpha spot object.
         *
         * @param p The position.
         */
        explicit AlphaSpot(const Point& p) :
            pos(p) { }
            
    };
    
    vector<AlphaSpot> alphaSpots;
    size_t currentWheel = 1;
    radius = game.config.pikmin.standardRadius;
    
    //Center spot first.
    alphaSpots.push_back(AlphaSpot(Point()));
    
    while(alphaSpots.size() < members.size()) {
        //First, calculate how far the center
        //of these spots are from the central spot.
        float distFromCenter =
            game.config.pikmin.standardRadius * currentWheel + //Spots.
            MOB::GROUP_SPOT_INTERVAL * currentWheel; //Interval between spots.
            
        /* Now we need to figure out what's the angular distance
         * between each spot. For that, we need the actual diameter
         * (distance from one point to the other),
         * and the central distance, which is distance between the center
         * and the middle of two spots.
         *
         * We can get the middle distance because we know the actual diameter,
         * which should be the size of a Pikmin and one interval unit,
         * and we know the distance from one spot to the center.
         */
        float actualDiameter =
            game.config.pikmin.standardRadius * 2.0 + MOB::GROUP_SPOT_INTERVAL;
            
        //Just calculate the remaining side of the triangle, now that we know
        //the hypotenuse and the actual diameter (one side of the triangle).
        float middleDistance =
            sqrt(
                (distFromCenter * distFromCenter) -
                (actualDiameter * 0.5 * actualDiameter * 0.5)
            );
            
        //Now, get the angular distance.
        float angularDist =
            atan2(actualDiameter, middleDistance * 2.0f) * 2.0;
            
        //Finally, we can calculate where the other spots are.
        size_t nSpotsOnWheel = floor(TAU / angularDist);
        //Get a better angle. One that can evenly distribute the spots.
        Angle angle = TAU / nSpotsOnWheel;
        
        for(unsigned s = 0; s < nSpotsOnWheel; s++) {
            alphaSpots.push_back(
                AlphaSpot(
                    Point(
                        distFromCenter * cos(angle * s) +
                        game.rng.f(
                            -MOB::GROUP_SPOT_MAX_DEVIATION,
                            MOB::GROUP_SPOT_MAX_DEVIATION
                        ),
                        distFromCenter * sin(angle * s) +
                        game.rng.f(
                            -MOB::GROUP_SPOT_MAX_DEVIATION,
                            MOB::GROUP_SPOT_MAX_DEVIATION
                        )
                    )
                )
            );
        }
        
        currentWheel++;
        radius = distFromCenter;
    }
    
    //Now, given all of these points, create our final spot vector,
    //with the rightmost points coming first.
    
    //Start by sorting the points.
    forIdx(a, alphaSpots) {
        alphaSpots[a].distanceToRightmost =
            Distance(
                alphaSpots[a].pos,
                Point(radius, 0)
            );
    }
    
    std::sort(
        alphaSpots.begin(), alphaSpots.end(),
    [] (const AlphaSpot & a1, const AlphaSpot & a2) -> bool {
        return a1.distanceToRightmost < a2.distanceToRightmost;
    }
    );
    
    //Finally, create the group spots.
    spots.clear();
    spots.resize(members.size(), GroupSpot());
    forIdx(s, members) {
        spots[s] =
            GroupSpot(
                Point(
                    alphaSpots[s].pos.x - radius,
                    alphaSpots[s].pos.y
                ),
                nullptr
            );
    }
    
    //Pass the old mobs over.
    if(oldMobs.size() < spots.size()) {
        forIdx(m, oldMobs) {
            spots[m].mobPtr = oldMobs[m];
            spots[m].mobPtr->groupSpotIdx = m;
        }
        spots[oldMobs.size()].mobPtr = affectedMobPtr;
        affectedMobPtr->groupSpotIdx = oldMobs.size();
        
    } else if(oldMobs.size() > spots.size()) {
        size_t s = 0;
        forIdx(m, oldMobs) {
            if(oldMobs[m] == affectedMobPtr) {
                oldMobs[m]->groupSpotIdx = INVALID;
                continue;
            }
            spots[s].mobPtr = oldMobs[m];
            spots[s].mobPtr->groupSpotIdx = s;
            s++;
        }
        
    } else {
        forIdx(m, oldMobs) {
            spots[m].mobPtr = oldMobs[m];
            spots[m].mobPtr->groupSpotIdx = m;
        }
    }
}


/**
 * @brief Assigns each mob a new spot, given how close each one of them is to
 * each spot.
 */
void Group::reassignSpots() {
    forIdx(m, members) {
        members[m]->groupSpotIdx = INVALID;
    }
    
    forIdx(s, spots) {
        Point spotPos = anchor + getSpotOffset(s);
        Mob* closestMob = nullptr;
        Distance closestDist;
        
        forIdx(m, members) {
            Mob* mPtr = members[m];
            if(mPtr->groupSpotIdx != INVALID) continue;
            
            Distance d(mPtr->center, spotPos);
            
            if(!closestMob || d < closestDist) {
                closestMob = mPtr;
                closestDist = d;
            }
        }
        
        if(closestMob) closestMob->groupSpotIdx = s;
    }
}


/**
 * @brief Sorts the group with the specified type at the front, and the
 * other types (in order) behind.
 *
 * @param leadingType The subgroup type that will be at the front of
 * the group.
 */
void Group::sort(SubgroupType* leadingType) {
    forIdx(m, members) {
        members[m]->groupSpotIdx = INVALID;
    }
    
    SubgroupType* curType = leadingType;
    MATURITY curMaturity = MATURITY_FLOWER;
    size_t curSpot = 0;
    
    while(curSpot != spots.size()) {
        Point spotPos = anchor + getSpotOffset(curSpot);
        
        //Find the member closest to this spot.
        Mob* closestMember = nullptr;
        Distance closestDist;
        forIdx(m, members) {
            Mob* mPtr = members[m];
            if(mPtr->type->category->id == MOB_CATEGORY_PIKMIN) {
                if(((Pikmin*) mPtr)->maturity != curMaturity) continue;
            }
            if(mPtr->subgroupTypePtr != curType) continue;
            if(mPtr->groupSpotIdx != INVALID) continue;
            
            Distance d(mPtr->center, spotPos);
            
            if(!closestMember || d < closestDist) {
                closestMember = mPtr;
                closestDist = d;
            }
            
        }
        
        if(!closestMember) {
            //There are no more members of the current maturity or type left.
            //Try the next maturity or type.
            if(curMaturity == MATURITY_LEAF) {
                curMaturity = MATURITY_FLOWER;
                curType =
                    game.states.gameplay->subgroupTypes.getNextType(curType);
            } else {
                curMaturity = (MATURITY) (((int) curMaturity) - 1);
            }
        } else {
            spots[curSpot].mobPtr = closestMember;
            closestMember->groupSpotIdx = curSpot;
            curSpot++;
        }
        
    }
    
}


#pragma endregion
#pragma region Hitbox interaction


/**
 * @brief Constructs a new hitbox interaction object.
 *
 * @param mob2 The other mob.
 * @param h1 The current mob's hitbox.
 * @param h2 The other mob's hitbox.
 */
HitboxInteraction::HitboxInteraction(
    Mob* mob2, Hitbox* h1, Hitbox* h2
) {
    this->mob2 = mob2;
    this->h1 = h1;
    this->h2 = h2;
}


#pragma endregion
#pragma region Hold info


/**
 * @brief Clears the information.
 */
void HoldInfo::clear() {
    m = nullptr;
    type = HOLD_TYPE_PURPOSE_GENERAL;
    hitboxIdx = INVALID;
    offsetDist = 0;
    offsetAngle = 0;
    verticalDist = 0;
}


/**
 * @brief Returns the final coordinates this mob should be at.
 *
 * @param outZ The Z coordinate is returned here.
 * @return The (X and Y) coordinates.
 */
Point HoldInfo::getFinalPos(float* outZ) const {
    if(!m) return Point();
    
    Hitbox* hPtr = nullptr;
    if(hitboxIdx != INVALID) {
        hPtr = m->getHitbox(hitboxIdx);
    }
    
    Point finalPos;
    
    if(hPtr) {
        //Hitbox.
        finalPos = rotatePoint(hPtr->center, m->angle);
        finalPos += m->center;
        
        finalPos +=
            angleToCoordinates(
                offsetAngle + m->angle,
                offsetDist * hPtr->radius
            );
        *outZ = m->bottomZ + hPtr->bottomZ + (hPtr->height * verticalDist);
    } else {
        //Body center.
        finalPos = m->center;
        
        finalPos +=
            angleToCoordinates(
                offsetAngle + m->angle,
                offsetDist * m->radius
            );
        *outZ = m->bottomZ + (m->height * verticalDist);
    }
    
    return finalPos;
}


#pragma endregion
#pragma region Parent


/**
 * @brief Constructs a new parent info object.
 *
 * @param m The parent mob.
 */
Parent::Parent(Mob* m) :
    m(m) {
    
}


#pragma endregion
#pragma region Path


/**
 * @brief Constructs a new path info object.
 *
 * @param m Mob this path info belongs to.
 * @param settings Settings about how the path should be followed.
 */
Path::Path(
    Mob* m,
    const PathFollowSettings& settings
) :
    m(m),
    settings(settings) {
    
    result =
        getPath(
            m->center, settings.targetPoint, settings,
            path, &totalDistance, nullptr, nullptr
        );
}


/**
 * @brief Calculates whether or not the way forward is currently blocked.
 *
 * @param outReason If not nullptr, the reason is returned here.
 * @return Whether there is a blockage.
 */
bool Path::checkBlockage(PATH_BLOCK_REASON* outReason) {
    if(
        path.size() >= 2 &&
        curPathStopIdx > 0 &&
        curPathStopIdx < path.size()
    ) {
        PathStop* curStop = path[curPathStopIdx - 1];
        PathStop* nextStop = path[curPathStopIdx];
        
        return
            !canTraversePathLink(
                curStop->getLink(nextStop),
                settings,
                outReason
            );
    }
    
    if(outReason) *outReason = PATH_BLOCK_REASON_NONE;
    return false;
}


/**
 * @brief Checks whether a path should directly go to the target destination.
 *
 * @return Whether the path is direct.
 */
bool Path::isDirect() const {
    return
        result == PATH_RESULT_DIRECT ||
        result == PATH_RESULT_DIRECT_NO_STOPS ||
        result == PATH_RESULT_DIRECT_NO_ACCESSIBLE_STOPS;
}


#pragma endregion
#pragma region Pikmin nest


/**
 * @brief Constructs a new Pikmin nest object.
 *
 * @param mPtr Nest mob responsible.
 * @param type Type of nest.
 */
PikminNest::PikminNest(
    Mob* mPtr, PikminNestType* type
) :
    mPtr(mPtr),
    nestType(type) {
    
    forIdx(t, nestType->pikTypes) {
        pikminInside.push_back(vector<size_t>(N_MATURITIES, 0));
        callQueue.push_back(0);
    }
}


/**
 * @brief Calls out a Pikmin from inside the nest, if possible.
 * Gives priority to the higher maturities.
 *
 * @param mPtr Pointer to the nest mob.
 * @param typeIdx Index of the Pikmin type, from the types this nest manages.
 * @return Whether a Pikmin spawned.
 */
bool PikminNest::callPikmin(Mob* mPtr, size_t typeIdx) {
    if(
        game.states.gameplay->mobs.pikmin.size() >=
        game.curArea->getMaxPikminInField()
    ) {
        return false;
    }
    
    for(size_t m = 0; m < N_MATURITIES; m++) {
        //Let's check the maturities in reverse order.
        size_t curM = N_MATURITIES - m - 1;
        
        if(pikminInside[typeIdx][curM] == 0) continue;
        
        //Spawn the Pikmin!
        //Update the Pikmin count.
        pikminInside[typeIdx][curM]--;
        
        //Decide a leg to come out of.
        size_t legIdx =
            game.rng.i(0, (int) (nestType->legBodyParts.size() / 2) - 1);
        size_t legHoleBPIdx =
            mPtr->anim.animDb->findBodyPart(
                nestType->legBodyParts[legIdx * 2]
            );
        size_t legFootBPIdx =
            mPtr->anim.animDb->findBodyPart(
                nestType->legBodyParts[legIdx * 2 + 1]
            );
        float spawnZ;
        Point spawnCoords =
            mPtr->getHitbox(legHoleBPIdx)->getCurPos(
                mPtr->center, mPtr->bottomZ, mPtr->angle, &spawnZ
            );
        Angle spawnAngle =
            getAngle(mPtr->center, spawnCoords);
            
        //Create the Pikmin.
        Pikmin* newPikmin =
            (Pikmin*)
            createMob(
                game.mobCategories.get(MOB_CATEGORY_PIKMIN),
                spawnCoords, nestType->pikTypes[typeIdx], spawnAngle,
                "maturity=" + i2s(curM)
            );
            
        //Set its data to start sliding or to be spat out.
        if(!nestType->pikminExitSpat) {
            newPikmin->scriptVM.fsm.setState(
                PIKMIN_STATE_LEAVING_ONION, (void*) this
            );
            vector<size_t> checkpoints;
            checkpoints.push_back(legHoleBPIdx);
            checkpoints.push_back(legFootBPIdx);
            newPikmin->trackInfo =
                new TrackRideInfo(
                mPtr, checkpoints, nestType->pikminExitSpeed
            );
            
        } else {
            newPikmin->scriptVM.fsm.setState(PIKMIN_STATE_THROWN);
            newPikmin->setAnimation(PIKMIN_ANIM_THROWN);
            getPikminSpitData(
                nSpitsPtr ? *nSpitsPtr : 0,
                ONION::SPIT_H_SPEED, ONION::SPIT_H_SPEED_DEVIATION,
                &newPikmin->angle, &newPikmin->speed
            );
            newPikmin->intendedTurnAngle = newPikmin->angle;
            newPikmin->bottomZ = spawnZ;
            newPikmin->speedZ = ONION::SPIT_V_SPEED;
            if(nSpitsPtr) (*nSpitsPtr)++;
        }
        
        //Set some other important data.
        newPikmin->leaderToReturnTo = callingLeader;
        
        //Play the sound.
        mPtr->playSound(nestType->soundPikminExitIdx);
        
        return true;
    }
    
    return false;
}


/**
 * @brief Returns how many Pikmin of the given type exist inside.
 *
 * @param type Type to check.
 * @return The amount.
 */
size_t PikminNest::getAmountByType(const PikminType* type) {
    size_t amount = 0;
    forIdx(t, nestType->pikTypes) {
        if(nestType->pikTypes[t] == type) {
            for(size_t m = 0; m < N_MATURITIES; m++) {
                amount += pikminInside[t][m];
            }
            break;
        }
    }
    return amount;
}


/**
 * @brief Returns whether there are any Pikmin inside of the given type.
 *
 * @param typeIdx The type.
 * @return Whether there are any.
 */
bool PikminNest::hasPikminInside(size_t typeIdx) {
    for(size_t m = 0; m < N_MATURITIES; m++) {
        if(pikminInside[typeIdx][m] > 0) {
            return true;
        }
    }
    return false;
}


/**
 * @brief Reads the provided script variables, if any, and does stuff with
 * any that are related to nests.
 *
 * @param varsMgr Script var manager to use.
 */
void PikminNest::readScriptVars(const ScriptVarManager& varsMgr) {
    string pikminInsideVar;
    
    if(varsMgr.getValue("pikmin_inside", pikminInsideVar)) {
        vector<string> pikminInsideVars = split(pikminInsideVar);
        size_t word = 0;
        
        forIdx(t, nestType->pikTypes) {
            for(size_t m = 0; m < N_MATURITIES; m++) {
                if(word < pikminInsideVars.size()) {
                    pikminInside[t][m] = s2i(pikminInsideVars[word]);
                    word++;
                }
            }
        }
    }
}


/**
 * @brief Requests that Pikmin of the given type get called out.
 *
 * @param typeIdx Index of the type of Pikmin to call out, from the
 * nest's types.
 * @param amount How many to call out.
 * @param lPtr Leader responsible.
 */
void PikminNest::requestPikmin(
    size_t typeIdx, size_t amount, Leader* lPtr
) {
    callQueue[typeIdx] += amount;
    nextCallTime = MOB::PIKMIN_NEST_CALL_INTERVAL;
    callingLeader = lPtr;
}


/**
 * @brief Stores the given Pikmin inside the nest. This basically deletes the
 * Pikmin and updates the amount inside the nest.
 *
 * @param pPtr Pikmin to store.
 */
void PikminNest::storePikmin(Pikmin* pPtr) {
    forIdx(t, nestType->pikTypes) {
        if(pPtr->type == nestType->pikTypes[t]) {
            pikminInside[t][pPtr->maturity]++;
            break;
        }
    }
    
    pPtr->toDelete = true;
    
    mPtr->playSound(nestType->soundPikminEntryIdx);
}


/**
 * @brief Ticks time by one frame of logic.
 *
 * @param deltaT How long the frame's tick is, in seconds.
 */
void PikminNest::tick(float deltaT) {
    if(callingLeader && callingLeader->toDelete) {
        callingLeader = nullptr;
    }
    
    //Call out Pikmin, if the timer agrees.
    if(nextCallTime > 0.0f) {
        nextCallTime -= deltaT;
    }
    
    while(nextCallTime < 0.0f) {
        size_t bestType = INVALID;
        size_t bestTypeAmount = 0;
        
        forIdx(t, nestType->pikTypes) {
            if(callQueue[t] == 0) continue;
            if(callQueue[t] > bestTypeAmount) {
                bestType = t;
                bestTypeAmount = callQueue[t];
            }
        }
        
        if(bestType != INVALID) {
            //Try to call a Pikmin.
            if(callPikmin(mPtr, bestType)) {
                //Call successful! Update the queue.
                callQueue[bestType]--;
            } else {
                //Call failed. Forget the player's request.
                callQueue[bestType] = 0;
            }
        }
        
        nextCallTime += MOB::PIKMIN_NEST_CALL_INTERVAL;
    }
}


#pragma endregion
#pragma region Pikmin nest type


/**
 * @brief Destroys the nest type object.
 */
PikminNestType::~PikminNestType() {
    al_destroy_bitmap(menuColormap);
    if(bmpIcon) {
        game.content.bitmaps.list.free(bmpIcon);
    }
}


/**
 * @brief Creates a bitmap containing smoothed colors between the nest's
 * types.
 */
void PikminNestType::createColormap() {
    if(pikTypes.empty()) return;
    
    //Create a keyframe interpolator that smoothly transitions
    //between each type's color.
    KeyframeInterpolator<ALLEGRO_COLOR> ki(pikTypes[0]->mainColor);
    float span = 1;
    if(pikTypes.size() > 1) {
        span = 1.0f / pikTypes.size();
    }
    for(size_t i = 1; i < pikTypes.size(); i++) {
        ki.addNew(span * i, pikTypes[i]->mainColor, EASE_METHOD_IN_OUT);
    }
    
    if(pikTypes.size() == 1) {
        //Add a darker variant for single-type Onions.
        ALLEGRO_COLOR c =
            tintColor(pikTypes[0]->mainColor, mapGray(0.40f * 255));
        ki.addNew(0.5, c, EASE_METHOD_IN_OUT);
    }
    //Readd the first color at the end to allow smooth looping
    ALLEGRO_COLOR c =
        pikTypes[0]->mainColor;
    ki.addNew(1.0, c, EASE_METHOD_IN_OUT);
    
    //Create the texture.
    ALLEGRO_BITMAP* oldTargetBmp = al_get_target_bitmap();
    int oldBmpFlags = al_get_new_bitmap_flags();
    //Clear any preset flags, as the smoothing they add leads to gaps.
    //Since this function should only run on a separate thread, we need to add ALLEGRO_CONVERT_BITMAP
    al_set_new_bitmap_flags(ALLEGRO_CONVERT_BITMAP);
    int bitmapSize = pikTypes.size() * 50;
    menuColormap = al_create_bitmap(bitmapSize, 1);
    al_set_target_bitmap(menuColormap);
    for(int i = 0; i < bitmapSize; i++) {
        al_put_pixel(i, 0, ki.get(i / (float) bitmapSize));
    }
    al_set_target_bitmap(oldTargetBmp);
    al_set_new_bitmap_flags(oldBmpFlags);
}


/**
 * @brief Loads nest-related properties from a data file.
 *
 * @param file File to read from.
 * @param mobType The mob type it belongs to.
 */
void PikminNestType::loadProperties(DataNode* file, MobType* mobType) {
    ReaderSetter nRS(file);
    
    string pikTypesStr;
    string legsStr;
    string iconStr;
    DataNode* pikTypesNode = nullptr;
    DataNode* legsNode = nullptr;
    DataNode* iconNode = nullptr;
    
    nRS.set("has_nest_menu", hasMenu);
    nRS.set("icon", iconStr, &iconNode);
    nRS.set("leg_body_parts", legsStr, &legsNode);
    nRS.set("pikmin_types", pikTypesStr, &pikTypesNode);
    nRS.set("pikmin_enter_speed", pikminEnterSpeed);
    nRS.set("pikmin_exit_spat", pikminExitSpat);
    nRS.set("pikmin_exit_speed", pikminExitSpeed);
    
    legBodyParts = semicolonListToVector(legsStr);
    if(pikTypesNode && legBodyParts.empty()) {
        game.log.write(
            LOG_LEVEL_ERROR,
            "A nest-like object type needs a list of leg body parts!",
            file
        );
    } else if(legsNode && legBodyParts.size() % 2 == 1) {
        game.log.write(
            LOG_LEVEL_ERROR,
            "A nest-like object type needs an even number of leg body parts!",
            legsNode
        );
    }
    
    vector<string> pikTypesStrs = semicolonListToVector(pikTypesStr);
    forIdx(t, pikTypesStrs) {
        string& str = pikTypesStrs[t];
        if(!isInMap(game.content.mobTypes.list.pikmin, str)) {
            game.log.write(
                LOG_LEVEL_ERROR,
                "Unknown Pikmin type \"" + str + "\"!",
                pikTypesNode
            );
        } else {
            pikTypes.push_back(game.content.mobTypes.list.pikmin[str]);
        }
    }
    
    if(iconNode) {
        bmpIcon =
            game.content.bitmaps.list.get(iconStr, iconNode);
    }
    
    forIdx(s, mobType->sounds) {
        if(mobType->sounds[s].name == "pikmin_entry") {
            soundPikminEntryIdx = s;
        } else if(mobType->sounds[s].name == "pikmin_exit") {
            soundPikminExitIdx = s;
        }
    }
}


#pragma endregion
#pragma region Track ride info


/**
 * @brief Constructs a new track ride info object.
 *
 * @param m Mob this track info belongs to.
 * @param checkpoints List of checkpoints (body part indexes) to cross.
 * @param rideSpeed Speed to ride at, in ratio per second.
 */
TrackRideInfo::TrackRideInfo(
    Mob* m, const vector<size_t>& checkpoints, float rideSpeed
) :
    m(m),
    checkpoints(checkpoints),
    rideSpeed(rideSpeed) {
    
}


#pragma endregion
#pragma region Global functions


/**
 * @brief Calculates the maximum physical span that a mob can ever reach
 * from its center.
 *
 * @param radius The mob's radius.
 * @param animHitboxSpan Maximum span of its hitboxes data.
 * @param rectangularDim Rectangular dimensions of the mob, if any.
 * @return The span.
 */
float calculateMobPhysicalSpan(
    float radius, float animHitboxSpan,
    const Point& rectangularDim
) {
    float finalSpan = std::max(radius, animHitboxSpan);
    
    if(rectangularDim.x != 0) {
        finalSpan =
            std::max(
                finalSpan, Distance(Point(0.0f), rectangularDim / 2.0).toFloat()
            );
    }
    
    return finalSpan;
}


/**
 * @brief Creates a mob, adding it to the corresponding vectors.
 *
 * @param category The category the new mob belongs to.
 * @param center Initial position.
 * @param type Type of the new mob.
 * @param angle Initial facing angle.
 * @param varsStr String representation of the script variables.
 * @param codeAfterCreation Code to run right after the mob is created,
 * if any. This is run before any scripting takes place.
 * @param firstStateOverride If this is INVALID, use the first state
 * index defined in the mob's FSM struct, or the standard first state index.
 * Otherwise, use this.
 * @param z Initial z position of the mob. If LARGE_FLOAT, create the mob on the floor. 
 * @return The new mob.
 */
Mob* createMob(
    MobCategory* category, const Point& center, MobType* type,
    Angle angle, const string& varsStr,
    std::function<void(Mob*)> codeAfterCreation,
    size_t firstStateOverride, const float z
) {
    //Create the mob from the category.
    Mob* mPtr = category->createMob(center, type, angle);
    
    //Set the z position if necessary.
    if(z == LARGE_FLOAT) {
        mPtr->bottomZ = z;
    }

    //Immediate post-creation logic, if any.
    if(codeAfterCreation) {
        codeAfterCreation(mPtr);
    }
    
    //Setup that reads data from the script vars.
    if(!varsStr.empty()) {
        ScriptVarManager vars(varsStr);
        mPtr->readScriptVars(vars);
    }
    
    //Start the script VM.
    mPtr->scriptVM.init(&type->scriptDef, mPtr);
    
    //Fill the script VM's script vars.
    mPtr->scriptVM.vars.fromString(varsStr);
    
    //Start the FSM.
    if(firstStateOverride != INVALID) {
        mPtr->scriptVM.fsm.firstStateOverride = firstStateOverride;
    }
    mPtr->scriptVM.initFsm();
    
    //Spawn its children.
    forIdx(c, type->children) {
        MobType::Child* childInfo =
            &type->children[c];
        MobType::SpawnInfo* spawnInfo =
            getSpawnInfoFromChildInfo(mPtr->type, &type->children[c]);
            
        if(!spawnInfo) {
            game.log.write(
                LOG_LEVEL_ERROR,
                "Object \"" + type->name + "\" tried to spawn a child with the "
                "spawn name \"" + childInfo->spawnName + "\", but that name "
                "does not exist in the list of spawn data!"
            );
            continue;
        }
        
        Mob* newMob = mPtr->spawn(spawnInfo);
        
        if(!newMob) continue;
        
        Parent* pInfo = new Parent(mPtr);
        newMob->parent = pInfo;
        pInfo->handleDamage = childInfo->handleDamage;
        pInfo->relayDamage = childInfo->relayDamage;
        pInfo->handleEvents = childInfo->handleEvents;
        pInfo->relayEvents = childInfo->relayEvents;
        pInfo->handleStatuses = childInfo->handleStatuses;
        pInfo->relayStatuses = childInfo->relayStatuses;
        if(!childInfo->limbAnimName.empty()) {
            pInfo->limbAnim.animDb = mPtr->anim.animDb;
            Animation* animToUse = nullptr;
            forIdx(a, mPtr->anim.animDb->animations) {
                if(
                    mPtr->anim.animDb->animations[a]->name ==
                    childInfo->limbAnimName
                ) {
                    animToUse = mPtr->anim.animDb->animations[a];
                }
            }
            
            if(animToUse) {
                pInfo->limbAnim.curAnim = animToUse;
                pInfo->limbAnim.toStart();
            } else {
                game.log.write(
                    LOG_LEVEL_ERROR,
                    "Object \"" + newMob->type->name + "\", child object of "
                    "object \"" + type->name + "\", tried to use animation \"" +
                    childInfo->limbAnimName + "\" for a limb, but that "
                    "animation doesn't exist in the parent object's animations!"
                );
            }
        }
        pInfo->limbThickness = childInfo->limbThickness;
        pInfo->limbParentBodyPart =
            type->animDb->findBodyPart(childInfo->limbParentBodyPart);
        pInfo->limbParentOffset = childInfo->limbParentOffset;
        pInfo->limbChildBodyPart =
            newMob->type->animDb->findBodyPart(
                childInfo->limbChildBodyPart
            );
        pInfo->limbChildOffset = childInfo->limbChildOffset;
        pInfo->limbDrawMethod = childInfo->limbDrawMethod;
        
        if(childInfo->parentHolds) {
            mPtr->hold(
                newMob, HOLD_TYPE_PARENT,
                type->animDb->findBodyPart(childInfo->holdBodyPart),
                childInfo->holdOffsetDist,
                childInfo->holdOffsetAngle,
                childInfo->holdOffsetVertDist,
                false,
                childInfo->holdRotationMethod
            );
        }
    }
    
    //Add it to the right vectors.
    game.states.gameplay->mobs.all.push_back(mPtr);
    if(mPtr->type->walkable) {
        game.states.gameplay->mobs.walkables.push_back(mPtr);
    }
    
    //Done.
    return mPtr;
}


/**
 * @brief Creates a mob, adding it to the corresponding vectors.
 *
 * @param gen The mob generator to use.
 * @return The new mob.
 */
Mob* createMob(MobGen* gen) {
    Mob* mPtr =
        createMob(
            gen->type->category, gen->center, gen->type,
            gen->angle, gen->varsStr
        );
        
    return mPtr;
}


/**
 * @brief Deletes a mob from the relevant vectors.
 *
 * It's always removed from the vector of mobs, but it's
 * also removed from the vector of Pikmin if it's a Pikmin,
 * leaders if it's a leader, etc.
 *
 * @param mPtr The mob to delete.
 * @param completeDestruction If true, don't bother removing it from groups
 * and such, since everything is going to be destroyed.
 */
void deleteMob(Mob* mPtr, bool completeDestruction) {
    if(game.makerTools.inspectedMob == mPtr) {
        game.makerTools.inspectedMob = nullptr;
    }
    
    if(!completeDestruction) {
        mPtr->leaveGroup();
        
        if(game.states.gameplay->scriptVM.focusedMob == mPtr) {
            game.states.gameplay->scriptVM.fsm.runEvent(
                FSM_EV_FOCUSED_MOB_UNAVAILABLE
            );
            game.states.gameplay->scriptVM.fsm.runEvent(
                FSM_EV_FOCUS_OFF_REACH
            );
            game.states.gameplay->scriptVM.fsm.runEvent(
                FSM_EV_FOCUS_DIED
            );
            game.states.gameplay->scriptVM.focusedMob = nullptr;
        }
        
        forIdx(m, game.states.gameplay->mobs.all) {
            Mob* m2Ptr = game.states.gameplay->mobs.all[m];
            if(m2Ptr->scriptVM.focusedMob == mPtr) {
                m2Ptr->scriptVM.fsm.runEvent(FSM_EV_FOCUSED_MOB_UNAVAILABLE);
                m2Ptr->scriptVM.fsm.runEvent(FSM_EV_FOCUS_OFF_REACH);
                m2Ptr->scriptVM.fsm.runEvent(FSM_EV_FOCUS_DIED);
                m2Ptr->scriptVM.focusedMob = nullptr;
            }
            if(m2Ptr->parent && m2Ptr->parent->m == mPtr) {
                delete m2Ptr->parent;
                m2Ptr->parent = nullptr;
                m2Ptr->toDelete = true;
            }
            forIdx(c, m2Ptr->chompingMobs) {
                if(m2Ptr->chompingMobs[c] == mPtr) {
                    m2Ptr->chompingMobs[c] = nullptr;
                }
            }
            forIdx(l, m2Ptr->links) {
                if(m2Ptr->links[l] == mPtr) {
                    eraseInVector(m2Ptr->links, l);
                    l--;
                }
            }
            if(m2Ptr->storedInside == mPtr) {
                mPtr->release(m2Ptr);
                m2Ptr->stopBeingStored();
            }
            if(m2Ptr->carryInfo) {
                forIdx(c, m2Ptr->carryInfo->spotInfo) {
                    if(m2Ptr->carryInfo->spotInfo[c].pikPtr == mPtr) {
                        m2Ptr->carryInfo->spotInfo[c].pikPtr =
                            nullptr;
                        m2Ptr->carryInfo->spotInfo[c].state =
                            CARRY_SPOT_STATE_FREE;
                    }
                }
                if(m2Ptr->carryInfo->intendedMob == mPtr) {
                    m2Ptr->carryInfo->mustRecalculate = true;
                }
            }
        }
        
        if(mPtr->holder.m) {
            mPtr->holder.m->release(mPtr);
        }
        
        while(!mPtr->holding.empty()) {
            mPtr->release(mPtr->holding[0]);
        }
        
        mPtr->setCanBlockPaths(false);
        
        mPtr->scriptVM.fsm.setState(INVALID);
    }
    
    if(game.curArea->type == AREA_TYPE_MISSION) {
        forIdx(g, game.states.gameplay->missionMobGroups) {
            game.states.gameplay->missionMobGroups[g].remove(mPtr);
        }
    }
    
    game.audio.handleMobDeletion(mPtr);
    
    mPtr->type->category->deleteMob(mPtr);
    game.states.gameplay->mobs.all.erase(
        find(
            game.states.gameplay->mobs.all.begin(),
            game.states.gameplay->mobs.all.end(),
            mPtr
        )
    );
    if(mPtr->type->walkable) {
        game.states.gameplay->mobs.walkables.erase(
            find(
                game.states.gameplay->mobs.walkables.begin(),
                game.states.gameplay->mobs.walkables.end(),
                mPtr
            )
        );
    }
    
    delete mPtr;
}


/**
 * @brief Returns a string that describes the given mob. Used in error messages
 * where you have to indicate a specific mob in the area.
 *
 * @param m The mob.
 * @return The string.
 */
string getErrorMessageMobInfo(Mob* m) {
    return
        "type \"" + m->type->name + "\", coordinates " +
        p2s(m->center) + ", area \"" + game.curArea->name + "\"";
}


/**
 * @brief Returns a list of hazards to which all mob types given
 * are invulnerable.
 *
 * @param types Mob types to check.
 * @return The invulnerabilities.
 */
vector<Hazard*> getMobTypeListInvulnerabilities(
    const unordered_set<MobType*>& types
) {
    //Count how many types are invulnerable to each detected hazard.
    map<Hazard*, size_t> invInstances;
    for(auto& t : types) {
        for(auto& h : t->hazardVulnerabilities) {
            if(
                h.second.effectMult == 0.0f &&
                !h.second.invulnBlockedBySectors
            ) {
                invInstances[h.first]++;
            }
        }
    }
    
    //Only accept those that ALL types are invulnerable to.
    vector<Hazard*> invulnerabilities;
    for(auto& i : invInstances) {
        if(i.second == types.size()) {
            invulnerabilities.push_back(i.first);
        }
    }
    
    return invulnerabilities;
}


/**
 * @brief Given a child info block, returns the spawn info block that matches.
 *
 * @param type Mob type that owns the children and spawn blocks.
 * @param childInfo Child info to check.
 * @return The spawn info, or nullptr if not found.
 */
MobType::SpawnInfo* getSpawnInfoFromChildInfo(
    MobType* type, const MobType::Child* childInfo
) {
    forIdx(s, type->spawns) {
        if(type->spawns[s].name == childInfo->spawnName) {
            return &type->spawns[s];
        }
    }
    return nullptr;
}


/**
 * @brief Returns whether a given mob is in reach or out of reach of another,
 * given the positional and reach data.
 *
 * @param reachTPtr Pointer to the reach information.
 * @param distBetween Distance between the two mobs.
 * @param angleDiff Angle difference between the two mobs.
 * @return Whether it's in reach.
 */
bool isMobInReach(
    MobType::Reach* reachTPtr, const Distance& distBetween, Angle angleDiff
) {
    bool inReach =
        (
            distBetween <= reachTPtr->radius1 &&
            angleDiff <= reachTPtr->angle1 / 2.0
        );
    if(inReach) return true;
    inReach =
        (
            distBetween <= reachTPtr->radius2 &&
            angleDiff <= reachTPtr->angle2 / 2.0
        );
    return inReach;
}


#pragma endregion
