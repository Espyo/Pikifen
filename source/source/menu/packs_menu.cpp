
/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Pack management menu object and functions.
 */

#include "packs_menu.hpp"

#include "../core/game.hpp"
#include "../core/load.hpp"
#include "../core/misc_functions.hpp"
#include "../util/os_utils.hpp"
#include "../util/string_utils.hpp"


using DrawInfo = GuiItem::DrawInfo;


namespace PACKS_MENU {

//Name of the pack management menu GUI definition file.
const string GUI_FILE_NAME = "packs_menu";

}


/**
 * @brief Returns whether the changes to packs requires a restart
 */
bool PacksMenu::changesRequireRestart(){
    //Never restart in expoMode
    if(game.options.advanced.expoMode) {
        return false;
    }

    if(game.options.packs.order != packOrder) {
        return true;
    }
    if(game.options.packs.disabled != packsDisabled) {
        return true;
    }

    return false;
}

/**
 * @brief Changes the info that's being shown about the currently-selected
 * pack.
 *
 * @param idx Index of the pack. -1 for the base pack, -2 for nothing.
 */
void PacksMenu::changeInfo(int idx) {
    //Figure out what pack this is.
    Pack* packPtr = nullptr;
    string newPackName;
    if(idx == -1) {
        newPackName = FOLDER_NAMES::BASE_PACK;
        packPtr = &game.content.packs.list[newPackName];
    } else if(isIdxValid(idx, packOrder)) {
        newPackName = packOrder[idx];
        packPtr = &game.content.packs.list[newPackName];
    }
    
    if(curPackName == newPackName) {
        return;
    }
    
    curPackName = newPackName;
    if(!packPtr) {
        packNameText->text.clear();
        packDescriptionText->text.clear();
        packTagsText->text.clear();
        packMakerText->text.clear();
        packVersionText->text.clear();
        return;
    }
    
    //Fill the GUI items.
    packNameText->text =
        packPtr->name;
    packNameText->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_TEXT_ELASTIC_LOW
    );
    
    packDescriptionText->text =
        packPtr->description;
    packDescriptionText->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_TEXT_ELASTIC_MEDIUM
    );
    
    packTagsText->text =
        (packPtr->tags.empty() ? "" : "Tags: " + packPtr->tags);
    packTagsText->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_TEXT_ELASTIC_LOW
    );
    
    packMakerText->text =
        (packPtr->maker.empty() ? "" : "Maker: " + packPtr->maker);
    packMakerText->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_TEXT_ELASTIC_LOW
    );
    
    packVersionText->text =
        (packPtr->version.empty() ? "" : "Version: " + packPtr->version);
    packVersionText->startJuiceAnimation(
        GuiItem::JUICE_TYPE_GROW_TEXT_ELASTIC_LOW
    );
}


/**
 * @brief Initializes the main GUI.
 */
