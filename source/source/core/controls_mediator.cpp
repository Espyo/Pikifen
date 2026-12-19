/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Control-related functions.
 */

#include <algorithm>
#include <typeinfo>

#define ALLEGRO_UNSTABLE
#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>

#include "controls_mediator.hpp"

#include "../game_state/gameplay/gameplay.hpp"
#include "../lib/easy_analog_cleaner/easy_analog_cleaner.hpp"
#include "../util/general_utils.hpp"
#include "../util/string_utils.hpp"
#include "const.hpp"
#include "drawing.hpp"
#include "game.hpp"
#include "misc_functions.hpp"


/**
 * @brief Returns whether the action queue contains an action of the given
 * action type.
 *
 * @param actionTypeId Action type to check.
 * @param playerNrFilter Player number to filter by, or
 * Inpution::PLAYER_FILTER_ANY to match any player number.
 * @return Whether it contains.
 */
bool ControlsMediator::actionQueueContains(
    PLAYER_ACTION_TYPE actionTypeId, int playerNrFilter
) const {
    return mgr.actionQueueContains(actionTypeId, playerNrFilter);
}


/**
 * @brief Returns the next action in this frame's action queue,
 * given the current iterator.
 *
 * @param outAction If there is any, the next action is returned here.
 * @return Whether there is any next action.
 */
bool ControlsMediator::getNextAction(Inpution::Action* outAction) {
    return mgr.getNextActionInQueue(outAction);
}


/**
 * @brief Resets the action queue iterator.
 */
void ControlsMediator::resetActionQueueIterator() {
    mgr.resetActionQueueIterator();
}


/**
 * @brief Returns whether the given action types have any binds where any of
 * them end up sharing an input source with another one.
 *
 * @param actionTypes List of action types to check.
 * @return Whether there's any sharing.
 */
bool ControlsMediator::actionTypesShareInputSource(
    const vector<PLAYER_ACTION_TYPE> actionTypes
) const {
    vector<Inpution::ActionTypeId> actionTypes2;
    forIdx(t, actionTypes) {
        actionTypes2.push_back(actionTypes[t]);
    }
    return mgr.actionTypesShareInputSource(actionTypes2);
}


/**
 * @brief Creates and adds a new player action to the list.
 *
 * @param id Its ID.
 * @param category Its category.
 * @param name Its name.
 * @param description Its description.
 * @param internalName The name of its property in the options file.
 * @param defaultBindStr String representing of this action's default
 * control bind.
 * @param valueType Type of value an action can have.
 * @param autoRepeat Auto-repeat threshold.
 * @param reinsertionTTL Time to live when reinserted into the queue.
 * @param freezable If true, its value can be frozen between game states.
 * @param recommended If true, it's recommended that this action has at least
 * one bind.
 */
void ControlsMediator::addNewActionType(
    PLAYER_ACTION_TYPE id, PLAYER_ACTION_CAT category,
    const string& name, const string& description, const string& internalName,
    const string& defaultBindStr, Inpution::ACTION_VALUE_TYPE valueType,
    float autoRepeat, float reinsertionTTL, bool freezable, bool recommended
) {
    PlayerActionType a;
    a.id = id;
    a.category = category;
    a.name = name;
    a.description = description;
    a.internalName = internalName;
    a.defaultBindStr = defaultBindStr;
    a.valueType = valueType;
    a.autoRepeat = autoRepeat;
    a.reinsertionTTL = reinsertionTTL;
    a.freezable = freezable;
    a.recommended = recommended;
    
    playerActionTypes.push_back(a);
    mgr.actionTypes[id] = a;
}


/**
 * @brief Registers a new modifier, for any binds that want modifiers.
 *
 * @param id ID of the modifier.
 * @param source Input source of the modifier.
 */
void ControlsMediator::addNewModifier(
    Inpution::ActionTypeId id, const Inpution::InputSource& source
) {
    mgr.translator.modifiers[id] = source;
}


