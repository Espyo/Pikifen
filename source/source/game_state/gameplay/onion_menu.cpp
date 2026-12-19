/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Onion menu classes and functions.
 */

#include <algorithm>

#include "../../core/drawing.hpp"
#include "../../core/game.hpp"
#include "../../core/misc_functions.hpp"
#include "../../util/allegro_utils.hpp"
#include "../../util/string_utils.hpp"
#include "gameplay.hpp"


using DrawInfo = GuiItem::DrawInfo;


namespace ONION_MENU {

//Name of the GUI definition file.
const string GUI_FILE_NAME = "onion_menu";

//Time scale of the Onion/group input icons size animation.
const float INPUT_ANIMATION_TIME_SCALE = 2.5f;

//Maximum scale addition of the Onion/group input icons size animation.
const float INPUT_ANIMATION_VALUE = 0.15f;

//Maximum number of Pikmin types visible without scrolling.
const size_t NR_TYPES_VISIBLE = 6;

//How long to let text turn red for.
const float RED_TEXT_DURATION = 1.0f;

//Name of the Pikmin type GUI definition file.
const string TYPE_GUI_FILE_NAME = "onion_menu_pikmin_type";

}


/**
 * @brief Constructs a new Onion menu object.
 *
 * @param nPtr Pointer to the nest information struct.
 * @param lPtr Leader responsible.
 */
