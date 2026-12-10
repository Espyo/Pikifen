/*
 * Copyright (c) Andre 'Espyo' Silva 2025.
 *
 * === FILE DESCRIPTION ===
 * Unit tests for the Inpution library.
 * Please read the included readme file.
 */


#ifdef INPUTION_UNIT_TESTS


#include <functional>
#include <string>

#include "../inpution.hpp"

using namespace Inpution;


#pragma region Generic test scaffolding


constexpr const char* COLOR_BOLD = "\033[1m";
constexpr const char* COLOR_GREEN = "\033[32m";
constexpr const char* COLOR_RED = "\033[31m";
constexpr const char* COLOR_RESET = "\033[0m";
constexpr const char* COLOR_YELLOW = "\033[33m";


//Number of tests executed so far.
size_t nTestsExecuted = 0;

//Description of the current test.
string testDescription = "";

//Number of checks executed this test so far.
size_t nChecksExecuted = 0;


/**
 * @brief Fails the current check.
 *
 * @param number Number that was being checked.
 * @param comparison Number it was being compared against.
 * @param extraInfo Extra information to display.
 */
void failCheck(int number, int comparison, const std::string& extraInfo) {
    printf(
        "%sTest #%u check #%u failed!%s\n",
        COLOR_RED, (unsigned int) nTestsExecuted + 1,
        (unsigned int) nChecksExecuted + 1, COLOR_RESET
    );
    printf(
        "  \"%s\"\n  Comparing %i against %i\n",
        testDescription.c_str(), number, comparison
    );
    if(!extraInfo.empty()) {
        printf("  %s\n", extraInfo.c_str());
    }
    abort();
}


/**
 * @brief Performs a generic check for whether a number is equal to another.
 * Aborts if it fails.
 *
 * @param receivedNr Received number.
 * @param compareNr Number to compare against.
 * @param extraInfo Extra information to display if the check fails.
 */
void checkNrEqual(
    int receivedNr, int compareNr,
    const std::string& extraInfo = ""
) {
    if(receivedNr != compareNr) {
        failCheck(receivedNr, compareNr, extraInfo);
    }
    nChecksExecuted++;
}


/**
 * @brief Performs a generic check for whether the number is greater than
 * another. Aborts if it fails.
 *
 * @param receivedNr Received number.
 * @param compareNr Number to compare against.
 * @param extraInfo Extra information to display if the check fails.
 */
void checkNrGreater(
    int receivedNr, int compareNr,
    const std::string& extraInfo = ""
) {
    if(receivedNr <= compareNr) {
        failCheck(receivedNr, compareNr, extraInfo);
    }
    nChecksExecuted++;
}


/**
 * @brief Performs a generic check for whether the number is lesser than
 * another. Aborts if it fails.
 *
 * @param receivedNr Received number.
 * @param compareNr Number to compare against.
 * @param extraInfo Extra information to display if the check fails.
 */
void checkNrLesser(
    int receivedNr, int compareNr,
    const std::string& extraInfo = ""
) {
    if(receivedNr >= compareNr) {
        failCheck(receivedNr, compareNr, extraInfo);
    }
    nChecksExecuted++;
}


#pragma endregion
#pragma region Inpution test scaffolding


enum PLAYER_ACTION {
    PLAYER_ACTION_PAUSE, //Pause and unpause.
    PLAYER_ACTION_MENU_OK, //Confirm selected pause menu option.
    PLAYER_ACTION_MOVE_LEFT, //Move left.
    PLAYER_ACTION_MOVE_RIGHT, //Move right.
    PLAYER_ACTION_JUMP, //Hold to charge jump, release to lift off.
    PLAYER_ACTION_SHOOT, //Shoot one projectile.
    PLAYER_ACTION_SHOOT_REPEAT, //Shoot one projectile, hold to repeat.
    PLAYER_ACTION_SHOOT_DIRECT, //Shoot one projectile, direct events.
    PLAYER_ACTION_CHEAT_MOD, //Requirement for activating some cheat.
    PLAYER_ACTION_CHEAT, //Activates some cheat (when mod + shoot are held).
};

enum KEYBOARD_KEY {
    KEYBOARD_KEY_LEFT,
    KEYBOARD_KEY_RIGHT,
    KEYBOARD_KEY_SPACE,
    KEYBOARD_KEY_A,
    KEYBOARD_KEY_S,
    KEYBOARD_KEY_D,
    KEYBOARD_KEY_Q,
    KEYBOARD_KEY_W,
    KEYBOARD_KEY_E,
    KEYBOARD_KEY_ESC,
    KEYBOARD_KEY_CTRL,
};