/**
 * @brief Returns the parsed input from an Allegro key char event.
 * This is not handled in allegroEventToInput since we don't want both a
 * key down event and a key char event to result in an input.
 *
 * @param ev The Allegro event.
 * @return The input.
 * If this event does not pertain to any valid input, an input of type
 * INPUT_SOURCE_TYPE_NONE is returned.
 */
Inpution::Input ControlsMediator::allegroCharEventToInput(
    const ALLEGRO_EVENT& ev
) const {
    Inpution::Input input;
    
    switch(ev.type) {
    case ALLEGRO_EVENT_KEY_CHAR: {
        input.source.type = Inpution::INPUT_SOURCE_TYPE_KEYBOARD_KEY;
        input.source.buttonNr = ev.keyboard.keycode;
        input.value = 1;
        break;
    }
    }
    
    return input;
}


/**
 * @brief Returns the parsed input from an Allegro event.
 * For Allegro key char events, see allegroCharEventToInput.
 *
 * @param ev The Allegro event.
 * @return The input.
 * If this event does not pertain to any valid input, an input of type
 * INPUT_SOURCE_TYPE_NONE is returned.
 */
Inpution::Input ControlsMediator::allegroEventToInput(
    const ALLEGRO_EVENT& ev
) const {
    Inpution::Input input;
    
    switch(ev.type) {
    case ALLEGRO_EVENT_KEY_DOWN:
    case ALLEGRO_EVENT_KEY_UP: {
        input.source.type = Inpution::INPUT_SOURCE_TYPE_KEYBOARD_KEY;
        input.source.buttonNr = ev.keyboard.keycode;
        input.value = (ev.type == ALLEGRO_EVENT_KEY_DOWN) ? 1 : 0;
        break;
        
    } case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
    case ALLEGRO_EVENT_MOUSE_BUTTON_UP: {
        input.source.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_BUTTON;
        input.source.buttonNr = ev.mouse.button;
        input.value = (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) ? 1 : 0;
        break;
        
    } case ALLEGRO_EVENT_MOUSE_AXES: {
        if(ev.mouse.dz > 0) {
            input.source.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_UP;
            input.value = ev.mouse.dz;
        } else if(ev.mouse.dz < 0) {
            input.source.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_DOWN;
            input.value = -ev.mouse.dz;
        } else if(ev.mouse.dw > 0) {
            input.source.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_RIGHT;
            input.value = ev.mouse.dw;
        } else if(ev.mouse.dw < 0) {
            input.source.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_LEFT;
            input.value = -ev.mouse.dw;
        }
        break;
        
    } case ALLEGRO_EVENT_JOYSTICK_BUTTON_DOWN:
    case ALLEGRO_EVENT_JOYSTICK_BUTTON_UP: {
        input.source.type = Inpution::INPUT_SOURCE_TYPE_CONTROLLER_BUTTON;
        input.source.deviceNr =
            (int) game.hardware.getControllerNr(ev.joystick.id);
        input.source.buttonNr = ev.joystick.button;
        input.value = (ev.type == ALLEGRO_EVENT_JOYSTICK_BUTTON_DOWN) ? 1 : 0;
        break;
        
    } case ALLEGRO_EVENT_JOYSTICK_AXIS: {
        //Figure out what type of analog this is.
        input.source.type = Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_POS;
        input.source.deviceNr =
            (int) game.hardware.getControllerNr(ev.joystick.id);
        input.source.stickNr = ev.joystick.stick;
        input.source.axisNr = ev.joystick.axis;
        input.source = game.hardware.sanitizeStick(input.source);
        
        if(
            input.source.type ==
            Inpution::INPUT_SOURCE_TYPE_CONTROLLER_ANALOG_BUTTON
        ) {
            input.value = ev.joystick.pos;
        } else {
            if(ev.joystick.pos >= 0.0f) {
                input.source.type =
                    Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_POS;
                input.value = ev.joystick.pos;
            } else {
                input.source.type =
                    Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_NEG;
                input.value = -ev.joystick.pos;
            }
        }
        break;
    }
    }
    
    return input;
}