void PacksMenu::initGuiMain() {
    bool isInGameplay = game.getCurStateName() == game.states.gameplay->getName();

    //Back button.
    gui.backItem =
        new ButtonGuiItem(
        "Back", game.sysContent.fntStandard, game.config.guiColors.back
    );
    gui.backItem->onActivate =
    [this] (float, float) {
        bool needsRestart = changesRequireRestart();
        game.options.packs.order = packOrder;
        game.options.packs.disabled = packsDisabled;
        saveOptions(false, needsRestart);
        leave();
    };
    gui.backItem->onGetTooltip =
    [] () { return "Return to the previous menu."; };
    gui.addItemP(gui.backItem, "back");
    
    //Back input icon.
    guiCreateBackInputIcon(&gui);
    
    //Packs list.
    packsList = new ListGuiItem();
    gui.addItemP(packsList, "list");
    
    const float ITEM_HEIGHT = 0.08f;
    const float ITEM_PADDING = 0.02f;
    const float ITEMS_OFFSET = 0.01f;
    
    //Base pack's bullet.
    BulletGuiItem* baseBullet =
        new BulletGuiItem(
        "Base", game.sysContent.fntStandard, game.config.guiColors.gold
    );
    baseBullet->setRawRatioRect(
        Rect(
            Point(0.37f, ITEMS_OFFSET + ITEM_HEIGHT / 2.0f),
            Point(0.70f, ITEM_HEIGHT)
        )
    );
    baseBullet->onFocused =
    [this] () { changeInfo(-1); };
    packsList->addChild(baseBullet);
    gui.addItemP(baseBullet);
    
    forIdx(p, packOrder) {
        float listBottomY = packsList->getChildrenSpanRatio();
        float rowCenterY = listBottomY + ITEM_PADDING + ITEM_HEIGHT / 2.0f;
        
        //Pack bullet.
        BulletGuiItem* bullet =
            new BulletGuiItem(
            "",
            game.sysContent.fntStandard
        );
        bullet->setRawRatioRect(
            Rect(
                Point(0.37f, rowCenterY), Point(0.70f, ITEM_HEIGHT)
            )
        );
        bullet->onFocused = [p, this] () { changeInfo((int) p); };
        packsList->addChild(bullet);
        gui.addItemP(bullet);
        packBullets.push_back(bullet);
        
        //Enable/disable checkbox.
        CheckGuiItem* check =
            new CheckGuiItem(
            false, "", game.sysContent.fntStandard
        );
        check->forceSquare = true;
        check->setRawRatioRect(
            Rect(
                Point(0.78f, rowCenterY), Point(0.08f, ITEM_HEIGHT)
            )
        );
        check->onActivate =
        [p, check, this] (float, float) {
            check->defActivateCode();
            if(check->value) {
                packsDisabled.erase(
                    findInContainer(packsDisabled, packOrder[p])
                );
            } else {
                packsDisabled.push_back(packOrder[p]);
            }
            updateRestartWarning();
        };
        check->onDrawP =
        [check, isInGameplay] (const DrawInfo & draw) {
            DrawInfo newDraw = draw;
            if(isInGameplay) {
                newDraw.tint.a = 0;
            }
            check->defDrawCode(newDraw);
        };
        check->onFocused = [p, this] () { changeInfo((int) p); };
        check->onGetTooltip =
        [] () {
            return "Enable or disable this pack.";
        };
        check->setInteractable(!isInGameplay);
        packsList->addChild(check);
        gui.addItemP(check);
        packChecks.push_back(check);
        
        //Move up button.
        if(p > 0) {
            ButtonGuiItem* upButton =
                new ButtonGuiItem("", game.sysContent.fntStandard);
            upButton->forceSquare = true;
            upButton->setRawRatioRect(
                Rect(
                    Point(0.87f, rowCenterY), Point(0.08f, ITEM_HEIGHT) * 0.80f
                )
            );
            upButton->onDrawP =
            [upButton, isInGameplay] (const DrawInfo & draw) {
                DrawInfo newDraw = draw;
                if(isInGameplay) {
                    newDraw.tint.a = 0;
                }
                upButton->defDrawCode(newDraw);
                drawBitmapInBox(
                    game.sysContent.bmpArrowUp, newDraw.center,
                    newDraw.size * 0.80f, true, true, 0.0f, newDraw.tint
                );
            };
            upButton->onActivate =
            [p, this] (float, float) {
                std::iter_swap(
                    packOrder.begin() + p, packOrder.begin() + (p - 1)
                );
                packBullets[p]->startJuiceAnimation(
                    GuiItem::JUICE_TYPE_GROW_TEXT_MEDIUM
                );
                packBullets[p - 1]->startJuiceAnimation(
                    GuiItem::JUICE_TYPE_GROW_TEXT_MEDIUM
                );
                updateRestartWarning();
                populatePacksList();
            };
            upButton->onFocused = [p, this] () { changeInfo((int) p); };
            upButton->onGetTooltip =
            [] () {
                return "Move up on the list (make it be loaded earlier).";
            };
            upButton->setInteractable(!isInGameplay);
            packsList->addChild(upButton);
            gui.addItemP(upButton);
        }
        
        //Move down button.
        if(p < packOrder.size() - 1) {
            ButtonGuiItem* downButton =
                new ButtonGuiItem("", game.sysContent.fntStandard);
            downButton->forceSquare = true;
            downButton->setRawRatioRect(
                Rect(
                    Point(0.95f, rowCenterY), Point(0.08f, ITEM_HEIGHT) * 0.80f
                )
            );
            downButton->onDrawP =
            [downButton, isInGameplay] (const DrawInfo & draw) {
                DrawInfo newDraw = draw;
                if(isInGameplay) {
                    newDraw.tint.a = 0;
                }
                downButton->defDrawCode(newDraw);
                drawBitmapInBox(
                    game.sysContent.bmpArrowDown, newDraw.center,
                    newDraw.size * 0.80f, true, true, 0.0f, newDraw.tint
                );
            };
            downButton->onActivate =
            [p, this] (float, float) {
                std::iter_swap(
                    packOrder.begin() + p, packOrder.begin() + (p + 1)
                );
                packBullets[p]->startJuiceAnimation(
                    GuiItem::JUICE_TYPE_GROW_TEXT_MEDIUM
                );
                packBullets[p + 1]->startJuiceAnimation(
                    GuiItem::JUICE_TYPE_GROW_TEXT_MEDIUM
                );
                updateRestartWarning();
                populatePacksList();
            };
            downButton->onFocused = [p, this] () { changeInfo((int) p); };
            downButton->onGetTooltip =
            [] () {
                return "Move down on the list (make it be loaded later).";
            };
            downButton->setInteractable(!isInGameplay);
            packsList->addChild(downButton);
            gui.addItemP(downButton);
        }
    }
    
    //Packs list scrollbar.
    ScrollGuiItem* listScroll = new ScrollGuiItem();
    listScroll->listItem = packsList;
    gui.addItemP(listScroll, "list_scroll");
    
    //Info box item.
    GuiItem* infoBox = new GuiItem();
    infoBox->onDrawP =
    [] (const DrawInfo & draw) {
        drawTexturedBox(
            draw.center, draw.size, game.sysContent.bmpFrameBox,
            tintColor(COLOR_TRANSPARENT_WHITE, draw.tint)
        );
    };
    gui.addItemP(infoBox, "info_box");
    
    //Pack name text.
    packNameText =
        new TextGuiItem(
        "", game.sysContent.fntAreaName,
        game.config.guiColors.gold, ALLEGRO_ALIGN_LEFT
    );
    gui.addItemP(packNameText, "pack_name");
    
    //Pack thumbnail.
    GuiItem* packThumbItem = new GuiItem();
    packThumbItem->forceSquare = true;
    packThumbItem->onDrawP =
    [this] (const DrawInfo & draw) {
        //Align it to the top-right corner.
        Point finalCenter(
            (draw.center.x + draw.size.x / 2.0f) - draw.size.x / 2.0f,
            (draw.center.y - draw.size.y / 2.0f) + draw.size.y / 2.0f
        );
        if(!curPackName.empty() && packThumbs[curPackName]) {
            drawBitmap(
                packThumbs[curPackName],
                finalCenter, draw.size - 4.0f, 0.0f, draw.tint
            );
        }
        drawTexturedBox(
            finalCenter, draw.size, game.sysContent.bmpFrameBox,
            tintColor(COLOR_TRANSPARENT_WHITE, draw.tint)
        );
    };
    gui.addItemP(packThumbItem, "pack_thumbnail");
    
    //Pack description text.
    packDescriptionText =
        new TextGuiItem(
        "", game.sysContent.fntStandard, COLOR_WHITE, ALLEGRO_ALIGN_LEFT
    );
    packDescriptionText->lineWrap = true;
    gui.addItemP(packDescriptionText, "pack_description");
    
    //Pack tags text.
    packTagsText =
        new TextGuiItem(
        "", game.sysContent.fntStandard, COLOR_WHITE, ALLEGRO_ALIGN_LEFT
    );
    gui.addItemP(packTagsText, "pack_tags");
    
    //Pack maker text.
    packMakerText =
        new TextGuiItem(
        "", game.sysContent.fntStandard, COLOR_WHITE, ALLEGRO_ALIGN_LEFT
    );
    gui.addItemP(packMakerText, "pack_maker");
    
    //Pack version text.
    packVersionText =
        new TextGuiItem(
        "", game.sysContent.fntStandard, COLOR_WHITE, ALLEGRO_ALIGN_RIGHT
    );
    gui.addItemP(packVersionText, "pack_version");
    
    //Restart warning text.
    string warningTextContents = 
        "The game will restart after leaving "
        "this menu to apply your changes.";
    if(isInGameplay) {
        warningTextContents =
            "Changing packs is unavailable "
            "unless you are in the main menu.";
    }
    warningText =
        new TextGuiItem(
        warningTextContents,
        game.sysContent.fntStandard, COLOR_WHITE, ALLEGRO_ALIGN_LEFT
    );
    warningText->visible = isInGameplay;
    gui.addItemP(warningText, "restart_warning");
    
    //Open folder button.
    ButtonGuiItem* openFolderButton =
        new ButtonGuiItem("Open folder", game.sysContent.fntStandard);
    openFolderButton->onActivate =
    [this] (float, float) {
        openFileExplorer(FOLDER_PATHS_FROM_ROOT::GAME_DATA);
    };
    openFolderButton->onGetTooltip =
    [] () {
        return
            "Opens the packs folder on your operative system. "
            "Place downloaded pack folders here!";
    };
    gui.addItemP(openFolderButton, "open_folder");
    
    //Tooltip text.
    TooltipGuiItem* tooltipText =
        new TooltipGuiItem(&gui);
    gui.addItemP(tooltipText, "tooltip");
    
    populatePacksList();
    
    //Add custom items and set the coordinates.
    DataNode* guiFile = &game.content.guiDefs.list[PACKS_MENU::GUI_FILE_NAME];
    gui.readDataFile(guiFile);
    
    //Finishing touches.
    gui.setFocusedItemP(gui.backItem, true);
    changeInfo(-1);
}