enum CONTROLLER_STICK {
    CONTROLLER_STICK_LEFT,
    CONTROLLER_STICK_RIGHT,
};

enum CONTROLLER_AXIS {
    CONTROLLER_AXIS_HORIZONTAL,
    CONTROLLER_AXIS_VERTICAL,
};

enum CONTROLLER_BUTTON {
    CONTROLLER_BUTTON_A,
    CONTROLLER_BUTTON_START,
    CONTROLLER_BUTTON_RT,
};


//Global Inpution manager.
Manager manager;


struct Game {

    struct Character {
    
        //The character's current movement speed.
        int movement = 0;
        
        //How long the character has charged a jump for.
        int charge = 0;
        
        //Whether the character is crouching to charge a jump.
        bool crouching = false;
        
        //Whether the character is airborne.
        bool airborne = false;

        //How many frames left until the character is no longer dazed.
        int dazedFrames = 0;
        
    };
    
    //Both players's characters.
    Character characters[2];
    
    //How many projectiles have been shot.
    int projectiles = 0;
    
    //Whether the game is paused.
    bool paused = false;
    
    //Whether some cheat is activated.
    bool cheating = false;
    
} game;


//Ticks one frame of logic in the test game.
void gameTick() {
    manager.newFrame(1.0f / 60.0f);
    Action action;
    while(manager.getNextActionInQueue(&action)) {
        Game::Character& cha = game.characters[action.playerNr - 1];
        if(game.paused) {
            switch(action.actionTypeId) {
            case PLAYER_ACTION_PAUSE:
                if(action.value > 0.0f) {
                    manager.setGameState("");
                    game.paused = false;
                }
                break;
            case PLAYER_ACTION_MENU_OK:
                //Pretend there's only one menu option, which is to unpause.
                if(action.value > 0.0f && game.paused) {
                    manager.setGameState("");
                    manager.preventActionLeak(PLAYER_ACTION_MENU_OK);
                    game.paused = false;
                }
                break;
            }
        } else if(cha.dazedFrames > 0) {
            switch(action.actionTypeId) {
            case PLAYER_ACTION_MOVE_LEFT:
            case PLAYER_ACTION_MOVE_RIGHT:
            case PLAYER_ACTION_JUMP:
            case PLAYER_ACTION_SHOOT:
            case PLAYER_ACTION_SHOOT_DIRECT:
            case PLAYER_ACTION_SHOOT_REPEAT:
                manager.reinsertAction(action);
            break;
            }
        } else {
            switch(action.actionTypeId) {
            case PLAYER_ACTION_MOVE_LEFT:
                cha.movement = -action.value * 100;
                break;
            case PLAYER_ACTION_MOVE_RIGHT:
                cha.movement = action.value * 100;
                break;
            case PLAYER_ACTION_JUMP:
                if(action.value > 0.0f && !cha.crouching) {
                    cha.crouching = true;
                } else if(action.value == 0.0f && cha.crouching) {
                    cha.charge = 0;
                    cha.crouching = false;
                    cha.airborne = true;
                }
                break;
            case PLAYER_ACTION_SHOOT:
            case PLAYER_ACTION_SHOOT_REPEAT:
            case PLAYER_ACTION_SHOOT_DIRECT:
                if(action.value > 0.0f) {
                    game.projectiles++;
                }
                break;
            case PLAYER_ACTION_PAUSE:
                if(action.value > 0.0f) {
                    manager.setGameState("pause");
                    game.paused = true;
                }
                break;
            case PLAYER_ACTION_CHEAT:
                if(action.value > 0.0f) {
                    game.cheating = true;
                }
                break;
            }
        }
    }
    
    if(!game.paused) {
        if(game.characters[0].crouching) game.characters[0].charge++;
        if(game.characters[1].crouching) game.characters[1].charge++;
        if(game.characters[0].dazedFrames > 0) game.characters[0].dazedFrames--;
        if(game.characters[1].dazedFrames > 0) game.characters[1].dazedFrames--;
    }
}


