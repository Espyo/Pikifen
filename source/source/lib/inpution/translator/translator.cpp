/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 *
 * === FILE DESCRIPTION ===
 * Source code for the Inpution middleware's translator.
 * Please read the included readme file.
 */

#include <algorithm>

#include "translator.hpp"


namespace Inpution {


/**
 * @brief Returns whether a bind's requirement modifiers are
 * currently being met.
 *
 * @param bind Bind to check.
 * @param modifiersHeld List of what action types are currently
 * held down. Since the list only needs to know about action
 * types registered as modifiers, you only need those in the list if
 * you want.
 * @return Whether they are met.
 */
bool Translator::areBindRequirementsMet(
    const Bind& bind, const vector<ActionTypeId>& modifiersHeld
) const {
    if(!bind.requireModifiers) return true;
    
    for(const auto& mod : modifiers) {
        bool modIsDown =
            std::find(
                modifiersHeld.begin(),
                modifiersHeld.end(),
                mod.first
            ) != modifiersHeld.end();
        bool needsDown =
            std::find(
                bind.modifiers.begin(),
                bind.modifiers.end(),
                mod.first
            ) != bind.modifiers.end();
            
        if(needsDown != modIsDown) return false;
    }
    
    return true;
}


/**
 * @brief Finds the first registered control bind for player 1 that matches
 * the requested action. Returns an empty bind if none is found.
 *
 * @param actionTypeId ID of the action type.
 * @return The bind.
 */
Bind Translator::findBind(const ActionTypeId actionTypeId) const {
    for(size_t b = 0; b < binds.size(); b++) {
        if(binds[b].actionTypeId == actionTypeId) {
            return binds[b];
        }
    }
    return Bind();
}


/**
 * @brief Finds all registered control binds for player 1 that match
 * the requested action. Returns an empty list if none is found.
 *
 * @param actionTypeId ID of the action type.
 * @return The list.
 */
vector<Bind> Translator::findBinds(const ActionTypeId actionTypeId) const {
    vector<Bind> result;
    for(size_t b = 0; b < binds.size(); b++) {
        if(binds[b].actionTypeId == actionTypeId) {
            result.push_back(binds[b]);
        }
    }
    return result;
}


/**
 * @brief Returns a list of action that happened as a result of
 * the given input.
 *
 * @param input The input.
 * @param modifiersHeld List of what action types are currently
 * held down. Since the list only needs to know about action
 * types registered as modifiers, you only need those in the list if
 * you want.
 * @return The actions.
 */
vector<BasicAction> Translator::getActionsFromInput(
    const Input& input, const vector<ActionTypeId>& modifiersHeld
) const {
    vector<BasicAction> actions;
    
    for(size_t b = 0; b < binds.size(); b++) {
        const Bind& bind = binds[b];
        if(!(bind.inputSource == input.source)) continue;
        if(!areBindRequirementsMet(bind, modifiersHeld)) continue;
        
        BasicAction newAction;
        newAction.actionTypeId = bind.actionTypeId;
        newAction.playerNr = bind.playerNr;
        newAction.value = input.value;
        actions.push_back(newAction);
    }
    
    return actions;
}


/**
 * @brief Returns whether there's any bind where the given input source
 * is bound to the given action type.
 *
 * @param inputSource The input source.
 * @param actionType The action type.
 * @return Whether a bind exists.
 */
bool Translator::isInputSourceBoundToActionType(
    const InputSource& inputSource, ActionTypeId actionTypeId
) const {
    for(size_t b = 0; b < binds.size(); b++) {
        if(
            binds[b].inputSource == inputSource &&
            binds[b].actionTypeId == actionTypeId
        ) {
            return true;
        }
    }
    return false;
}


/**
 * @brief Fully resets the translator's state
 * 
 * @return Whether the reset was successful.
 */
bool Translator::reset() {
    binds.clear();
    modifiers.clear();
    return true;
}


}