/**
 * @brief Returns the array of registered bind.
 *
 * @return The binds.
 */
vector<Inpution::Bind>& ControlsMediator::getBinds() {
    return mgr.translator.binds;
}


/**
 * @brief Resets the state to reinitialize.
 */
void ControlsMediator::cleanup() {
    releaseEverything();
    playerActionTypes.clear();
    getBinds().clear();
}


/**
 * @brief Finds the first registered control bind for player 1 that matches
 * the requested action. Returns an empty bind if none is found.
 *
 * @param actionTypeId ID of the action type.
 * @return The bind.
 */
Inpution::Bind ControlsMediator::findBind(
    const PLAYER_ACTION_TYPE actionTypeId
) const {
    return mgr.translator.findBind(actionTypeId);
}


/**
 * @brief Finds the first registered control bind for player 1 that matches
 * the requested action. Returns an empty bind if none is found.
 *
 * @param actionTypeName Name of the action type.
 * @return The bind.
 */
Inpution::Bind ControlsMediator::findBind(
    const string& actionTypeName
) const {
    forIdx(b, playerActionTypes) {
        if(playerActionTypes[b].internalName == actionTypeName) {
            return findBind(playerActionTypes[b].id);
        }
    }
    return Inpution::Bind();
}


/**
 * @brief Finds all registered control binds for player 1 that match
 * the requested action. Returns an empty list if none is found.
 *
 * @param actionTypeId ID of the action type.
 * @return The list.
 */
vector<Inpution::Bind> ControlsMediator::findBinds(
    const PLAYER_ACTION_TYPE actionTypeId
) const {
    return mgr.translator.findBinds(actionTypeId);
}


/**
 * @brief Finds all registered control binds for player 1 that match
 * the requested action. Returns an empty list if none is found.
 *
 * @param actionTypeName Name of the action type.
 * @return The list.
 */
vector<Inpution::Bind> ControlsMediator::findBinds(
    const string& actionTypeName
) const {
    forIdx(b, playerActionTypes) {
        if(playerActionTypes[b].internalName == actionTypeName) {
            return findBinds(playerActionTypes[b].id);
        }
    }
    return vector<Inpution::Bind>();
}


/**
 * @brief Returns a reference to the queue of actions for this frame.
 *
 * @return The queue.
 */
vector<Inpution::Action>& ControlsMediator::getActionQueue() {
    return mgr.actionQueue;
}


/**
 * @brief Returns a registered type, given its ID.
 *
 * @param id ID of the player action.
 * @return The type, or an empty type on failure.
 */
PlayerActionType ControlsMediator::getActionTypeById(
    PLAYER_ACTION_TYPE id
) const {
    forIdx(b, playerActionTypes) {
        if(playerActionTypes[b].id == id) {
            return playerActionTypes[b];
        }
    }
    return PlayerActionType();
}


/**
 * @brief Returns a player action type's ID given its internal name.
 * For this, it checks the list of registered player action types.
 *
 * @param iName The internal name.
 * @return The ID, or PLAYER_ACTION_TYPE_NONE if not found.
 */
PLAYER_ACTION_TYPE ControlsMediator::getActionTypeByIName(
    const string& iName
) const {
    forIdx(b, playerActionTypes) {
        if(playerActionTypes[b].internalName == iName) {
            return playerActionTypes[b].id;
        }
    }
    return PLAYER_ACTION_TYPE_NONE;
}


/**
 * @brief Returns the current list of registered player action types.
 *
 * @return The types.
 */
const vector<PlayerActionType>
& ControlsMediator::getAllActionTypes() const {
    return playerActionTypes;
}