//Performs a new test in the mock game.
void testGame(
    const std::string& description,
    const std::function<void()> steps, const std::function<void()> check
) {
    testDescription = description;
    nChecksExecuted = 0;
    
    game.characters[0].movement = 0;
    game.characters[0].charge = 0;
    game.characters[0].crouching = false;
    game.characters[0].airborne = false;
    game.characters[1].movement = 0;
    game.characters[1].charge = 0;
    game.characters[1].crouching = false;
    game.characters[1].airborne = false;
    game.projectiles = 0;
    game.paused = false;
    game.cheating = 0;
    manager.resetStates();
    
    if(steps) steps();
    check();
    nTestsExecuted++;
}


#pragma endregion
#pragma region Test program


/**
 * @brief Main testing program.
 *
 * @param argc Unused.
 * @param argv Unused.
 * @return 0.
 */
int main(int argc, char** argv) {
    //--- Startup ---
    printf(
        "%s====== INPUTION UNIT TESTS ======%s\n",
        COLOR_BOLD, COLOR_RESET
    );
    printf("Testing...\n");
    
    //--- Environment setup ---
    
    manager.actionTypes[PLAYER_ACTION_MOVE_LEFT] = {
        .valueType = ACTION_VALUE_TYPE_ANALOG,
        .reinsertionTTL = 0.200f
    };
    manager.actionTypes[PLAYER_ACTION_MOVE_RIGHT] = {
        .valueType = ACTION_VALUE_TYPE_ANALOG,
        .reinsertionTTL = 0.200f
    };
    manager.actionTypes[PLAYER_ACTION_JUMP] = {
        .valueType = ACTION_VALUE_TYPE_DIGITAL,
        .reinsertionTTL = 0.200f
    };
    manager.actionTypes[PLAYER_ACTION_SHOOT] = {
        .valueType = ACTION_VALUE_TYPE_DIGITAL,
        .reinsertionTTL = 0.200f
    };
    manager.actionTypes[PLAYER_ACTION_SHOOT_REPEAT] = {
        .valueType = ACTION_VALUE_TYPE_DIGITAL,
        .autoRepeat = 0.5f,
        .reinsertionTTL = 0.200f
    };
    manager.actionTypes[PLAYER_ACTION_SHOOT_DIRECT] = {
        .valueType = ACTION_VALUE_TYPE_DIGITAL,
        .directEvents = true,
        .reinsertionTTL = 0.200f
    };
    manager.actionTypes[PLAYER_ACTION_PAUSE] = {
        .valueType = ACTION_VALUE_TYPE_DIGITAL
    };
    
    InputSource keyLeftIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_LEFT,
    };
    InputSource keyRightIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_RIGHT,
    };
    InputSource keySpaceIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_SPACE,
    };
    InputSource keyAIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_A,
    };
    InputSource keySIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_S,
    };
    InputSource keyDIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_D,
    };
    InputSource keyQIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_Q,
    };
    InputSource keyWIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_W,
    };
    InputSource keyEIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_E,
    };
    InputSource keyEscIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_ESC,
    };
    InputSource keyCtrlIS = {
        .type = INPUT_SOURCE_TYPE_KEYBOARD_KEY,
        .buttonNr = KEYBOARD_KEY_CTRL,
    };
    InputSource wheelUpIS = {
        .type = INPUT_SOURCE_TYPE_MOUSE_WHEEL_UP,
    };
    InputSource wheelDownIS = {
        .type = INPUT_SOURCE_TYPE_MOUSE_WHEEL_DOWN,
    };
    InputSource analogRightIS = {
        .type = INPUT_SOURCE_TYPE_CONTROLLER_AXIS_POS,
        .deviceNr = 0,
        .stickNr = CONTROLLER_STICK_LEFT,
        .axisNr = CONTROLLER_AXIS_HORIZONTAL,
    };
    InputSource analogLeftIS = {
        .type = INPUT_SOURCE_TYPE_CONTROLLER_AXIS_NEG,
        .deviceNr = 0,
        .stickNr = CONTROLLER_STICK_LEFT,
        .axisNr = CONTROLLER_AXIS_VERTICAL,
    };
    InputSource buttonAIS = {
        .type = INPUT_SOURCE_TYPE_CONTROLLER_BUTTON,
        .deviceNr = 0,
        .buttonNr = CONTROLLER_BUTTON_A,
    };
    InputSource buttonStartIS = {
        .type = INPUT_SOURCE_TYPE_CONTROLLER_BUTTON,
        .deviceNr = 0,
        .buttonNr = CONTROLLER_BUTTON_START,
    };
    InputSource buttonRTIS = {
        .type = INPUT_SOURCE_TYPE_CONTROLLER_BUTTON,
        .deviceNr = 0,
        .buttonNr = CONTROLLER_BUTTON_RT,
    };
    
    Input keyRightIH = {
        .source = keyRightIS,
        .value = 1.0f,
    };
    Input keySpaceIH = {
        .source = keySpaceIS,
        .value = 1.0f,
    };
    Input keySpaceIR = {
        .source = keySpaceIS,
        .value = 0.0f,
    };
    Input keyAIH = {
        .source = keyAIS,
        .value = 1.0f,
    };
    Input keyAIR = {
        .source = keyAIS,
        .value = 0.0f,
    };
    Input keySIH = {
        .source = keySIS,
        .value = 1.0f,
    };
    Input keyDIH = {
        .source = keyDIS,
        .value = 1.0f,
    };
    Input keyQIH = {
        .source = keyQIS,
        .value = 1.0f,
    };
    Input keyWIH = {
        .source = keyWIS,
        .value = 1.0f,
    };
    Input keyEIH = {
        .source = keyEIS,
        .value = 1.0f,
    };
    Input keyEscIH = {
        .source = keyEscIS,
        .value = 1.0f,
    };
    Input keyEscIR = {
        .source = keyEscIS,
        .value = 0.0f,
    };
    Input keyCtrlIH = {
        .source = keyCtrlIS,
        .value = 1.0f,
    };
    Input wheelUpI = {
        .source = wheelUpIS,
        .value = 1.0f,
    };
    Input wheelDownI = {
        .source = wheelDownIS,
        .value = 1.0f,
    };
    
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_MOVE_LEFT,
        .inputSource = keyLeftIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_MOVE_RIGHT,
        .inputSource = keyRightIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_JUMP,
        .inputSource = keySpaceIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_SHOOT,
        .inputSource = keyAIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_SHOOT_REPEAT,
        .inputSource = keySIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_SHOOT,
        .inputSource = keyQIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_SHOOT_DIRECT,
        .inputSource = keyWIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_SHOOT_DIRECT,
        .inputSource = keyEIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_PAUSE,
        .inputSource = keyEscIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_MENU_OK,
        .inputSource = keyAIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_SHOOT,
        .inputSource = wheelUpIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_MOVE_RIGHT,
        .inputSource = wheelDownIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_MOVE_RIGHT,
        .inputSource = keyDIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_SHOOT,
        .inputSource = keyDIS,
        .playerNr = 1,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_CHEAT,
        .inputSource = keyAIS,
        .playerNr = 1,
        .requireModifiers = true,
        .modifiers = { PLAYER_ACTION_CHEAT_MOD },
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_MOVE_RIGHT,
        .inputSource = analogRightIS,
        .playerNr = 2,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_MOVE_LEFT,
        .inputSource = analogLeftIS,
        .playerNr = 2,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_JUMP,
        .inputSource = buttonAIS,
        .playerNr = 2,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_SHOOT,
        .inputSource = buttonRTIS,
        .playerNr = 2,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_PAUSE,
        .inputSource = buttonStartIS,
        .playerNr = 2,
        .modifiers = {}
    }
    );
    manager.translator.binds.push_back(
    Bind {
        .actionTypeId = PLAYER_ACTION_MENU_OK,
        .inputSource = buttonAIS,
        .playerNr = 2,
        .modifiers = {}
    }
    );
    
    manager.translator.modifiers[PLAYER_ACTION_CHEAT_MOD] = keyCtrlIS;
    
    //--- Steps ---
    
    const auto doNothing3Frames =
    [&] () {
        gameTick();
        gameTick();
        gameTick();
    };
    const auto doHoldRight =
    [&] () {
        manager.handleInput(keyRightIH);
        gameTick();
    };
    const auto doHoldJump =
    [&] () {
        manager.handleInput(keySpaceIH);
        gameTick();
    };
    const auto doHoldAndReleaseJump =
    [&] () {
        manager.handleInput(keySpaceIH);
        gameTick();
        manager.handleInput(keySpaceIR);
        gameTick();
    };
    const auto doHoldShoot3Frames =
    [&] () {
        manager.handleInput(keyAIH);
        gameTick();
        gameTick();
        gameTick();
    };
    const auto doHoldShootThenShootDirect =
    [&] () {
        manager.handleInput(keyWIH);
        gameTick();
        manager.handleInput(keyEIH);
        gameTick();
    };
    const auto doHoldShootThenShootNonDirect =
    [&] () {
        manager.handleInput(keyAIH);
        gameTick();
        manager.handleInput(keyQIH);
        gameTick();
    };
    const auto doHoldRightBeforeIgnoringActionAlways =
    [&] () {
        manager.handleInput(keyRightIH);
        gameTick();
        manager.startIgnoringActionInputSources(
            PLAYER_ACTION_MOVE_RIGHT, false
        );
        gameTick();
    };
    const auto doHoldRightAfterIgnoringActionAlways =
    [&] () {
        manager.startIgnoringActionInputSources(
            PLAYER_ACTION_MOVE_RIGHT, false
        );
        gameTick();
        manager.handleInput(keyRightIH);
        gameTick();
    };
    const auto doHoldRightBeforeIgnoringSourceAlways =
    [&] () {
        manager.handleInput(keyRightIH);
        gameTick();
        manager.startIgnoringInputSource(
            keyRightIS, false
        );
        gameTick();
    };
    const auto doHoldRightBeforeIgnoringActionNow =
    [&] () {
        manager.handleInput(keyRightIH);
        gameTick();
        manager.startIgnoringActionInputSources(
            PLAYER_ACTION_MOVE_RIGHT, true
        );
        gameTick();
    };
    const auto doHoldRightAfterIgnoringActionNow =
    [&] () {
        manager.startIgnoringActionInputSources(
            PLAYER_ACTION_MOVE_RIGHT, true
        );
        gameTick();
        manager.handleInput(keyRightIH);
        gameTick();
    };
    const auto doHoldRightAfterIgnoringEverything =
    [&] () {
        manager.actionIgnoringFrames = UINT32_MAX;
        gameTick();
        manager.handleInput(keyRightIH);
        gameTick();
    };
    const auto doHoldRightAfterIgnoringEverything1Frame =
    [&] () {
        manager.actionIgnoringFrames = 1;
        gameTick();
        manager.handleInput(keyRightIH);
        gameTick();
    };
    const auto doHoldCheatModAndShoot =
    [&] () {
        manager.handleInput(keyCtrlIH);
        gameTick();
        manager.handleInput(keyAIH);
        gameTick();
    };
    const auto doWheelMoveRight =
    [&] () {
        manager.handleInput(wheelDownI);
        gameTick();
    };
    const auto doWheelShoot =
    [&] () {
        manager.handleInput(wheelUpI);
        gameTick();
    };
    const auto doDazeAndShoot =
    [&] () {
        game.characters[0].dazedFrames = 4;
        manager.handleInput(keyAIH);
        gameTick();
        manager.handleInput(keyAIR);
        gameTick();
        gameTick();
        gameTick();
        gameTick();
    };
    const auto doHoldJumpAndForceReleaseEverything =
    [&] () {
        manager.handleInput(keySpaceIH);
        gameTick();
        manager.releaseEverything();
        gameTick();
    };
    const auto doHoldMultiRightAndShoot =
    [&] () {
        manager.handleInput(keyDIH);
        gameTick();
    };
    const auto doHoldShootRepeatManyFrames =
    [&] () {
        manager.handleInput(keySIH);
        for(int f = 0; f < 60; f++) { //One full second.
            gameTick();
        }
    };
    const auto doHoldRightAndUnpause =
    [&] () {
        manager.handleInput(keyEscIH);
        manager.handleInput(keyEscIR);
        gameTick();
        manager.handleInput(keyRightIH);
        gameTick();
        manager.handleInput(keyEscIH);
    };
    const auto doHoldShootAndUnpause =
    [&] () {
        manager.handleInput(keyEscIH);
        manager.handleInput(keyEscIR);
        gameTick();
        manager.handleInput(keyEIH);
        gameTick();
        manager.handleInput(keyEscIH);
    };
    const auto doPauseAndUnpauseMenuConfirm =
    [&] () {
        manager.handleInput(keyEscIH);
        gameTick();
        manager.handleInput(keyEscIR);
        gameTick();
        manager.handleInput(keyAIH);
        gameTick();
        gameTick();
    };
    
    //--- Checkers ---
    
    const auto checkP1Initial =
    [&] () {
        checkNrEqual(game.characters[0].movement, 0);
        checkNrEqual(game.characters[0].charge, 0);
        checkNrEqual(game.characters[0].crouching, 0);
        checkNrEqual(game.characters[0].airborne, 0);
    };
    const auto checkP2Initial =
    [&] () {
        checkNrEqual(game.characters[1].movement, 0);
        checkNrEqual(game.characters[1].charge, 0);
        checkNrEqual(game.characters[1].crouching, 0);
        checkNrEqual(game.characters[1].airborne, 0);
    };
    const auto checkInitial =
    [&] () {
        checkP1Initial();
        checkP2Initial();
        checkNrEqual(game.projectiles, 0);
        checkNrEqual(game.paused, 0);
        checkNrEqual(game.cheating, 0);
    };
    const auto checkP1MovingRight =
    [&] () {
        checkNrGreater(game.characters[0].movement, 0);
        checkNrEqual(game.characters[0].charge, 0);
        checkNrEqual(game.characters[0].crouching, 0);
        checkNrEqual(game.characters[0].airborne, 0);
        checkP2Initial();
        checkNrEqual(game.projectiles, 0);
        checkNrEqual(game.paused, 0);
        checkNrEqual(game.cheating, 0);
    };
    const auto checkP1Charging =
    [&] () {
        checkNrEqual(game.characters[0].movement, 0);
        checkNrEqual(game.characters[0].charge, 1);
        checkNrGreater(game.characters[0].crouching, 0);
        checkNrEqual(game.characters[0].airborne, 0);
        checkP2Initial();
        checkNrEqual(game.projectiles, 0);
        checkNrEqual(game.paused, 0);
        checkNrEqual(game.cheating, 0);
    };
    const auto checkP1Jumping =
    [&] () {
        checkNrEqual(game.characters[0].movement, 0);
        checkNrEqual(game.characters[0].charge, 0);
        checkNrEqual(game.characters[0].crouching, 0);
        checkNrEqual(game.characters[0].airborne, 1);
        checkP2Initial();
        checkNrEqual(game.projectiles, 0);
        checkNrEqual(game.paused, 0);
        checkNrEqual(game.cheating, 0);
    };
    const auto checkOneProjectile =
    [&] () {
        checkP1Initial();
        checkP2Initial();
        checkNrEqual(game.projectiles, 1);
        checkNrEqual(game.paused, 0);
        checkNrEqual(game.cheating, 0);
    };
    const auto checkPollingP1Right =
    [&] () {
        checkNrGreater(manager.getValue(PLAYER_ACTION_MOVE_RIGHT), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_MOVE_LEFT), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_JUMP), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_SHOOT), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_PAUSE), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_MENU_OK), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_CHEAT), 0);
    };
    const auto checkCheatActivated =
    [&] () {
        checkP1Initial();
        checkP2Initial();
        checkNrEqual(game.cheating, 1);
    };
    const auto checkPollingP1RightInput =
    [&] () {
        checkNrGreater(manager.getInputSourceValue(keyRightIS), 0);
        checkNrEqual(manager.getInputSourceValue(keyLeftIS), 0);
        checkNrEqual(manager.getInputSourceValue(keySpaceIS), 0);
        checkNrEqual(manager.getInputSourceValue(keyAIS), 0);
        checkNrEqual(manager.getInputSourceValue(keyEscIS), 0);
    };
    const auto checkP1MovingRightAndOneProjectile =
    [&] () {
        checkNrGreater(game.characters[0].movement, 0);
        checkNrEqual(game.characters[0].charge, 0);
        checkNrEqual(game.characters[0].crouching, 0);
        checkNrEqual(game.characters[0].airborne, 0);
        checkP2Initial();
        checkNrEqual(game.projectiles, 1);
        checkNrEqual(game.paused, 0);
        checkNrEqual(game.cheating, 0);
    };
    const auto checkMultipleProjectiles =
    [&] () {
        checkP1Initial();
        checkP2Initial();
        checkNrGreater(game.projectiles, 1);
        checkNrEqual(game.paused, 0);
        checkNrEqual(game.cheating, 0);
    };
    
    //--- Do the tests ---
    
    //Basics.
    testGame(
        "Test that doing nothing for 3 frames changes nothing.",
        doNothing3Frames, checkInitial
    );
    testGame(
        "Test that holding right moves right.",
        doHoldRight, checkP1MovingRight
    );
    testGame(
        "Test that holding jump starts charging.",
        doHoldJump, checkP1Charging
    );
    testGame(
        "Test that holding jump and then releasing lifts off.",
        doHoldAndReleaseJump, checkP1Jumping
    );
    testGame(
        "Test that holding shoot fires only one projectile.",
        doHoldShoot3Frames, checkOneProjectile
    );
    
    //Polling and events.
    testGame(
        "Test that holding right and polling for the value works.",
        doHoldRight, checkPollingP1Right
    );
    testGame(
        "Test that holding right and polling for the actual key works.",
        doHoldRight, checkPollingP1RightInput
    );
    
    //Direct events.
    testGame(
        "Test that holding a shoot button, then another, for a shoot action "
        "configured for direct events, launches two projectiles.",
        doHoldShootThenShootDirect, checkMultipleProjectiles
    );
    testGame(
        "Test that holding a shoot button, then another, for a shoot action "
        "not configured for direct events, launches one projectile.",
        doHoldShootThenShootNonDirect, checkOneProjectile
    );
    
    //Auto-repeats.
    testGame(
        "Test that holding an input that auto-repeats "
        "performs its action multiple times.",
        doHoldShootRepeatManyFrames, checkMultipleProjectiles
    );
    
    //Multiplayer.
    //TODO add when multiplayer support is finished.

    //Game states.
    testGame(
        "Test that holding a continuous gameplay input during the pause menu "
        "and unpausing performs the move immediately.",
        doHoldRightAndUnpause, checkP1MovingRight
    );
    testGame(
        "Test that holding a one-shot gameplay input during the pause menu "
        "and unpausing performs the move immediately.",
        doHoldShootAndUnpause, checkOneProjectile
    );
    
    //Ignoring.
    testGame(
        "Test that holding right and then ignoring moving right (action, "
        "always), no movement occurs.",
        doHoldRightBeforeIgnoringActionAlways, checkInitial
    );
    testGame(
        "Test that ignoring moving right (action, "
        "always) and then holding right, no movement occurs.",
        doHoldRightAfterIgnoringActionAlways, checkInitial
    );
    testGame(
        "Test that holding right and then ignoring moving right (source, "
        "always), no movement occurs.",
        doHoldRightBeforeIgnoringSourceAlways, checkInitial
    );
    testGame(
        "Test that holding right and then ignoring moving right (action, "
        "'now'), no movement occurs.",
        doHoldRightBeforeIgnoringActionNow, checkInitial
    );
    testGame(
        "Test that ignoring moving right (action, "
        "'now') and then holding right, movement occurs.",
        doHoldRightAfterIgnoringActionNow, checkP1MovingRight
    );
    testGame(
        "Test that generally ignoring actions, then moving right does nothing",
        doHoldRightAfterIgnoringEverything, checkInitial
    );
    testGame(
        "Test that generally ignoring actions for one frame, "
        "then moving right moves right",
        doHoldRightAfterIgnoringEverything1Frame, checkP1MovingRight
    );
    
    //Modifiers.
    testGame(
        "Test if hitting the Ctrl modifier and the shoot button activate "
        "a cheat.",
        doHoldCheatModAndShoot, checkCheatActivated
    );
    
    //Stateless inputs.
    testGame(
        "Test that scrolling the mouse wheel doesn't hold its action.",
        doWheelMoveRight, checkInitial
    );
    testGame(
        "Test that scrolling the mouse wheel performs one-off actions.",
        doWheelShoot, checkOneProjectile
    );

    //Queue reinsertion.
    testGame(
        "Test that performing an action that can't be processed right now "
        "and is reinserted into the queue gets processed later.",
        doDazeAndShoot, checkOneProjectile
    );
    
    //Misc. things.
    testGame(
        "Test that forcing everything to be released releases a jump.",
        doHoldJumpAndForceReleaseEverything, checkP1Jumping
    );
    testGame(
        "Test that holding an input that moves right and shoots simultaneously "
        "is recognized.",
        doHoldMultiRightAndShoot, checkP1MovingRightAndOneProjectile
    );
    //TODO an analog button input being boiled down to a digital action (already set up for P2)
    
    //Tricky cases.
    testGame(
        "Test that holding a menu confirm option won't do an action outside "
        "the menu.",
        doPauseAndUnpauseMenuConfirm, checkInitial
    );
    
    
    //--- Finish ---
    printf(
        "%sAll %u tests succeeded!%s\n",
        COLOR_GREEN, (unsigned int) nTestsExecuted, COLOR_RESET
    );
    
    return 0;
}


#pragma endregion


#endif //ifdef INPUTION_UNIT_TESTS
