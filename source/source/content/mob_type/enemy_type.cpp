/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Enemy type class and enemy type-related functions.
 */

#include "enemy_type.hpp"

#include "../../core/misc_functions.hpp"
#include "../../util/string_utils.hpp"
#include "../mob_script/gen_mob_fsm.hpp"


/**
 * @brief Constructs a new enemy type object.
 */
EnemyType::EnemyType() :
    MobType(MOB_CATEGORY_ENEMIES) {
    
    targetType = MOB_TARGET_FLAG_ENEMY;
    huntableTargets =
        MOB_TARGET_FLAG_ENEMY |
        MOB_TARGET_FLAG_PLAYER;
    hurtableTargets =
        MOB_TARGET_FLAG_ENEMY |
        MOB_TARGET_FLAG_PLAYER |
        MOB_TARGET_FLAG_FRAGILE;
    startingTeam = MOB_TEAM_ENEMY_1;
    useDamageSquashAndStretch = true;
    
    AreaEditorProp aepBoss;
    aepBoss.name = "Boss";
    aepBoss.var = "boss";
    aepBoss.type = AEMP_TYPE_BOOL;
    aepBoss.defValue = "false";
    aepBoss.tooltip =
        "If this enemy should be considered a boss. "
        "Boss enemies will trigger boss music when nearby.";
    areaEditorProps.push_back(aepBoss);
}


/**
 * @brief Creates and adds carrying-related states to the FSM.
 * This should be called before any other states are loaded, since it is
 * using hardcoded state index numbers starting at 0, and trusts
 * that that will always be the case (i.e. loaded states would come after).
 */
void EnemyType::createAndAddCarryingStates() {
    EasyFsmCreator efc;
    
    efc.newState("carriable_waiting", ENEMY_EXTRA_STATE_CARRIABLE_WAITING); {
        efc.newEvent(FSM_EV_ON_ENTER); {
            efc.run(GenMobFsm::carryStopMove);
        }
        efc.newEvent(FSM_EV_CARRIER_ADDED); {
            efc.run(GenMobFsm::handleCarrierAdded);
        }
        efc.newEvent(FSM_EV_CARRIER_REMOVED); {
            efc.run(GenMobFsm::handleCarrierRemoved);
        }
        efc.newEvent(FSM_EV_CARRY_BEGIN_MOVE); {
            efc.run(GenMobFsm::carryGetPath);
            efc.changeState("carriable_moving");
        }
    }
    
    efc.newState("carriable_moving", ENEMY_EXTRA_STATE_CARRIABLE_MOVING); {
        efc.newEvent(FSM_EV_ON_ENTER); {
            efc.run(GenMobFsm::carryBeginMove);
        }
        efc.newEvent(FSM_EV_CARRIER_ADDED); {
            efc.run(GenMobFsm::handleCarrierAdded);
        }
        efc.newEvent(FSM_EV_CARRIER_REMOVED); {
            efc.run(GenMobFsm::handleCarrierRemoved);
        }
        efc.newEvent(FSM_EV_CARRY_STOP_MOVE); {
            efc.changeState("carriable_waiting");
        }
        efc.newEvent(FSM_EV_CARRY_BEGIN_MOVE); {
            efc.run(GenMobFsm::carryGetPath);
            efc.run(GenMobFsm::carryBeginMove);
        }
        efc.newEvent(FSM_EV_REACHED_DESTINATION); {
            efc.run(GenMobFsm::carryReachDestination);
        }
        efc.newEvent(FSM_EV_PATH_BLOCKED); {
            efc.changeState("carriable_stuck");
        }
        efc.newEvent(FSM_EV_PATHS_CHANGED); {
            efc.run(GenMobFsm::carryGetPath);
            efc.run(GenMobFsm::carryBeginMove);
        }
        efc.newEvent(FSM_EV_CARRY_DELIVERED); {
            efc.changeState("being_delivered");
        }
        efc.newEvent(FSM_EV_TOUCHED_BOUNCER); {
            efc.changeState("carriable_thrown");
        }
    }
    
    efc.newState("carriable_stuck", ENEMY_EXTRA_STATE_CARRIABLE_STUCK); {
        efc.newEvent(FSM_EV_ON_ENTER); {
            efc.run(GenMobFsm::carryBecomeStuck);
        }
        efc.newEvent(FSM_EV_CARRIER_ADDED); {
            efc.run(GenMobFsm::handleCarrierAdded);
        }
        efc.newEvent(FSM_EV_CARRIER_REMOVED); {
            efc.run(GenMobFsm::handleCarrierRemoved);
        }
        efc.newEvent(FSM_EV_CARRY_BEGIN_MOVE); {
            efc.run(GenMobFsm::carryStopBeingStuck);
            efc.run(GenMobFsm::carryGetPath);
            efc.changeState("carriable_moving");
        }
        efc.newEvent(FSM_EV_CARRY_STOP_MOVE); {
            efc.run(GenMobFsm::carryStopBeingStuck);
            efc.changeState("carriable_waiting");
        }
        efc.newEvent(FSM_EV_PATHS_CHANGED); {
            efc.run(GenMobFsm::carryStopBeingStuck);
            efc.run(GenMobFsm::carryGetPath);
            efc.changeState("carriable_moving");
        }
    }
    
    efc.newState("carriable_thrown", ENEMY_EXTRA_STATE_CARRIABLE_THROWN); {
        efc.newEvent(FSM_EV_LANDED); {
            efc.run(GenMobFsm::loseMomentum);
            efc.run(GenMobFsm::carryGetPath);
            efc.changeState("carriable_moving");
        }
    }
    
    efc.newState("being_delivered", ENEMY_EXTRA_STATE_BEING_DELIVERED); {
        efc.newEvent(FSM_EV_ON_ENTER); {
            efc.run(GenMobFsm::startBeingDelivered);
        }
        efc.newEvent(FSM_EV_TIMER); {
            efc.run(GenMobFsm::handleDelivery);
        }
    }
    
    
    vector<FsmStateDef*> newStates = efc.finish();
    scriptDef.fsm.states.insert(
        scriptDef.fsm.states.begin(),
        newStates.begin(), newStates.end()
    );
}


/**
 * @brief Loads properties from a data file.
 *
 * @param file File to read from.
 */
void EnemyType::loadCatProperties(DataNode* file) {
    ReaderSetter eRS(file);
    
    eRS.set("allow_ground_attacks", allowGroundAttacks);
    eRS.set("revive_time", reviveTime);
    eRS.set("pikmin_seeds", pikminSeeds);
    eRS.set("points", points);
}


/**
 * @brief Loads script data from the script's data file, before the script
 * proper is loaded.
 *
 * @param file File to read from.
 */
void EnemyType::loadCatScriptDataPre(DataNode* file) {
    MobType::loadCatScriptDataPre(file);
    createAndAddCarryingStates();
}
