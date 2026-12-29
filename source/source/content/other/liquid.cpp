/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Liquid class and liquid-related functions.
 */

#include "liquid.hpp"

#include "../../content/other/status.hpp"
#include "../../core/game.hpp"
#include "../../core/load.hpp"
#include "../../core/misc_functions.hpp"
#include "../../core/misc_structs.hpp"
#include "../../util/string_utils.hpp"


using std::string;
using std::vector;


namespace LIQUID {

//Liquids drain for this long.
const float DRAIN_DURATION = 2.0f;

//How opaque the sheet of ice is [0 - 1].
const float FREEZING_ALPHA = 0.8f;

//How long the just-frozen flash effect lasts for.
const float FREEZING_EFFECT_DURATION = 0.3f;

//Multiply the liquid's surface area by this to get the freezing point.
const float FREEZING_POINT_AREA_MULT = 0.0003f;

//Sectors can have a var with this name to control the freezing point.
const string FREEZING_POINT_SECTOR_VAR = "freezing_point";

//Frozen liquids should show up as cracked for this long.
const float THAW_CRACKED_DURATION = 4.0f;

//Liquids thaw from being frozen for this long.
const float THAW_DURATION = 8.0f;

//How long the thawing transparency effect lasts for.
const float THAW_EFFECT_DURATION = 0.1f;

}


/**
 * @brief Constructs a new liquid object.
 *
 * @param hazard Hazard that brought this liquid about.
 * @param sectors List of sectors that contain this liquid.
 */
Liquid::Liquid(Hazard* hazard, const vector<Sector*>& sectors) :
    hazard(hazard),
    sectors(sectors) {
    
    if(!hazard->associatedLiquid) {
        hazard = nullptr;
    }
    
    if(hazard->associatedLiquid->canFreeze) {
        bool freezingPointFromVars = false;
        size_t highestVarValue = 0;
        float totalSurfaceArea = 0.0f;
        
        forIdx(s, sectors) {
            totalSurfaceArea += sectors[s]->surfaceArea;
            if(!sectors[s]->varsStr.empty()) {
                ScriptVarManager vars(sectors[s]->varsStr);
                size_t value = 0;
                if(vars.getValue(LIQUID::FREEZING_POINT_SECTOR_VAR, value)) {
                    freezingPointFromVars = true;
                    highestVarValue = std::max(highestVarValue, value);
                }
            }
        }
        
        if(freezingPointFromVars && highestVarValue > 0) {
            freezingPoint = highestVarValue;
        } else {
            freezingPoint =
                roundToNearestMultipleOf(
                    totalSurfaceArea * LIQUID::FREEZING_POINT_AREA_MULT, 5
                );
        }
    }
}


/**
 * @brief Destroys the liquid object.
 */
Liquid::~Liquid() {
    if(chillFraction) delete chillFraction;
}


/**
 * @brief Changes the hazard of all its sectors.
 *
 * @param hPtr New hazard, or nullptr to remove.
 */
void Liquid::changeSectorsHazard(Hazard* hPtr) {
    forIdx(s, sectors) {
        Sector* sPtr = sectors[s];
        sPtr->hazard = hPtr;
        game.states.gameplay->pathMgr.handleSectorHazardChange(sPtr);
        
        unordered_set<Vertex*> sectorVertexes;
        forIdx(e, sPtr->edges) {
            sectorVertexes.insert(sPtr->edges[e]->vertexes[0]);
            sectorVertexes.insert(sPtr->edges[e]->vertexes[1]);
        }
        updateOffsetEffectCaches(
            game.liquidLimitEffectCaches,
            sectorVertexes,
            doesEdgeHaveLiquidLimit,
            getLiquidLimitLength,
            getLiquidLimitColor
        );
    }
}


/**
 * @brief Returns the alpha the liquid should render at, based on how and if
 * it is draining.
 */
float Liquid::getDrainAlpha() const {
    switch(state) {
    case LIQUID_STATE_DRAINING:
        return 1.0f - (stateTime / LIQUID::DRAIN_DURATION);
    case LIQUID_STATE_GONE:
    case LIQUID_STATE_FROZEN:
    case LIQUID_STATE_THAWING:
        return 0.0f;
    case LIQUID_STATE_NORMAL:
        return 1.0f;
    }
    return 1.0f;
}


/**
 * @brief Returns the center point of the entire liquid.
 */