OnionMenu::OnionMenu(
    PikminNest* nPtr, Leader* lPtr
) :
    nestPtr(nPtr),
    leaderPtr(lPtr) {
    
    forIdx(t, nPtr->nestType->pikTypes) {
        types.push_back(
            OnionMenuPikminType(t, nPtr->nestType->pikTypes[t])
        );
    }
    
    //Cancel button.
    gui.backItem =
        new ButtonGuiItem(
        "Cancel", game.sysContent.fntStandard, game.config.guiColors.bad
    );
    gui.backItem->onActivate =
    [this] (float, float) {
        startClosing();
    };
    gui.backItem->onGetTooltip =
    [] () { return "Forget all changes and leave the Onion menu."; };
    gui.addItemP(gui.backItem, "cancel");
    
    //Cancel input icon.
    guiCreateBackInputIcon(&gui, "cancel_input", true);
    
    //Ok button.
    okButton =
        new ButtonGuiItem(
        "Confirm", game.sysContent.fntStandard, game.config.guiColors.good
    );
    okButton->onActivate =
    [this] (float, float) {
        confirm();
    };
    okButton->onGetTooltip =
    [] () { return "Confirm changes."; };
    gui.addItemP(okButton, "ok");
    
    //Ok input.
    GuiItem* okInput = new GuiItem();
    okInput->onDrawP =
    [this] (const DrawInfo & draw) {
        drawPlayerActionInputSourceIcon(
            PLAYER_ACTION_TYPE_MENU_OK, draw.center, draw.size,
            true, game.sysContent.fntSlim, draw.tint, true, true
        );
    };
    gui.addItemP(okInput, "ok_input");
    
    //Field amount text.
    fieldAmountText =
        new TextGuiItem("", game.sysContent.fntStandard);
    fieldAmountText->onDrawP =
    [this] (const DrawInfo & draw) {
        const ALLEGRO_COLOR TEXT_COLOR = al_map_rgb(188, 230, 230);
        const ALLEGRO_COLOR ERROR_COLOR = al_map_rgb(224, 0, 0);
        
        int totalDelta = 0;
        forIdx(t, this->types) {
            totalDelta += this->types[t].delta;
        }
        
        ALLEGRO_COLOR color = tintColor(TEXT_COLOR, draw.tint);
        const auto& redIt = this->redItems.find(fieldAmountText);
        if(redIt != this->redItems.end()) {
            color =
                interpolateColor(
                    redIt->second,
                    0, ONION_MENU::RED_TEXT_DURATION,
                    color, tintColor(ERROR_COLOR, draw.tint)
                );
        }
        
        float juicyGrowAmount = fieldAmountText->getJuiceValue();
        drawText(
            "Field: " +
            i2s(game.states.gameplay->mobs.pikmin.size() + totalDelta),
            game.sysContent.fntStandard, draw.center,
            draw.size * GUI::STANDARD_CONTENT_SIZE, color,
            ALLEGRO_ALIGN_CENTER, V_ALIGN_MODE_CENTER, 0,
            Point(1.0f + juicyGrowAmount)
        );
    };
    gui.addItemP(fieldAmountText, "field");
    
    //Change ten at a time button.
    changeTenButton = new ButtonGuiItem("", game.sysContent.fntStandard);
    changeTenButton->forceSquare = true;
    changeTenButton->onActivate =
    [this] (float, float) {
        toggleChangeTen();
    };
    changeTenButton->onDrawP =
    [this] (const DrawInfo & draw) {
        float juicyGrowAmount = changeTenButton->getJuiceValue();
        drawBitmapInBox(
            changeTen ?
            game.sysContent.bmpOnionMenu10 :
            game.sysContent.bmpOnionMenu1,
            draw.center, (draw.size * (0.8f + juicyGrowAmount)), true, true,
            0.0f, draw.tint
        );
        changeTenButton->defDrawCode(draw);
    };
    changeTenButton->onGetTooltip =
    [this] () {
        if(changeTen) {
            return
                "Changing the numbers by ten at a time. "
                "Press to change by one.";
        } else {
            return
                "Changing the numbers by one at a time. "
                "Press to change by ten.";
        }
    };
    gui.addItemP(changeTenButton, "change_ten");
    
    //Change ten at a time input.
    GuiItem* changeTenInput = new GuiItem();
    changeTenInput->onDrawP =
    [this] (const DrawInfo & draw) {
        drawPlayerActionInputSourceIcon(
            PLAYER_ACTION_TYPE_ONION_CHANGE_10, draw.center, draw.size,
            true, game.sysContent.fntSlim, draw.tint, true, true
        );
    };
    gui.addItemP(changeTenInput, "change_ten_input");
    
    //Select all button.
    selectAllButton = new ButtonGuiItem("", game.sysContent.fntStandard);
    selectAllButton->forceSquare = true;
    selectAllButton->onActivate =
    [this] (float, float) {
        toggleSelectAll();
    };
    selectAllButton->onDrawP =
    [this] (const DrawInfo & draw) {
        float juicyGrowAmount = selectAllButton->getJuiceValue();
        drawBitmapInBox(
            selectAll ?
            game.sysContent.bmpOnionMenuAll :
            game.sysContent.bmpOnionMenuSingle,
            draw.center, (draw.size * (0.8f + juicyGrowAmount)), true, true,
            0.0f, draw.tint
        );
        selectAllButton->defDrawCode(draw);
    };
    selectAllButton->visible = types.size() > 1;
    selectAllButton->focusable = types.size() > 1;
    selectAllButton->onGetTooltip =
    [this] () {
        if(selectAll) {
            return
                "Controlling all Pikmin types at once. "
                "Press to control one at a time.";
        } else {
            return
                "Controlling one Pikmin type at a time. "
                "Press to control all at once.";
        }
    };
    gui.addItemP(selectAllButton, "select_all");
    
    //Select all input.
    GuiItem* selectAllInput = new GuiItem();
    selectAllInput->onDrawP =
    [this] (const DrawInfo & draw) {
        drawPlayerActionInputSourceIcon(
            PLAYER_ACTION_TYPE_ONION_SELECT_ALL, draw.center, draw.size,
            true, game.sysContent.fntSlim, draw.tint, true, true
        );
    };
    selectAllInput->visible = types.size() > 1;
    gui.addItemP(selectAllInput, "select_all_input");
    
    //List box.
    listItem = new ListGuiItem();
    listItem->horizontal = true;
    gui.addItemP(listItem, "list");
    
    //List scrollbar.
    ScrollGuiItem* listScroll = new ScrollGuiItem();
    listScroll->horizontal = true;
    listScroll->listItem = listItem;
    gui.addItemP(listScroll, "list_scroll");
    
    //Items for each Pikmin type.
    forIdx(t, types) {
        //Full type item.
        GuiItem* fullTypeItem = new GuiItem();
        fullTypeItem->onMenuSNAction =
        [this, t] (PLAYER_ACTION_TYPE playerActionId) {
            return doButtonSNLogic(playerActionId, t);
        };
        fullTypeItem->focusableFromMouse = false;
        fullTypeItem->onGetTooltip =
        [this, t] () {
            OnionMenuPikminType* tPtr = &this->types[t];
            return
                "Call or store " + getTransferAmountStr() + " " +
                tPtr->pikType->name + ".";
        };
        listItem->addChild(fullTypeItem);
        gui.addItemP(fullTypeItem, "full_type");
        fullTypeItems.push_back(fullTypeItem);
        
        //Onion icon.
        GuiItem* onionIcon = new GuiItem(false);
        onionIcon->forceSquare = true;
        onionIcon->onDrawP =
        [this, nPtr, onionIcon] (const DrawInfo & draw) {
            if(nPtr->nestType->bmpIcon) {
                float juicyGrowAmount = onionIcon->getJuiceValue();
                drawBitmapInBox(
                    nPtr->nestType->bmpIcon, draw.center,
                    (draw.size * 0.8f) + juicyGrowAmount, true, true,
                    0.0f, draw.tint
                );
            }
        };
        listItem->addChild(onionIcon);
        gui.addItemP(onionIcon, "onion_button");
        onionIconItems.push_back(onionIcon);
        
        //Onion button.
        ButtonGuiItem* onionButton =
            new ButtonGuiItem("", game.sysContent.fntStandard);
        onionButton->forceSquare = true;
        onionButton->onDrawP =
        [this, onionButton] (const DrawInfo & draw) {
            if(spatNavMode) return;
            float juicyGrowAmount = onionButton->getJuiceValue();
            drawButton(
                draw.center,
                draw.size + juicyGrowAmount,
                "", game.sysContent.fntStandard, COLOR_WHITE,
                onionButton->focused, 0.0f, draw.tint
            );
        };
        onionButton->onActivate =
        [this, t, onionButton] (float, float) {
            doButtonLogic(false, t, false);
        };
        onionButton->canAutoRepeat = true;
        onionButton->focusableFromSN = false;
        onionButton->onGetTooltip =
        [this, t] () {
            OnionMenuPikminType* tPtr = &this->types[t];
            return
                "Store " + getTransferAmountStr() + " " +
                tPtr->pikType->name + " inside.";
        };
        listItem->addChild(onionButton);
        gui.addItemP(onionButton, "onion_button");
        onionButtonItems.push_back(onionButton);
        
        //Onion amount text.
        GuiItem* onionAmountText = new GuiItem(false);
        onionAmountText->onDrawP =
            [this, t, onionAmountText]
        (const DrawInfo & draw) {
            const ALLEGRO_COLOR BG_COLOR = al_map_rgba(188, 230, 230, 128);
            const ALLEGRO_COLOR TEXT_COLOR = COLOR_WHITE;
            const ALLEGRO_COLOR ERROR_COLOR = al_map_rgb(224, 0, 0);
            
            OnionMenuPikminType* tPtr = &this->types[t];
            
            size_t realOnionAmount =
                this->nestPtr->getAmountByType(tPtr->pikType);
                
            drawFilledRoundedRatioRectangle(
                draw.center, draw.size, 0.30f,
                tintColor(BG_COLOR, draw.tint)
            );
            
            ALLEGRO_COLOR color = tintColor(TEXT_COLOR, draw.tint);
            const auto& redIt = this->redItems.find(onionAmountText);
            if(redIt != this->redItems.end()) {
                color =
                    interpolateColor(
                        redIt->second,
                        0, ONION_MENU::RED_TEXT_DURATION,
                        color, tintColor(ERROR_COLOR, draw.tint)
                    );
            }
            
            float juicyGrowAmount = onionAmountText->getJuiceValue();
            drawText(
                i2s(realOnionAmount - tPtr->delta),
                game.sysContent.fntAreaName, draw.center,
                draw.size * GUI::STANDARD_CONTENT_SIZE, color,
                ALLEGRO_ALIGN_CENTER, V_ALIGN_MODE_CENTER, 0,
                Point(1.0f + juicyGrowAmount)
            );
        };
        listItem->addChild(onionAmountText);
        gui.addItemP(onionAmountText, "onion_amount");
        onionAmountItems.push_back(onionAmountText);
        
        //Onion button input icon.
        GuiItem* onionButtonInput = new GuiItem();
        onionButtonInput->onDrawP =
        [this, fullTypeItem] (const DrawInfo & draw) {
            if(!spatNavMode) return;
            if(gui.getFocusedItem() != fullTypeItem) return;
            Point finalSize =
                draw.size * (
                    1.0f + sin(
                        game.timePassed *
                        ONION_MENU::INPUT_ANIMATION_TIME_SCALE
                    ) * ONION_MENU::INPUT_ANIMATION_VALUE
                );
            drawPlayerActionInputSourceIcon(
                PLAYER_ACTION_TYPE_MENU_UP, draw.center, finalSize,
                true, game.sysContent.fntSlim, draw.tint, true, true
            );
        };
        listItem->addChild(onionButtonInput);
        gui.addItemP(onionButtonInput, "onion_button_input");
        onionButtonInputItems.push_back(onionButtonInput);
        
        //Group button input icon.
        GuiItem* groupButtonInput = new GuiItem();
        groupButtonInput->onDrawP =
        [this, fullTypeItem] (const DrawInfo & draw) {
            if(!spatNavMode) return;
            if(gui.getFocusedItem() != fullTypeItem) return;
            Point finalSize =
                draw.size * (
                    1.0f + sin(
                        game.timePassed *
                        ONION_MENU::INPUT_ANIMATION_TIME_SCALE + TAU / 2.0f
                    ) * ONION_MENU::INPUT_ANIMATION_VALUE
                );
            drawPlayerActionInputSourceIcon(
                PLAYER_ACTION_TYPE_MENU_DOWN, draw.center, finalSize,
                true, game.sysContent.fntSlim, draw.tint, true, true
            );
        };
        listItem->addChild(groupButtonInput);
        gui.addItemP(groupButtonInput, "group_button_input");
        groupButtonInputItems.push_back(groupButtonInput);
        
        //Group icon.
        GuiItem* groupIcon = new GuiItem(false);
        groupIcon->forceSquare = true;
        groupIcon->onDrawP =
        [this, t, groupIcon] (const DrawInfo & draw) {
            OnionMenuPikminType* tPtr = &this->types[t];
            float juicyGrowAmount = groupIcon->getJuiceValue();
            if(tPtr->pikType->bmpIcon) {
                drawBitmapInBox(
                    tPtr->pikType->bmpIcon, draw.center,
                    (draw.size * 0.8f) + juicyGrowAmount, true, true,
                    0.0f, draw.tint
                );
            }
        };
        listItem->addChild(groupIcon);
        gui.addItemP(groupIcon, "group_button");
        groupIconItems.push_back(groupIcon);
        
        //Group button.
        ButtonGuiItem* groupButton =
            new ButtonGuiItem("", game.sysContent.fntStandard);
        groupButton->forceSquare = true;
        groupButton->onDrawP =
        [this, groupButton] (const DrawInfo & draw) {
            if(spatNavMode) return;
            float juicyGrowAmount = groupButton->getJuiceValue();
            drawButton(
                draw.center,
                draw.size + juicyGrowAmount,
                "", game.sysContent.fntStandard, COLOR_WHITE,
                groupButton->focused, 0.0f, draw.tint
            );
        };
        groupButton->onActivate =
        [this, t, groupButton] (float, float) {
            doButtonLogic(true, t, false);
        };
        groupButton->canAutoRepeat = true;
        groupButton->focusableFromSN = false;
        groupButton->onGetTooltip =
        [this, t] () {
            OnionMenuPikminType* tPtr = &this->types[t];
            return
                "Call " + getTransferAmountStr() + " " +
                tPtr->pikType->name + " to the group.";
        };
        listItem->addChild(groupButton);
        gui.addItemP(groupButton, "group_button");
        groupButtonItems.push_back(groupButton);
        
        //Group amount text.
        GuiItem* groupAmountText = new GuiItem(false);
        groupAmountText->onDrawP =
            [this, t, groupAmountText]
        (const DrawInfo & draw) {
            const ALLEGRO_COLOR BG_COLOR = al_map_rgba(188, 230, 230, 128);
            const ALLEGRO_COLOR TEXT_COLOR = COLOR_WHITE;
            const ALLEGRO_COLOR ERROR_COLOR = al_map_rgb(224, 0, 0);
            
            OnionMenuPikminType* tPtr = &this->types[t];
            
            size_t realGroupAmount =
                this->leaderPtr->group->getAmountByType(tPtr->pikType);
                
            drawFilledRoundedRatioRectangle(
                draw.center, draw.size, 0.30f,
                tintColor(BG_COLOR, draw.tint)
            );
            
            ALLEGRO_COLOR color = tintColor(TEXT_COLOR, draw.tint);
            const auto& redIt = this->redItems.find(groupAmountText);
            if(redIt != this->redItems.end()) {
                color =
                    interpolateColor(
                        redIt->second,
                        0, ONION_MENU::RED_TEXT_DURATION,
                        color, ERROR_COLOR
                    );
            }
            
            float juicyGrowAmount = groupAmountText->getJuiceValue();
            drawText(
                i2s(realGroupAmount + tPtr->delta),
                game.sysContent.fntAreaName, draw.center,
                draw.size * GUI::STANDARD_CONTENT_SIZE, color,
                ALLEGRO_ALIGN_CENTER, V_ALIGN_MODE_CENTER, 0,
                Point(1.0f + juicyGrowAmount)
            );
        };
        listItem->addChild(groupAmountText);
        gui.addItemP(groupAmountText, "group_amount");
        groupAmountItems.push_back(groupAmountText);
    }
    
    //Onion's all button.
    onionAllButton =
        new ButtonGuiItem("", game.sysContent.fntStandard);
    onionAllButton->onDrawP =
    [this] (const DrawInfo & draw) {
        float juicyGrowAmount = onionAllButton->getJuiceValue();
        drawButton(
            draw.center,
            draw.size + juicyGrowAmount,
            "", game.sysContent.fntStandard, COLOR_WHITE,
            onionAllButton->focused, 0.0f, draw.tint
        );
    };
    onionAllButton->onActivate =
    [this] (float, float) {
        doButtonLogic(false, 0, false);
    };
    onionAllButton->onMenuSNAction =
    [this] (PLAYER_ACTION_TYPE playerActionId) {
        return doButtonSNLogic(playerActionId, 0);
    };
    onionAllButton->canAutoRepeat = true;
    onionAllButton->focusableFromSN = false;
    onionAllButton->onGetTooltip =
    [this] () {
        return
            "Store " + getTransferAmountStr() +
            " Pikmin of each type inside.";
    };
    listItem->addChild(onionAllButton);
    gui.addItemP(onionAllButton, "onion_all_button");
    
    //Group's all button.
    groupAllButton =
        new ButtonGuiItem("", game.sysContent.fntStandard);
    groupAllButton->onDrawP =
    [this] (const DrawInfo & draw) {
        float juicyGrowAmount = groupAllButton->getJuiceValue();
        drawButton(
            draw.center,
            draw.size + juicyGrowAmount,
            "", game.sysContent.fntStandard, COLOR_WHITE,
            groupAllButton->focused, 0.0f, draw.tint
        );
    };
    groupAllButton->onActivate =
    [this] (float, float) {
        doButtonLogic(true, 0, false);
    };
    groupAllButton->onMenuSNAction =
    [this] (PLAYER_ACTION_TYPE playerActionId) {
        return doButtonSNLogic(playerActionId, 0);
    };
    groupAllButton->canAutoRepeat = true;
    groupAllButton->focusableFromSN = false;
    groupAllButton->onGetTooltip =
    [this] () {
        return
            "Call " + getTransferAmountStr() +
            " Pikmin of each type to the group.";
    };
    listItem->addChild(groupAllButton);
    gui.addItemP(groupAllButton, "group_all_button");
    
    //All types item.
    fullTypeAllItem = new GuiItem();
    fullTypeAllItem->onMenuSNAction =
    [this] (PLAYER_ACTION_TYPE playerActionId) {
        return doButtonSNLogic(playerActionId, 0);
    };
    fullTypeAllItem->focusableFromMouse = false;
    fullTypeAllItem->onGetTooltip =
    [this] () {
        return
            "Call or store " + getTransferAmountStr() + " " +
            "Pikmin of each type.";
    };
    listItem->addChild(fullTypeAllItem);
    gui.addItemP(fullTypeAllItem, "full_type_all");
    fullTypeItems.push_back(fullTypeAllItem);
    
    //List padding dummy item.
    listPaddingDummyItem = new GuiItem();
    listItem->addChild(listPaddingDummyItem);
    gui.addItemP(listPaddingDummyItem);
    
    //Tooltip text.
    TooltipGuiItem* tooltipText =
        new TooltipGuiItem(&gui);
    gui.addItemP(tooltipText, "tooltip");
    
    //Add custom items and set the coordinates.
    DataNode* guiFile = &game.content.guiDefs.list[ONION_MENU::GUI_FILE_NAME];
    gui.readDataFile(guiFile);
    
    DataNode* typeGuiFile =
        &game.content.guiDefs.list[ONION_MENU::TYPE_GUI_FILE_NAME];
    gui.readDataFile(typeGuiFile);
    
    //Finishing touches.
    update();
    updateSpatNavMode();
    if(spatNavMode) {
        gui.setFocusedItemP(fullTypeItems[0], true);
    } else {
        gui.setFocusedItemP(groupButtonItems[0], true);
    }
    gui.startAnimation(
        GUI_MANAGER_ANIM_UP_TO_CENTER,
        GAMEPLAY::MENU_ENTRY_HUD_MOVE_TIME
    );
}


