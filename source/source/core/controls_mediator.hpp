/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for the control-related classes and functions.
 * This is the mediator between Allegro inputs, Pikifen player actions,
 * and the controls manager.
 */

#pragma once

#include <functional>
#include <string>
#include <vector>
#include <unordered_set>

#include <allegro5/allegro.h>

#include "../lib/data_file/data_file.hpp"
#include "../lib/inpution/inpution.hpp"


using std::size_t;
using std::string;
using std::unordered_set;
using std::vector;


#pragma region Constants


//List of player action types.
enum PLAYER_ACTION_TYPE {

    //None.
    PLAYER_ACTION_TYPE_NONE,
    
    //Main.
    
    //Move right.
    PLAYER_ACTION_TYPE_RIGHT,
    
    //Move down.
    PLAYER_ACTION_TYPE_DOWN,
    
    //Move left.
    PLAYER_ACTION_TYPE_LEFT,
    
    //Move up.
    PLAYER_ACTION_TYPE_UP,
    
    //Throw.
    PLAYER_ACTION_TYPE_THROW,
    
    //Whistle.
    PLAYER_ACTION_TYPE_WHISTLE,
    
    //Swap to next standby type.
    PLAYER_ACTION_TYPE_NEXT_TYPE,
    
    //Swap to previous standby type.
    PLAYER_ACTION_TYPE_PREV_TYPE,
    
    //Swap to next leader.
    PLAYER_ACTION_TYPE_NEXT_LEADER,
    
    //Swarm group towards leader cursor.
    PLAYER_ACTION_TYPE_GROUP_CURSOR,
    
    //Dismiss.
    PLAYER_ACTION_TYPE_DISMISS,
    
    //Inventory.
    PLAYER_ACTION_TYPE_INVENTORY,
    
    //Pause.
    PLAYER_ACTION_TYPE_PAUSE,
    
    //Menus.
    
    //Menu navigation right.
    PLAYER_ACTION_TYPE_MENU_RIGHT,
    
    //Menu navigation up.
    PLAYER_ACTION_TYPE_MENU_UP,
    
    //Menu navigation left.
    PLAYER_ACTION_TYPE_MENU_LEFT,
    
    //Menu navigation down.
    PLAYER_ACTION_TYPE_MENU_DOWN,
    
    //Menu navigation OK.
    PLAYER_ACTION_TYPE_MENU_OK,
    
    //Radar pan right.
    PLAYER_ACTION_TYPE_RADAR_RIGHT,
    
    //Radar pan down.
    PLAYER_ACTION_TYPE_RADAR_DOWN,
    
    //Radar pan left.
    PLAYER_ACTION_TYPE_RADAR_LEFT,
    
    //Radar pan up.
    PLAYER_ACTION_TYPE_RADAR_UP,
    
    //Radar zoom in.
    PLAYER_ACTION_TYPE_RADAR_ZOOM_IN,
    
    //Radar zoom out.
    PLAYER_ACTION_TYPE_RADAR_ZOOM_OUT,
    
    //Onion menu change 10 toggle.
    PLAYER_ACTION_TYPE_ONION_CHANGE_10,
    
    //Onion menu select all toggle.
    PLAYER_ACTION_TYPE_ONION_SELECT_ALL,
    
    //Advanced.
    
    //Move leader cursor right.
    PLAYER_ACTION_TYPE_LEADER_CURSOR_RIGHT,
    
    //Move leader cursor down.
    PLAYER_ACTION_TYPE_LEADER_CURSOR_DOWN,
    
    //Move leader cursor left.
    PLAYER_ACTION_TYPE_LEADER_CURSOR_LEFT,
    
    //Move leader cursor up.
    PLAYER_ACTION_TYPE_LEADER_CURSOR_UP,
    
    //Swarm group right.
    PLAYER_ACTION_TYPE_GROUP_RIGHT,
    
    //Swarm group down.
    PLAYER_ACTION_TYPE_GROUP_DOWN,
    
    //Swarm group left.
    PLAYER_ACTION_TYPE_GROUP_LEFT,
    
    //Swarm group up.
    PLAYER_ACTION_TYPE_GROUP_UP,
    
    //Swap to previous leader.
    PLAYER_ACTION_TYPE_PREV_LEADER,
    
    //Change zoom level.
    PLAYER_ACTION_TYPE_CHANGE_ZOOM,
    
    //Zoom in.
    PLAYER_ACTION_TYPE_ZOOM_IN,
    
    //Zoom out.
    PLAYER_ACTION_TYPE_ZOOM_OUT,
    
    //Swap to next standby type maturity.
    PLAYER_ACTION_TYPE_NEXT_MATURITY,
    
    //Swap to previous standby type maturity.
    PLAYER_ACTION_TYPE_PREV_MATURITY,
    
    //Inventory shortcut A.
    PLAYER_ACTION_TYPE_INVENTORY_SHORTCUT_A,
    
    //Inventory shortcut B.
    PLAYER_ACTION_TYPE_INVENTORY_SHORTCUT_B,
    
