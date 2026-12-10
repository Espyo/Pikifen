/*
 * Copyright (c) Andre 'Espyo' Silva 2025.
 *
 * === FILE DESCRIPTION ===
 * Unit tests for the Inpution library.
 * Please read the included readme file.
 */


#define INPUTION_UNIT_TESTS
#ifdef INPUTION_UNIT_TESTS


#include <functional>
#include <string>

#include "scaffolding.hpp"
#include "../inpution.hpp"

using namespace Inpution;


#pragma region Mock game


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
Input analogRightIH = {
    .source = analogRightIS,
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


//Global Inpution manager.
Manager manager;


//The mock game. It consists of two characters (one for each player),
//where the players can move them left or right, crouch down to charge a jump,
//release to lift off, shoot a projectile.
//The game can also be paused into a simple pause menu with just
//one option (unpause), and there is also a button combination that enables
//a cheat mode.
struct Game {

    //Represents a character.
    struct Character {
    
        //Current movement speed.
        int movement = 0;
        
        //How long they have charged a jump for.
        int charge = 0;
        
        //Whether they are crouching to charge a jump.
        bool crouching = false;
        
        //Whether they are airborne from a jump.
        bool airborne = false;

        //How many frames left until they are no longer dazed.
        int dazedFrames = 0;
        
    };
    
    //Both players's characters.
    Character characters[2];
    
    //How many projectiles are currently in the air.
    int projectiles = 0;
    
    //Whether the game is paused.
    bool paused = false;
    
    //Whether some cheat is activated.
    bool cheating = false;


    //Sets up the mock game and Inpution.
    void setup() {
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
    }

    //Ticks one frame of logic.
    void tick() {
        manager.newFrame(1.0f / 60.0f);
        Action action;
        while(manager.getNextActionInQueue(&action)) {
            Game::Character& cha = characters[action.playerNr - 1];
            if(paused) {
                switch(action.actionTypeId) {
                case PLAYER_ACTION_PAUSE:
                    if(action.value > 0.0f) {
                        manager.setGameState("");
                        paused = false;
                    }
                    break;
                case PLAYER_ACTION_MENU_OK:
                    //Pretend there's only one menu option, which is to unpause.
                    if(action.value > 0.0f && paused) {
                        manager.setGameState("");
                        manager.preventActionLeak(PLAYER_ACTION_MENU_OK);
                        paused = false;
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
                        projectiles++;
                    }
                    break;
                case PLAYER_ACTION_PAUSE:
                    if(action.value > 0.0f) {
                        manager.setGameState("pause");
                        paused = true;
                    }
                    break;
                case PLAYER_ACTION_CHEAT:
                    if(action.value > 0.0f) {
                        cheating = true;
                    }
                    break;
                }
            }
        }
        
        if(!paused) {
            if(characters[0].crouching) characters[0].charge++;
            if(characters[1].crouching) characters[1].charge++;
            if(characters[0].dazedFrames > 0) characters[0].dazedFrames--;
            if(characters[1].dazedFrames > 0) characters[1].dazedFrames--;
        }
    }

    //Resets the gameplay scene.
    void reset() {
        characters[0].movement = 0;
        characters[0].charge = 0;
        characters[0].crouching = false;
        characters[0].airborne = false;
        characters[1].movement = 0;
        characters[1].charge = 0;
        characters[1].crouching = false;
        characters[1].airborne = false;
        projectiles = 0;
        paused = false;
        cheating = false;
    }
    
} game;


#pragma endregion
#pragma region Test program


//Performs a new test in the mock game.
void test(
    const std::string& description,
    const std::function<void()> steps, const std::function<void()> check
) {
    testDescription = description;
    nChecksExecuted = 0;
    
    game.reset();
    manager.resetStates();
    
    if(steps) steps();
    check();
    nTestsExecuted++;
}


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
    
    game.setup();
    
    //--- Steps ---
    
    const auto doNothing3Frames =
    [&] () {
        game.tick();
        game.tick();
        game.tick();
    };
    const auto doHoldRight =
    [&] () {
        manager.handleInput(keyRightIH);
        game.tick();
    };
    const auto doHoldJump =
    [&] () {
        manager.handleInput(keySpaceIH);
        game.tick();
    };
    const auto doHoldAndReleaseJump =
    [&] () {
        manager.handleInput(keySpaceIH);
        game.tick();
        manager.handleInput(keySpaceIR);
        game.tick();
    };
    const auto doHoldShoot3Frames =
    [&] () {
        manager.handleInput(keyAIH);
        game.tick();
        game.tick();
        game.tick();
    };
    const auto doHoldShootThenShootDirect =
    [&] () {
        manager.handleInput(keyWIH);
        game.tick();
        manager.handleInput(keyEIH);
        game.tick();
    };
    const auto doHoldShootThenShootNonDirect =
    [&] () {
        manager.handleInput(keyAIH);
        game.tick();
        manager.handleInput(keyQIH);
        game.tick();
    };
    const auto doHoldRightBeforeIgnoringActionAlways =
    [&] () {
        manager.handleInput(keyRightIH);
        game.tick();
        manager.startIgnoringActionInputSources(
            PLAYER_ACTION_MOVE_RIGHT, -1, false
        );
        game.tick();
    };
    const auto doHoldRightAfterIgnoringActionAlways =
    [&] () {
        manager.startIgnoringActionInputSources(
            PLAYER_ACTION_MOVE_RIGHT, -1, false
        );
        game.tick();
        manager.handleInput(keyRightIH);
        game.tick();
    };
    const auto doHoldRightBeforeIgnoringSourceAlways =
    [&] () {
        manager.handleInput(keyRightIH);
        game.tick();
        manager.startIgnoringInputSource(
            keyRightIS, false
        );
        game.tick();
    };
    const auto doHoldRightBeforeIgnoringActionNow =
    [&] () {
        manager.handleInput(keyRightIH);
        game.tick();
        manager.startIgnoringActionInputSources(
            PLAYER_ACTION_MOVE_RIGHT, -1, true
        );
        game.tick();
    };
    const auto doHoldRightAfterIgnoringActionNow =
    [&] () {
        manager.startIgnoringActionInputSources(
            PLAYER_ACTION_MOVE_RIGHT, -1, true
        );
        game.tick();
        manager.handleInput(keyRightIH);
        game.tick();
    };
    const auto doHoldRightAfterIgnoringEverything =
    [&] () {
        manager.actionIgnoringFrames = UINT32_MAX;
        game.tick();
        manager.handleInput(keyRightIH);
        game.tick();
    };
    const auto doHoldRightAfterIgnoringEverything1Frame =
    [&] () {
        manager.actionIgnoringFrames = 1;
        game.tick();
        manager.handleInput(keyRightIH);
        game.tick();
    };
    const auto doHoldCheatModAndShoot =
    [&] () {
        manager.handleInput(keyCtrlIH);
        game.tick();
        manager.handleInput(keyAIH);
        game.tick();
    };
    const auto doWheelMoveRight =
    [&] () {
        manager.handleInput(wheelDownI);
        game.tick();
    };
    const auto doWheelShoot =
    [&] () {
        manager.handleInput(wheelUpI);
        game.tick();
    };
    const auto doDazeAndShoot =
    [&] () {
        game.characters[0].dazedFrames = 4;
        manager.handleInput(keyAIH);
        game.tick();
        manager.handleInput(keyAIR);
        game.tick();
        game.tick();
        game.tick();
        game.tick();
    };
    const auto doHoldJumpAndForceReleaseEverything =
    [&] () {
        manager.handleInput(keySpaceIH);
        game.tick();
        manager.releaseEverything();
        game.tick();
    };
    const auto doHoldMultiRightAndShoot =
    [&] () {
        manager.handleInput(keyDIH);
        game.tick();
    };
    const auto doHoldShootRepeatManyFrames =
    [&] () {
        manager.handleInput(keySIH);
        for(int f = 0; f < 60; f++) { //One full second.
            game.tick();
        }
    };
    const auto doHoldRightP2 =
    [&] () {
        manager.handleInput(analogRightIH);
        game.tick();
    };
    const auto doHoldRightAndUnpause =
    [&] () {
        manager.handleInput(keyEscIH);
        manager.handleInput(keyEscIR);
        game.tick();
        manager.handleInput(keyRightIH);
        game.tick();
        manager.handleInput(keyEscIH);
    };
    const auto doHoldShootAndUnpause =
    [&] () {
        manager.handleInput(keyEscIH);
        manager.handleInput(keyEscIR);
        game.tick();
        manager.handleInput(keyEIH);
        game.tick();
        manager.handleInput(keyEscIH);
    };
    const auto doPauseAndUnpauseMenuConfirm =
    [&] () {
        manager.handleInput(keyEscIH);
        game.tick();
        manager.handleInput(keyEscIR);
        game.tick();
        manager.handleInput(keyAIH);
        game.tick();
        game.tick();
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
    const auto checkP2MovingRight =
    [&] () {
        checkP1Initial();
        checkNrGreater(game.characters[1].movement, 0);
        checkNrEqual(game.characters[1].charge, 0);
        checkNrEqual(game.characters[1].crouching, 0);
        checkNrEqual(game.characters[1].airborne, 0);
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
        checkNrGreater(manager.getValue(PLAYER_ACTION_MOVE_RIGHT, 1), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_MOVE_LEFT, 1), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_JUMP, 1), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_SHOOT, 1), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_PAUSE, 1), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_MENU_OK, 1), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_CHEAT, 1), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_MOVE_RIGHT, 2), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_MOVE_LEFT, 2), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_JUMP, 2), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_SHOOT, 2), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_PAUSE, 2), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_MENU_OK, 2), 0);
        checkNrEqual(manager.getValue(PLAYER_ACTION_CHEAT, 2), 0);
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
    test(
        "Test that doing nothing for 3 frames changes nothing.",
        doNothing3Frames, checkInitial
    );
    test(
        "Test that holding right moves right.",
        doHoldRight, checkP1MovingRight
    );
    test(
        "Test that holding jump starts charging.",
        doHoldJump, checkP1Charging
    );
    test(
        "Test that holding jump and then releasing lifts off.",
        doHoldAndReleaseJump, checkP1Jumping
    );
    test(
        "Test that holding shoot fires only one projectile.",
        doHoldShoot3Frames, checkOneProjectile
    );
    
    //Polling and events.
    test(
        "Test that holding right and polling for the value works.",
        doHoldRight, checkPollingP1Right
    );
    test(
        "Test that holding right and polling for the actual key works.",
        doHoldRight, checkPollingP1RightInput
    );
    
    //Direct events.
    test(
        "Test that holding a shoot button, then another, for a shoot action "
        "configured for direct events, launches two projectiles.",
        doHoldShootThenShootDirect, checkMultipleProjectiles
    );
    test(
        "Test that holding a shoot button, then another, for a shoot action "
        "not configured for direct events, launches one projectile.",
        doHoldShootThenShootNonDirect, checkOneProjectile
    );
    
    //Auto-repeats.
    test(
        "Test that holding an input that auto-repeats "
        "performs its action multiple times.",
        doHoldShootRepeatManyFrames, checkMultipleProjectiles
    );
    
    //Multiplayer.
    test(
        "Test that holding right for player 2 moves only player 2.",
        doHoldRightP2, checkP2MovingRight
    );

    //Game states.
    test(
        "Test that holding a continuous gameplay input during the pause menu "
        "and unpausing performs the move immediately.",
        doHoldRightAndUnpause, checkP1MovingRight
    );
    test(
        "Test that holding a one-shot gameplay input during the pause menu "
        "and unpausing performs the move immediately.",
        doHoldShootAndUnpause, checkOneProjectile
    );
    
    //Ignoring.
    test(
        "Test that holding right and then ignoring moving right (action, "
        "always), no movement occurs.",
        doHoldRightBeforeIgnoringActionAlways, checkInitial
    );
    test(
        "Test that ignoring moving right (action, "
        "always) and then holding right, no movement occurs.",
        doHoldRightAfterIgnoringActionAlways, checkInitial
    );
    test(
        "Test that holding right and then ignoring moving right (source, "
        "always), no movement occurs.",
        doHoldRightBeforeIgnoringSourceAlways, checkInitial
    );
    test(
        "Test that holding right and then ignoring moving right (action, "
        "'now'), no movement occurs.",
        doHoldRightBeforeIgnoringActionNow, checkInitial
    );
    test(
        "Test that ignoring moving right (action, "
        "'now') and then holding right, movement occurs.",
        doHoldRightAfterIgnoringActionNow, checkP1MovingRight
    );
    test(
        "Test that generally ignoring actions, then moving right does nothing",
        doHoldRightAfterIgnoringEverything, checkInitial
    );
    test(
        "Test that generally ignoring actions for one frame, "
        "then moving right moves right",
        doHoldRightAfterIgnoringEverything1Frame, checkP1MovingRight
    );
    
    //Modifiers.
    test(
        "Test if hitting the Ctrl modifier and the shoot button activate "
        "a cheat.",
        doHoldCheatModAndShoot, checkCheatActivated
    );
    
    //Stateless inputs.
    test(
        "Test that scrolling the mouse wheel doesn't hold its action.",
        doWheelMoveRight, checkInitial
    );
    test(
        "Test that scrolling the mouse wheel performs one-off actions.",
        doWheelShoot, checkOneProjectile
    );

    //Queue reinsertion.
    test(
        "Test that performing an action that can't be processed right now "
        "and is reinserted into the queue gets processed later.",
        doDazeAndShoot, checkOneProjectile
    );
    
    //Misc. things.
    test(
        "Test that forcing everything to be released releases a jump.",
        doHoldJumpAndForceReleaseEverything, checkP1Jumping
    );
    test(
        "Test that holding an input that moves right and shoots simultaneously "
        "is recognized.",
        doHoldMultiRightAndShoot, checkP1MovingRightAndOneProjectile
    );
    
    //Tricky cases.
    test(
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