/**
 * @brief Returns whether there's any bind where the given input source
 * is bound to the given action type.
 *
 * @param inputSource The input source.
 * @param actionType The action type.
 * @return Whether a bind exists.
 */
bool ControlsMediator::getInputSourceIsBoundToActionType(
    const Inpution::InputSource& inputSource, PLAYER_ACTION_TYPE actionTypeId
) const {
    return
        mgr.translator.isInputSourceBoundToActionType(
            inputSource, actionTypeId
        );
}


/**
 * @brief Returns the current input value of a given action type.
 *
 * @param playerActionTypeId Action type to use.
 * @param playerNr The player.
 * @return The value.
 */
float ControlsMediator::getValueOfActionType(
    PLAYER_ACTION_TYPE playerActionTypeId, int playerNr
) const {
    return mgr.getValue((Inpution::ActionTypeId) playerActionTypeId, playerNr);
}


/**
 * @brief Returns the current value of an input source.
 *
 * @param source The source.
 * @return The value, or 0.0f if not found.
 */
float ControlsMediator::getValueOfInputSource(
    const Inpution::InputSource& source
) const {
    return mgr.getInputSourceValue(source);
}


/**
 * @brief Handles an Allegro event related to user input.
 *
 * @param ev The Allegro event.
 * @return Whether the event was handled.
 */
bool ControlsMediator::handleAllegroInputEvent(const ALLEGRO_EVENT& ev) {
    Inpution::Input input = allegroEventToInput(ev);
    
    if(input.source.type == Inpution::INPUT_SOURCE_TYPE_NONE) {
        //Nothing to do.
        return false;
        
    } else if(
        input.source.type == Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_NEG ||
        input.source.type == Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_POS
    ) {
        //Analog stick. We need to clean it up, then send two inputs,
        //one for each axis. We're assuming axis 0 is horizontal and 1 vertical.
        auto& rawStick =
            rawSticks[input.source.deviceNr][input.source.stickNr];
            
        rawStick[input.source.axisNr] =
            input.source.type ==
            Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_POS ?
            input.value :
            -input.value;
            
        float stickCoords[2] = { rawStick[0], rawStick[1] };
        
        EasyAnalogCleaner::Settings cleanupSettings;
        cleanupSettings.deadzones.radial.inner =
            game.options.advanced.joystickMinDeadzone;
        cleanupSettings.deadzones.radial.outer =
            game.options.advanced.joystickMaxDeadzone;
        EasyAnalogCleaner::clean(stickCoords, cleanupSettings);
        
        for(size_t a = 0; a < 2; a++) {
            Inpution::Input axisInput = input;
            axisInput.source.type =
                stickCoords[a] > 0.0f ?
                Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_POS :
                Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_NEG;
            axisInput.source.axisNr = (int) a;
            axisInput.value = fabs(stickCoords[a]);
            mgr.handleInput(axisInput);
        }
        
        return true;
        
    } else if(
        input.source.type ==
        Inpution::INPUT_SOURCE_TYPE_CONTROLLER_ANALOG_BUTTON
    ) {
        //Analog button. We need to clean it up first.
        EasyAnalogCleaner::Settings cleanupSettings;
        cleanupSettings.deadzones.button.unpressed =
            game.options.advanced.joystickMinDeadzone;
        cleanupSettings.deadzones.button.pressed =
            game.options.advanced.joystickMaxDeadzone;
        EasyAnalogCleaner::cleanButton(&input.value, cleanupSettings);
        mgr.handleInput(input);
        
        return true;
        
    } else {
        //We've got the final input from allegroEventToInput(). Send it.
        mgr.handleInput(input);
        return true;
        
    }
    
    return false;
}


/**
 * @brief Ignores actions for one frame. Stops ignoring at the end of the frame.
 */
void ControlsMediator::ignoreActionsForOneFrame() {
    mgr.actionIgnoringFrames = 1;
}