/**
 * @brief Loads the menu.
 */
void PacksMenu::load() {
    //Fill the menu's lists of packs.
    packOrder =
        sortVectorWithPreferenceList(
            game.content.packs.manifestsSansBaseRaw,
            game.options.packs.order
        );
    packsDisabled = game.options.packs.disabled;
    
    //Get the thumbnails.
    forIdx(p, game.content.packs.manifestsWithBaseRaw) {
        string pack = game.content.packs.manifestsWithBaseRaw[p];
        string thumbPath =
            FOLDER_PATHS_FROM_ROOT::GAME_DATA + "/" + pack + "/thumbnail.png";
        ALLEGRO_BITMAP* thumbBmp =
            loadBmp(thumbPath, nullptr, false, false, false);
        packThumbs[pack] = thumbBmp;
    }
    
    //Initialize the GUIs.
    initGuiMain();
    
    //Finish the menu class setup.
    guis.push_back(&gui);
    Menu::load();
}


/**
 * @brief Populates the packs list with rows for each pack.
 */
void PacksMenu::populatePacksList() {
    forIdx(p, packOrder) {
        packBullets[p]->text =
            game.content.packs.list[packOrder[p]].name;
        packChecks[p]->value = !isInContainer(packsDisabled, packOrder[p]);
    }
}


/**
 * @brief Updates the visibility of the restart warning.
 */
void PacksMenu::updateRestartWarning() {
    bool shouldBeVisible = changesRequireRestart() || 
        game.getCurStateName() == game.states.gameplay->getName();
       
    if(shouldBeVisible != warningText->visible) {
        warningText->visible = shouldBeVisible;
        warningText->startJuiceAnimation(
            GuiItem::JUICE_TYPE_GROW_TEXT_ELASTIC_MEDIUM
        );
    }
}


/**
 * @brief Unloads the menu.
 */
void PacksMenu::unload() {
    for(auto& t : packThumbs) {
        al_destroy_bitmap(t.second);
    }
    packThumbs.clear();
    
    Menu::unload();
}