    //Inventory shortcut C.
    PLAYER_ACTION_TYPE_INVENTORY_SHORTCUT_C,
    
    //Inventory shortcut D.
    PLAYER_ACTION_TYPE_INVENTORY_SHORTCUT_D,
    
    //Custom A.
    PLAYER_ACTION_TYPE_CUSTOM_A,
    
    //Custom B.
    PLAYER_ACTION_TYPE_CUSTOM_B,
    
    //Custom C.
    PLAYER_ACTION_TYPE_CUSTOM_C,
    
    //Toggle the radar.
    PLAYER_ACTION_TYPE_RADAR,
    
    //Menu navigation back.
    PLAYER_ACTION_TYPE_MENU_BACK,
    
    //Menu navigation page to the left.
    PLAYER_ACTION_TYPE_MENU_PAGE_LEFT,
    
    //Menu navigation page to the right.
    PLAYER_ACTION_TYPE_MENU_PAGE_RIGHT,
    
    //General maker tool things.
    
    //Toggle maker console.
    PLAYER_ACTION_TYPE_MT_CONSOLE,
    
    //Set auto-start data.
    PLAYER_ACTION_TYPE_MT_SET_AUTO_START,
    
    //Set song position near loop point.
    PLAYER_ACTION_TYPE_MT_SET_SONG_POS_NEAR_LOOP,
    
    //Maker tool modifier 1.
    PLAYER_ACTION_TYPE_MT_MOD_1,
    
    //Maker tool modifier 2.
    PLAYER_ACTION_TYPE_MT_MOD_2,
    
    //Gameplay maker tools.
    
    //Control camera.
    PLAYER_ACTION_TYPE_MT_CONTROL_CAM,
    
    //Create an area maker reminder.
    PLAYER_ACTION_TYPE_MT_CREATE_REMINDER,
    
    //Delete mob.
    PLAYER_ACTION_TYPE_MT_DELETE_MOB,
    
    //Fill inventory.
    PLAYER_ACTION_TYPE_MT_FILL_INVENTORY,
    
    //Frame advance.
    PLAYER_ACTION_TYPE_MT_FRAME_ADVANCE,
    
    //Hide HUD.
    PLAYER_ACTION_TYPE_MT_HIDE_HUD,
    
    //Hurt mob.
    PLAYER_ACTION_TYPE_MT_HURT_MOB,
    
    //Inspect area.
    PLAYER_ACTION_TYPE_MT_INSPECT_AREA,
    
    //Inspect mob.
    PLAYER_ACTION_TYPE_MT_INSPECT_MOB,
    
    //Save area image.
    PLAYER_ACTION_TYPE_MT_SAVE_AREA_IMAGE,
    
    //Set speed.
    PLAYER_ACTION_TYPE_MT_SET_SPEED,
    
    //Show collision.
    PLAYER_ACTION_TYPE_MT_SHOW_COLLISION,
    
    //Show geometry info.
    PLAYER_ACTION_TYPE_MT_SHOW_GEOMETRY_INFO,
    
    //Show hitboxes.
    PLAYER_ACTION_TYPE_MT_SHOW_HITBOXES,
    
    //Show path info.
    PLAYER_ACTION_TYPE_MT_SHOW_PATH_INFO,
    
    //Show reaches.
    PLAYER_ACTION_TYPE_MT_SHOW_REACHES,
    
    //Spawn Pikmin.
    PLAYER_ACTION_TYPE_MT_SPAWN_PIKMIN,
    
    //Teleport.
    PLAYER_ACTION_TYPE_MT_TELEPORT,
    
    //System.
    
    //System info.
    PLAYER_ACTION_TYPE_SYSTEM_INFO,
    
    //Screenshot.
    PLAYER_ACTION_TYPE_SCREENSHOT,
    
};


//Categories of player action types.
enum PLAYER_ACTION_CAT {

    //None.
    PLAYER_ACTION_CAT_NONE,
    
    //Main.
    PLAYER_ACTION_CAT_MAIN,
    
    //Menus.
    PLAYER_ACTION_CAT_MENUS,
    
    //Advanced.
    PLAYER_ACTION_CAT_ADVANCED,
    
    //General maker tool things.
    PLAYER_ACTION_CAT_GENERAL_MAKER_TOOLS,
    
    //Gameplay maker tools.
    PLAYER_ACTION_CAT_GAMEPLAY_MAKER_TOOLS,
    
    //System.
    PLAYER_ACTION_CAT_SYSTEM,
    
};


//Game states, as far as the controls are concerned.
enum CONTROLS_GAME_STATE {

    //Menus outside the gameplay state.
    CONTROLS_GAME_STATE_MENUS,
    
    //Interlude in the gameplay state.
    CONTROLS_GAME_STATE_INTERLUDE,
    
    //Normal gameplay.
    CONTROLS_GAME_STATE_GAMEPLAY,
    
};


#pragma endregion
#pragma region Classes


/**
 * @brief Data about a type of action that can be performed in the game.
 * This data is pertinent only to Pikifen, not the library.
 */