Point Liquid::getCenter() const {
    RectCorners corners = RectCorners::readyForSearch;
    
    forIdx(s, sectors) {
        updateMinCoords(corners.tl, sectors[s]->bBox.tl);
        updateMaxCoords(corners.br, sectors[s]->bBox.br);
    }
    
    return rectCornersToRect(corners).center;
}


/**
 * @brief Returns the hotspot of where the chilliness GUI and sounds
 * should be.
 *
 * @return The spot.
 */
Point Liquid::getChillHotspot() const {
    if(lastFirstChillingMobPos.x != FLT_MAX) {
        return
            Point(
                lastFirstChillingMobPos.x,
                lastFirstChillingMobPos.y -
                game.config.pikmin.standardRadius *  2.0f
            );
    }
    
    if(lastCursorPos.x != FLT_MAX) {
        return
            Point(
                lastCursorPos.x,
                lastCursorPos.y - 32.0f
            );
    }
    
    return getCenter();
}


/**
 * @brief Returns the leader cursor coordinates that are on the liquid.
 * If no leader cursor is on the liquid, returns FLT_MAX.
 *
 * @return The coordinates.
 */
Point Liquid::getCursorOn() const {
    Point cursorPos(FLT_MAX);
    forIdx(p, game.states.gameplay->players) {
        Player& player = game.states.gameplay->players[p];
        Pikmin* throwee = nullptr;
        if(!player.leaderCursorSector) continue;
        if(player.leaderCursorSector->liquid != this) continue;
        if(!player.leaderPtr) continue;
        if(!player.leaderPtr->throwee) continue;
        if(
            player.leaderPtr->throwee->type->category->id ==
            MOB_CATEGORY_PIKMIN
        ) {
            throwee = (Pikmin*) player.leaderPtr->throwee;
        }
        if(!throwee) continue;
        if(!throwee->pikType->chillsLiquids) continue;
        
        cursorPos = player.leaderCursorWorld;
    }
    return cursorPos;
}


/**
 * @brief Returns a list of all mobs currently on the liquid.
 *
 * @return The list.
 */
vector<Mob*> Liquid::getMobsOn() const {
    vector<Mob*> result;
    forIdx(m, game.states.gameplay->mobs.all) {
        Mob* mPtr = game.states.gameplay->mobs.all[m];
        forIdx(s, sectors) {
            if(
                mPtr->groundSector == sectors[s] &&
                mPtr->bottomZ <= mPtr->groundSector->floorZ
            ) {
                result.push_back(mPtr);
                break;
            }
        }
    }
    return result;
}


/**
 * @brief Returns whether the liquid is currently frozen.
 *
 * @param thawAlpha If it's just about to thaw, the alpha of the ice
 * is returned here [0 - 1]. Otherwise, 0 is returned.
 * @param flashAlpha If it's just been frozen, the alpha of the white flash
 * is returned here [0 - 1]. Otherwise, 0 is returned.
 * @param cracked If it's getting close to thawing, true is returned here so
 * the ice texture can be drawn cracked. Otherwise, false is returned.
 * @return Whether it is frozen.
 */
bool Liquid::isFrozen(
    float* thawAlpha, float* flashAlpha, bool* cracked
) const {
    *thawAlpha = 0.0f;
    *flashAlpha = 0.0f;
    *cracked = false;
    
    if(freezingPoint == 0) return false;
    
    if(state == LIQUID_STATE_THAWING) {
        float timeLeft = LIQUID::THAW_DURATION - stateTime;
        if(timeLeft < LIQUID::THAW_EFFECT_DURATION) {
            *thawAlpha = timeLeft / LIQUID::THAW_EFFECT_DURATION;
        }
        if(timeLeft < LIQUID::THAW_CRACKED_DURATION) {
            *cracked = true;
        }
        return true;
    }
    if(state == LIQUID_STATE_FROZEN) {
        if(stateTime < LIQUID::FREEZING_EFFECT_DURATION) {
            *flashAlpha =
                1.0f - (stateTime / LIQUID::FREEZING_EFFECT_DURATION);
        }
        return true;
    }
    
    return false;
}


/**
 * @brief Sets the liquid's state.
 *
 * @param newState The new state.
 */
void Liquid::setState(LIQUID_STATE newState) {
    state = newState;
    stateTime = 0.0f;
}


/**
 * @brief Starts the draining process.
 *
 * @return Whether it could start draining.
 */