/**
 * @brief Ignores actions that can close menus. This stops them from bleeding
 * from the closed menu into gameplay.
 */
void ControlsMediator::ignoreMenuCloseActions() {
    //Ignore the actions that directly close menus, if any.
    mgr.preventActionLeak(PLAYER_ACTION_TYPE_PAUSE);
    mgr.preventActionLeak(PLAYER_ACTION_TYPE_MENU_OK);
    mgr.preventActionLeak(PLAYER_ACTION_TYPE_MENU_BACK);
    
    //Ignore the mouse click used to close a menu, if any.
    Inpution::InputSource lmb;
    lmb.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_BUTTON;
    lmb.buttonNr = 1;
    startIgnoringInputSource(lmb, true);
}


/**
 * @brief Creates a string that represents an input.
 * Ignores the player number.
 *
 * @param s Input source to read from.
 * @return The string, or an empty string on error.
 */
string ControlsMediator::inputSourceToStr(
    const Inpution::InputSource& s
) const {
    switch(s.type) {
    case Inpution::INPUT_SOURCE_TYPE_KEYBOARD_KEY: {
        return "k_" + i2s(s.buttonNr);
    } case Inpution::INPUT_SOURCE_TYPE_MOUSE_BUTTON: {
        return "mb_" + i2s(s.buttonNr);
    } case Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_UP: {
        return "mwu";
    } case Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_DOWN: {
        return "mwd";
    } case Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_LEFT: {
        return "mwl";
    } case Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_RIGHT: {
        return "mwr";
    } case Inpution::INPUT_SOURCE_TYPE_CONTROLLER_BUTTON: {
        return "jb_" + i2s(s.deviceNr) + "_" + i2s(s.buttonNr);
    } case Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_POS: {
        return
            "jap_" + i2s(s.deviceNr) +
            "_" + i2s(s.stickNr) + "_" + i2s(s.axisNr);
    } case Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_NEG: {
        return
            "jan_" + i2s(s.deviceNr) +
            "_" + i2s(s.stickNr) + "_" + i2s(s.axisNr);
    } case Inpution::INPUT_SOURCE_TYPE_CONTROLLER_ANALOG_BUTTON: {
        return
            "jab_" + i2s(s.deviceNr) +
            "_" + i2s(s.stickNr) + "_" + i2s(s.axisNr);
    } default: {
        return "";
    }
    }
}


/**
 * @brief Loads a list of binds from a data node. Binds are formatted like so:
 * "<action type>=<input 1>;<input 2>;<...>"
 *
 * @param node The node.
 * @param playerNr Player number.
 */
void ControlsMediator::loadBindsFromDataNode(
    DataNode* node, unsigned char playerNr
) {
    const vector<PlayerActionType>& playerActionTypes =
        getAllActionTypes();
        
    forIdx(a, playerActionTypes) {
        string actionTypeName = playerActionTypes[a].internalName;
        if(actionTypeName.empty()) continue;
        
        DataNode* bindNode = node->getChildByName(actionTypeName);
        vector<string> inputs = semicolonListToVector(bindNode->value);
        
        forIdx(c, inputs) {
            Inpution::InputSource inputSource = strToInputSource(inputs[c]);
            if(inputSource.type == Inpution::INPUT_SOURCE_TYPE_NONE) continue;
            
            Inpution::Bind newBind;
            newBind.actionTypeId = playerActionTypes[a].id;
            newBind.playerNr = playerNr;
            newBind.inputSource = inputSource;
            getBinds().push_back(newBind);
        }
    }
}


/**
 * @brief Begins a new frame.
 *
 * @param deltaT How much time has passed since the last frame.
 */
void ControlsMediator::newFrame(float deltaT) {
    mgr.newFrame(deltaT);
}


/**
 * @brief Reinserts an action into the queue, decreasing its time-to-live.
 *
 * @param action The action.
 */
void ControlsMediator::reinsertAction(const Inpution::Action& action) {
    mgr.reinsertAction(action);
}