class PlayerActionType : public Inpution::ActionType {

public:

    //--- Public members ---
    
    //ID of the action type.
    PLAYER_ACTION_TYPE id = PLAYER_ACTION_TYPE_NONE;
    
    //Category, for use in stuff like the options menu.
    PLAYER_ACTION_CAT category = PLAYER_ACTION_CAT_NONE;
    
    //Name, for use in the options menu.
    string name;
    
    //Description, for use in the options menu.
    string description;
    
    //Its name in the options file.
    string internalName;
    
    //String representing of this action type's default control bind.
    string defaultBindStr;
    
    //If true, it's recommended the player has at least one input bound.
    bool recommended = true;
    
};


/**
 * @brief Mediates everything control-related in Pikifen.
 */
class ControlsMediator {

public:

    //--- Public function declarations ---
    
    //- Setup -
    
    void addNewModifier(
        Inpution::ActionTypeId id, const Inpution::InputSource& source
    );
    void addNewActionType(
        PLAYER_ACTION_TYPE id,
        PLAYER_ACTION_CAT category,
        const string& name,
        const string& description,
        const string& internalName,
        const string& defaultBindStr,
        Inpution::ACTION_VALUE_TYPE valueType,
        float autoRepeat = 0.0f,
        float reinsertionTTL = 0.0f,
        bool freezable = false,
        bool recommended = true
    );
    
    //- Basics -
    
    void newFrame(float deltaT);
    
    //- Action queue -
    
    vector<Inpution::Action>& getActionQueue();
    bool getNextAction(Inpution::Action* outAction);
    bool actionQueueContains(
        PLAYER_ACTION_TYPE actionTypeId, int playerNr
    ) const;
    void resetActionQueueIterator();
    
    //- Allegro things -
    
    bool handleAllegroInputEvent(const ALLEGRO_EVENT& ev);
    
    //- Binds -
    
    void loadBindsFromDataNode(DataNode* node, unsigned char playerNr);
    void saveBindsToDataNode(DataNode* node, unsigned char playerNr);
    vector<Inpution::Bind>& getBinds();
    Inpution::Bind findBind(
        const PLAYER_ACTION_TYPE actionTypeId
    ) const;
    Inpution::Bind findBind(
        const string& actionTypeName
    ) const;
    vector<Inpution::Bind> findBinds(
        const PLAYER_ACTION_TYPE actionTypeId
    ) const;
    vector<Inpution::Bind> findBinds(
        const string& actionTypeName
    ) const;
    
    //- Getting information -
    
    const vector<PlayerActionType>& getAllActionTypes() const;
    PlayerActionType getActionTypeById(PLAYER_ACTION_TYPE id) const;
    PLAYER_ACTION_TYPE getActionTypeByIName(const string& iName) const;
    float getValueOfInputSource(const Inpution::InputSource& source) const;
    float getValueOfActionType(PLAYER_ACTION_TYPE id, int playerNr) const;
    
    //- Allegro and string conversions -
    
    string inputSourceToStr(const Inpution::InputSource& s) const;
    Inpution::InputSource strToInputSource(const string& s) const;
    Inpution::Input allegroCharEventToInput(const ALLEGRO_EVENT& ev) const;
    Inpution::Input allegroEventToInput(const ALLEGRO_EVENT& ev) const;
    
    //- Game state and ignoring -
    
    void setGameState(CONTROLS_GAME_STATE state);
    void ignoreActionsForOneFrame();
    void ignoreMenuCloseActions();
    void startIgnoringActionInputSources(
        PLAYER_ACTION_TYPE actionType, int playerNrFilter, bool nowOnly
    );
    void startIgnoringActions();
    void startIgnoringInputSource(
        const Inpution::InputSource& inputSource, bool nowOnly
    );
    void stopIgnoringActions();
    
    bool actionTypesShareInputSource(
        const vector<PLAYER_ACTION_TYPE> actionTypes
    );
    void cleanup();
  
    //- Specific features -
    
    void reinsertAction(const Inpution::Action& action);
    void releaseEverything();
    void releaseInput(const Inpution::InputSource& inputSource);
    void releaseInputs(PLAYER_ACTION_TYPE actionType, int playerNrFilter);
    void setOptions(const Inpution::ManagerOptions& options);
    
    //- Auxiliary -
    
    bool actionTypesShareInputSource(
        const vector<PLAYER_ACTION_TYPE> actionTypes
    ) const;
    bool getInputSourceIsBoundToActionType(
        const Inpution::InputSource& inputSource,
        PLAYER_ACTION_TYPE actionTypeId
    ) const;
    
    
private:

    //--- Private members ---
    
    //List of registered player action types.
    vector<PlayerActionType> playerActionTypes;
    
    //Raw state of each game controller stick.
    map<int, map<int, map<int, float> > > rawSticks;
    
    //Inpution manager.
    Inpution::Manager mgr;
    
    //Whether we should stop ignoring actions when this frame is over.
    bool stopIgnoringActionsAfterFrame = false;
    
};


#pragma endregion
