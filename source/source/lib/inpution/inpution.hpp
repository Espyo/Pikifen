/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 *
 * === FILE DESCRIPTION ===
 * Header for the Inpution middleware.
 * Please read the included readme file.
 */

#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "translator/translator.hpp"


using std::map;
using std::set;
using std::string;
using std::tuple;
using std::vector;


namespace Inpution {

//Identifier for an action type.
typedef int ActionTypeId;


#pragma region Constants


extern const size_t ACTION_IGNORING_FOREVER;
extern const int PLAYER_FILTER_ANY;


//Possible flags for emitted actions.
enum ACTION_FLAG {

    //This action was inserted into the queue directly, when the hardware event
    //was received, as opposed to the hardware being updated internally and
    //then the action being inserted in Manager::newFrame as needed.
    ACTION_FLAG_DIRECT = 1 << 0,
    
    //This action was issued as an auto-repeat.
    ACTION_FLAG_REPEAT = 1 << 1,
    
    //This action was manually reinserted into the queue.
    ACTION_FLAG_REINSERTED = 1 << 2,
    
};


//Possible types of value an action can have.
enum ACTION_VALUE_TYPE {

    //A float in the range [0 - 1].
    //e.g. Forward movement amount.
    ACTION_VALUE_TYPE_ANALOG,
    
    //Either 0 or 1 (basically held or released).
    //e.g. charging a power shot or releasing.
    ACTION_VALUE_TYPE_DIGITAL,
    
    //Just 1.
    //e.g. Save command in the editor.
    ACTION_VALUE_TYPE_1_ONLY,
    
};


#pragma endregion
#pragma region Misc. classes


/**
 * @brief Represents one of the game's possible actions.
 */
class ActionType {

public:

    //--- Public members ---
    
    //Type of value it can store. If digital but the input source is analog,
    //the value is rounded to 0 or 1 (i.e. depends on whether it's held
    //more than or less than halfway in).
    ACTION_VALUE_TYPE valueType = ACTION_VALUE_TYPE_ANALOG;
    
    //Auto-repeat. 0 if disabled, otherwise this indicates the threshold [0 - 1]
    //after which the input will start auto-repeating.
    //The manager's auto-repeat options need to be set for this to work.
    float autoRepeat = 0.0f;
    
    //If true, any input event that Inpution receives that's bound to this
    //action type will immediately add an action to the action queue.
    //This can be useful, for instance, if you have two buttons
    //bound to the same action, and want either button's hold event
    //to trigger an action, like in a fast-paced rhythm game or a QTE
    //where you must mash both shoulder bumper buttons.
    //If false, input events feed an internal hardware state inside Inpution,
    //which is processed every frame to deliver the list in newFrame(). This
    //is useful for most cases, since if you have two inputs for the same
    //action, only the highest value of the two at any moment will be returned.
    //For example, if you have an analog stick and a D-pad bound to menu
    //focus cursor movement.
    bool directEvents = false;
    
    //Actions can be told to return to the action queue. This is
    //useful as a buffer, where if the game can't handle that action, it can
    //throw it back into the queue to try to handle it in one of the next few
    //frames. For instance, the player held the kick button while mid-air,
    //close to the ground. The game can't perform a kick now, so it sends the
    //action back to the queue. In a few frames, the character lands, and the
    //action can now be processed, even if it happened some frames after
    //the player really held the button.
    //This number controls the maximum time to live for a re-inserted action.
    //0 means it cannot be reinserted.
    float reinsertionTTL = 0.0f;
    
    //If true, this action's value in a given game state can remain "frozen".
    //If false, the action will always update regardless of game state.
    //See Manager::setGameState.
    bool freezable = false;
    
};


/**
 * @brief Defines an instance of a specific action, with some extra info.
 * This is an abstract gameplay activity, without any notion of hardware input.
 * It's a pure representation of what the player wants to do
 * regardless of how they physically did it.
 */
class Action : public BasicAction {

public:

    //--- Public members ---
    
    //Flags. Use ACTION_FLAG.
    uint8_t flags = 0;
    
    //Queue reinsertion lifetime. See ActionType::insertionTTL.
    float reinsertionLifetime = 0.0f;
    
    //Name of the state in which it happened, if any.
    string gameStateName;
    
};


/**
 * @brief Info about a control manager's options.
 */
class ManagerOptions {

public:

    //--- Public members ---
    
    //Threshold for converting analog values to digital.
    //If the value is equal to or higher than this, it will convert to 1.
    //Otherwise to 0.
    float digitalThreshold = 0.5f;
    
    //Interval between auto-repeat activations, at the slowest speed.
    float autoRepeatMaxInterval = 0.3f;
    
    //Interval between auto-repeat activations, at the fastest speed.
    float autoRepeatMinInterval = 0.05f;
    