/**
 * @brief Destroys the Onion menu object.
 */
OnionMenu::~OnionMenu() {
    gui.destroy();
}


/**
 * @brief Returns whether it's possible to add one Pikmin from the
 * Onion to the group.
 *
 * @param typeIdx Index of the Onion's Pikmin type.
 * @return The transfer's result.
 */
ONION_TRANSFER_RESULT OnionMenu::canAddToGroup(size_t typeIdx) {
    size_t realOnionAmount =
        nestPtr->getAmountByType(nestPtr->nestType->pikTypes[typeIdx]);
        
    //First, check if there are enough in the Onion to take out.
    if((signed int) (realOnionAmount - types[typeIdx].delta) <= 0) {
        return ONION_TRANSFER_RESULT_NONE_IN_ONION;
    }
    
    //Next, check if the addition won't make the field amount hit the limit.
    int totalDelta = 0;
    forIdx(t, types) {
        totalDelta += types[t].delta;
    }
    if(
        game.states.gameplay->mobs.pikmin.size() + totalDelta >=
        game.curArea->getMaxPikminInField()
    ) {
        return ONION_TRANSFER_RESULT_FIELD_FULL;
    }
    
    //All good!
    return ONION_TRANSFER_RESULT_OK;
}


/**
 * @brief Returns whether it's possible to add one Pikmin from the
 * group to the Onion.
 *
 * @param typeIdx Index of the Onion's Pikmin type.
 * @return The transfer's result.
 */