bool Liquid::startDraining() {
    if(state == LIQUID_STATE_GONE) return false;
    if(state == LIQUID_STATE_DRAINING) return false;
    setState(LIQUID_STATE_DRAINING);
    chillAmount = 0;
    return true;
}


/**
 * @brief Ticks time by one frame of logic.
 *
 * @param deltaT How long the frame's tick is, in seconds.
 */
void Liquid::tick(float deltaT) {
    stateTime += deltaT;
    
    //Process timer-based states.
    switch(state) {
    case LIQUID_STATE_DRAINING: {
        if(stateTime >= LIQUID::DRAIN_DURATION) {
            setState(LIQUID_STATE_GONE);
            changeSectorsHazard(nullptr);
        }
        break;
        
    } case LIQUID_STATE_THAWING: {
        if(stateTime >= LIQUID::THAW_DURATION) {
            setState(LIQUID_STATE_NORMAL);
            changeSectorsHazard(hazard);
            game.audio.addNewPosSoundSource(
                game.sysContent.sndFrozenLiquidThaw,
                getChillHotspot(), false,
            { .speedDeviation = 0.1f }
            );
            freezeCaughtMobs.clear();
        }
        if(
            passedBy(
                stateTime - deltaT, stateTime, LIQUID::THAW_CRACKED_DURATION
            )
        ) {
            game.audio.addNewPosSoundSource(
                game.sysContent.sndFrozenLiquidCrack,
                getChillHotspot(), false,
            { .speedDeviation = 0.1f }
            );
        }
        break;
    } default: {
        break;
    }
    }
    
    //Apply a status to any mobs that got caught.
    forIdx(m, freezeCaughtMobs) {
        Mob* mPtr = freezeCaughtMobs[m];
        
        bool mustRemove = false;
        if(!isInContainer(game.states.gameplay->mobs.all, mPtr)) {
            mustRemove = true;
        }
        if(mPtr->health <= 0.0f) {
            mustRemove = true;
        }
        
        if(mustRemove) {
            eraseInVector(freezeCaughtMobs, m);
            m--;
            continue;
        }
        
        mPtr->handleStatusSource(
            hazard->associatedLiquid->freezeMobStatus,
            false, true, nullptr, 1.0f, true
        );
    }
    
    //Tick chill.
    if(freezingPoint != 0) {
        Point cursorPos = getCursorOn();
        vector<Mob*> mobsOn = getMobsOn();
        size_t chillingMobs = 0;
        Point firstChillingMobPos(FLT_MAX);
        forIdx(m, mobsOn) {
            if(mobsOn[m]->type->category->id == MOB_CATEGORY_PIKMIN) {
                Pikmin* pikPtr = (Pikmin*) mobsOn[m];
                if(pikPtr->pikType->chillsLiquids) {
                    chillingMobs++;
                    firstChillingMobPos = pikPtr->center;
                }
            }
        }
        
        updateChill(chillingMobs, mobsOn);
        
        if(
            lastFirstChillingMobPos.x == FLT_MAX &&
            firstChillingMobPos.x != FLT_MAX
        ) {
            lastFirstChillingMobPos = firstChillingMobPos;
        }
        if(
            cursorPos.x != FLT_MAX
        ) {
            lastCursorPos = cursorPos;
        }
        
        //Update chill fraction.
        bool mustShowFraction = chillAmount > 0.0f || cursorPos.x != FLT_MAX;
        
        if(mustShowFraction && !chillFraction) {
            chillFraction = new InWorldFraction();
            chillFraction->bmpIcon = game.sysContent.bmpChill;
        } else if(!mustShowFraction && chillFraction) {
            chillFraction->startFadingOut();
        }
        
        if(chillFraction) {
            chillFraction->setColor(
                chillAmount >= freezingPoint ?
                game.config.aestheticGen.carryingColorMove :
                game.config.aestheticGen.carryingColorStop
            );
            chillFraction->setRequirementNumber(freezingPoint);
            chillFraction->setValueNumber(chillAmount);
            chillFraction->setNoMobPos(getChillHotspot());
            chillFraction->tick(deltaT);
            if(chillFraction->toDelete) {
                delete chillFraction;
                chillFraction = nullptr;
            }
        }
        
        if(!chillFraction) {
            lastFirstChillingMobPos.x = FLT_MAX;
            lastCursorPos.x = FLT_MAX;
        }
    }
}


/**
 * @brief Updates the chill amount to the new amount, and starts freezing or
 * thawing if necessary.
 *
 * @param newAmount The new amount.
 * @param mobsOn Mobs currently on the liquid.
 */