/**
 * @brief Releases all player inputs. Basically, set all of their values to 0.
 * Useful for when the game state is changed, or the window is out of focus.
 */
void ControlsMediator::releaseEverything() {
    al_clear_keyboard_state(game.display);
    mgr.releaseEverything();
}


/**
 * @brief Acts as if the given input source has been released by the player.
 *
 * @param actionType The action.
 * @param playerNrFilter Player number to filter by, or PLAYER_FILTER_ANY
 * to match any player number.
 */
void ControlsMediator::releaseInput(
    const Inpution::InputSource& inputSource
) {
    mgr.releaseInput(inputSource);
}


/**
 * @brief Acts as if all input sources bound to the given action
 * have been released by the player.
 *
 * @param actionType The action.
 * @param playerNrFilter Player number to filter by, or PLAYER_FILTER_ANY
 * to match any player number.
 */
void ControlsMediator::releaseInputs(
    PLAYER_ACTION_TYPE actionType, int playerNrFilter
) {
    mgr.releaseInputs(actionType, playerNrFilter);
}


/**
 * @brief Loads the list of binds to a data node.
 *
 * @param node The node.
 * @param playerNr Player number.
 */
void ControlsMediator::saveBindsToDataNode(
    DataNode* node, unsigned char playerNr
) {
    map<string, string> bindStrs;
    const vector<PlayerActionType>& playerActionTypes =
        getAllActionTypes();
    const vector<Inpution::Bind>& allBinds = getBinds();
    
    //Fill the defaults, which are all empty strings.
    forIdx(b, playerActionTypes) {
        string actionTypeName = playerActionTypes[b].internalName;
        if(actionTypeName.empty()) continue;
        bindStrs[actionTypeName].clear();
    }
    
    //Fill their input strings.
    forIdx(b, allBinds) {
        if(allBinds[b].playerNr != playerNr) continue;
        PlayerActionType actionType =
            getActionTypeById((PLAYER_ACTION_TYPE) allBinds[b].actionTypeId);
        bindStrs[actionType.internalName] +=
            inputSourceToStr(allBinds[b].inputSource) + ";";
    }
    
    //Save them all.
    for(auto& c : bindStrs) {
        //Remove the final character, which is always an extra semicolon.
        if(c.second.size()) c.second.erase(c.second.size() - 1);
        
        node->addNew(c.first, c.second);
    }
}


/**
 * @brief Sets the game state for the controls manager.
 *
 * @param state The state.
 */
void ControlsMediator::setGameState(CONTROLS_GAME_STATE state) {
    switch(state) {
    case CONTROLS_GAME_STATE_MENUS: {
        mgr.setGameState("menus");
        break;
    } case CONTROLS_GAME_STATE_INTERLUDE: {
        mgr.setGameState("interlude");
        break;
    } case CONTROLS_GAME_STATE_GAMEPLAY: {
        mgr.setGameState("gameplay");
        break;
    }
    }
}


/**
 * @brief Sets the options for the controls manager.
 *
 * @param options Options.
 */
void ControlsMediator::setOptions(const Inpution::ManagerOptions& options) {
    mgr.options = options;
}


/**
 * @brief Ignores input sources of a given action from now on until the player
 * performs the input with value 0, at which point it becomes unignored.
 *
 * @param actionType Action type whose input sources to ignore.
 * @param playerNrFilter Player number to filter by, or
 * Inpution::PLAYER_FILTER_ANY to match any player number.
 * @param nowOnly If true, only apply to inputs that are currently held down.
 * If false, keep the ignore rule up to the next time it's pressed down.
 */
void ControlsMediator::startIgnoringActionInputSources(
    PLAYER_ACTION_TYPE actionType, int playerNrFilter, bool nowOnly
) {
    mgr.startIgnoringActionInputSources(actionType, playerNrFilter, nowOnly);
}


/**
 * @brief Ignore player actions from here on.
 */