ONION_TRANSFER_RESULT OnionMenu::canAddToOnion(size_t typeIdx) {
    size_t realGroupAmount =
        leaderPtr->group->getAmountByType(nestPtr->nestType->pikTypes[typeIdx]);
        
    //First, check if there are enough in the group to put in.
    if((signed int) (realGroupAmount + types[typeIdx].delta) <= 0) {
        return ONION_TRANSFER_RESULT_NONE_IN_GROUP;
    }
    
    //All good!
    return ONION_TRANSFER_RESULT_OK;
}


/**
 * @brief Confirms the player's changes, and sets up the Pikmin to climb up the
 * Onion, if any, and sets up the Onion to spit out Pikmin, if any.
 */
void OnionMenu::confirm() {
    forIdx(t, types) {
        if(types[t].delta > 0) {
            nestPtr->requestPikmin(t, types[t].delta, leaderPtr);
        } else if(types[t].delta < 0) {
            leaderPtr->orderPikminToOnion(
                types[t].pikType, nestPtr, -types[t].delta
            );
        }
    }
    
    startClosing();
}


/**
 * @brief Does all of the logic for either an Onion or a group button
 * having been pressed, no matter which way that happened.
 *
 * @param toGroup Whether the transfer is to the group or to the Onion.
 * @param typeIdx Index of the Onion's Pikmin type, if applicable.
 * @param fromSN Whether it came from spatial navigation.
 */