void Liquid::updateChill(
    size_t newAmount, const vector<Mob*>& mobsOn
) {
    if(!hazard) return;
    if(!hazard->associatedLiquid->canFreeze) return;
    if(freezingPoint == 0) return;
    if(chillAmount == newAmount) return;
    
    switch(state) {
    case LIQUID_STATE_NORMAL: {
        if(newAmount >= freezingPoint) {
            setState(LIQUID_STATE_FROZEN);
            game.audio.addNewPosSoundSource(
                game.sysContent.sndFrozenLiquid,
                getChillHotspot(), false,
            { .speedDeviation = 0.1f }
            );
            changeSectorsHazard(nullptr);
            if(hazard->associatedLiquid->freezeMobStatus) {
                freezeCaughtMobs = mobsOn;
            }
        }
        break;
    } case LIQUID_STATE_GONE:
    case LIQUID_STATE_DRAINING: {
        return;
        break;
    } case LIQUID_STATE_FROZEN: {
        if(newAmount < freezingPoint) {
            setState(LIQUID_STATE_THAWING);
        }
        break;
    } case LIQUID_STATE_THAWING: {
        if(newAmount >= freezingPoint) {
            setState(LIQUID_STATE_FROZEN);
            game.audio.addNewPosSoundSource(
                game.sysContent.sndFrozenLiquid,
                getChillHotspot(), false,
            { .speedDeviation = 0.1f }
            );
        }
        break;
    }
    }
    
    chillAmount = newAmount;
}


/**
 * @brief Loads liquid data from a data node.
 *
 * @param node Data node to load from.
 * @param level Level to load at.
 */
void LiquidType::loadFromDataNode(DataNode* node, CONTENT_LOAD_LEVEL level) {
    //Content metadata.
    loadMetadataFromDataNode(node);
    
    //Standard data.
    ReaderSetter lRS(node);
    string freezeMobStatusStr;
    string frozenTextureStr;
    string frozenCrackedTextureStr;
    string overlayTextureStr;
    DataNode* freezeMobStatusNode = nullptr;
    DataNode* frozenTextureNode = nullptr;
    DataNode* frozenCrackedTextureNode = nullptr;
    DataNode* overlayTextureNode = nullptr;

    lRS.set("animation_speed", animSpeed);
    lRS.set("body_color", bodyColor);
    lRS.set("can_freeze", canFreeze);
    lRS.set("freeze_mob_status", freezeMobStatusStr, &freezeMobStatusNode);
    lRS.set("frozen_texture", frozenTextureStr, &frozenTextureNode);
    lRS.set("frozen_cracking_texture", frozenCrackedTextureStr, &frozenCrackedTextureNode);
    lRS.set("distortion_amount", distortionAmount);
    lRS.set("distortion_density", distortionDensity);
    lRS.set("overlay_texture", overlayTextureStr, &overlayTextureNode);
    lRS.set("overlay_scale", overlayScale);
    lRS.set("overlay_scroll_speed", overlayScrollSpeed);
    lRS.set("overlay_tint", overlayTint);
    lRS.set("radar_color", radarColor);
    lRS.set("shine_color", shineColor);
    lRS.set("shine_max_threshold", shineMaxThreshold);
    lRS.set("shine_min_threshold", shineMinThreshold);
    
    if(freezeMobStatusNode) {
        auto s = game.content.statusTypes.list.find(freezeMobStatusStr);
        if(s != game.content.statusTypes.list.end()) {
            freezeMobStatus = s->second;
        } else {
            game.log.write(
                LOG_LEVEL_ERROR,
                "Unknown status type \"" + freezeMobStatusStr + "\"!",
                freezeMobStatusNode
            );
        }
    }

    if(level >= CONTENT_LOAD_LEVEL_EDITOR) {
        if(overlayTextureNode) {
            overlayTextureBmp =
                game.content.bitmaps.list.get(
                    overlayTextureStr, overlayTextureNode
                );
        }
    }
    if(level >= CONTENT_LOAD_LEVEL_FULL) {
        if(frozenTextureNode) {
            frozenTextureBmp =
                game.content.bitmaps.list.get(
                    frozenTextureStr, frozenTextureNode
                );
        }
        if(frozenCrackedTextureNode) {
            frozenCrackedTextureBmp =
                game.content.bitmaps.list.get(
                    frozenCrackedTextureStr, frozenCrackedTextureNode
                );
        }
    }
}