void ControlsMediator::startIgnoringActions() {
    mgr.actionIgnoringFrames = UINT32_MAX;
}


/**
 * @brief Ignores an input source from now on until the player performs the
 * input with value 0, at which point it becomes unignored.
 *
 * @param inputSource Input source to ignore.
 * @param nowOnly If true, only apply to inputs that are currently held down.
 * If false, keep the ignore rule up the next time it's pressed down.
 */
void ControlsMediator::startIgnoringInputSource(
    const Inpution::InputSource& inputSource, bool nowOnly
) {
    mgr.startIgnoringInputSource(inputSource, nowOnly);
}


/**
 * @brief No longer ignore player actions from here on.
 */
void ControlsMediator::stopIgnoringActions() {
    mgr.actionIgnoringFrames = 0;
}


/**
 * @brief Creates an input from a string representation.
 * Ignores the player number. Input strings are formatted like so:
 * "<input type>_<parameters, underscore separated>"
 * Input types are:
 * "k" (keyboard key), "mb" (mouse button),
 * "mwu" (mouse wheel up), "mwd" (down),
 * "mwl" (left), "mwr" (right), "jb" (joystick button),
 * "jap" (joystick axis, positive), "jan" (joystick axis, negative).
 * The parameters are the key/button number, controller number,
 * controller stick and axis, etc.
 * @param s String to read from.
 * @return The input, or a default input instance on error.
 */
Inpution::InputSource ControlsMediator::strToInputSource(
    const string& s
) const {
    Inpution::InputSource inputSource;
    
    vector<string> parts = split(s, "_");
    size_t nParts = parts.size();
    
    if(nParts == 0) return inputSource;
    
    if(parts[0] == "k" && nParts >= 2) {
        //Keyboard.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_KEYBOARD_KEY;
        inputSource.buttonNr = s2i(parts[1]);
        
    } else if(parts[0] == "mb" && nParts >= 2) {
        //Mouse button.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_BUTTON;
        inputSource.buttonNr = s2i(parts[1]);
        
    } else if(parts[0] == "mwu") {
        //Mouse wheel up.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_UP;
        
    } else if(parts[0] == "mwd") {
        //Mouse wheel down.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_DOWN;
        
    } else if(parts[0] == "mwl") {
        //Mouse wheel left.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_LEFT;
        
    } else if(parts[0] == "mwr") {
        //Mouse wheel right.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_MOUSE_WHEEL_RIGHT;
        
    } else if(parts[0] == "jb" && nParts >= 3) {
        //Controller button.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_CONTROLLER_BUTTON;
        inputSource.deviceNr = s2i(parts[1]);
        inputSource.buttonNr = s2i(parts[2]);
        
    } else if(parts[0] == "jap" && nParts >= 4) {
        //Controller stick axis, positive.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_POS;
        inputSource.deviceNr = s2i(parts[1]);
        inputSource.stickNr = s2i(parts[2]);
        inputSource.axisNr = s2i(parts[3]);
        
    } else if(parts[0] == "jan" && nParts >= 4) {
        //Controller stick axis, negative.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_CONTROLLER_AXIS_NEG;
        inputSource.deviceNr = s2i(parts[1]);
        inputSource.stickNr = s2i(parts[2]);
        inputSource.axisNr = s2i(parts[3]);
        
    } else if(parts[0] == "jab" && nParts >= 4) {
        //Controller stick analog button.
        inputSource.type = Inpution::INPUT_SOURCE_TYPE_CONTROLLER_ANALOG_BUTTON;
        inputSource.deviceNr = s2i(parts[1]);
        inputSource.stickNr = s2i(parts[2]);
        inputSource.axisNr = s2i(parts[3]);
        
    } else {
        game.log.write(
            LOG_LEVEL_ERROR, "Unrecognized input \"" + s + "\"!"
        );
    }
    
    return inputSource;
}