void OnionMenu::doButtonLogic(
    bool toGroup, size_t typeIdx, bool fromSN
) {
    GuiItem* relevantItem = nullptr;
    if(toGroup) {
        if(selectAll) {
            relevantItem = groupAllButton;
        } else {
            relevantItem = groupButtonItems[typeIdx];
        }
    } else {
        if(selectAll) {
            relevantItem = onionAllButton;
        } else {
            relevantItem = onionButtonItems[typeIdx];
        }
    }
    
    ONION_TRANSFER_RESULT result = transfer(toGroup, typeIdx);
    
    if(!fromSN) {
        if(result != ONION_TRANSFER_RESULT_OK) {
            relevantItem->playFailSound = true;
        }
    } else {
        if(result == ONION_TRANSFER_RESULT_OK) {
            game.audio.addNewUiSoundSource(
                game.sysContent.sndMenuActivate, { .volume = 0.75f }
            );
        } else {
            game.audio.addNewUiSoundSource(
                game.sysContent.sndMenuFail, { .volume = 0.75f }
            );
        }
    }
}


/**
 * @brief Does all of the logic for the player having chosen to store or
 * call a Pikmin via directional menu inputs.
 *
 * @param playerActionId Player action.
 * @param typeIdx Index of the Onion's Pikmin type, if applicable.
 * @return Whether the action was consumed.
 */
bool OnionMenu::doButtonSNLogic(
    PLAYER_ACTION_TYPE playerActionId, size_t typeIdx
) {
    if(playerActionId == PLAYER_ACTION_TYPE_MENU_UP) {
        doButtonLogic(false, typeIdx, true);
        return true;
    } else if(playerActionId == PLAYER_ACTION_TYPE_MENU_DOWN) {
        doButtonLogic(true, typeIdx, true);
        return true;
    }
    return false;
}


/**
 * @brief Returns "ten" or "one", depending on the amount of Pikmin slated to
 * be transferred each transfer. Used in tooltips.
 *
 * @return "ten" or "one".
 */
string OnionMenu::getTransferAmountStr() {
    return changeTen ? "ten" : "one";
}


/**
 * @brief Makes the Onion and group buttons juicy grow.
 */