    //How long it takes for the auto-repeat activations to reach max speed.
    float autoRepeatRampTime = 0.9f;
    
};


#pragma endregion
#pragma region Manager


/**
 * @brief Manages the connections between inputs and actions.
 *
 * The idea of this class is to be game-agnostic.
 * An input is data about some hardware signal. For instance, the fact
 * that a key was held along with its key code, or the fact that a game
 * controller's button was released, along with the button code and game
 * controller number.
 * The manager holds a list of control binds, and when an input is received,
 * it scans through all binds to figure out what actions should be
 * triggered.
 * It also has logic to do some cleanup like normalizing a game controller's
 * analog stick positions.
 */
class Manager {

public:

    //--- Public members ---
    
    //- Setup -
    
    //Map of all registered action types, using their IDs as the key.
    map<ActionTypeId, ActionType> actionTypes;
    
    //- Modules -
    
    //Hardware state manager.
    HardwareManager hardware;
    
    //Input to action translator.
    Translator translator;
    
    //- Action queue -
    
    //Queue of actions the game needs to handle this frame.
    vector<Action> actionQueue;
    
    //- Other data -
    
    //If not 0, for the next n frames, ignore all actions.
    //If ACTION_IGNORING_FOREVER, ignore forever until changed manually.
    size_t actionIgnoringFrames = 0;
    
    //Options of the manager itself.
    ManagerOptions options;
    
    
    //--- Public function declarations ---
    
    //- Basics -
    
    bool handleInput(const Input& input);
    void newFrame(float deltaT);
    bool getNextActionInQueue(Action* outAction);
    
    //- Obtaining information -
    
    float getInputSourceValue(const Inpution::InputSource& source) const;
    float getValue(ActionTypeId actionTypeId, int playerNr) const;
    
    //- Game states and ignoring -
    
    bool setGameState(const string& name = "");
    
    //- Edge case prevention -
    
    bool actionQueueContains(
        ActionTypeId actionTypeId, int playerNrFilter
    ) const;
    size_t removeInActionQueueSharingSource(ActionTypeId actionTypeId);
    bool startIgnoringActionInputSources(
        ActionTypeId actionTypeId, int player, bool nowOnly
    );
    bool startIgnoringInputSource(const InputSource& inputSource, bool nowOnly);
    size_t preventActionLeak(ActionTypeId actionTypeId);
    
    //- Other operations -
    
    void resetActionQueueIterator();
    bool reinsertAction(const Action& action);
    bool releaseEverything();
    bool releaseInput(const InputSource& inputSource);
    bool releaseInputs(ActionTypeId actionTypeId, int playerNrFilter);
    bool resetStates();
    bool reset();
    
    //- Auxiliary -
    
    bool actionTypesShareInputSource(
        const vector<ActionTypeId> actionTypes
    ) const;
    set<int> getKnownPlayerNumbers() const;
    
    
protected:

    //--- Protected structs ---
    
    /**
     * @brief Information about an action type's current status.
     */
    struct ActionTypeStatus {
    
        public:
        
        //--- Public members ---
        
        //Current value [0 - 1].
        float value = 0.0f;
        
        //Old value [0 - 1].
        float oldValue = 0.0f;
        
        //How long it's been been held (!= 0) or released (== 0) for.
        float activationTimer = 0.0f;
        
        //How long until the next auto-repeat activation.
        float nextAutoRepeatTimer = 0.0f;
        
    };
    
    
    /**
     * @brief Represents one of the game's macro states.
     */
    struct GameState {
    
        public:
        
        //--- Public members ---
        
        //Status of each action type in this game state, per player.
        map<int, map<ActionTypeId, ActionTypeStatus> > actionTypeStatuses;
        
    };
    
    
    /**
     * @brief Rule for ignoring a given input source.
     */
    struct IgnoreRule {
    
        public:
        
        //--- Public members ---
        
        //The input source to ignore.
        InputSource source;
        
        //Whether it should only be ignored if it's held now, or if it can
        //wait until the next time it's held.
        bool nowOnly = true;
        
    };
    
    
    //--- Protected members ---
    
    //- Action queue -
    
    //Queue of actions being built this frame, to be given
    //to the game on the next frame.
    vector<Action> nextActionQueue;
    
    //Iterator to use when iterating through the current frame's action queue.
    size_t actionQueueIterator = 0;
    
    //- Game states and ignoring -
    
    //Name of the current game state, or empty if none specified.
    string curGameStateName;
    
    //Game states. Used for freezable action types.
    map<string, GameState> gameStates;
    
    //Global "game state". Used for non-freezable action types.
    GameState globalState;
    
    //Input sources currently being ignored.
    vector<IgnoreRule> ignoredInputSources;
    
    //- Other things -
    
    //Last known time delta.
    float lastDeltaT = 0.0f;
    
    
    //--- Protected function declarations ---
    
    //- Processing -
    
    void processAutoRepeats(
        ActionTypeStatus& status, ActionTypeId actionTypeId,
        const ActionType& actionType, float deltaT
    );
    bool processInputIgnoring(const Input& input);
    void processTimers(
        ActionTypeStatus& status, const ActionType& actionType, float deltaT
    );
    
    //- Auxiliary -
    
    float convertActionValue(ActionTypeId actionTypeId, float value) const;
    vector<ActionTypeId> getModifiersHeld() const;
    
};


#pragma endregion


};