void OnionMenu::growButtons() {
    forIdx(t, types) {
        onionIconItems[t]->startJuiceAnimation(
            GuiItem::JUICE_TYPE_GROW_ICON
        );
        onionButtonItems[t]->startJuiceAnimation(
            GuiItem::JUICE_TYPE_GROW_ICON
        );
        groupIconItems[t]->startJuiceAnimation(
            GuiItem::JUICE_TYPE_GROW_ICON
        );
        groupButtonItems[t]->startJuiceAnimation(
            GuiItem::JUICE_TYPE_GROW_ICON
        );
        fullTypeItems[t]->startJuiceAnimation(
            GuiItem::JUICE_TYPE_GROW_ICON
        );
    }
    onionAllButton->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_ICON
    );
    groupAllButton->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_ICON
    );
    fullTypeAllItem->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_ICON
    );
}


/**
 * @brief Handles an Allegro event related to user input.
 *
 * @param ev Event to handle.
 */
void OnionMenu::handleAllegroInputEvent(const ALLEGRO_EVENT& ev) {
    if(!gui.shouldHandleEvents()) return;
    if(closing) return;
    gui.handleAllegroInputEvent(ev);
}


/**
 * @brief Handles a player action.
 *
 * @param action Data about the player action.
 */
void OnionMenu::handlePlayerAction(const Inpution::Action& action) {
    if(!gui.shouldHandleEvents()) return;
    
    switch(action.actionTypeId) {
    case PLAYER_ACTION_TYPE_ONION_CHANGE_10: {
        if(action.value >= 0.5f) {
            changeTenButton->activate();
        }
        break;
    } case PLAYER_ACTION_TYPE_ONION_SELECT_ALL: {
        if(action.value >= 0.5f) {
            selectAllButton->activate();
        }
        break;
    } case PLAYER_ACTION_TYPE_MENU_OK: {
        if(action.value >= 0.5f) {
            okButton->activate();
        }
        break;
    }
    }
    
    gui.handlePlayerAction(action);
}


/**
 * @brief Makes a given GUI item turn red.
 *
 * @param item The item.
 */
void OnionMenu::makeGuiItemRed(GuiItem* item) {
    redItems[item] = ONION_MENU::RED_TEXT_DURATION;
}


/**
 * @brief Starts the closing process.
 */
void OnionMenu::startClosing() {
    closing = true;
    closingTimer = GAMEPLAY::MENU_EXIT_HUD_MOVE_TIME;
    gui.startAnimation(
        GUI_MANAGER_ANIM_CENTER_TO_UP, GAMEPLAY::MENU_EXIT_HUD_MOVE_TIME
    );
    gui.responsive = false;
    forIdx(p, game.states.gameplay->players) {
        Player& player = game.states.gameplay->players[p];
        player.hud->gui.startAnimation(
            GUI_MANAGER_ANIM_OUT_TO_IN,
            GAMEPLAY::MENU_EXIT_HUD_MOVE_TIME
        );
    }
}


/**
 * @brief Ticks time by one frame of logic.
 *
 * @param deltaT How long the frame's tick is, in seconds.
 */
void OnionMenu::tick(float deltaT) {
    //Correct the amount of wanted group members, if they are invalid.
    int totalDelta = 0;
    
    forIdx(t, nestPtr->nestType->pikTypes) {
        //Get how many the player really has with them.
        int realGroupAmount =
            (int) leaderPtr->group->getAmountByType(
                nestPtr->nestType->pikTypes[t]
            );
            
        //Make sure the player can't request to store more than what they have.
        types[t].delta = std::max(-realGroupAmount, (int) types[t].delta);
        
        //Get how many are really in the Onion.
        int realOnionAmount =
            (int) nestPtr->getAmountByType(nestPtr->nestType->pikTypes[t]);
            
        //Make sure the player can't request to call more than the Onion has.
        types[t].delta = std::min(realOnionAmount, (int) types[t].delta);
        
        //Calculate the total delta.
        totalDelta += types[t].delta;
    }
    
    //Make sure the player can't request to have more than the field limit.
    int deltaOverLimit =
        (int) game.states.gameplay->mobs.pikmin.size() +
        totalDelta - (int) game.curArea->getMaxPikminInField();
        
    while(deltaOverLimit > 0) {
        vector<size_t> candidateTypes;
        
        forIdx(t, nestPtr->nestType->pikTypes) {
            int realGroupAmount =
                (int) leaderPtr->group->getAmountByType(
                    nestPtr->nestType->pikTypes[t]
                );
                
            if((-types[t].delta) < realGroupAmount) {
                //It's possible to take away from this type's delta request.
                candidateTypes.push_back(t);
            }
        }
        
        //Figure out the type with the largest delta.
        size_t bestType = 0;
        int bestTypeDelta = types[candidateTypes[0]].delta;
        for(size_t t = 1; t < candidateTypes.size(); t++) {
            if(types[candidateTypes[t]].delta > bestTypeDelta) {
                bestType = candidateTypes[t];
                bestTypeDelta = types[candidateTypes[t]].delta;
            }
        }
        
        //Finally, remove one request from this type.
        types[candidateTypes[bestType]].delta--;
        deltaOverLimit--;
    }
    
    //Animate red text, if any.
    for(auto w = redItems.begin(); w != redItems.end();) {
        w->second -= deltaT;
        if(w->second <= 0.0f) {
            w = redItems.erase(w);
        } else {
            ++w;
        }
    }
    
    //Decide the display and navigation mode.
    updateSpatNavMode();
    
    //Tick the GUI.
    gui.tick(deltaT);
    
    //Tick the background.
    const float bgAlphaMultSpeed =
        1.0f / GAMEPLAY::MENU_ENTRY_HUD_MOVE_TIME;
    const float diff =
        closing ? -bgAlphaMultSpeed : bgAlphaMultSpeed;
    bgAlphaMult = std::clamp(bgAlphaMult + diff * deltaT, 0.0f, 1.0f);
    
    //Tick the menu closing.
    if(closing) {
        closingTimer -= deltaT;
        if(closingTimer <= 0.0f) {
            toDelete = true;
        }
    }
}


/**
 * @brief Toggles the "change 10" mode.
 *
 * @return Whether it succeeded.
 */
bool OnionMenu::toggleChangeTen() {
    changeTenButton->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_TEXT_ELASTIC_HIGH
    );
    changeTen = !changeTen;
    return true;
}


/**
 * @brief Toggles the "select all" mode.
 *
 * @return Whether it succeeded.
 */
bool OnionMenu::toggleSelectAll() {
    if(types.size() <= 1) return false;
    
    selectAll = !selectAll;
    growButtons();
    selectAllButton->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_TEXT_ELASTIC_HIGH
    );
    
    update();
    
    return true;
}


/**
 * @brief Transfers some Pikmin, if possible. This moves either one or ten
 * depending on changeTen, moves from either one type or from each type
 * depending on selectAll, and moves to either direction.
 *
 * @param toGroup Whether the transfer is to the group or to the Onion.
 * @param typeIdx Index of the Onion's Pikmin type, if applicable.
 * @return Success if any transfer succeeded, otherwise the failure reason.
 */
ONION_TRANSFER_RESULT OnionMenu::transfer(bool toGroup, size_t typeIdx) {
    bool success = false;
    ONION_TRANSFER_RESULT latestError = ONION_TRANSFER_RESULT_OK;
    const size_t amountToTransfer = changeTen ? 10 : 1;
    const size_t firstTypeIdx = selectAll ? 0 : typeIdx;
    const size_t lastTypeIdx = selectAll ? types.size() - 1 : typeIdx;
    
    for(size_t p = 0; p < amountToTransfer; p++) {
        for(size_t t = firstTypeIdx; t <= lastTypeIdx; t++) {
            ONION_TRANSFER_RESULT oneResult =
                toGroup ? canAddToGroup(t) : canAddToOnion(t);
                
            switch(oneResult) {
            case ONION_TRANSFER_RESULT_OK: {
                if(toGroup) {
                    types[t].delta++;
                    onionAmountItems[t]->startJuiceAnimation(
                        GuiItem::JUICE_TYPE_GROW_TEXT_HIGH
                    );
                    groupAmountItems[t]->startJuiceAnimation(
                        GuiItem::JUICE_TYPE_GROW_TEXT_HIGH
                    );
                    fieldAmountText->startJuiceAnimation(
                        GuiItem::JUICE_TYPE_GROW_TEXT_MEDIUM
                    );
                } else {
                    types[t].delta--;
                    onionAmountItems[t]->startJuiceAnimation(
                        GuiItem::JUICE_TYPE_GROW_TEXT_HIGH
                    );
                    groupAmountItems[t]->startJuiceAnimation(
                        GuiItem::JUICE_TYPE_GROW_TEXT_HIGH
                    );
                    fieldAmountText->startJuiceAnimation(
                        GuiItem::JUICE_TYPE_GROW_TEXT_MEDIUM
                    );
                }
                success = true;
                break;
                
            } case ONION_TRANSFER_RESULT_NONE_IN_ONION: {
                makeGuiItemRed(onionAmountItems[t]);
                latestError = oneResult;
                break;
                
            } case ONION_TRANSFER_RESULT_NONE_IN_GROUP: {
                makeGuiItemRed(groupAmountItems[t]);
                latestError = oneResult;
                break;
                
            } case ONION_TRANSFER_RESULT_FIELD_FULL: {
                makeGuiItemRed(fieldAmountText);
                latestError = oneResult;
                break;
                
            }
            }
        }
    }
    
    return success ? ONION_TRANSFER_RESULT_OK : latestError;
}


/**
 * @brief Updates some things about the Onion's state, especially caches.
 */
void OnionMenu::update() {
    //Calculate size and position things.
    float columnWidth = onionButtonItems[0]->getRawRatioRect().size.x;
    columnWidth = std::max(columnWidth, onionAmountItems[0]->getRawRatioRect().size.x);
    columnWidth = std::max(columnWidth, groupButtonItems[0]->getRawRatioRect().size.x);
    columnWidth = std::max(columnWidth, groupAmountItems[0]->getRawRatioRect().size.x);
    columnWidth = std::max(columnWidth, fullTypeItems[0]->getRawRatioRect().size.x);
    float visibleColWidthSums = columnWidth * ONION_MENU::NR_TYPES_VISIBLE;
    float visibleColPaddingSums = 1.0f - visibleColWidthSums;
    float columnPadding =
        visibleColPaddingSums / (ONION_MENU::NR_TYPES_VISIBLE + 1);
        
    float listWidth =
        columnWidth * types.size() + columnPadding * (types.size() + 1);
    float listStartX = 0.0f;
    if(listWidth < 1.0f) {
        listStartX = (1.0f - listWidth) / 2.0f;
    }
    
    //Assign the coordinates of each type GUI item.
    float curX = listStartX;
    forIdx(t, types) {
        curX += columnPadding + columnWidth / 2.0f;
        Rect rect = onionIconItems[t]->getRawRatioRect();
        rect.center.x = curX;
        onionIconItems[t]->setRawRatioRect(rect);
        
        rect = onionButtonItems[t]->getRawRatioRect();
        rect.center.x = curX;
        onionButtonItems[t]->setRawRatioRect(rect);
        
        rect = onionAmountItems[t]->getRawRatioRect();
        rect.center.x = curX;
        onionAmountItems[t]->setRawRatioRect(rect);
        
        rect = onionButtonInputItems[t]->getRawRatioRect();
        rect.center.x = curX;
        onionButtonInputItems[t]->setRawRatioRect(rect);
        
        rect = groupButtonInputItems[t]->getRawRatioRect();
        rect.center.x = curX;
        groupButtonInputItems[t]->setRawRatioRect(rect);
        
        rect = groupIconItems[t]->getRawRatioRect();
        rect.center.x = curX;
        groupIconItems[t]->setRawRatioRect(rect);
        
        rect = groupButtonItems[t]->getRawRatioRect();
        rect.center.x = curX;
        groupButtonItems[t]->setRawRatioRect(rect);
        
        rect = groupAmountItems[t]->getRawRatioRect();
        rect.center.x = curX;
        groupAmountItems[t]->setRawRatioRect(rect);
        
        rect = fullTypeItems[t]->getRawRatioRect();
        rect.center.x = curX;
        fullTypeItems[t]->setRawRatioRect(rect);
        
        curX += columnWidth / 2.0f;
    }
    
    //Make all relevant GUI items in/active.
    forIdx(t, types) {
        onionButtonItems[t]->visible = !selectAll;
        onionButtonItems[t]->focusable = !selectAll;
        groupButtonItems[t]->visible = !selectAll;
        groupButtonItems[t]->focusable = !selectAll;
        fullTypeItems[t]->focusable = !selectAll;
    }
    onionAllButton->visible = selectAll;
    onionAllButton->focusable = selectAll;
    groupAllButton->visible = selectAll;
    groupAllButton->focusable = selectAll;
    fullTypeAllItem->visible = selectAll;
    fullTypeAllItem->focusable = selectAll;
    
    //Make the "all" buttons fit.
    float onionAllButtonX1 = FLT_MAX;
    float onionAllButtonX2 = -FLT_MAX;
    float groupAllButtonX1 = FLT_MAX;
    float groupAllButtonX2 = -FLT_MAX;
    forIdx(t, types) {
        onionAllButtonX1 =
            std::min(
                onionAllButtonX1,
                onionButtonItems[t]->getRawRatioRect().center.x -
                onionButtonItems[t]->getRawRatioRect().size.x / 2.0f
            );
        onionAllButtonX2 =
            std::max(
                onionAllButtonX2,
                onionButtonItems[t]->getRawRatioRect().center.x +
                onionButtonItems[t]->getRawRatioRect().size.x / 2.0f
            );
        groupAllButtonX1 =
            std::min(
                groupAllButtonX1,
                groupButtonItems[t]->getRawRatioRect().center.x -
                groupButtonItems[t]->getRawRatioRect().size.x / 2.0f
            );
        groupAllButtonX2 =
            std::max(
                groupAllButtonX2,
                groupButtonItems[t]->getRawRatioRect().center.x +
                groupButtonItems[t]->getRawRatioRect().size.x / 2.0f
            );
    }
    float fullTypeAllButtonX1 = std::min(onionAllButtonX1, groupAllButtonX1);
    float fullTypeAllButtonX2 = std::max(onionAllButtonX2, groupAllButtonX2);
    
    Rect rect = onionAllButton->getRawRatioRect();
    rect.center.x = (onionAllButtonX1 + onionAllButtonX2) / 2.0f;
    rect.size.x = (onionAllButtonX2 - onionAllButtonX1);
    onionAllButton->setRawRatioRect(rect);
    
    rect = groupAllButton->getRawRatioRect();
    rect.center.x = (groupAllButtonX1 + groupAllButtonX2) / 2.0f;
    rect.size.x = (groupAllButtonX2 - groupAllButtonX1);
    groupAllButton->setRawRatioRect(rect);
    
    rect = fullTypeAllItem->getRawRatioRect();
    rect.center.x = (fullTypeAllButtonX1 + fullTypeAllButtonX2) / 2.0f;
    rect.size.x = (fullTypeAllButtonX2 - fullTypeAllButtonX1);
    fullTypeAllItem->setRawRatioRect(rect);
    
    //If the list has more than ONION_MENU::NR_TYPES_VISIBLE type, the final
    //type won't have padding to the right since the scrollbar calculations
    //only take into account actually used space. Let's adjust the dummy
    //padding GUI item to fix that.
    rect = listPaddingDummyItem->getRawRatioRect();
    rect.center.x = listStartX + listWidth / 2.0f;
    rect.size.x = listWidth;
    listPaddingDummyItem->setRawRatioRect(rect);
}


/**
 * @brief Updates whether we should use "spatial navigation only" mode.
 */
void OnionMenu::updateSpatNavMode() {
    if(spatNavMode && game.hardware.lastInputDevice == DEVICE_MOUSE) {
        spatNavMode = false;
        gui.setFocusedItemP(groupButtonItems[0], true);
    } else if(!spatNavMode && game.hardware.lastInputDevice != DEVICE_MOUSE) {
        spatNavMode = true;
    }
}


/**
 * @brief Constructs a new Onion menu type object.
 *
 * @param idx Index of the Pikmin type in the nest object.
 * @param pikType The Pikmin type.
 */
OnionMenuPikminType::OnionMenuPikminType(
    size_t idx, PikminType* pikType
) :
    typeIdx(idx),
    pikType(pikType) {
    
}
