/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Area editor Dear ImGui logic.
 */

#include <algorithm>

#include "editor.hpp"

#include "../../core/game.hpp"
#include "../../core/misc_functions.hpp"
#include "../../lib/imgui/imgui_impl_allegro5.h"
#include "../../lib/imgui/imgui_stdlib.h"
#include "../../util/allegro_utils.hpp"
#include "../../util/enum_utils.hpp"
#include "../../util/general_utils.hpp"
#include "../../util/imgui_utils.hpp"
#include "../../util/os_utils.hpp"
#include "../../util/string_utils.hpp"


/**
 * @brief Opens the "load" dialog.
 */
void AreaEditor::openLoadDialog() {
    reloadAreas();
    
    //Set up the picker's behavior and data.
    vector<PickerItem> areas;
    
    forIdx(a, game.content.areas.list[AREA_TYPE_SIMPLE]) {
        Area* areaPtr = game.content.areas.list[AREA_TYPE_SIMPLE][a];
        ContentManifest* man = areaPtr->manifest;
        areas.push_back(
            PickerItem(
                areaPtr->name,
                "Pack: " + game.content.packs.list[man->pack].name,
                "Simple", (void*) man,
                getFolderTooltip(man->path, ""),
                areaPtr->thumbnail.get()
            )
        );
    }
    forIdx(a, game.content.areas.list[AREA_TYPE_MISSION]) {
        Area* areaPtr = game.content.areas.list[AREA_TYPE_MISSION][a];
        ContentManifest* man = areaPtr->manifest;
        areas.push_back(
            PickerItem(
                areaPtr->name,
                "Pack: " + game.content.packs.list[man->pack].name,
                "Mission", (void*) man,
                getFolderTooltip(man->path, ""),
                areaPtr->thumbnail.get()
            )
        );
    }
    
    //Sort the items.
    std::sort(
        areas.begin(), areas.end(),
    [] (const PickerItem & i1, const PickerItem & i2) {
        if(i1.topCategory != i2.topCategory) {
            ContentManifest* man1 = (ContentManifest*) i1.info;
            ContentManifest* man2 = (ContentManifest*) i2.info;
            //Base category takes priority.
            //Otherwise sort categories alphabetically.
            if(man1->pack == "base") {
                return true;
            } else if(man2->pack == "Base") {
                return false;
            } else {
                return man1->pack < man2->pack;
            }
        } else if(i1.secCategory != i2.secCategory) {
            //Simple areas take priority.
            if(i1.secCategory == "Simple") {
                return true;
            } else {
                return false;
            }
        } else {
            //Sort by name.
            return i1.name < i2.name;
        }
    }
    );
    
    loadDialogPicker = Picker(this);
    loadDialogPicker.items = areas;
    loadDialogPicker.pickCallback =
        std::bind(
            &AreaEditor::pickAreaFolder, this,
            std::placeholders::_1,
            std::placeholders::_2,
            std::placeholders::_3,
            std::placeholders::_4,
            std::placeholders::_5
        );
        
    //Open the dialog that will contain the picker and history.
    openDialog(
        "Load an area or create a new one",
        std::bind(&AreaEditor::processGuiDialogLoad, this)
    );
    dialogs.back()->closeCallback =
        std::bind(&AreaEditor::closeLoadDialog, this);
}


/**
 * @brief Opens the "new" dialog.
 */
void AreaEditor::openNewDialog() {
    openDialog(
        "Create a new area",
        std::bind(&AreaEditor::processGuiDialogNew, this)
    );
    dialogs.back()->customSize = Point(400, 0);
    dialogs.back()->closeCallback = [this] () {
        newDialog.pack.clear();
        newDialog.internalName = "my_area";
        newDialog.type = AREA_TYPE_SIMPLE;
        newDialog.areaPath.clear();
        newDialog.lastCheckedAreaPath.clear();
        newDialog.areaPathExists = false;
    };
}


/**
 * @brief Opens the options dialog.
 */
void AreaEditor::openOptionsDialog() {
    openDialog(
        "Options",
        std::bind(&AreaEditor::processGuiDialogOptions, this)
    );
    dialogs.back()->closeCallback =
        std::bind(&AreaEditor::closeOptionsDialog, this);
}


/**
 * @brief Processes Dear ImGui for this frame.
 */
void AreaEditor::processGui() {
    //Set up the entire editor window.
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(game.winW, game.winH));
    ImGui::Begin(
        "Area editor", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_MenuBar |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse
    );
    
    //The menu bar.
    processGuiMenuBar();
    
    //The two main columns that split the canvas (+ toolbar + status bar)
    //and control panel.
    ImGui::Columns(2, "colMain");
    
    //Do the toolbar.
    processGuiToolbar();
    
    //Draw the canvas now.
    processGuiCanvas();
    ImGui::GetWindowDrawList()->AddCallback(
        drawCanvasDearImGuiCallback, nullptr
    );
    
    //Status bar.
    processGuiStatusBar();
    
    //Set up the separator for the control panel.
    ImGui::NextColumn();
    
    if(canvasSeparatorX == -1) {
        canvasSeparatorX = game.winW * 0.675;
        ImGui::SetColumnWidth(0, canvasSeparatorX);
    } else {
        canvasSeparatorX = ImGui::GetColumnOffset(1);
    }
    
    //Do the control panel now.
    processGuiControlPanel();
    ImGui::NextColumn();
    
    //Finish the main window.
    ImGui::Columns(1);
    ImGui::End();
    
    //Process any dialogs.
    processDialogs();
}


/**
 * @brief Processes the Dear ImGui control panel for this frame.
 */
void AreaEditor::processGuiControlPanel() {
    ImGui::BeginChild("panel");
    
    //Basically, just show the correct panel for the current state.
    switch(state) {
    case EDITOR_STATE_MAIN: {
        processGuiPanelMain();
        break;
    } case EDITOR_STATE_LAYOUT: {
        processGuiPanelLayout();
        break;
    } case EDITOR_STATE_MOBS: {
        processGuiPanelMobs();
        break;
    } case EDITOR_STATE_PATHS: {
        processGuiPanelPaths();
        break;
    } case EDITOR_STATE_DETAILS: {
        processGuiPanelDetails();
        break;
    } case EDITOR_STATE_INFO: {
        processGuiPanelInfo();
        break;
    } case EDITOR_STATE_GAMEPLAY: {
        processGuiPanelGameplay();
        break;
    } case EDITOR_STATE_MISSION: {
        processGuiPanelMission();
        break;
    } case EDITOR_STATE_REVIEW: {
        processGuiPanelReview();
        break;
    } case EDITOR_STATE_TOOLS: {
        processGuiPanelTools();
        break;
    }
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui area deletion dialog for this frame.
 */
void AreaEditor::processGuiDialogDeleteArea() {
    //Explanation text.
    string explanationStr;
    if(!changesMgr.existsOnDisk()) {
        explanationStr =
            "You have never saved this area to your disk, so if you\n"
            "delete, you will only lose your unsaved progress.";
    } else {
        explanationStr =
            "If you delete, you will lose all unsaved progress,\n"
            "and the area's files in your disk will be gone FOREVER!";
    }
    ImGui::BeginAlign();
    ImGui::AlignNextText(explanationStr.c_str());
    ImGui::Text("%s", explanationStr.c_str());
    ImGui::EndAlign();
    
    //Final warning text.
    string finalWarningStr =
        "Are you sure you want to delete the current area?";
    ImGui::BeginAlign();
    ImGui::AlignNextText(finalWarningStr.c_str());
    ImGui::TextColored(
        ImVec4(0.8, 0.6, 0.6, 1.0),
        "%s", finalWarningStr.c_str()
    );
    ImGui::EndAlign();
    
    //Cancel button.
    ImGui::Spacer();
    ImGui::BeginAlign();
    ImGui::AlignNextItems({100, 100});
    if(ImGui::Button("Cancel", ImVec2(100, 40))) {
        closeTopDialog();
    }
    
    //Delete button.
    ImGui::SameLine();
    ImGui::PushStyleColor(
        ImGuiCol_Button, ImVec4(0.3, 0.1, 0.1, 1.0)
    );
    ImGui::PushStyleColor(
        ImGuiCol_ButtonHovered, ImVec4(0.5, 0.1, 0.1, 1.0)
    );
    ImGui::PushStyleColor(
        ImGuiCol_ButtonActive, ImVec4(0.4, 0.1, 0.1, 1.0)
    );
    if(ImGui::Button("Delete", ImVec2(100, 40))) {
        closeTopDialog();
        deleteCurrentArea();
    }
    ImGui::PopStyleColor(3);
    ImGui::EndAlign();
}


/**
 * @brief Processes the Dear ImGui "load" dialog for this frame.
 */
void AreaEditor::processGuiDialogLoad() {
    //History node.
    processGuiHistory(
        game.options.areaEd.history,
    [this](const string& name) -> string {
        return name;
    },
    [this](const string& path) {
        closeTopDialog();
        loadAreaFolder(path, false, true);
    },
    [this](const string& path) {
        return getFolderTooltip(path, "");
    }
    );
    
    //New node.
    ImGui::Spacer();
    if(saveableTreeNode("load", "New")) {
        if(ImGui::Button("Create new...", ImVec2(168.0f, 32.0f))) {
            openNewDialog();
        }
        
        ImGui::TreePop();
    }
    setTooltip("Create a new area.");
    
    //Load node.
    ImGui::Spacer();
    if(saveableTreeNode("load", "Load")) {
        loadDialogPicker.process();
        
        ImGui::TreePop();
    }
}


/**
 * @brief Processes the Dear ImGui "change mission preset" dialog
 * for this frame.
 */
void AreaEditor::processGuiDialogMissionPreset() {
    //Explanation text.
    string explanationStr =
        "If you change the preset, whatever mission data\n"
        "the area had before will be overwritten.\n"
        "If you choose \"custom\", whatever was there before\n"
        "will be kept, and you can then customize the mission in depth.";
    ImGui::BeginAlign();
    ImGui::AlignNextText(explanationStr.c_str());
    ImGui::Text("%s", explanationStr.c_str());
    ImGui::EndAlign();
    
    //New preset combobox.
    int presetInt = missionPresetDialogPreset;
    ImGui::Spacer();
    if(
        ImGui::Combo(
            "New preset", &presetInt, enumGetNames(missionPresetNames), 15
        )
    ) {
        missionPresetDialogPreset = (MISSION_PRESET) presetInt;
    }
    setTooltip("The new preset.");
    
    //Preset description text.
    string descriptionStr;
    switch(missionPresetDialogPreset) {
    case MISSION_PRESET_COLLECT_PIKMIN: {
        descriptionStr =
            "Collect as many Pikmin as you can within the time limit.\n"
            "Medal depends on how many you grew.\n"
            "(Like Pikmin's Challenge Mode.)";
        break;
    } case MISSION_PRESET_COLLECT_TREASURE: {
        descriptionStr =
            "Collect as many treasures as you can within the time limit.\n"
            "Medal depends on how many got collected, platinum for all.\n"
            "(Like Pikmin 3's Mission Mode.)";
        break;
    } case MISSION_PRESET_BATTLE_ENEMIES: {
        descriptionStr =
            "Defeat as many enemies as you can within the time limit.\n"
            "Medal depends on how many were defeated, platinum for all.\n"
            "(Like Pikmin 3's Mission Mode.)";
        break;
    } case MISSION_PRESET_DEFEAT_BOSSES: {
        descriptionStr =
            "Defeat the boss within the time limit.\n"
            "Medal depends on time taken.\n"
            "(Like Pikmin 3's Mission Mode.)";
        break;
    } case MISSION_PRESET_COLLECT_EVERYTHING: {
        descriptionStr =
            "Collect as many treasures and enemies as "
            "you can within the time limit.\n"
            "Medal depends on amount collected.\n"
            "(Like Pikmin 4's Dandori Challenge.)";
        break;
    } case MISSION_PRESET_CUSTOM: {
        break;
    }
    }
    if(!descriptionStr.empty()) {
        ImGui::BeginDisabled();
        ImGui::BeginAlign();
        ImGui::AlignNextText(descriptionStr.c_str());
        ImGui::Text("%s", descriptionStr.c_str());
        ImGui::EndAlign();
        ImGui::EndDisabled();
    }
    
    //Cancel button.
    ImGui::Spacer();
    ImGui::BeginAlign();
    ImGui::AlignNextItems({100, 100});
    if(ImGui::Button("Cancel", ImVec2(100, 40))) {
        closeTopDialog();
    }
    setTooltip("Cancel.");
    
    //Change button.
    ImGui::SameLine();
    if(ImGui::Button("Change", ImVec2(100, 40))) {
        registerChange("mission preset change");
        game.curArea->mission.applyPreset(missionPresetDialogPreset);
        closeTopDialog();
    }
    setTooltip("Apply the new preset.");
    ImGui::EndAlign();
}


/**
 * @brief Processes the Dear ImGui "new" dialog for this frame.
 */
void AreaEditor::processGuiDialogNew() {
    string problem;
    bool hitCreateButton = false;
    
    //Pack widgets.
    processGuiWidgetsNewDialogPack(&newDialog.pack);
    
    //Internal name input.
    ImGui::Spacer();
    ImGui::FocusOnInputText(newDialog.needsTextFocus);
    if(
        monoInputText(
            "Internal name", &newDialog.internalName,
            ImGuiInputTextFlags_EnterReturnsTrue
        )
    ) {
        hitCreateButton = true;
    }
    setTooltip(
        "Internal name of the new area.\n"
        "Remember to keep it simple, type in lowercase, and use underscores!"
    );
    
    //Simple area radio.
    ImGui::Spacer();
    ImGui::RadioButton("Simple area", &newDialog.type, AREA_TYPE_SIMPLE);
    setTooltip("Choose this to make your area a simple area.");
    
    //Mission area radio.
    ImGui::SameLine();
    ImGui::RadioButton("Mission", &newDialog.type, AREA_TYPE_MISSION);
    setTooltip("Choose this to make your area a mission area.");
    
    //Check if everything's ok.
    ContentManifest tempMan;
    tempMan.pack = newDialog.pack;
    tempMan.internalName = newDialog.internalName;
    newDialog.areaPath =
        game.content.areas.manifestToPath(
            tempMan, (AREA_TYPE) newDialog.type
        );
    if(newDialog.lastCheckedAreaPath != newDialog.areaPath) {
        newDialog.areaPathExists = folderExists(newDialog.areaPath);
        newDialog.lastCheckedAreaPath = newDialog.areaPath;
    }
    
    if(newDialog.internalName.empty()) {
        problem = "You have to type an internal name first!";
    } else if(!isInternalNameGood(newDialog.internalName)) {
        problem =
            "The internal name should only have lowercase letters,\n"
            "numbers, and underscores!";
    } else if(newDialog.areaPathExists) {
        problem =
            "There is already an area of that type with\n"
            "that internal name in that pack!";
    }
    
    //Create button.
    ImGui::Spacer();
    ImGui::BeginAlign();
    ImGui::AlignNextItems({100});
    if(!problem.empty()) {
        ImGui::BeginDisabled();
    }
    if(ImGui::Button("Create area", ImVec2(100, 40))) {
        hitCreateButton = true;
    }
    if(!problem.empty()) {
        ImGui::EndDisabled();
    }
    setTooltip(
        problem.empty() ? "Create the area!" : problem
    );
    ImGui::EndAlign();
    
    //Creation logic.
    if(hitCreateButton) {
        if(!problem.empty()) return;
        auto reallyCreate = [this] () {
            createArea(newDialog.areaPath);
            closeTopDialog();
            closeTopDialog(); //Close the load dialog.
        };
        
        if(
            newDialog.pack == FOLDER_NAMES::BASE_PACK &&
            !game.options.advanced.engineDev
        ) {
            openBaseContentWarningDialog(reallyCreate);
        } else {
            reallyCreate();
        }
    }
}


/**
 * @brief Processes the options dialog for this frame.
 */
void AreaEditor::processGuiDialogOptions() {
    //Controls node.
    if(saveableTreeNode("options", "Controls")) {
        processGuiDialogOptionsControls();
        ImGui::TreePop();
    }
    
    //View node.
    ImGui::Spacer();
    if(saveableTreeNode("options", "View")) {
        processGuiDialogOptionsView();
        ImGui::TreePop();
    }
    
    ImGui::Spacer();
    
    processGuiEditorStyle();
    
    ImGui::Spacer();
    
    //Misc. node.
    if(saveableTreeNode("options", "Misc.")) {
        processGuiDialogOptionsMisc();
        ImGui::TreePop();
    }
}


/**
 * @brief Processes the controls widgets of the
 * options dialog for this frame.
 */
void AreaEditor::processGuiDialogOptionsControls() {
    //Snap threshold value.
    int snapThreshold = (int) game.options.areaEd.snapThreshold;
    ImGui::SetNextItemWidth(64.0f);
    ImGui::DragInt(
        "Snap threshold", &snapThreshold,
        0.1f, 0, INT_MAX
    );
    setTooltip(
        "Mouse cursor must be these many pixels close\n"
        "to a vertex/edge in order to snap there.\n"
        "Default: " +
        i2s(OPTIONS::AREA_ED_D::SNAP_THRESHOLD) + ".",
        "", WIDGET_EXPLANATION_DRAG
    );
    game.options.areaEd.snapThreshold = snapThreshold;
    
    //Middle mouse button pans checkbox.
    ImGui::Checkbox("Use MMB to pan", &game.options.editors.mmbPan);
    setTooltip(
        "Use the middle mouse button to pan the camera\n"
        "(and RMB to reset camera/zoom).\n"
        "Default: " +
        b2s(OPTIONS::EDITORS_D::MMB_PAN) + "."
    );
    
    //Drag threshold value.
    int dragThreshold = (int) game.options.editors.mouseDragThreshold;
    ImGui::SetNextItemWidth(64.0f);
    ImGui::DragInt(
        "Drag threshold", &dragThreshold,
        0.1f, 0, INT_MAX
    );
    setTooltip(
        "Mouse cursor must move these many pixels "
        "to be considered a drag.\n"
        "Default: " + i2s(OPTIONS::EDITORS_D::MOUSE_DRAG_THRESHOLD) +
        ".",
        "", WIDGET_EXPLANATION_DRAG
    );
    game.options.editors.mouseDragThreshold = dragThreshold;
}


/**
 * @brief Processes the misc. widgets of the
 * options dialog for this frame.
 */
void AreaEditor::processGuiDialogOptionsMisc() {
    //Interface mode text.
    ImGui::Text("Interface mode:");
    
    //Basic interface button.
    int interfaceModeI = (int) game.options.areaEd.advancedMode;
    ImGui::Indent();
    ImGui::RadioButton("Basic", &interfaceModeI, 0);
    setTooltip(
        "Only shows basic GUI items. Recommended for starters\n"
        "so that the interface isn't overwhelming. See the\n"
        "\"Advanced\" option's description for a list of such items."
    );
    
    //Advanced interface button.
    ImGui::RadioButton("Advanced", &interfaceModeI, 1);
    setTooltip(
        "Shows and enables some advanced GUI items:\n"
        "- Toolbar buttons (and shortcut keys) to quickly swap "
        "modes with.\n"
        "- Toolbar button to toggle preview mode with."
    );
    ImGui::Unindent();
    game.options.areaEd.advancedMode = (bool) interfaceModeI;
    
    //Auto-backup interval value.
    int backupInterval = game.options.areaEd.backupInterval;
    ImGui::SetNextItemWidth(64.0f);
    ImGui::DragInt(
        "Auto-backup interval", &backupInterval, 1, 0, INT_MAX
    );
    setTooltip(
        "Interval between auto-backup saves, in seconds. 0 = off.\n"
        "Default: " + i2s(OPTIONS::AREA_ED_D::BACKUP_INTERVAL) +
        ".",
        "", WIDGET_EXPLANATION_DRAG
    );
    game.options.areaEd.backupInterval = backupInterval;
    
    //Undo limit value.
    size_t oldUndoLimit = game.options.areaEd.undoLimit;
    int undoLimit = (int) game.options.areaEd.undoLimit;
    ImGui::SetNextItemWidth(64.0f);
    ImGui::DragInt(
        "Undo limit", &undoLimit, 0.1, 0, INT_MAX
    );
    setTooltip(
        "Maximum number of operations that can be undone. 0 = off.\n"
        "Default: " + i2s(OPTIONS::AREA_ED_D::UNDO_LIMIT) + ".",
        "", WIDGET_EXPLANATION_DRAG
    );
    game.options.areaEd.undoLimit = undoLimit;
    
    if(game.options.areaEd.undoLimit != oldUndoLimit) {
        updateUndoHistory();
    }
}


/**
 * @brief Processes the view widgets of the
 * options dialog for this frame.
 */
void AreaEditor::processGuiDialogOptionsView() {
    //Show edge length checkbox.
    ImGui::Checkbox(
        "Show edge length", &game.options.areaEd.showEdgeLength
    );
    setTooltip(
        "Show the length of nearby edges when drawing or moving vertexes.\n"
        "Default: " +
        b2s(OPTIONS::AREA_ED_D::SHOW_EDGE_LENGTH) + "."
    );
    
    //Show circular sector info checkbox.
    ImGui::Checkbox(
        "Show circular sector info",
        &game.options.areaEd.showCircularInfo
    );
    setTooltip(
        "Show the radius and number of vertexes of a circular sector\n"
        "when drawing one.\n"
        "Default: " +
        b2s(OPTIONS::AREA_ED_D::SHOW_CIRCULAR_INFO) + "."
    );
    
    //Show path link length checkbox.
    ImGui::Checkbox(
        "Show path link length",
        &game.options.areaEd.showPathLinkLength
    );
    setTooltip(
        "Show the length of nearby path links when drawing or\n"
        "moving path stops.\n"
        "Default: " +
        b2s(OPTIONS::AREA_ED_D::SHOW_PATH_LINK_LENGTH) + "."
    );
    
    //Show territory checkbox.
    ImGui::Checkbox(
        "Show territory/terrain radius",
        &game.options.areaEd.showTerritory
    );
    setTooltip(
        "Show the territory radius and terrain radius\n"
        "of the selected objects, when applicable.\n"
        "Default: " + b2s(OPTIONS::AREA_ED_D::SHOW_TERRITORY) +
        "."
    );
    
    //View mode text.
    int viewMode = game.options.areaEd.viewMode;
    ImGui::Text("View mode:");
    
    ImGui::Indent();
    
    //Textures view mode radio button.
    ImGui::RadioButton("Textures", &viewMode, VIEW_MODE_TEXTURES);
    setTooltip(
        "Draw textures on the sectors." +
        (string) (
            (
                OPTIONS::AREA_ED_D::VIEW_MODE ==
                VIEW_MODE_TEXTURES
            ) ?
            "\nThis is the default." :
            ""
        )
    );
    
    //Wireframe view mode radio button.
    ImGui::RadioButton("Wireframe", &viewMode, VIEW_MODE_WIREFRAME);
    setTooltip(
        "Do not draw sectors, only edges and vertexes.\n"
        "Best for performance." +
        (string) (
            (
                OPTIONS::AREA_ED_D::VIEW_MODE ==
                VIEW_MODE_WIREFRAME
            ) ?
            "This is the default." :
            ""
        )
    );
    
    //Heightmap view mode radio button.
    ImGui::RadioButton("Heightmap", &viewMode, VIEW_MODE_HEIGHTMAP);
    setTooltip(
        "Draw sectors as heightmaps. Lighter means taller." +
        (string) (
            (
                OPTIONS::AREA_ED_D::VIEW_MODE ==
                VIEW_MODE_HEIGHTMAP
            ) ?
            "This is the default." :
            ""
        )
    );
    
    //Brightness view mode radio button.
    ImGui::RadioButton("Brightness", &viewMode, VIEW_MODE_BRIGHTNESS);
    setTooltip(
        "Draw sectors as solid grays based on their brightness." +
        (string) (
            (
                OPTIONS::AREA_ED_D::VIEW_MODE ==
                VIEW_MODE_BRIGHTNESS
            ) ?
            "This is the default." :
            ""
        )
    );
    game.options.areaEd.viewMode = (VIEW_MODE) viewMode;
    
    ImGui::Unindent();
}


/**
 * @brief Processes the Dear ImGui menu bar for this frame.
 */
void AreaEditor::processGuiMenuBar() {
    if(ImGui::BeginMenuBar()) {
    
        //Editor menu.
        if(ImGui::BeginMenu("Editor")) {
        
            processGuiMenuBarEditor();
            ImGui::EndMenu();
            
        }
        
        //Edit menu.
        if(ImGui::BeginMenu("Edit")) {
        
            processGuiMenuBarEdit();
            ImGui::EndMenu();
            
        }
        
        //View menu.
        if(ImGui::BeginMenu("View")) {
        
            processGuiMenuBarView();
            ImGui::EndMenu();
            
        }
        
        //Help menu.
        if(ImGui::BeginMenu("Help")) {
        
            //Show tooltips item.
            if(
                ImGui::MenuItem(
                    "Show tooltips", "", &game.options.editors.showTooltips
                )
            ) {
                string stateStr =
                    game.options.editors.showTooltips ? "Enabled" : "Disabled";
                setStatus(stateStr + " tooltips.");
                saveOptions();
            }
            setTooltip(
                "Whether tooltips should appear when you place your mouse on\n"
                "top of something in the GUI. Like the tooltip you are\n"
                "reading right now."
            );
            
            //General help item.
            if(ImGui::MenuItem("Help...")) {
                string helpStr =
                    "To create an area, start by drawing its layout. "
                    "For this, you draw the polygons that make up the "
                    "geometry of the area. These polygons cannot overlap, "
                    "and a polygon whose floor is higher than its neighbor's "
                    "makes a wall. After that, place objects where you want, "
                    "specify the carrying paths, add details, and try it out."
                    "\n\n"
                    "If you need more help on how to use the area editor, "
                    "check out the tutorial in the manual, located "
                    "in the engine's folder.";
                openHelpDialog(helpStr, "area.html");
            }
            setTooltip(
                "Opens a general help message for this editor."
            );
            
            ImGui::EndMenu();
            
        }
        
        ImGui::EndMenuBar();
        
    }
}


/**
 * @brief Processes the Dear ImGui menu bar's edit menu for this frame.
 */
void AreaEditor::processGuiMenuBarEdit() {
    //Undo item.
    if(ImGui::MenuItem("Undo", "Ctrl+Z")) {
        undoCmd(1.0f);
    }
    string undoText;
    if(undoHistory.empty()) {
        undoText = "Nothing to undo.";
    } else {
        undoText = "Undo: " + undoHistory.front().second + ".";
    }
    setTooltip(
        undoText,
        "Ctrl + Z"
    );
    
    //Redo item.
    if(ImGui::MenuItem("Redo", "Ctrl+Y")) {
        redoCmd(1.0f);
    }
    string redoText;
    if(redoHistory.empty()) {
        redoText =
            "Nothing to redo.";
    } else {
        redoText =
            "Redo: " + redoHistory.front().second + ".";
    }
    setTooltip(
        redoText,
        "Ctrl + Y"
    );
    
    //Separator.
    ImGui::Separator();
    
    //Copy properties item.
    if(ImGui::MenuItem("Copy properties", "Ctrl+C")) {
        copyPropertiesCmd(1.0f);
    }
    setTooltip(
        "Copies the properties of what you selected, if applicable.",
        "Ctrl + C"
    );
    
    //Paste properties item.
    if(ImGui::MenuItem("Paste properties", "Ctrl+V")) {
        pastePropertiesCmd(1.0f);
    }
    setTooltip(
        "Pastes previously-copied properties onto what you selected, "
        "if applicable.",
        "Ctrl + V"
    );
    
    if(
        state == EDITOR_STATE_LAYOUT &&
        subState == EDITOR_SUB_STATE_NONE
    ) {
        //Paste texture item.
        if(ImGui::MenuItem("Paste texture", "Ctrl+T")) {
            pasteTextureCmd(1.0f);
        }
        setTooltip(
            "Pastes a previously-copied sector's texture onto "
            "the sector you selected.",
            "Ctrl + T"
        );
    }
    
    //Separator.
    ImGui::Separator();
    
    //Select all item.
    if(ImGui::MenuItem("Select all", "Ctrl+A")) {
        selectAllCmd(1.0f);
    }
    setTooltip(
        "Selects everything in the current mode, if applicable.",
        "Ctrl + A"
    );
    
    //Delete item.
    if(ImGui::MenuItem("Delete", "Delete")) {
        deleteCmd(1.0f);
    }
    setTooltip(
        "Deletes the selected things, if applicable.",
        "Delete"
    );
    
    //Separator.
    ImGui::Separator();
    
    //Selection transformation checkbox.
    ImGui::MenuItem(
        "Selection transformation", "", &game.options.areaEd.selTrans
    );
    setTooltip(
        "If true, when you select two or more things, some handles\n"
        "will appear, allowing you to scale or rotate them together.\n"
        "Default: " + b2s(OPTIONS::AREA_ED_D::SEL_TRANS) + "."
    );

    //Separator.
    ImGui::Separator();

    //Increase grid interval button.
    if(ImGui::MenuItem("Increase grid interval", "Shift+Plus")) {
        gridIntervalIncreaseCmd(1.0f);
    }
    setTooltip(
        "Double the spacing on the grid, from " +
        i2s(game.options.areaEd.gridInterval) + " to " +
        i2s(
            std::min(
                game.options.areaEd.gridInterval * 2.0f,
                AREA_EDITOR::MAX_GRID_INTERVAL
            )
        ) + ".\n"
        "Default grid spacing: " + i2s(OPTIONS::AREA_ED_D::GRID_INTERVAL) + ".",
        "Shift + Plus"
    );
    
    //Decrease grid interval button.
    if(ImGui::MenuItem("Decrease grid interval", "Shift+Minus")) {
        gridIntervalDecreaseCmd(1.0f);
    }
    setTooltip(
        "Half the spacing on the grid, from " +
        i2s(game.options.areaEd.gridInterval) + " to " +
        i2s(
            std::max(
                AREA_EDITOR::MIN_GRID_INTERVAL,
                game.options.areaEd.gridInterval / 2.0f
            )
        ) + ".\n"
        "Default grid spacing: " + i2s(OPTIONS::AREA_ED_D::GRID_INTERVAL) + ".",
        "Shift + Minus"
    );
}


/**
 * @brief Processes the Dear ImGui menu bar's editor menu for this frame.
 */
void AreaEditor::processGuiMenuBarEditor() {
    //Load or create area item.
    if(ImGui::MenuItem("Load or create...", "Ctrl+L")) {
        loadWidgetPos = getLastWidgetPost();
        loadCmd(1.0f);
    }
    setTooltip(
        "Pick an area to load, or create a new one.",
        "Ctrl + L"
    );
    
    //Reload current area item.
    if(ImGui::MenuItem("Reload current area")) {
        reloadWidgetPos = getLastWidgetPost();
        reloadCmd(1.0f);
    }
    setTooltip(
        "Lose all changes and reload the current area from your disk."
    );
    
    //Save current area item.
    if(ImGui::MenuItem("Save current area", "Ctrl+S")) {
        saveCmd(1.0f);
    }
    setTooltip(
        "Save the GUI definition to your disk.",
        "Ctrl + S"
    );
    
    //Delete current area item.
    if(ImGui::MenuItem("Delete current area")) {
        deleteAreaCmd(1.0f);
    }
    setTooltip(
        "Delete the current area from your disk."
    );
    
    //Open externally item.
    if(ImGui::MenuItem("Open externally")) {
        openExternallyCmd(1.0f);
    }
    setTooltip(
        "Open the folder with the area's data in your "
        "operative system.\n"
        "Useful if you need to edit things by hand."
    );
    
    //Open user data externally item.
    if(ImGui::MenuItem("Open user data externally")) {
        openUserDataExternallyCmd(1.0f);
    }
    setTooltip(
        "Open the folder with the area's user data in your "
        "operative system."
    );
    
    //Quick play item.
    if(ImGui::MenuItem("Quick play", "Ctrl+P")) {
        quickPlayCmd(1.0f);
    }
    setTooltip(
        "Save, quit, and start playing the area. Leaving will return "
        "to the editor.",
        "Ctrl + P"
    );
    
    //Separator item.
    ImGui::Separator();
    
    //Options menu item.
    if(ImGui::MenuItem("Options...")) {
        openOptionsDialog();
    }
    setTooltip(
        "Open the options menu, so you can tweak your preferences."
    );
    
    //Debug menu.
    if(ImGui::BeginMenu("Debug")) {
    
        //Show edge indexes item.
        if(
            ImGui::MenuItem(
                "Show edge indexes", "F2", &debugEdgeIdxs
            )
        ) {
            if(debugEdgeIdxs) {
                setStatus("Enabled debug edge index display.");
            } else {
                setStatus("Disabled debug edge index display.");
            }
        }
        setTooltip(
            "Shows what index each edge is.\n"
            "Mostly useful for debugging the engine."
        );
        
        //Show sector indexes item.
        if(
            ImGui::MenuItem(
                "Show sector indexes", "F3", &debugSectorIdxs
            )
        ) {
            if(debugSectorIdxs) {
                setStatus("Enabled debug sector index display.");
            } else {
                setStatus("Disabled debug sector index display.");
            }
        }
        setTooltip(
            "Shows the sector index on either side of an edge.\n"
            "Mostly useful for debugging the engine."
        );
        
        //Show vertex indexes item.
        if(
            ImGui::MenuItem(
                "Show vertex indexes", "F4", &debugVertexIdxs
            )
        ) {
            if(debugVertexIdxs) {
                setStatus("Enabled debug vertex index display.");
            } else {
                setStatus("Disabled debug vertex index display.");
            }
        }
        setTooltip(
            "Shows what index each vertex is.\n"
            "Mostly useful for debugging the engine."
        );
        
        //Show sector triangulation item.
        if(
            ImGui::MenuItem(
                "Show sector triangulation", "F5", &debugTriangulation
            )
        ) {
            if(debugTriangulation) {
                setStatus("Enabled debug triangulation display.");
            } else {
                setStatus("Disabled debug triangulation display.");
            }
        }
        setTooltip(
            "Shows what triangles make up the selected sector.\n"
            "Mostly useful for debugging the engine."
        );
        
        //Show path indexes item.
        if(
            ImGui::MenuItem(
                "Show path indexes", "F6", &debugPathIdxs
            )
        ) {
            if(debugPathIdxs) {
                setStatus("Enabled debug path index display.");
            } else {
                setStatus("Disabled debug path index display.");
            }
        }
        setTooltip(
            "Shows what index each path stop is.\n"
            "Mostly useful for debugging the engine."
        );
        
        ImGui::EndMenu();
        
    }
    
    //Quit editor item.
    if(ImGui::MenuItem("Quit", "Ctrl+Q")) {
        quitWidgetPos = getLastWidgetPost();
        quitCmd(1.0f);
    }
    setTooltip(
        "Quit the area editor.",
        "Ctrl + Q"
    );
}


/**
 * @brief Processes the Dear ImGui menu bar's view menu for this frame.
 */
void AreaEditor::processGuiMenuBarView() {
    //Zoom in item.
    if(ImGui::MenuItem("Zoom in", "Plus")) {
        zoomInCmd(1.0f);
    }
    setTooltip(
        "Zooms the camera in a bit.",
        "Plus"
    );
    
    //Zoom out item.
    if(ImGui::MenuItem("Zoom out", "Minus")) {
        zoomOutCmd(1.0f);
    }
    setTooltip(
        "Zooms the camera out a bit.",
        "Minus"
    );
    
    //Zoom and position reset item.
    if(ImGui::MenuItem("Zoom/position reset", "0")) {
        zoomAndPosResetCmd(1.0f);
    }
    setTooltip(
        "Reset the zoom level, and if pressed again,\n"
        "reset the camera position.",
        "0"
    );
    
    //Zoom everything item.
    if(ImGui::MenuItem("Zoom onto everything", "Home")) {
        zoomEverythingCmd(1.0f);
    }
    setTooltip(
        "Move and zoom the camera so that everything in the area\n"
        "fits nicely into view.",
        "Home"
    );
    
    //Zoom onto selection.
    if(ImGui::MenuItem("Zoom onto selection")) {
        zoomSelectionCmd(1.0f);
    }
    setTooltip(
        "Move and zoom the camera so that everything that is\n"
        "selected fits nicely into view.",
        "Home"
    );
}


/**
 * @brief Processes the Dear ImGui mob script vars for this frame.
 *
 * @param mPtr Mob to process.
 */
void AreaEditor::processGuiMobScriptVars(MobGen* mPtr) {
    if(!mPtr->type) return;
    
    ScriptVarManager vars(mPtr->varsStr);
    map<string, bool> varsInWidgets;
    
    //Start with the properties that apply to all objects.
    
    //Team property.
    string teamVar;
    vars.getValue("team", teamVar);
    
    vector<string> teamNames = enumGetNames(mobTeamNames);
    teamNames.insert(teamNames.begin(), "(Default)");
    
    int teamNr;
    if(teamVar.empty()) {
        teamNr = 0;
    } else {
        bool found;
        MOB_TEAM team = enumGetValue(mobTeamINames, teamVar, &found);
        if(!found) {
            teamNr = 0;
        } else {
            //0 is reserved in this widget for "default".
            //Increase it by one to get the widget's team index number.
            teamNr = ((int) team) + 1;
        }
    }
    
    if(ImGui::Combo("Team", &teamNr, teamNames, 15)) {
        registerChange("script vars change");
        if(teamNr > 0) {
            //0 is reserved in this widget for "default".
            //Decrease it by one to get the real team index number.
            teamNr--;
            teamVar = enumGetName(mobTeamINames, teamNr);
        } else {
            teamVar.clear();
        }
    }
    setTooltip(
        "What sort of team this object belongs to.\n"
        "(Variable name: \"team\".)"
    );
    
    if(teamVar.empty()) {
        vars.erase("team");
    } else {
        vars.setValue("team", teamVar);
    }
    varsInWidgets["team"] = true;
    
    //Health property.
    float maxHealth = mPtr->type->maxHealth;
    vars.getValue("max_health", maxHealth);
    float health = maxHealth;
    vars.getValue("health", health);
    
    if(ImGui::DragFloat("Health", &health, 0.25f, 0.0f, maxHealth)) {
        registerChange("script vars change");
    }
    setTooltip(
        "Starting health for this specific object.\n"
        "(Variable name: \"health\".)",
        "",
        WIDGET_EXPLANATION_DRAG
    );
    
    if(health == maxHealth) {
        vars.erase("health");
    } else {
        vars.setValue("health", health);
    }
    varsInWidgets["health"] = true;
    
    //Max health property.
    if(ImGui::DragFloat("Max health", &maxHealth, 0.25f, 0.0f, FLT_MAX)) {
        registerChange("script vars change");
    }
    setTooltip(
        "Maximum health for this specific object.\n"
        "The object type's default is " + f2s(mPtr->type->maxHealth) + ".\n"
        "(Variable name: \"max_health\".)",
        "",
        WIDGET_EXPLANATION_DRAG
    );
    
    if(maxHealth == mPtr->type->maxHealth) {
        vars.erase("max_health");
    } else {
        vars.setValue("max_health", maxHealth);
    }
    varsInWidgets["max_health"] = true;

    //Lighting properties.
    bool lit = false;
    vars.getValue("lit", lit);
    if(ImGui::Checkbox("Lit ", &lit)) {
        registerChange("script vars change");
    }
    setTooltip(
        "Apply a bright white light around the mob.\n"
        "This has no effect if the mob already emits a light.\n"
        "(Variable name: \"lit\".)",
        "",
        WIDGET_EXPLANATION_DRAG
    );
    
    if(!lit) {
        vars.erase("lit");
    } else {
        vars.setValue("lit", lit);
    }
    varsInWidgets["lit"] = true;

    
    //Now, dynamically create widgets for all properties this mob type has.
    
    forIdx(p, mPtr->type->areaEditorProps) {
    
        MobType::AreaEditorProp* pPtr =
            &mPtr->type->areaEditorProps[p];
            
        string value = pPtr->defValue;
        vars.getValue(pPtr->var, value);
        
        switch(pPtr->type) {
        case AEMP_TYPE_TEXT: {
    
            string valueS = value;
            if(ImGui::InputText(pPtr->name.c_str(), &valueS)) {
                registerChange("script vars change");
                value = valueS;
            }
            
            break;
            
        } case AEMP_TYPE_INT: {
    
            int valueI = s2i(value);
            if(
                ImGui::DragInt(
                    pPtr->name.c_str(), &valueI, 0.02f,
                    pPtr->minValue, pPtr->maxValue
                )
            ) {
                registerChange("script vars change");
                value = i2s(valueI);
            }
            
            break;
            
        } case AEMP_TYPE_FLOAT: {
    
            float valueF = s2f(value);
            if(
                ImGui::DragFloat(
                    pPtr->name.c_str(), &valueF, 0.1f,
                    pPtr->minValue, pPtr->maxValue
                )
            ) {
                registerChange("script vars change");
                value = f2s(valueF);
            }
            
            break;
            
        } case AEMP_TYPE_BOOL: {
    
            bool valueB = s2b(value);
            if(ImGui::Checkbox(pPtr->name.c_str(), &valueB)) {
                registerChange("script vars change");
                value = b2s(valueB);
            }
            
            break;
            
        } case AEMP_TYPE_LIST: {
    
            string displayValueS;
            forIdx(v, pPtr->internalValueList) {
                if(pPtr->internalValueList[v] == value) {
                    displayValueS = pPtr->displayValueList[v];
                }
            }
            if(
                ImGui::Combo(
                    pPtr->name, &displayValueS, pPtr->displayValueList, 15
                )
            ) {
                registerChange("script vars change");
                forIdx(v, pPtr->displayValueList) {
                    if(pPtr->displayValueList[v] == displayValueS) {
                        value = pPtr->internalValueList[v];
                    }
                }
            }
            
            break;
            
        } case AEMP_TYPE_NR_LIST: {
    
            int itemIdx = s2i(value);
            if(ImGui::Combo(pPtr->name, &itemIdx, pPtr->displayValueList, 15)) {
                registerChange("script vars change");
                value = i2s(itemIdx);
            }
            
            break;
            
        }
        }
        
        setTooltip(
            wordWrap(pPtr->tooltip, 50) +
            (pPtr->tooltip.empty() ? "" : "\n") +
            "(Variable name: \"" + pPtr->var + "\".)",
            "",
            (pPtr->type == AEMP_TYPE_INT || pPtr->type == AEMP_TYPE_FLOAT) ?
            WIDGET_EXPLANATION_DRAG :
            WIDGET_EXPLANATION_NONE
        );
        
        if(value == pPtr->defValue) {
            vars.erase(pPtr->var);
        } else {
            vars.setValue(pPtr->var, value);
        }
        
        varsInWidgets[pPtr->var] = true;
        
    }
    
    mPtr->varsStr = vars.toString();
    
    //Finally, a widget for the entire list.
    string mobVars = mPtr->varsStr;
    ImGui::Spacer();
    if(monoInputText("Full list", &mobVars)) {
        registerChange("script vars change");
        mPtr->varsStr = mobVars;
    }
    setTooltip(
        "This is the full list of script variables to use.\n"
        "You can add variables here, though variables in the "
        "wrong format will be removed.\n"
        "Format example: \"sleep=y;jumping=n\"."
    );
}


/**
 * @brief Processes the Dear ImGui area details control panel for this frame.
 */
void AreaEditor::processGuiPanelDetails() {
    ImGui::BeginChild("details");
    
    if(subState == EDITOR_SUB_STATE_NEW_DECAL) {
    
        //Creation explanation text.
        ImGui::TextWrapped(
            "Use the canvas to place a decal. It'll appear where "
            "you click."
        );
        
        //Creation cancel button.
        if(ImGui::Button("Cancel", ImVec2(-1.0f, 32.0f))) {
            setStatus();
            subState = EDITOR_SUB_STATE_NONE;
        }
        setTooltip(
            "Cancel the creation.",
            "Escape"
        );
        
    } else if(subState == EDITOR_SUB_STATE_NEW_SHADOW) {
    
        //Creation explanation text.
        ImGui::TextWrapped(
            "Use the canvas to place a tree shadow. It'll appear where "
            "you click."
        );
        
        //Creation cancel button.
        if(ImGui::Button("Cancel", ImVec2(-1.0f, 32.0f))) {
            setStatus();
            subState = EDITOR_SUB_STATE_NONE;
        }
        setTooltip(
            "Cancel the creation.",
            "Escape"
        );
        
    } else {
    
        //Back button.
        if(ImGui::Button("Back")) {
            changeState(EDITOR_STATE_MAIN);
        }
        
        //Panel title text.
        panelTitle("DETAILS");
        
        //Tabs.
        ImGui::Spacer();
        if(ImGui::BeginTabBar("tabTabs")) {
        
            //Data tab.
            if(ImGui::BeginTabItem("Data")) {
            
                if(detailsMode != DETAILS_MODE_DATA) {
                    clearSelections();
                    decalsSelCtrl.disable(true);
                    shadowsSelCtrl.disable(true);
                }
                detailsMode = DETAILS_MODE_DATA;
                
                //Ambiance node.
                if(saveableTreeNode("details", "Ambiance")) {
                
                    processGuiPanelDetailsAmbiance();
                    ImGui::TreePop();
                }
                
                //Background node.
                ImGui::Spacer();
                if(saveableTreeNode("details", "Background")) {
                
                    processGuiPanelDetailsBackground();
                    ImGui::TreePop();
                }
                
                ImGui::EndTabItem();
                
            }
            
            //Decals tab.
            if(ImGui::BeginTabItem("Decals")) {
            
                if(detailsMode != DETAILS_MODE_DECALS) {
                    clearSelections();
                    decalsSelCtrl.enable(true);
                    shadowsSelCtrl.disable(true);
                }
                detailsMode = DETAILS_MODE_DECALS;
                
                //Decals node.
                if(saveableTreeNode("details", "Decals")) {
                
                    processGuiPanelDetailsDecals();
                    ImGui::TreePop();
                }
                
                ImGui::EndTabItem();
                
            }
            
            //Tree shadows tab.
            if(ImGui::BeginTabItem("Shadows")) {
            
                if(detailsMode != DETAILS_MODE_SHADOWS) {
                    clearSelections();
                    decalsSelCtrl.disable(true);
                    shadowsSelCtrl.enable(true);
                }
                detailsMode = DETAILS_MODE_SHADOWS;
                
                //Shadows node.
                if(saveableTreeNode("details", "Tree shadows")) {
                
                    processGuiPanelDetailsShadows();
                    ImGui::TreePop();
                }
                
                ImGui::EndTabItem();
                
            }
            
            ImGui::EndTabBar();
        }
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui ambiance widgets in the
 * area details control panel for this frame.
 */
void AreaEditor::processGuiPanelDetailsAmbiance() {
    //Area song widgets.
    processGuiWidgetsSong(
        &game.curArea->songName, "Area theme",
        "Song to play in the area."
    );
    
    //Boss theme override widgets.
    processGuiWidgetsSong(
        &game.curArea->bossSongOverrideName, "Boss theme override",
        "If you want boss encounters to play a different theme\n"
        "from the game's default, specify it here."
    );
    
    //Boss victory theme override widgets.
    processGuiWidgetsSong(
        &game.curArea->bossVictoryOverrideSongName,
        "Boss victory theme override",
        "If you want boss defeats to play a different fanfare\n"
        "from the game's default, specify it here."
    );
    
    //Area weather combobox.
    vector<string> weatherCondInternals;
    vector<string> weatherCondNames;
    weatherCondInternals.push_back("");
    weatherCondNames.push_back(NONE_OPTION);
    for(auto& w : game.content.weatherConditions.list) {
        weatherCondInternals.push_back(w.first);
        weatherCondNames.push_back(w.second.name);
    }
    string weatherName = game.curArea->weatherName;
    if(
        ImGui::Combo(
            "Weather", &weatherName,
            weatherCondInternals, weatherCondNames, 15
        )
    ) {
        registerChange("area weather change");
        game.curArea->weatherName = weatherName;
    }
    setTooltip(
        "The weather condition to use."
    );
    
    ImGui::Spacer();
    
    bool hasTimeLimit = false;
    float missionMin = 0;
    if(game.curArea->type == AREA_TYPE_MISSION) {
        hasTimeLimit = game.curArea->mission.timeLimit != 0;
        if(hasTimeLimit) {
            missionMin = game.curArea->mission.timeLimit / 60.0f;
        }
    }
    int dayStartMin = (int) game.curArea->dayTimeStart;
    dayStartMin = wrapFloat(dayStartMin, 0, 60 * 24);
    float daySpeed = game.curArea->dayTimeSpeed;
    int dayEndMin = (int) (dayStartMin + missionMin * daySpeed);
    dayEndMin = wrapFloat(dayEndMin, 0, 60 * 24);
    
    //Area day time at start value.
    if(
        ImGui::DragTime2(
            "Start day time", &dayStartMin, "h", "m", 23, 59
        )
    ) {
        registerChange("day time change");
        game.curArea->dayTimeStart = dayStartMin;
        if(hasTimeLimit) {
            daySpeed =
                calculateDaySpeed(
                    dayStartMin, dayEndMin, missionMin
                );
            game.curArea->dayTimeSpeed = daySpeed;
        }
    }
    setTooltip(
        "Point of the (game world) day at which gameplay starts.",
        "", WIDGET_EXPLANATION_DRAG
    );
    
    if(hasTimeLimit) {
        //Area day time at end value.
        if(
            ImGui::DragTime2(
                "End day time", &dayEndMin, "h", "m", 23, 59
            )
        ) {
            registerChange("day time change");
            daySpeed =
                calculateDaySpeed(
                    dayStartMin, dayEndMin, missionMin
                );
            game.curArea->dayTimeSpeed = daySpeed;
        }
        setTooltip(
            "Point of the (game world) day at which gameplay ends.\n"
            "Only applicable in missions with time limits.\n"
            "Set this to the same as the area start time to make\n"
            "the day time frozen.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
    } else {
    
        //Area day time speed value.
        ImGui::SetNextItemWidth(165);
        if(
            ImGui::DragFloat(
                "Day time speed", &daySpeed, 0.1f, 0.0f, FLT_MAX
            )
        ) {
            registerChange("day time change");
            game.curArea->dayTimeSpeed = daySpeed;
        }
        setTooltip(
            "Speed at which the (game world) day passes.\n"
            "60 means 1 game-world-hour goes by "
            "in 1 real-world-minute.\n"
            "0 means it's stopped.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
    }
}


/**
 * @brief Processes the Dear ImGui background widgets in the
 * area details control panel for this frame.
 */
void AreaEditor::processGuiPanelDetailsBackground() {
    //Background void color value.
    ALLEGRO_COLOR bgVoidColor = game.curArea->bgVoidColor;
    if(
        ImGui::ColorEdit3(
            "Void color", (float*) &bgVoidColor,
            ImGuiColorEditFlags_NoInputs
        )
    ) {
        registerChange("area background void color change");
        game.curArea->bgVoidColor = bgVoidColor;
        quickPreviewTimer.start();
    }
    setTooltip(
        "The color of the void. If you have a background texture,\n"
        "it will appear above this solid void color."
    );
    
    //Background texture node.
    ImGui::Spacer();
    if(saveableTreeNode("details", "Texture")) {
    
        //Remove background texture button.
        float remBgAlpha =
            game.curArea->bgBmpName.empty() ? 0.20f : 1.0f;
        if(
            ImGui::ImageButton(
                "remBgButton", editorIcons[EDITOR_ICON_REMOVE],
                Point(ImGui::GetTextLineHeight()), Point(), Point(1.0f),
                COLOR_EMPTY, mapAlpha(remBgAlpha * 255)
            ) &&
            !game.curArea->bgBmpName.empty()
        ) {
            registerChange("area background removal");
            game.content.bitmaps.list.free(
                game.curArea->bgBmpName
            );
            game.curArea->bgBmp = nullptr;
            game.curArea->bgBmpName.clear();
            setStatus("Removed the background texture successfully.");
            quickPreviewTimer.start();
        }
        setTooltip(
            "Remove the background texture for the area."
        );
        
        //Choose background image button.
        ImGui::SameLine();
        if(ImGui::Button("Choose image...")) {
            openBitmapDialog(
            [this] (const string& bmp) {
                registerChange("area background change");
                game.content.bitmaps.list.free(
                    game.curArea->bgBmpName
                );
                game.curArea->bgBmpName = bmp;
                game.curArea->bgBmp =
                    game.content.bitmaps.list.get(
                        game.curArea->bgBmpName
                    );
                setStatus("Picked a background texture successfully.");
                quickPreviewTimer.start();
            },
            FOLDER_NAMES::TEXTURES
            );
        }
        setTooltip(
            "Choose which background image to "
            "use from the game's content.\n"
            "This repeating texture can be "
            "seen when looking at the void."
        );
        
        //Background texture name text.
        ImGui::SameLine();
        monoText("%s", game.curArea->bgBmpName.c_str());
        setTooltip("Internal name:\n" + game.curArea->bgBmpName);
        
        //Background texture offset value.
        Point bgBmpOffset = game.curArea->bgBmpTrans.trans;
        if(
            ImGui::DragFloat2("Offset", (float*) &bgBmpOffset)
        ) {
            registerChange("area background texture offset change");
            game.curArea->bgBmpTrans.trans = bgBmpOffset;
            quickPreviewTimer.start();
        }
        setTooltip(
            "Offset the background texture horizontally or vertically.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Background texture scale value.
        Point bgBmpScale = game.curArea->bgBmpTrans.scale;
        if(
            ImGui::DragFloat2(
                "Scale", (float*) &bgBmpScale, 0.01f, 0.001f
            )
        ) {
            registerChange("area background texture scale change");
            game.curArea->bgBmpTrans.scale = bgBmpScale;
            quickPreviewTimer.start();
        }
        setTooltip(
            "Scale the background texture by this amount.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Background texture angle value.
        Angle bgBmpAngle =
            normalizeAngle(game.curArea->bgBmpTrans.rot);
        if(
            ImGui::SliderAngleWithContext(
                "Angle", &bgBmpAngle, 0, 360, "%.2f"
            )
        ) {
            registerChange("area background texture angle change");
            game.curArea->bgBmpTrans.rot = bgBmpAngle;
            quickPreviewTimer.start();
        }
        setTooltip(
            "Angle of the background texture.",
            "", WIDGET_EXPLANATION_SLIDER
        );
        
        //Background texture tint color.
        ALLEGRO_COLOR bgBmpTint = game.curArea->bgBmpTint;
        if(ImGui::ColorEdit4("Tint", (float*) &bgBmpTint)) {
            registerChange("area background texture tint change");
            game.curArea->bgBmpTint = bgBmpTint;
            quickPreviewTimer.start();
        }
        setTooltip(
            "Background texture tint color, including opacity."
        );
        
        //Background texture distance value.
        float bgDist = game.curArea->bgBmpDist;
        if(ImGui::DragFloat("Distance", &bgDist, 0.05f)) {
            registerChange("area background texture distance change");
            game.curArea->bgBmpDist = bgDist;
            quickPreviewTimer.start();
        }
        setTooltip(
            "How far away the background texture is. "
            "Affects parallax scrolling, and also naturally\n"
            "zooms the texture out, accordingly.\n"
            "2 is a good general value for distant floors.\n"
            "1 makes it flush with the regular terrain.\n"
            "Values less than 1 use an inverse effect!",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        ImGui::TreePop();
        
    }
}


/**
 * @brief Processes the Dear ImGui decals widgets in the
 * area details control panel for this frame.
 */
void AreaEditor::processGuiPanelDetailsDecals() {
    //Nav box start.
    size_t curDecalIdx = decalSelection.getSingleItemIdx();
    processGuiNavBoxStart(
        "decal", "Decal", "", &curDecalIdx,
    [this] () { return game.curArea->decals.size(); },
    [this] () { return decalSelection.getCount(); }
    );
    
    //Previous decal button.
    if(processGuiNavBoxPrev()) {
        decalSelection.setSingle(curDecalIdx);
    }
    
    //Current Decal text.
    processGuiNavBoxCur();
    
    //Next Decal button.
    if(processGuiNavBoxNext()) {
        decalSelection.setSingle(curDecalIdx);
    }
    
    //Nav box second line setup.
    processGuiNavBoxSecondLine(2);
    
    //New Decal button.
    if(
        processGuiNavWidgetNew(
            &curDecalIdx, game.curArea->decals.size()
        )
    ) {
        addNewDecalCmd(1.0f);
    }
    setTooltip(
        "Start creating a new decal.\n"
        "Click on the canvas where you want the decal to be.",
        "N"
    );
    
    //Delete decal button.
    ImGui::SameLine();
    if(decalSelection.getCount() > 0) {
        if(
            processGuiNavWidgetDel(
                &curDecalIdx, game.curArea->decals.size()
            )
        ) {
            deleteDecalCmd(1.0f);
        }
        setTooltip(
            "Delete the selected decal.",
            "Delete"
        );
    } else {
        processGuiNavBoxPlaceholder();
    }
    
    //End the nav box.
    processGuiNavBoxEnd();
    
    if(decalSelection.hasOne()) {
        Decal* curDecal =
            game.curArea->decals[
                decalSelection.getSingleItemIdx()
            ];
            
        //Choose the decal image button.
        if(ImGui::Button("Choose image...")) {
            openBitmapDialog(
            [this, curDecal] (const string& bmp) {
                if(bmp != curDecal->bmpName) {
                    //New image, delete the old one.
                    registerChange("decal image change");
                    if(curDecal->bitmap != game.bmpError) {
                        game.content.bitmaps.list.free(
                            curDecal->bmpName
                        );
                    }
                    curDecal->bmpName = bmp;
                    curDecal->bitmap =
                        game.content.bitmaps.list.get(
                            curDecal->bmpName, nullptr, false
                        );
                }
                setStatus("Picked a decal image successfully.");
            },
            FOLDER_NAMES::TEXTURES
            );
        }
        setTooltip(
            "Choose which texture to use from the game's content."
        );
        
        //Decal image name text.
        ImGui::SameLine();
        monoText("%s", curDecal->bmpName.c_str());
        setTooltip("Internal name:\n" + curDecal->bmpName);
        
        //Decal center value.
        Point decalCenter = curDecal->pose.pos;
        if(
            ImGui::DragFloat2("Center", (float*) &decalCenter)
        ) {
            registerChange("decal center change");
            curDecal->pose.pos = decalCenter;
        }
        setTooltip(
            "Center coordinates of the decal.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Decal size value.
        Point decalSize = curDecal->pose.size;
        if(
            processGuiWidgetsSize(
                "Size", decalSize,
                1.0f, selectedDecalKeepAspectRatio, false,
                -FLT_MAX
            )
        ) {
            registerChange("decal size change");
            curDecal->pose.size = decalSize;
        };
        setTooltip(
            "Width and height of the decal.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Decal aspect ratio checkbox.
        ImGui::Indent();
        ImGui::Checkbox(
            "Keep aspect ratio",
            &selectedDecalKeepAspectRatio
        );
        ImGui::Unindent();
        setTooltip("Keep the aspect ratio when resizing the image.");
        
        //Decal angle value.
        Angle decalAngle =
            normalizeAngle(curDecal->pose.angle);
        if(
            ImGui::SliderAngleWithContext(
                "Angle", &decalAngle, 0, 360, "%.2f"
            )
        ) {
            registerChange("decal angle change");
            curDecal->pose.angle = decalAngle;
        }
        setTooltip(
            "Angle of the decal.",
            "", WIDGET_EXPLANATION_SLIDER
        );
        
        //Decal tint color.
        ALLEGRO_COLOR decalTint = curDecal->tint;
        if(ImGui::ColorEdit4("Tint", (float*) &decalTint)) {
            registerChange("decal tint change");
            curDecal->tint = decalTint;
        }
        setTooltip(
            "Tint color. You can use this to control how "
            "opaque the decal is."
        );
        
    }
}


/**
 * @brief Processes the Dear ImGui tree shadow widgets in the
 * area details control panel for this frame.
 */
void AreaEditor::processGuiPanelDetailsShadows() {
    //Nav box start.
    size_t curShadowIdx = shadowSelection.getSingleItemIdx();
    processGuiNavBoxStart(
        "shadow", "Tree shadow", "", &curShadowIdx,
    [this] () { return game.curArea->treeShadows.size(); },
    [this] () { return shadowSelection.getCount(); }
    );
    
    //Previous shadow button.
    if(processGuiNavBoxPrev()) {
        shadowSelection.setSingle(curShadowIdx);
    }
    
    //Current shadow text.
    processGuiNavBoxCur();
    
    //Next shadow button.
    if(processGuiNavBoxNext()) {
        shadowSelection.setSingle(curShadowIdx);
    }
    
    //Nav box second line setup.
    processGuiNavBoxSecondLine(2);
    
    //New shadow button.
    if(
        processGuiNavWidgetNew(
            &curShadowIdx, game.curArea->treeShadows.size()
        )
    ) {
        addNewTreeShadowCmd(1.0f);
    }
    setTooltip(
        "Start creating a new tree shadow.\n"
        "Click on the canvas where you want the shadow to be.",
        "N"
    );
    
    //Delete shadow button.
    ImGui::SameLine();
    if(shadowSelection.getCount() > 0) {
        if(
            processGuiNavWidgetDel(
                &curShadowIdx, game.curArea->treeShadows.size()
            )
        ) {
            deleteTreeShadowCmd(1.0f);
        }
        setTooltip(
            "Delete the selected tree shadow.",
            "Delete"
        );
    } else {
        processGuiNavBoxPlaceholder();
    }
    
    //End the nav box.
    processGuiNavBoxEnd();
    
    if(shadowSelection.hasOne()) {
        TreeShadow* curShadow =
            game.curArea->treeShadows[
                shadowSelection.getSingleItemIdx()
            ];
            
        //Choose the tree shadow image button.
        if(ImGui::Button("Choose image...")) {
            openBitmapDialog(
            [this, curShadow] (const string& bmp) {
                if(bmp != curShadow->bmpName) {
                    //New image, delete the old one.
                    registerChange("tree shadow image change");
                    if(curShadow->bitmap != game.bmpError) {
                        game.content.bitmaps.list.free(
                            curShadow->bmpName
                        );
                    }
                    curShadow->bmpName = bmp;
                    curShadow->bitmap =
                        game.content.bitmaps.list.get(
                            curShadow->bmpName, nullptr, false
                        );
                }
                setStatus("Picked a tree shadow image successfully.");
            },
            FOLDER_NAMES::TEXTURES
            );
        }
        setTooltip(
            "Choose which texture to use from the game's content."
        );
        
        //Tree shadow image name text.
        ImGui::SameLine();
        monoText("%s", curShadow->bmpName.c_str());
        setTooltip("Internal name:\n" + curShadow->bmpName);
        
        //Tree shadow center value.
        Point shadowCenter = curShadow->pose.pos;
        if(
            ImGui::DragFloat2("Center", (float*) &shadowCenter)
        ) {
            registerChange("tree shadow center change");
            curShadow->pose.pos = shadowCenter;
        }
        setTooltip(
            "Center coordinates of the tree shadow.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Tree shadow size value.
        Point shadowSize = curShadow->pose.size;
        if(
            processGuiWidgetsSize(
                "Size", shadowSize,
                1.0f, selectedShadowKeepAspectRatio, false,
                -FLT_MAX
            )
        ) {
            registerChange("tree shadow size change");
            curShadow->pose.size = shadowSize;
        };
        setTooltip(
            "Width and height of the tree shadow.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Tree shadow aspect ratio checkbox.
        ImGui::Indent();
        ImGui::Checkbox(
            "Keep aspect ratio",
            &selectedShadowKeepAspectRatio
        );
        ImGui::Unindent();
        setTooltip("Keep the aspect ratio when resizing the image.");
        
        //Tree shadow angle value.
        Angle shadowAngle =
            normalizeAngle(curShadow->pose.angle);
        if(
            ImGui::SliderAngleWithContext(
                "Angle", &shadowAngle, 0, 360, "%.2f"
            )
        ) {
            registerChange("tree shadow angle change");
            curShadow->pose.angle = shadowAngle;
        }
        setTooltip(
            "Angle of the tree shadow.",
            "", WIDGET_EXPLANATION_SLIDER
        );
        
        //Tree shadow tint color.
        ALLEGRO_COLOR shadowTint = curShadow->tint;
        if(ImGui::ColorEdit4("Tint", (float*) &shadowTint)) {
            registerChange("tree shadow tint change");
            curShadow->tint = shadowTint;
        }
        setTooltip(
            "Tint color. You can use this to control how "
            "opaque the tree shadow is."
        );
        
        //Tree shadow sway value.
        Point shadowSway = curShadow->sway;
        if(ImGui::DragFloat2("Sway", (float*) &shadowSway, 0.1)) {
            registerChange("tree shadow sway change");
            curShadow->sway = shadowSway;
        }
        setTooltip(
            "Multiply the amount of swaying by this much. 0 means "
            "no swaying in that direction.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
    }
}


/**
 * @brief Processes the Dear ImGui edge control panel for this frame.
 */
void AreaEditor::processGuiPanelEdge() {
    Edge* ePtr = game.curArea->edges[edgeSelection.getFirstItemIdx()];
    
    //Wall shadow node.
    if(saveableTreeNode("layout", "Wall shadow")) {
    
        processGuiPanelEdgeShadow(ePtr);
        ImGui::TreePop();
    }
    
    //Ledge smoothing node.
    ImGui::Spacer();
    if(saveableTreeNode("layout", "Ledge smoothing")) {
    
        processGuiPanelEdgeSmoothing(ePtr);
        ImGui::TreePop();
    }
    
    if(enableEdgeSectorPatching && edgeSelection.hasOne()) {
    
        //Sector patching node.
        ImGui::Spacer();
        if(saveableTreeNode("layout", "Sector patching")) {
        
            //Information text.
            ImGui::TextWrapped(
                "See: Main panel > Tools > Misc. > Enable edge sector patching."
            );
            
            for(size_t s = 0; s < 2; s++) {
                //Side value.
                int sInt = (int) ePtr->sectorIdxs[s];
                ImGui::SetNextItemWidth(80);
                string label = s == 0 ? "A-side" : "B-side";
                if(ImGui::DragInt(label.c_str(), &sInt)) {
                    if(isIdxValid(sInt, game.curArea->sectors)) {
                        registerChange("edge sector patch");
                        Sector* oldSector = ePtr->sectors[s];
                        size_t newSectorIdx = (size_t) sInt;
                        Sector* newSector =
                            game.curArea->sectors[newSectorIdx];
                        size_t edgeIdx = game.curArea->findEdgeIdx(ePtr);
                        ePtr->transferSector(
                            oldSector, newSector,
                            newSectorIdx, edgeIdx
                        );
                        updateAffectedSectors({oldSector, newSector});
                    }
                }
                setTooltip(
                    s == 0 ?
                    "Index of the sector on the A-side." :
                    "Index of the sector on the B-side.",
                    "", WIDGET_EXPLANATION_DRAG
                );
                
                //Angle arrow widget.
                Angle angle =
                    getAngle(v2p(ePtr->vertexes[0]), v2p(ePtr->vertexes[1]));
                angle +=
                    s == 0 ? -(TAU / 4.0f) : (TAU / 4.0f);
                ImGui::SameLine();
                angleVisualizer(angle);
                
            }
            
            //Swap sides button.
            if(ImGui::Button("Swap sides")) {
                registerChange("edge sector patch");
                Sector* sector0 = ePtr->sectors[0];
                Sector* sector1 = ePtr->sectors[1];
                std::swap(ePtr->sectorIdxs[0], ePtr->sectorIdxs[1]);
                game.curArea->fixEdgePointers(ePtr);
                updateAffectedSectors({sector0, sector1});
            }
            setTooltip("Swap the two sides.");
            
            ImGui::TreePop();
        }
        
    }
    
    homogenizeSelectedEdges();
    updateAllEdgeOffsetCaches();
    
}


/**
 * @brief Processes the Dear ImGui wall shadow widgets in the
 * edge control panel for this frame.
 *
 * @param ePtr The edge.
 */
void AreaEditor::processGuiPanelEdgeShadow(Edge* ePtr) {
    //Length/presence text.
    ImGui::Text("Length and presence:");
    
    //Automatic length radio button.
    bool autoLength = (ePtr->wallShadowLength == LARGE_FLOAT);
    if(ImGui::RadioButton("Automatic length", autoLength)) {
        if(!autoLength) {
            registerChange("edge shadow length change");
            ePtr->wallShadowLength = LARGE_FLOAT;
            quickPreviewTimer.start();
        }
        autoLength = true;
    }
    setTooltip(
        "The wall shadow's length will depend "
        "on the height of the wall.\n"
        "If it's too short, the wall shadow will also "
        "automatically disappear."
    );
    
    //Never show radio button.
    bool noLength = (ePtr->wallShadowLength == 0.0f);
    if(ImGui::RadioButton("Never show", noLength)) {
        if(!noLength) {
            registerChange("edge shadow length change");
            ePtr->wallShadowLength = 0.0f;
            quickPreviewTimer.start();
        }
        noLength = true;
    }
    setTooltip(
        "The wall shadow will never appear, no matter what."
    );
    
    //Fixed length radio button.
    bool fixedLength = (!noLength && !autoLength);
    if(ImGui::RadioButton("Fixed length", fixedLength)) {
        if(!fixedLength) {
            registerChange("edge shadow length change");
            ePtr->wallShadowLength = 30.0f;
            quickPreviewTimer.start();
        }
        fixedLength = true;
    }
    setTooltip(
        "The wall shadow will always appear, and will "
        "have a fixed length regardless of the wall's height."
    );
    
    //Length value.
    if(fixedLength) {
        float length = ePtr->wallShadowLength;
        if(
            ImGui::DragFloat(
                "Length", &length, 0.2f,
                GEOMETRY::SHADOW_MIN_LENGTH, GEOMETRY::SHADOW_MAX_LENGTH
            )
        ) {
            registerChange("edge shadow length change");
            ePtr->wallShadowLength = length;
            quickPreviewTimer.start();
        }
        setTooltip(
            "Length of the shadow.",
            "", WIDGET_EXPLANATION_DRAG
        );
    }
    
    //Shadow color.
    ALLEGRO_COLOR color = ePtr->wallShadowColor;
    ImGui::Spacer();
    if(
        ImGui::ColorEdit4(
            "Color", (float*) &color,
            ImGuiColorEditFlags_NoInputs
        )
    ) {
        registerChange("edge shadow color change");
        ePtr->wallShadowColor = color;
        quickPreviewTimer.start();
    }
    setTooltip(
        "Color of the shadow, opacity included. "
        "This is the color\n"
        "closest to the wall, since it becomes more "
        "transparent as it goes out."
    );
}


/**
 * @brief Processes the Dear ImGui ledge smoothing widgets in the
 * edge control panel for this frame.
 *
 * @param ePtr The edge.
 */
void AreaEditor::processGuiPanelEdgeSmoothing(Edge* ePtr) {
    //Length value.
    float length = ePtr->ledgeSmoothingLength;
    if(
        ImGui::DragFloat(
            "Length", &length, 0.2f,
            0.0f, GEOMETRY::SMOOTHING_MAX_LENGTH
        )
    ) {
        registerChange("edge ledge smoothing length change");
        ePtr->ledgeSmoothingLength = length;
        quickPreviewTimer.start();
    }
    setTooltip(
        "Length of the ledge smoothing effect.\n"
        "Use this to make a ledge leading into a wall look more rounded.\n"
        "0 means there will be no effect.",
        "", WIDGET_EXPLANATION_DRAG
    );
    
    //Smoothing color.
    ALLEGRO_COLOR color = ePtr->ledgeSmoothingColor;
    ImGui::Spacer();
    if(
        ImGui::ColorEdit4(
            "Color", (float*) &color,
            ImGuiColorEditFlags_NoInputs
        )
    ) {
        registerChange("edge ledge smoothing color change");
        ePtr->ledgeSmoothingColor = color;
        quickPreviewTimer.start();
    }
    setTooltip(
        "Color of the ledge smoothing effect, opacity included. "
        "This is the color\n"
        "closest to the edge, since it becomes more "
        "transparent as it goes out."
    );
}


/**
 * @brief Processes the Dear ImGui area gameplay settings control panel for
 * this frame.
 */
void AreaEditor::processGuiPanelGameplay() {
    ImGui::BeginChild("gameplay");
    
    //Back button.
    if(ImGui::Button("Back")) {
        changeState(EDITOR_STATE_MAIN);
    }
    
    //Panel title text.
    panelTitle("GAMEPLAY");
    
    //Sprays node.
    ImGui::Spacer();
    if(saveableTreeNode("gameplay", "Starting sprays")) {
    
        ScriptVarManager sprayData(game.curArea->sprayAmounts);
        forIdx(s, game.config.misc.sprayOrder) {
            string sprayInternalName =
                game.config.misc.sprayOrder[s]->manifest->internalName;
            int amount = 0;
            sprayData.getValue(sprayInternalName, amount);
            ImGui::SetNextItemWidth(50);
            if(
                ImGui::DragInt(
                    game.config.misc.sprayOrder[s]->name.c_str(), &amount,
                    0.1, 0, INT_MAX
                )
            ) {
                registerChange("area spray amounts change");
                sprayData.setValue(sprayInternalName, amount);
                game.curArea->sprayAmounts = sprayData.toString();
            }
            setTooltip(
                "Starting amount of spray dosages to give the player.", "",
                WIDGET_EXPLANATION_DRAG
            );
            
        }
        
        ImGui::TreePop();
    }
    
    //Rules node.
    ImGui::Spacer();
    if(saveableTreeNode("gameplay", "Game rules")) {
    
        processGuiPanelGameplayRules();
        ImGui::TreePop();
    }
    
    //Regions node.
    ImGui::Spacer();
    if(saveableTreeNode("gameplay", "Regions")) {
    
        processGuiPanelGameplayRegions();
        ImGui::TreePop();
        
    }
    
    //Script node.
    ImGui::Spacer();
    if(saveableTreeNode("gameplay", "Script")) {
    
        //Open script file button.
        if(ImGui::Button("Open script file externally")) {
            string filePath =
                game.curArea->manifest->path + "/" +
                FILE_NAMES::AREA_SCRIPT;
            if(!al_filename_exists(filePath.c_str())) {
                ALLEGRO_FILE* file = al_fopen(filePath.c_str(), "w");
                al_fclose(file);
            }
            openFileExplorer(filePath);
        }
        setTooltip(
            "Open the area's script file in your operative system.\n"
            "If it does not exist, it will be created."
        );
        
        ImGui::TreePop();
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui regions widgets in the
 * area gameplay settings control panel for this frame.
 */
void AreaEditor::processGuiPanelGameplayRegions() {
    //Nav box start.
    size_t curRegionIdx = regionSelection.getSingleItemIdx();
    processGuiNavBoxStart(
        "region", "Region", "", &curRegionIdx,
    [this] () { return game.curArea->regions.size(); },
    [this] () { return regionSelection.getCount(); }
    );
    
    //Previous region button.
    if(processGuiNavBoxPrev()) {
        regionSelection.setSingle(curRegionIdx);
    }
    
    //Current region text.
    processGuiNavBoxCur();
    
    //Next region button.
    if(processGuiNavBoxNext()) {
        regionSelection.setSingle(curRegionIdx);
    }
    
    //Nav box second line setup.
    processGuiNavBoxSecondLine(2);
    
    //New region button.
    if(
        processGuiNavWidgetNew(
            &curRegionIdx, game.curArea->regions.size()
        )
    ) {
        addNewRegionCmd(1.0f);
    }
    setTooltip("Create a new area region.");
    
    //Delete region button.
    ImGui::SameLine();
    if(regionSelection.getCount() > 0) {
        if(
            processGuiNavWidgetDel(
                &curRegionIdx, game.curArea->regions.size()
            )
        ) {
            deleteRegionCmd(1.0f);
        }
        setTooltip("Delete the selected area region.", "Delete");
    } else {
        processGuiNavBoxPlaceholder();
    }
    
    //End the nav box.
    processGuiNavBoxEnd();
    
    if(regionSelection.hasOne()) {
    
        AreaRegion* curRegion =
            game.curArea->regions[
                regionSelection.getSingleItemIdx()
            ];
            
        //Region type combobox.
        int typeInt = curRegion->type;
        if(
            ImGui::Combo(
                "Type", &typeInt, enumGetNames(areaRegionTypeNames), 15
            )
        ) {
            registerChange("region type change");
            curRegion->type = (AREA_REGION_TYPE) typeInt;
        }
        setTooltip("The type and purpose of the region.");
        
        //Region center value.
        Point regionCenter = curRegion->pose.pos;
        if(
            ImGui::DragFloat2("Center", (float*) &regionCenter)
        ) {
            registerChange("region center change");
            curRegion->pose.pos = regionCenter;
        };
        setTooltip(
            "Center coordinates of the region.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Region size value.
        Point regionSize = curRegion->pose.size;
        if(
            ImGui::DragFloat2(
                "Size", (float*) &regionSize, 1.0f, 1.0f
            )
        ) {
            registerChange("region size change");
            curRegion->pose.size = regionSize;
        };
        setTooltip(
            "Width and height of the region.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Region angle value.
        Angle regionAngle = curRegion->pose.angle;
        if(
            ImGui::SliderAngleWithContext(
                "Angle", &regionAngle, 0, 360, "%.2f"
            )
        ) {
            registerChange("region angle change");
            curRegion->pose.angle = regionAngle;
        };
        setTooltip(
            "Angle of the region.",
            "", WIDGET_EXPLANATION_SLIDER
        );
        
    }
}


/**
 * @brief Processes the Dear ImGui game rules widgets in the
 * area gameplay settings control panel for this frame.
 */
void AreaEditor::processGuiPanelGameplayRules() {
    //Max Pikmin in field override checkbox.
    bool overrideMaxPik = game.curArea->maxPikminInField != INVALID;
    if(
        ImGui::Checkbox(
            "Override max Pikmin in field", &overrideMaxPik
        )
    ) {
        registerChange("Pikmin maximum override");
        if(overrideMaxPik) {
            game.curArea->maxPikminInField =
                game.config.rules.maxPikminInField;
        } else {
            game.curArea->maxPikminInField = INVALID;
        }
    }
    setTooltip(
        "Whether to use a custom maximum of Pikmin on the field,\n"
        "or to use the game configuration default."
    );
    
    if(overrideMaxPik) {
    
        //Max Pikmin in field override value.
        int maxPik = (int) game.curArea->maxPikminInField;
        ImGui::Indent();
        ImGui::SetNextItemWidth(50);
        if(
            ImGui::DragInt(
                "Maximum", &maxPik,
                0.1, 0, INT_MAX
            )
        ) {
            registerChange("Pikmin maximum override");
            game.curArea->maxPikminInField = maxPik;
        }
        ImGui::Unindent();
        setTooltip(
            "Maximum amount of Pikmin that can be out on the field.", "",
            WIDGET_EXPLANATION_DRAG
        );
        
    }
    
    //Onions auto eject override checkbox.
    bool onionsAutoEject = game.curArea->onionsAutoEject;
    if(ImGui::Checkbox("Onions auto-eject", &onionsAutoEject)) {
        registerChange("Onion auto-eject override");
        game.curArea->onionsAutoEject = onionsAutoEject;
    }
    setTooltip(
        "If checked, all Onions will automatically eject Pikmin\n"
        "whenever there is enough free space in the field."
    );
    
    //Onions eject grown Pikmin override checkbox.
    bool onionsEjectGrown = game.curArea->onionsEjectGrownPikmin;
    if(ImGui::Checkbox("Onions eject grown Pikmin", &onionsEjectGrown)) {
        registerChange("Onion eject grown Pikmin override");
        game.curArea->onionsEjectGrownPikmin = onionsEjectGrown;
    }
    setTooltip(
        "If checked, all Onions will eject fully-grown Pikmin\n"
        "instead of seeds."
    );
}


/**
 * @brief Processes the Dear ImGui area info control panel for this frame.
 */
void AreaEditor::processGuiPanelInfo() {
    ImGui::BeginChild("info");
    
    //Back button.
    if(ImGui::Button("Back")) {
        changeState(EDITOR_STATE_MAIN);
    }
    
    //Panel title text.
    panelTitle("INFO");
    
    //General node.
    if(saveableTreeNode("info", "General")) {
    
        //Area name input.
        string name = game.curArea->name;
        if(ImGui::InputText("Name", &name)) {
            registerChange("area name change");
            game.curArea->name = name;
        }
        setTooltip(
            "Name of the area."
        );
        
        //Area subtitle input.
        string subtitle = game.curArea->subtitle;
        if(ImGui::InputText("Subtitle", &subtitle)) {
            registerChange("area subtitle change");
            game.curArea->subtitle = subtitle;
        }
        setTooltip(
            "Subtitle, if any. Appears on the loading screen."
        );
        
        //Area description input.
        string description = game.curArea->description;
        if(ImGui::InputText("Description", &description)) {
            registerChange("area description change");
            game.curArea->description = description;
        }
        setTooltip(
            "A general description about the area, like what the player "
            "does here."
        );
        
        //Add area tags button.
        if(
            ImGui::Button(
                "+",
                ImVec2(ImGui::GetFrameHeight(), ImGui::GetFrameHeight())
            )
        ) {
            ImGui::OpenPopup("addTags");
        }
        setTooltip(
            "Add tags from a list of recommended tags.\n"
            "You can still add your own, of course."
        );
        
        //Add area tags popup.
        if(popup("addTags")) {
        
            string newTag;
            
            //Gameplay tags combo.
            vector<string> gameplayTags = {
                "Standard",
                "Puzzle",
                "Short and sweet",
                "Exploration",
                "Battle",
                "Challenge",
                "Gimmick",
                "Role-playing",
                "Custom game mode",
            };
            int gameplayTagIdx = -1;
            if(ImGui::Combo("Gameplay", &gameplayTagIdx, gameplayTags, 15)) {
                newTag = gameplayTags[gameplayTagIdx];
            }
            
            //Theme tags combo.
            vector<string> themeTags = {
                "Autumn",
                "Beach",
                "Cave",
                "Concrete",
                "Desert",
                "Forest",
                "Garden",
                "House",
                "Lakeside",
                "Man-made",
                "Metal",
                "Snow",
                "Swamp",
                "Tiles",
                "Toys",
            };
            int themeTagIdx = -1;
            if(ImGui::Combo("Theme", &themeTagIdx, themeTags, 15)) {
                newTag = themeTags[themeTagIdx];
            }
            
            //Misc. tags combo.
            vector<string> miscTags = {
                "Art",
                "Technical",
                "Troll",
                "Tutorial",
            };
            int miscTagIdx = -1;
            if(ImGui::Combo("Misc.", &miscTagIdx, miscTags, 15)) {
                newTag = miscTags[miscTagIdx];
            }
            
            if(!newTag.empty()) {
                registerChange("area tags change");
                if(!game.curArea->tags.empty()) {
                    game.curArea->tags += "; ";
                }
                game.curArea->tags += newTag;
                ImGui::CloseCurrentPopup();
            }
            
            ImGui::EndPopup();
        }
        
        //Area tags input.
        ImGui::SameLine();
        string tags = game.curArea->tags;
        if(ImGui::InputText("Tags", &tags)) {
            registerChange("area tags change");
            game.curArea->tags = tags;
        }
        setTooltip(
            "Short keywords that describe the area, separated by semicolon.\n"
            "Example: \"Beach; Gimmick; Short and sweet\""
        );
        
        //Difficulty combobox.
        int difficulty = game.curArea->difficulty;
        vector<string> difficultyOptions = {
            "Not specified", "1", "2", "3", "4", "5"
        };
        if(ImGui::Combo("Difficulty", &difficulty, difficultyOptions, 15)) {
            registerChange("difficulty change");
            game.curArea->difficulty = difficulty;
        }
        setTooltip(
            "How hard this area is. This is very subjective, and only\n"
            "serves as a way to tell players if this area is something\n"
            "relaxed and easy (1), or if it's something that only the\n"
            "most experienced Pikmin veterans can handle (5).\n"
            "Or anything in between.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        ImGui::TreePop();
    }
    
    //Thumbnail node.
    ImGui::Spacer();
    if(saveableTreeNode("info", "Thumbnail")) {
    
        //Remove thumbnail button.
        float remThumbAlpha = !game.curArea->thumbnail ? 0.20f : 1.0f;
        if(
            ImGui::ImageButton(
                "remThumbButton", editorIcons[EDITOR_ICON_REMOVE],
                Point(ImGui::GetTextLineHeight()), Point(), Point(1.0f),
                COLOR_EMPTY, mapAlpha(remThumbAlpha * 255)
            ) &&
            game.curArea->thumbnail
        ) {
            registerChange("area thumbnail removal");
            removeThumbnail();
            thumbnailNeedsSaving = true;
            thumbnailBackupNeedsSaving = true;
        }
        setTooltip(
            "Remove the current thumbnail, if any."
        );
        
        //Thumbnail browse button.
        ImGui::SameLine();
        if(ImGui::Button("Browse...")) {
            vector<string> f =
                promptFileDialog(
                    "",
                    "Please choose an image to copy over and "
                    "use as the thumbnail.",
                    "*.jpg;*.png",
                    ALLEGRO_FILECHOOSER_FILE_MUST_EXIST |
                    ALLEGRO_FILECHOOSER_PICTURES,
                    game.display
                );
                
            if(!f.empty() && !f[0].empty()) {
                registerChange("area thumbnail change");
                removeThumbnail();
                game.curArea->loadThumbnail(f[0]);
                thumbnailNeedsSaving = true;
                thumbnailBackupNeedsSaving = true;
            }
            
        }
        setTooltip(
            "Press the Browse... button to set the area's thumbnail from\n"
            "a file in your disk. When you save the area, the thumbnail\n"
            "gets saved into \"thumbnail.png\" in the area's folder, \n"
            "but the original file you selected with the\n"
            "'Browse...' button will be left untouched."
        );
        
        //Current thumbnail text.
        //This needs to come after everything else, because the previous buttons
        //could delete the bitmap after we already told Dear ImGui that it
        //would be drawing it.
        ImGui::Text("Current thumbnail:");
        
        if(!game.curArea->thumbnail) {
            //No thumbnail text.
            ImGui::Text("None");
        } else {
            //Thumbnail image.
            Point size =
                resizeToBoxKeepingAspectRatio(
                    getBitmapDimensions(game.curArea->thumbnail.get()),
                    Point(200.0f)
                );
            ImGui::Image(game.curArea->thumbnail.get(), size);
        }
        
        ImGui::TreePop();
    }
    
    //Metadata node.
    ImGui::Spacer();
    if(saveableTreeNode("info", "Metadata")) {
    
        //Maker input.
        string maker = game.curArea->maker;
        if(ImGui::InputText("Maker", &maker)) {
            registerChange("area maker change");
            game.curArea->maker = maker;
        }
        setTooltip(
            "Name (or nickname) of who made this area. "
            "Optional."
        );
        
        //Version input.
        string version = game.curArea->version;
        if(monoInputText("Version", &version)) {
            registerChange("area version change");
            game.curArea->version = version;
        }
        setTooltip(
            "Version of the area, optional.\n"
            "Preferably, use a \"X.Y.Z\" format, since the engine will\n"
            "use that to support old version mission records.\n"
            "For instance, a player gets a mission record on the area with\n"
            "version \"1.2.3\". When you update the area, if you change\n"
            "the version to \"1.2.4\" it will signal that only tiny changes\n"
            "have been made, and the player's record will still be considered\n"
            "valid. But change it to \"1.3.0\" or \"2.0.0\", and that will\n"
            "signal that the area suffered too many changes and\n"
            "the player's record will no longer be valid; they'll have to\n"
            "play the mission again."
        );
        
        //License input.
        string license = game.curArea->license;
        if(ImGui::InputText("License", &game.curArea->license)) {
            registerChange("area license change");
            game.curArea->license = license;
        }
        setTooltip(
            "Software license. Optional.\n"
            "If not specified, it uses the license of the pack it is in.\n"
            "\"MIT\" is recommended, since it allows others to\n"
            "use and change the content at will, while still\n"
            "keeping credit, and is what Pikifen as a whole uses.\n"
            "If this content and its pack do not have a license,\n"
            "the content will be assumed to have all\n"
            "rights reserved by the maker, which makes it harder\n"
            "for others to use their content!"
        );
        
        //Maker notes input.
        string makerNotes = game.curArea->makerNotes;
        if(ImGui::InputText("Maker notes", &makerNotes)) {
            registerChange("area maker notes change");
            game.curArea->makerNotes = makerNotes;
        }
        setTooltip(
            "Extra notes or comments about the area for other makers to see. "
            "Optional."
        );
        
        //Notes input.
        string notes = game.curArea->notes;
        if(ImGui::InputText("Notes", &notes)) {
            registerChange("area notes change");
            game.curArea->notes = notes;
        }
        setTooltip(
            "Extra notes or comments of any kind. "
            "Optional."
        );
        
        ImGui::TreePop();
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui layout control panel for this frame.
 */
void AreaEditor::processGuiPanelLayout() {
    ImGui::BeginChild("main");
    
    if(subState == EDITOR_SUB_STATE_DRAWING) {
        //Drawing explanation text.
        ImGui::TextWrapped(
            "Use the canvas to draw your layout. Each click places a vertex. "
            "You either draw edges from one edge/vertex to another "
            "edge/vertex, or draw a sector's shape and finish on the "
            "starting vertex."
        );
        
        //Drawing cancel button.
        if(ImGui::Button("Cancel", ImVec2(-1.0f, 32.0f))) {
            clearLayoutDrawing();
            cancelLayoutDrawing();
        }
        setTooltip(
            "Cancel the drawing.",
            "Escape"
        );
        
    } else if(subState == EDITOR_SUB_STATE_CIRCLE_SECTOR) {
        //Drawing explanation text.
        ImGui::TextWrapped(
            "Use the canvas to draw a circle sector. First, click to choose "
            "the sector's center. Then, choose how large the circle is. "
            "Finally, choose how many edges it'll have."
        );
        
        //Drawing cancel button.
        if(ImGui::Button("Cancel", ImVec2(-1.0f, 32.0f))) {
            clearCircleSector();
            cancelCircleSector();
        }
        setTooltip(
            "Cancel the drawing.",
            "Escape"
        );
        
    } else if(subState == EDITOR_SUB_STATE_QUICK_HEIGHT_SET) {
        //Explanation text.
        ImGui::TextWrapped(
            "Move the cursor up or down to change the sector's height. "
            "Release the key to return to normal."
        );
        
    } else {
    
        //Back button.
        if(ImGui::Button("Back")) {
            changeState(EDITOR_STATE_MAIN);
        }
        
        //Panel title text.
        panelTitle("LAYOUT");
        
        //New sector button.
        if(
            ImGui::ImageButton(
                "newSectorButton", editorIcons[EDITOR_ICON_ADD],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            layoutDrawingCmd(1.0f);
        }
        setTooltip(
            "Start drawing a new sector.\n"
            "Click on the canvas to draw the lines that make up the sector.",
            "N"
        );
        
        //New circle sector button.
        ImGui::SameLine();
        if(
            ImGui::ImageButton(
                "newCircleButton", editorIcons[EDITOR_ICON_NEW_CIRCLE_SECTOR],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            circleSectorCmd(1.0f);
        }
        setTooltip(
            "Start creating a new circular sector.\n"
            "Click on the canvas to set the center, then radius, then the "
            "number of edges.",
            "C"
        );
        
        //Delete edges button.
        if(edgeSelection.hasAny()) {
            ImGui::SameLine();
            if(
                ImGui::ImageButton(
                    "delEdgesButton", editorIcons[EDITOR_ICON_REMOVE],
                    Point(EDITOR::ICON_BMP_SIZE)
                )
            ) {
                deleteEdgeCmd(1.0f);
            }
            setTooltip(
                "Delete the selected edges.\n"
                "Sectors without any edges left get deleted too.\n"
                "Sectors that would end up with edge gaps also get deleted.\n"
                "If you delete an edge between two sectors,\n"
                "the smallest will merge into the largest.",
                "Delete"
            );
        }
        
        //Selection filter button.
        ALLEGRO_BITMAP* selFilterBmp = nullptr;
        string selFilterDescription;
        switch(selectionFilter) {
        case SELECTION_FILTER_VERTEXES: {
            selFilterBmp = editorIcons[EDITOR_ICON_VERTEXES];
            selFilterDescription = "vertexes only";
            break;
        } case SELECTION_FILTER_EDGES: {
            selFilterBmp = editorIcons[EDITOR_ICON_EDGES];
            selFilterDescription = "edges + vertexes";
            break;
        } case SELECTION_FILTER_SECTORS: {
            selFilterBmp = editorIcons[EDITOR_ICON_SECTORS];
            selFilterDescription = "sectors + edges + vertexes";
            break;
        } case N_SELECTION_FILTERS: {
            break;
        }
        }
        
        ImGui::SameLine();
        if(
            ImGui::ImageButton(
                "selFilterButton", selFilterBmp,
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            selectionFilterCmd(1.0f);
        }
        setTooltip(
            "Current selection filter: " + selFilterDescription + ".\n"
            "When selecting things in the canvas, only these will "
            "become selected.",
            "F or Shift + F"
        );
        
        //Clear selection button.
        if(
            sectorSelection.hasAny() ||
            edgeSelection.hasAny() ||
            vertexSelection.hasAny()
        ) {
            ImGui::SameLine();
            if(
                ImGui::ImageButton(
                    "clearSelButton", editorIcons[EDITOR_ICON_SELECT_NONE],
                    Point(EDITOR::ICON_BMP_SIZE)
                )
            ) {
                clearSelections();
            }
            setTooltip(
                "Clear the selection.",
                "Escape"
            );
        }
        
        //Sectors/edges tabs.
        ImGui::Spacer();
        if(ImGui::BeginTabBar("tabTabs")) {
        
            //Sectors tab.
            if(ImGui::BeginTabItem("Sectors")) {
            
                if(layoutMode == LAYOUT_MODE_EDGES) {
                    //If the user homogenized the edges, then
                    //the homogenization state is true. But the sectors aren't
                    //homogenized, so reset the state back to false.
                    sectorSelection.setHomogenized(false);
                }
                
                layoutMode = LAYOUT_MODE_SECTORS;
                
                if(
                    sectorSelection.hasOne() || sectorSelection.isHomogenized()
                ) {
                    processGuiPanelSector();
                    
                } else if(!sectorSelection.hasAny()) {
                
                    //"No sector selected" text.
                    ImGui::TextDisabled("(No sector selected)");
                    
                } else {
                
                    //Non-homogenized sectors warning.
                    ImGui::TextWrapped(
                        "Multiple different sectors selected. "
                        "To make all their properties the same "
                        "and edit them all together, press here:"
                    );
                    
                    //Homogenize sectors button.
                    if(ImGui::Button("Edit all together")) {
                        registerChange("sector combining");
                        sectorSelection.setHomogenized(true);
                        homogenizeSelectedSectors();
                    }
                }
                
                ImGui::EndTabItem();
            }
            
            //Edges tab.
            if(ImGui::BeginTabItem("Edges", nullptr)) {
            
                layoutMode = LAYOUT_MODE_EDGES;
                
                if(edgeSelection.hasOne() || edgeSelection.isHomogenized()) {
                    processGuiPanelEdge();
                    
                } else if(!edgeSelection.hasAny()) {
                
                    //"No edge selected" text.
                    ImGui::TextDisabled("(No edge selected)");
                    
                } else {
                
                    //Non-homogenized edges warning.
                    ImGui::TextWrapped(
                        "Multiple different edges selected. "
                        "To make all their properties the same "
                        "and edit them all together, press here:"
                    );
                    
                    //Homogenize edges button.
                    if(ImGui::Button("Edit all together")) {
                        registerChange("edge combining");
                        edgeSelection.setHomogenized(true);
                        homogenizeSelectedEdges();
                    }
                }
                
                ImGui::EndTabItem();
            }
            
            ImGui::EndTabBar();
        }
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui main control panel for this frame.
 */
void AreaEditor::processGuiPanelMain() {
    if(manifest.internalName.empty() || !game.curArea) return;
    
    ImGui::BeginChild("main");
    
    //Current folder header text.
    ImGui::Text("Folder: ");
    
    //Current folder text.
    ImGui::SameLine();
    monoText("%s", manifest.internalName.c_str());
    string folderTooltip =
        getFolderTooltip(manifest.path, game.curArea->userDataPath) +
        "\n\n"
        "Folder state: ";
    if(!changesMgr.existsOnDisk()) {
        folderTooltip += "Doesn't exist in your disk yet!";
    } else if(changesMgr.hasUnsavedChanges()) {
        folderTooltip += "You have unsaved changes.";
    } else {
        folderTooltip += "Everything ok.";
    }
    setTooltip(folderTooltip);
    
    //Layout button.
    ImGui::Spacer();
    if(
        ImGui::ImageButtonAndText(
            "layoutButton", editorIcons[EDITOR_ICON_SECTORS],
            Point(EDITOR::ICON_BMP_SIZE),
            24.0f, "Layout"
        )
    ) {
        changeState(EDITOR_STATE_LAYOUT);
    }
    setTooltip(
        "Draw sectors (polygons) to create the area's layout."
    );
    
    //Objects button.
    if(
        ImGui::ImageButtonAndText(
            "mobsButton", editorIcons[EDITOR_ICON_MOBS],
            Point(EDITOR::ICON_BMP_SIZE),
            24.0f, "Objects"
        )
    ) {
        changeState(EDITOR_STATE_MOBS);
    }
    setTooltip(
        "Change object settings and placements."
    );
    
    //Paths button.
    if(
        ImGui::ImageButtonAndText(
            "pathsButton", editorIcons[EDITOR_ICON_PATHS],
            Point(EDITOR::ICON_BMP_SIZE),
            24.0f, "Paths"
        )
    ) {
        changeState(EDITOR_STATE_PATHS);
    }
    setTooltip(
        "Draw movement paths by plotting down the stops and their links."
    );
    
    //Details button.
    ImGui::Spacer();
    if(
        ImGui::ImageButtonAndText(
            "detailsButton", editorIcons[EDITOR_ICON_DETAILS],
            Point(EDITOR::ICON_BMP_SIZE),
            12.0f, "Details"
        )
    ) {
        changeState(EDITOR_STATE_DETAILS);
    }
    setTooltip(
        "Edit miscellaneous details to make the area really shine!"
    );
    
    //Info button.
    if(
        ImGui::ImageButtonAndText(
            "infoButton", editorIcons[EDITOR_ICON_INFO],
            Point(EDITOR::ICON_BMP_SIZE),
            12.0f, "Info"
        )
    ) {
        changeState(EDITOR_STATE_INFO);
    }
    setTooltip(
        "Set the area's name and other basic information here."
    );
    
    //Gameplay settings button.
    if(
        ImGui::ImageButtonAndText(
            "gameplayButton", editorIcons[EDITOR_ICON_GAMEPLAY],
            Point(EDITOR::ICON_BMP_SIZE),
            12.0f, "Gameplay settings"
        )
    ) {
        changeState(EDITOR_STATE_GAMEPLAY);
    }
    setTooltip(
        "Specify how the player's gameplay experience in this area will be."
    );
    
    //Mission settings button.
    if(game.curArea->type == AREA_TYPE_MISSION) {
        if(
            ImGui::ImageButtonAndText(
                "missionButton", editorIcons[EDITOR_ICON_MISSION],
                Point(EDITOR::ICON_BMP_SIZE),
                12.0f, "Mission settings"
            )
        ) {
            changeState(EDITOR_STATE_MISSION);
        }
        setTooltip(
            "Control the way the mission works."
        );
    }
    
    //Review button.
    ImGui::Spacer();
    if(
        ImGui::ImageButtonAndText(
            "reviewButton", editorIcons[EDITOR_ICON_REVIEW],
            Point(EDITOR::ICON_BMP_SIZE),
            8.0f, "Review"
        )
    ) {
        changeState(EDITOR_STATE_REVIEW);
    }
    setTooltip(
        "Use this to make sure everything is okay with the area."
    );
    
    //Tools button.
    if(
        ImGui::ImageButtonAndText(
            "toolsButton", editorIcons[EDITOR_ICON_TOOLS],
            Point(EDITOR::ICON_BMP_SIZE),
            8.0f, "Tools"
        )
    ) {
        changeState(EDITOR_STATE_TOOLS);
    }
    setTooltip(
        "Special tools to help you make the area."
    );
    
    ImGui::Spacer();
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui mission control panel for this frame.
 */
void AreaEditor::processGuiPanelMission() {
    ImGui::BeginChild("mission");
    
    //Back button.
    if(ImGui::Button("Back")) {
        changeState(EDITOR_STATE_MAIN);
    }
    
    //Panel title text.
    panelTitle("MISSION");
    
    processGuiPanelMissionEssentials();
    
    ImGui::Spacer();
    
    processGuiPanelMissionMedalAward();
    
    if(game.curArea->mission.preset == MISSION_PRESET_CUSTOM) {
        processGuiPanelMissionEndCond();
        processGuiPanelMissionMobGroups();
        processGuiPanelMissionScoreCriteria();
        processGuiPanelMissionHudItems();
        processGuiPanelMissionBriefing();
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui briefing part of the
 * mission control panel for this frame.
 */
void AreaEditor::processGuiPanelMissionBriefing() {
    //Mission briefing node.
    if(saveableTreeNode("mission", "Briefing")) {
    
        //Objective input.
        string objective = game.curArea->mission.briefingObjective;
        if(ImGui::InputText("Objective", &objective)) {
            registerChange("mission briefing objective change");
            game.curArea->mission.briefingObjective = objective;
        }
        setTooltip(
            "Briefing to present to the player regarding the mission's\n"
            "objective. Use this to tell the player what their ultimate\n"
            "goal in this mission is, as well as how to score even the\n"
            "most basic medal."
        );
        
        ImGui::Spacer();
        
        //Note setup.
        static size_t curNoteIdx = 0;
        processGuiNavSetup(
            &curNoteIdx, game.curArea->mission.briefingNotes.size(), false
        );
        
        //Nav box start.
        processGuiNavBoxStart(
            "note", "Note", "", &curNoteIdx,
        [this] () { return game.curArea->mission.briefingNotes.size(); },
        [this] () { return 1; }
        );
        
        //Previous note button.
        processGuiNavBoxPrev();
        
        //Current note text.
        processGuiNavBoxCur();
        
        //Next note button.
        processGuiNavBoxNext();
        
        //Nav box second line setup.
        processGuiNavBoxSecondLine(2);
        
        //Add note button.
        if(
            processGuiNavWidgetNew(
                &curNoteIdx, game.curArea->mission.briefingNotes.size()
            )
        ) {
            registerChange("mission briefing note creation");
            insertInVector(game.curArea->mission.briefingNotes, curNoteIdx);
            setStatus(
                "Created mission briefing note #" + i2s(curNoteIdx + 1) + "."
            );
        };
        setTooltip("Add a new mission briefing note.");
        
        //Delete note button.
        size_t prevCurNoteIdx = curNoteIdx;
        ImGui::SameLine();
        if(!game.curArea->mission.briefingNotes.empty()) {
            if(
                processGuiNavWidgetDel(
                    &curNoteIdx, game.curArea->mission.briefingNotes.size()
                )
            ) {
                registerChange("mission briefing note deletion");
                eraseInVector(
                    game.curArea->mission.briefingNotes, prevCurNoteIdx
                );
                setStatus(
                    "Deleted mission briefing note #" +
                    i2s(prevCurNoteIdx + 1) + "."
                );
            }
            setTooltip("Delete the current mission briefing note.");
        } else {
            processGuiNavBoxPlaceholder();
        }
        
        //End the nav box.
        processGuiNavBoxEnd();
        
        if(!game.curArea->mission.briefingNotes.empty()) {
        
            //Note input.
            string note = game.curArea->mission.briefingNotes[curNoteIdx];
            if(ImGui::InputText("Note", &note)) {
                registerChange("mission briefing note change");
                game.curArea->mission.briefingNotes[curNoteIdx] = note;
            }
            setTooltip(
                "A briefing note to present to the player regarding the\n"
                "mission rules' finer details. Use this to tell the player\n"
                "what can make them fail the mission, how the score is\n"
                "calculated in general, what happens if they end from\n"
                "the pause menu, and so on. The mission's time limit\n"
                "is added here automatically. Don't use semicolons (;)\n"
                "as that affects how each note is saved in the area's\n"
                "data file."
            );
            
        }
        
        ImGui::TreePop();
        
    }
    
    ImGui::Spacer();
}


/**
 * @brief Processes the Dear ImGui end condition part of the
 * mission control panel for this frame.
 */
void AreaEditor::processGuiPanelMissionEndCond() {
    //Mission end condition node.
    if(saveableTreeNode("mission", "End conditions")) {
    
        static size_t curCondIdx = 0;
        
        //Setup.
        processGuiNavSetup(
            &curCondIdx, game.curArea->mission.endConds.size(), false
        );
        
        //Nav box start.
        processGuiNavBoxStart(
            "condition", "Condition", "", &curCondIdx,
        [this] () { return game.curArea->mission.endConds.size(); },
        [this] () { return 1; }
        );
        
        //Previous condition button.
        processGuiNavBoxPrev();
        
        //Current condition text.
        processGuiNavBoxCur();
        
        //Next condition button.
        processGuiNavBoxNext();
        
        //Nav box second line setup.
        processGuiNavBoxSecondLine(4);
        
        //Add condition button.
        if(
            processGuiNavWidgetNew(
                &curCondIdx, game.curArea->mission.endConds.size()
            )
        ) {
            registerChange("mission end condition creation");
            insertInVector(game.curArea->mission.endConds, curCondIdx);
            setStatus(
                "Created mission end condition #" + i2s(curCondIdx + 1) + "."
            );
        };
        setTooltip("Add a new mission end condition.");
        
        //Delete end condition button.
        size_t prevCurCondIdx = curCondIdx;
        ImGui::SameLine();
        if(!game.curArea->mission.endConds.empty()) {
            if(
                processGuiNavWidgetDel(
                    &curCondIdx, game.curArea->mission.endConds.size()
                )
            ) {
                registerChange("mission end condition deletion");
                eraseInVector(
                    game.curArea->mission.endConds, prevCurCondIdx
                );
                setStatus(
                    "Deleted mission end condition #" +
                    i2s(prevCurCondIdx + 1) + "."
                );
            };
            setTooltip("Delete the current end condition.");
        } else {
            processGuiNavBoxPlaceholder();
        }
        
        //Trigger end condition earlier button.
        ImGui::SameLine();
        if(!game.curArea->mission.endConds.empty()) {
            if(
                processGuiNavWidgetMoveLeft(
                    &curCondIdx, game.curArea->mission.endConds.size()
                )
            ) {
                registerChange("mission end condition reorder");
                std::swap(
                    game.curArea->mission.endConds[curCondIdx],
                    game.curArea->mission.endConds[curCondIdx - 1]
                );
                curCondIdx--;
                setStatus("Made the end condition trigger earlier.");
            }
            setTooltip(
                "Make this end condition trigger earlier.\n"
                "End conditions are triggered in the order\n"
                "they're displayed here."
            );
        } else {
            processGuiNavBoxPlaceholder();
        }
        
        //Trigger end condition later button.
        ImGui::SameLine();
        if(!game.curArea->mission.endConds.empty()) {
            if(
                processGuiNavWidgetMoveRight(
                    &curCondIdx, game.curArea->mission.endConds.size()
                )
            ) {
                registerChange("mission end condition reorder");
                std::swap(
                    game.curArea->mission.endConds[curCondIdx],
                    game.curArea->mission.endConds[curCondIdx + 1]
                );
                curCondIdx++;
                setStatus("Made the end condition trigger later.");
            }
            setTooltip(
                "Make this end condition trigger later.\n"
                "End conditions are triggered in the order\n"
                "they're displayed here."
            );
        } else {
            processGuiNavBoxPlaceholder();
        }
        
        //End the nav box.
        processGuiNavBoxEnd();
        
        if(!game.curArea->mission.endConds.empty()) {
        
            MissionEndCond* condPtr =
                &game.curArea->mission.endConds[curCondIdx];
            MissionEndCondType::Info condInfo =
                game.missionEndCondTypes[condPtr->type]->getInfo();
                
            //End condition type combobox.
            vector<string> condTypeNames;
            forIdx(e, game.missionEndCondTypes) {
                condTypeNames.push_back(
                    game.missionEndCondTypes[e]->getInfo().name
                );
            }
            int missionCondType = condPtr->type;
            if(ImGui::Combo("Type", &missionCondType, condTypeNames, 15)) {
                registerChange("mission end condition type change");
                condPtr->type = (MISSION_END_COND) missionCondType;
                condInfo =
                    game.missionEndCondTypes[condPtr->type]->getInfo();
                condPtr->idxParam = 0;
                condPtr->matchAmount = 1;
            }
            setTooltip(
                "What thing needs to happen for the end condition to trigger."
            );
            
            if(!condInfo.description.empty()) {
            
                //End condition description text.
                ImGui::TextDisabled("(%s info)", condInfo.name.c_str());
                setTooltip(wordWrap(condInfo.description, 50));
                
            }
            
            if(condPtr->usesMetric()) {
            
                ImGui::Spacer();
                
                //Metric widgets.
                processGuiWidgetsMetric(
                    &condPtr->metricType, &condPtr->idxParam,
                    &condPtr->matchAmount,
                    "mission end condition", true
                );
                
            }
            
            //Clear checkbox.
            bool condClear = condPtr->clear;
            ImGui::Spacer();
            if(
                ImGui::Checkbox("Mission clear", &condClear)
            ) {
                registerChange("mission end condition change");
                condPtr->clear = condClear;
            }
            setTooltip(
                "When this condition is met and the mission ends,\n"
                "is it a clear (player can receive a medal),\n"
                "or is it a fail (player can't receive a medal)?"
            );
            
            //Zero time for scoring checkbox.
            bool zeroTime = condPtr->zeroTimeForScore;
            if(
                ImGui::Checkbox(
                    "Zero time for score", &zeroTime
                )
            ) {
                registerChange("mission end condition time rule change");
                condPtr->zeroTimeForScore = zeroTime;
            }
            setTooltip(
                "When this condition is met and the mission ends,\n"
                "should the scoring system consider the time remaining was 0?"
            );
            
            //Neutral mood checkbox.
            bool neutralMood = condPtr->neutralMood;
            if(
                ImGui::Checkbox(
                    "Neutral mood", &neutralMood
                )
            ) {
                registerChange("mission end condition mood change");
                condPtr->neutralMood = neutralMood;
            }
            setTooltip(
                "When this condition is met and the mission ends,\n"
                "should the big message and jingle use a  neutral mood?\n"
                "This is useful for situations that are neither good nor bad,\n"
                "it's simply something that ends the mission sooner, and then\n"
                "the player is going to find out if they got a medal or not.\n"
                "If unchecked, the big message and jingle will depend on\n"
                "whether the mission was cleared."
            );
            
            //Reason input.
            string reason = condPtr->reason;
            if(
                ImGui::InputText(
                    "Reason", &reason
                )
            ) {
                registerChange("mission end condition reason change");
                condPtr->reason = reason;
            }
            setTooltip(
                "When this condition is met and the mission ends,\n"
                "what should the results menu show as the reason for\n"
                "the mission being over?"
            );
            
        }
        
        ImGui::TreePop();
    }
    
    ImGui::Spacer();
}


/**
 * @brief Processes the Dear ImGui essentials part of the
 * mission control panel for this frame.
 */
void AreaEditor::processGuiPanelMissionEssentials() {
    float oldTimeLimit = game.curArea->mission.timeLimit;
    bool dayDurationNeedsUpdate = false;
    
    //Mission essentials node.
    if(saveableTreeNode("mission", "Essentials")) {
    
        //Preset text.
        ImGui::Text(
            "Preset: %s",
            enumGetName(missionPresetNames, game.curArea->mission.preset)
            .c_str()
        );
        
        //Change preset button.
        ImGui::SameLine();
        if(ImGui::Button("Change...")) {
            missionPresetDialogPreset = game.curArea->mission.preset;
            openDialog(
                "Change mission preset",
                std::bind(
                    &AreaEditor::processGuiDialogMissionPreset, this
                )
            );
            dialogs.back()->customSize = Point(500, 300);
        }
        setTooltip(
            "Change the mission's preset.\n"
            "By using one of the presets you can skip most of the setup,\n"
            "whereas by picking \"custom\" you can control all the details."
        );
        
        bool useTimeLimit = game.curArea->mission.timeLimit > 0;
        if(game.curArea->mission.preset == MISSION_PRESET_CUSTOM) {
            //Time limit checkbox.
            if(ImGui::Checkbox("Time limit", &useTimeLimit)) {
                registerChange("mission time limit change");
                if(useTimeLimit) {
                    game.curArea->mission.timeLimit = MISSION::DEF_TIME_LIMIT;
                } else {
                    game.curArea->mission.timeLimit = 0;
                }
                dayDurationNeedsUpdate = true;
            }
            setTooltip("Whether to use a time limit for the mission.");
            
        } else {
            //Time limit label.
            useTimeLimit = true;
            ImGui::Text("Time limit: ");
            
        }
        
        //Time limit values.
        if(useTimeLimit) {
            int seconds = (int) game.curArea->mission.timeLimit;
            ImGui::SameLine();
            if(ImGui::DragTime2("##timeLimitValues", &seconds)) {
                registerChange("mission time limit change");
                game.curArea->mission.timeLimit = seconds;
                dayDurationNeedsUpdate = true;
            }
            setTooltip(
                "Time limit for the mission.",
                "", WIDGET_EXPLANATION_DRAG
            );
            game.curArea->mission.timeLimit =
                std::max(game.curArea->mission.timeLimit, (size_t) 1);
        }
        
        ImGui::TreePop();
    }
    
    if(dayDurationNeedsUpdate) {
        if(
            game.curArea->mission.timeLimit == 0 &&
            oldTimeLimit > 0
        ) {
            game.curArea->dayTimeSpeed = AREA::DEF_DAY_TIME_SPEED;
        } else {
            float oldDayStartMin = game.curArea->dayTimeStart;
            oldDayStartMin = wrapFloat(oldDayStartMin, 0, 60 * 24);
            float oldDaySpeed = game.curArea->dayTimeSpeed;
            float oldTimeLimitMin = oldTimeLimit / 60.0f;
            size_t newTimeLimitSec = game.curArea->mission.timeLimit;
            float oldDayEndMin = oldDayStartMin + oldTimeLimitMin * oldDaySpeed;
            oldDayEndMin = wrapFloat(oldDayEndMin, 0, 60 * 24);
            newTimeLimitSec = std::max(newTimeLimitSec, (size_t) 1);
            float newTimeLimitMin = newTimeLimitSec / 60.0f;
            game.curArea->dayTimeSpeed =
                calculateDaySpeed(
                    oldDayStartMin, oldDayEndMin, newTimeLimitMin
                );
        }
    }
}


/**
 * @brief Processes the Dear ImGui HUD items part of the
 * mission control panel for this frame.
 */
void AreaEditor::processGuiPanelMissionHudItems() {
    //Mission HUD items node.
    if(saveableTreeNode("mission", "HUD items")) {
    
        static size_t curHudItemIdx = 0;
        
        //Setup.
        processGuiNavSetup(
            &curHudItemIdx, enumGetCount(missionHudItemIdNames), false
        );
        
        //Nav box start.
        processGuiNavBoxStart(
            "item", "Item", "", &curHudItemIdx,
        [this] () { return enumGetCount(missionHudItemIdNames); },
        [this] () { return 1; }
        );
        
        //Previous item button.
        processGuiNavBoxPrev();
        
        //Current item text.
        processGuiNavBoxCur(
            enumGetName(missionHudItemIdNames, curHudItemIdx) +
            " (typically)"
        );
        
        //Next item button.
        processGuiNavBoxNext();
        
        //End the nav box.
        processGuiNavBoxEnd();
        
        MissionHudItem* itemPtr =
            &game.curArea->mission.hudItems[curHudItemIdx];
            
        //Enabled checkbox.
        bool enabled = itemPtr->enabled;
        if(
            ImGui::Checkbox("Enabled", &enabled)
        ) {
            registerChange("mission HUD item toggle");
            itemPtr->enabled = enabled;
        }
        setTooltip(
            "Whether this HUD item is enabled and visible in this mission."
        );
        
        if(itemPtr->enabled) {
        
            //Display type combobox.
            int displayType = itemPtr->displayType;
            if(
                ImGui::Combo(
                    "Display type", &displayType,
                    enumGetNames(missionHudItemDisplayTypeNames), 15
                )
            ) {
                registerChange("mission HUD item display type change");
                itemPtr->displayType = (MISSION_HUD_ITEM_DISPLAY) displayType;
            }
            setTooltip(
                "How the information will be displayed to the player."
            );
            
            if(itemPtr->usesMetric()) {
            
                //Metric widgets.
                processGuiWidgetsMetric(
                    &itemPtr->metricType, &itemPtr->idxParam,
                    itemPtr->usesTotal() ? &itemPtr->totalAmount : nullptr,
                    "mission HUD item", false
                );
                
            }
            
            if(itemPtr->usesText()) {
            
                bool isScriptVarName =
                    itemPtr->displayType == MISSION_HUD_ITEM_DISPLAY_SCRIPT_VAR;
                    
                //Text input.
                string text = itemPtr->text;
                if(
                    ImGui::InputText(
                        isScriptVarName ? "Script var name" : "Text", &text
                    )
                ) {
                    registerChange("mission HUD item text change");
                    itemPtr->text = text;
                }
                setTooltip(
                    isScriptVarName ?
                    "Name of the area script var to get the text from." :
                    "Text to show in the HUD item."
                );
                
            }
            
        }
        
        ImGui::TreePop();
    }
    
    ImGui::Spacer();
    
}


/**
 * @brief Processes the Dear ImGui mission medal award part of the
 * mission control panel for this frame.
 */
void AreaEditor::processGuiPanelMissionMedalAward() {
    //Medal award node.
    if(saveableTreeNode("mission", "Medal award")) {
    
        //Medal award mode text.
        ImGui::Text("Medal award mode:");
        
        //Medal award mode widgets.
        processGuiWidgetsMedalAwardMode(
            0, "Points",
            "The player's final medal depends on how many points they\n"
            "got in different criteria."
        );
        
        ImGui::SameLine();
        processGuiWidgetsMedalAwardMode(
            1, "Clear",
            "The player's final medal depends on whether they have\n"
            "cleared the mission (platinum) or failed (nothing)."
        );
        
        ImGui::SameLine();
        processGuiWidgetsMedalAwardMode(
            2, "Participation",
            "The player's final medal depends on whether they have played\n"
            "the mission (platinum) or not (nothing)."
        );
        
        //Medal award criterion widgets.
        if(
            game.curArea->mission.medalAwardMode ==
            MISSION_MEDAL_AWARD_MODE_POINTS
        ) {
        
            //Starting score value.
            ImGui::Spacer();
            int startingPoints = game.curArea->mission.startingPoints;
            ImGui::SetNextItemWidth(60);
            if(ImGui::DragInt("Starting points", &startingPoints, 1.0f)) {
                registerChange("mission starting points change");
                game.curArea->mission.startingPoints = startingPoints;
            }
            setTooltip(
                "Starting amount of points. It can be positive or negative.",
                "", WIDGET_EXPLANATION_DRAG
            );
            
            //Can be negative checkbox.
            bool canBeNegative = game.curArea->mission.pointsCanBeNegative;
            if(ImGui::Checkbox("Can be negative", &canBeNegative)) {
                registerChange("mission points option change");
                game.curArea->mission.pointsCanBeNegative = canBeNegative;
            }
            setTooltip(
                "Whether the amount of points can go into the negatives,\n"
                "or stay at 0. Useful if you don't want to discourage\n"
                "the player with a constantly-decreasing negative number."
            );
            
            //Medal point requirements text.
            ImGui::Spacer();
            ImGui::Text("Medal point requirements:");
            
            //Medal point requirement widgets.
            processGuiWidgetsMedalAwardMedal(
                &game.curArea->mission.bronzeReq, "Bronze",
                INT_MIN, game.curArea->mission.silverReq - 1,
                "To get a bronze medal, the player needs at least these\n"
                "many points. Fewer than this, and the player gets no medal.\n"
                "If the score depends on treasures or enemies,\n"
                "check the review panel's stats listing for hints."
            );
            
            processGuiWidgetsMedalAwardMedal(
                &game.curArea->mission.silverReq, "Silver",
                game.curArea->mission.bronzeReq + 1,
                game.curArea->mission.goldReq - 1,
                "To get a silver medal, the player needs at least these\n"
                "many points. If the score depends on treasures or enemies,\n"
                "check the review panel's stats listing for hints."
            );
            
            processGuiWidgetsMedalAwardMedal(
                &game.curArea->mission.goldReq, "Gold",
                game.curArea->mission.silverReq + 1,
                game.curArea->mission.platinumReq - 1,
                "To get a gold medal, the player needs at least these\n"
                "many points. If the score depends on treasures or enemies,\n"
                "check the review panel's stats listing for hints."
            );
            
            processGuiWidgetsMedalAwardMedal(
                &game.curArea->mission.platinumReq, "Platinum",
                game.curArea->mission.goldReq + 1, INT_MAX,
                "To get a platinum medal, the player needs at least these\n"
                "many points. If the score depends on treasures or enemies,\n"
                "check the review panel's stats listing for hints."
            );
            
            //Maker record value.
            ImGui::Spacer();
            int makerRecord = game.curArea->mission.makerRecord;
            ImGui::SetNextItemWidth(60);
            if(ImGui::DragInt("Maker's record", &makerRecord, 1.0f)) {
                registerChange("maker record change");
                game.curArea->mission.makerRecord = makerRecord;
            }
            setTooltip(
                "Specify your best score here, if you want.\n"
                "You must write a date too in that case.",
                "", WIDGET_EXPLANATION_DRAG
            );
            
            //Maker record date input.
            string makerRecordDate =
                game.curArea->mission.makerRecordDate;
            ImGui::SetNextItemWidth(120);
            if(
                monoInputText(
                    "Date (YYYY/MM/DD)", &makerRecordDate
                )
            ) {
                registerChange("maker record change");
                game.curArea->mission.makerRecordDate = makerRecordDate;
            }
            setTooltip(
                "Specify the date in which you got your best score here,\n"
                "if you want. Your record will only be saved if you\n"
                "write a date.\n"
                "The format must be YYYY/MM/DD."
            );
        }
        
        ImGui::TreePop();
        
    }
    
    ImGui::Spacer();
}


/**
 * @brief Processes the Dear ImGui mob groups part of the
 * mission control panel for this frame.
 */
void AreaEditor::processGuiPanelMissionMobGroups() {
    //Mission mob groups node.
    if(saveableTreeNode("mission", "Mob groups")) {
    
        //Setup.
        processGuiNavSetup(
            &curMobGroupIdx, game.curArea->mission.mobGroups.size(),
            false
        );
        
        //Nav box start.
        processGuiNavBoxStart(
            "group", "Group", "", &curMobGroupIdx,
        [this] () { return game.curArea->mission.mobGroups.size(); },
        [this] () { return 1; }
        );
        
        //Previous group button.
        processGuiNavBoxPrev();
        
        //Current group text.
        processGuiNavBoxCur();
        
        //Next group button.
        processGuiNavBoxNext();
        
        //Nav box second line setup.
        processGuiNavBoxSecondLine(2);
        
        //Create group button.
        size_t prevCurMobGroupIdx = curMobGroupIdx;
        if(
            processGuiNavWidgetNew(
                &curMobGroupIdx,
                game.curArea->mission.mobGroups.size()
            )
        ) {
            registerChange("mission mob group creation");
            insertInVector(game.curArea->mission.mobGroups, curMobGroupIdx);
            forIdx(e, game.curArea->mission.endConds) {
                MissionEndCond* ePtr = &game.curArea->mission.endConds[e];
                if(!ePtr->usesMetric()) continue;
                if(ePtr->metricType != MISSION_METRIC_MOB_GROUP_CLEARED_MOBS) {
                    continue;
                }
                if(ePtr->idxParam == 0) continue;
                adjustMisalignedIdx(
                    ePtr->idxParam, prevCurMobGroupIdx, true
                );
            }
            setStatus(
                "Created mission mob group #" +
                i2s(curMobGroupIdx + 1) + "."
            );
        }
        setTooltip("Add a new mission mob group.");
        
        //Delete group button.
        prevCurMobGroupIdx = curMobGroupIdx;
        ImGui::SameLine();
        if(!game.curArea->mission.mobGroups.empty()) {
            if(
                processGuiNavWidgetDel(
                    &curMobGroupIdx,
                    game.curArea->mission.mobGroups.size()
                )
            ) {
                registerChange("mission mob group deletion");
                eraseInVector(
                    game.curArea->mission.mobGroups, prevCurMobGroupIdx
                );
                forIdx(e, game.curArea->mission.endConds) {
                    MissionEndCond* ePtr = &game.curArea->mission.endConds[e];
                    if(!ePtr->usesMetric()) continue;
                    if(
                        ePtr->metricType !=
                        MISSION_METRIC_MOB_GROUP_CLEARED_MOBS
                    ) {
                        continue;
                    }
                    if(ePtr->idxParam == 0) continue;
                    adjustMisalignedIdx(
                        ePtr->idxParam, prevCurMobGroupIdx, false
                    );
                }
                setStatus(
                    "Deleted mission mob group #" +
                    i2s(prevCurMobGroupIdx + 1) + "."
                );
            }
            setTooltip("Delete the current mission mob group.");
        } else {
            processGuiNavBoxPlaceholder();
        }
        
        //End the nav box.
        processGuiNavBoxEnd();
        
        if(!game.curArea->mission.mobGroups.empty()) {
        
            MissionMobGroup* groupPtr =
                &game.curArea->mission.mobGroups[curMobGroupIdx];
                
            //Group type combobox.
            int groupType = groupPtr->type;
            if(
                ImGui::Combo(
                    "Type", &groupType,
                    enumGetNames(missionMobGroupTypeNames), 15
                )
            ) {
                registerChange("mission mob group type change");
                groupPtr->type = (MISSION_MOB_GROUP) groupType;
            }
            setTooltip(
                "The group type controls how the objects that are\n"
                "a part of it are determined."
            );
            
            if(
                groupPtr->type == MISSION_MOB_GROUP_CUSTOM ||
                groupPtr->type == MISSION_MOB_GROUP_ENEMIES ||
                groupPtr->type == MISSION_MOB_GROUP_TREASURES_ENEMIES
            ) {
            
                //Enemies need collection checkbox.
                bool enemiesNeedCollection =
                    groupPtr->enemiesNeedCollection;
                if(
                    ImGui::Checkbox(
                        "Enemies need collection", &enemiesNeedCollection
                    )
                ) {
                    registerChange("mission mob group requirement change");
                    groupPtr->enemiesNeedCollection = enemiesNeedCollection;
                }
                setTooltip(
                    "If true, enemies need to be defeated and\n"
                    "collected in order to be marked as cleared.\n"
                    "If false, they only need to be defeated."
                );
                
            }
            
            //Highlight on radar checkbox.
            bool highlightOnRadar = groupPtr->highlightOnRadar;
            if(
                ImGui::Checkbox("Highlight on radar", &highlightOnRadar)
            ) {
                registerChange("mission mob group highlight change");
                groupPtr->highlightOnRadar = highlightOnRadar;
            }
            setTooltip(
                "Whether mobs in this group should appear with a glowing\n"
                "icon on top of them on the radar."
            );
            
            if(groupPtr->type == MISSION_MOB_GROUP_CUSTOM) {
            
                //Choose mobs button.
                if(ImGui::Button("Pick objects...")) {
                    changeState(EDITOR_STATE_MOBS);
                    subState = EDITOR_SUB_STATE_MISSION_MOBS;
                }
                setTooltip(
                    "Press here to start picking which objects do and\n"
                    "do not belong to the group."
                );
                
                //Mob amount text.
                ImGui::SameLine();
                ImGui::Text(
                    "(%u chosen)", (unsigned int) groupPtr->mobIdxs.size()
                );
                
            }
            
        }
        
        ImGui::TreePop();
    }
    
    ImGui::Spacer();
}


/**
 * @brief Processes the Dear ImGui score criteria part of the
 * mission control panel for this frame.
 */
void AreaEditor::processGuiPanelMissionScoreCriteria() {
    //Mission score criteria node.
    if(saveableTreeNode("mission", "Scoring")) {
    
        //Setup.
        static size_t curCriterionIdx = 0;
        processGuiNavSetup(
            &curCriterionIdx, game.curArea->mission.scoreCriteria.size(),
            false
        );
        
        //Nav box start.
        processGuiNavBoxStart(
            "criterion", "Criterion", "Criteria", &curCriterionIdx,
        [this] () { return game.curArea->mission.scoreCriteria.size(); },
        [this] () { return 1; }
        );
        
        //Previous criterion button.
        processGuiNavBoxPrev();
        
        //Current criterion text.
        processGuiNavBoxCur();
        
        //Next criterion button.
        processGuiNavBoxNext();
        
        //Nav box second line setup.
        processGuiNavBoxSecondLine(2);
        
        //Add criterion button.
        size_t prevCurCriterionIdx = curCriterionIdx;
        if(
            processGuiNavWidgetNew(
                &curCriterionIdx,
                game.curArea->mission.scoreCriteria.size()
            )
        ) {
            registerChange("mission score criterion creation");
            insertInVector(
                game.curArea->mission.scoreCriteria, curCriterionIdx
            );
            setStatus(
                "Created mission score criterion #" +
                i2s(curCriterionIdx + 1) + "."
            );
        }
        setTooltip("Add a new mission score criterion.");
        
        //Delete criterion button.
        prevCurCriterionIdx = curCriterionIdx;
        ImGui::SameLine();
        if(!game.curArea->mission.scoreCriteria.empty()) {
            if(
                processGuiNavWidgetDel(
                    &curCriterionIdx,
                    game.curArea->mission.scoreCriteria.size()
                )
            ) {
                registerChange("mission score criterion deletion");
                eraseInVector(
                    game.curArea->mission.scoreCriteria, prevCurCriterionIdx
                );
                setStatus(
                    "Deleted mission score criterion #" +
                    i2s(prevCurCriterionIdx + 1) + "."
                );
            }
            setTooltip("Delete the current mission score criterion.");
        } else {
            processGuiNavBoxPlaceholder();
        }
        
        //End the nav box.
        processGuiNavBoxEnd();
        
        if(!game.curArea->mission.scoreCriteria.empty()) {
        
            MissionScoreCriterion* criterionPtr =
                &game.curArea->mission.scoreCriteria[curCriterionIdx];
                
            //Metric widgets.
            processGuiWidgetsMetric(
                &criterionPtr->metricType, &criterionPtr->idxParam,
                nullptr, "mission score criterion", false
            );
            
            //Point multiplier value.
            int points = criterionPtr->points;
            if(
                ImGui::DragInt(
                    "Points", &points, 0.1f, 1, INT_MAX
                )
            ) {
                registerChange("mission score criterion point change");
                criterionPtr->points = points;
            }
            setTooltip(
                "The player receives these many points per criterion item.",
                "", WIDGET_EXPLANATION_DRAG
            );
            
            //Applies to HUD checkbox.
            bool hud = criterionPtr->affectsHud;
            if(
                ImGui::Checkbox(
                    "Applies to HUD", &hud
                )
            ) {
                registerChange("mission score criterion option change");
                criterionPtr->affectsHud = hud;
            }
            setTooltip(
                "If unchecked, this criterion will only affect the score\n"
                "received at the end of the mission.\n"
                "If checked, it will also affect the score items in the HUD\n"
                "in real time.",
                "", WIDGET_EXPLANATION_DRAG
            );
            
            //Custom name input.
            string customName = criterionPtr->customName;
            if(ImGui::InputText("Custom name", &customName)) {
                registerChange("mission score criterion name change");
                criterionPtr->customName = customName;
            }
            setTooltip(
                "What name to show in the results screen.\n"
                "If empty, the metric type's name will be shown.\n"
                "This is useful for those cases where the metric type's\n"
                "name is something technical or not specific enough, and\n"
                "you want a name that better explains to the player\n"
                "what they are being scored with."
            );
        }
        
        ImGui::TreePop();
        
    }
    
    ImGui::Spacer();
}


/**
 * @brief Processes the Dear ImGui mob control panel for this frame.
 */
void AreaEditor::processGuiPanelMob() {
    MobGen* mPtr = game.curArea->mobGenerators[mobSelection.getFirstItemIdx()];
    
    //Category and type comboboxes.
    string customCatName = "";
    if(mPtr->type) customCatName = mPtr->type->customCategoryName;
    MobType* type = mPtr->type;
    
    if(processGuiWidgetsMobType(&customCatName, &type)) {
        registerChange("object type change");
        mPtr->type = type;
        lastMobCustomCatName = "";
        if(mPtr->type) {
            lastMobCustomCatName = mPtr->type->customCategoryName;
        }
        lastMobType = mPtr->type;
    }
    
    if(mPtr->type) {
        //Tips text.
        ImGui::TextDisabled("(%s info & tips)", mPtr->type->name.c_str());
        string fullStr =
            "Internal object category: " + mPtr->type->category->name + "\n" +
            wordWrap(mPtr->type->description, 50);
        if(!mPtr->type->areaEditorTips.empty()) {
            fullStr +=
                "\n\n" +
                wordWrap(mPtr->type->areaEditorTips, 50);
        }
        setTooltip(fullStr);
        
        if(mPtr->type->areaEditorRecommendLinksFrom) {
            if(mPtr->links.empty()) {
                //No outgoing links warning.
                ImGui::PushStyleColor(
                    ImGuiCol_Text, ImVec4(0.95f, 0.95f, 0.05f, 1.0f)
                );
                ImGui::Text("Warning: no links from this mob!");
                ImGui::PopStyleColor();
                setTooltip(
                    "Warning: you need to link this object to a different one\n"
                    "in order for it to work as intended!"
                );
            }
        }
        
        if(mPtr->type->areaEditorRecommendLinksTo) {
            bool hasLinksTo = false;
            forIdx(m, game.curArea->mobGenerators) {
                MobGen* otherMPtr = game.curArea->mobGenerators[m];
                forIdx(l, otherMPtr->links) {
                    if(otherMPtr->links[l] == mPtr) {
                        hasLinksTo = true;
                        break;
                    }
                }
                if(hasLinksTo) break;
            }
            if(!hasLinksTo) {
                //No incoming links warning.
                ImGui::PushStyleColor(
                    ImGuiCol_Text, ImVec4(0.95f, 0.95f, 0.05f, 1.0f)
                );
                ImGui::Text("Warning: no links to this mob!");
                ImGui::PopStyleColor();
                setTooltip(
                    "Warning: you need to link a different object to this one\n"
                    "in order for it to work as intended!"
                );
            }
        }
        
        //If the mob type exists, obviously the missing mob type problem is
        //gone, if it was active.
        if(problemType == EPT_TYPELESS_MOB) {
            clearProblems();
        }
    }
    
    //Object angle value.
    Angle mobAngle = normalizeAngle(mPtr->angle);
    ImGui::Spacer();
    if(ImGui::SliderAngleWithContext("Angle", &mobAngle, 0, 360, "%.2f")) {
        registerChange("object angle change");
        mPtr->angle = mobAngle;
    }
    setTooltip(
        "Angle that the object is facing.\n"
        "You can also press R in the canvas to "
        "make it face the cursor.",
        "", WIDGET_EXPLANATION_SLIDER
    );
    
    //Script vars node.
    ImGui::Spacer();
    if(saveableTreeNode("mobs", "Script vars")) {
    
        processGuiMobScriptVars(mPtr);
        
        ImGui::TreePop();
        
    }
    
    //Object advanced node.
    ImGui::Spacer();
    if(saveableTreeNode("mobs", "Advanced")) {
    
        if(mPtr->storedInside == INVALID) {
            //Store inside another mob button.
            if(ImGui::Button("Store inside...")) {
                subState = EDITOR_SUB_STATE_STORE_MOB_INSIDE;
            }
            setTooltip(
                "If you want to store this object inside another object,\n"
                "press here to choose which object will do the storing.\n"
                "When that object dies, this one pops out."
            );
            
        } else {
        
            //Unstore button.
            if(ImGui::Button("Unstore")) {
                registerChange("Object in object storing");
                mPtr->storedInside = INVALID;
            }
            setTooltip(
                "This object is currently stored inside another. Press here\n"
                "to unstore it and make it a regular object instead."
            );
        }
        
        //Object link amount text.
        ImGui::Spacer();
        ImGui::Text(
            "%i link%s", (int) mPtr->links.size(),
            mPtr->links.size() == 1 ? "" : "s"
        );
        
        //Object new link button.
        ImGui::SameLine();
        if(
            ImGui::ImageButton(
                "newLinkButton", editorIcons[EDITOR_ICON_ADD],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            if(subState == EDITOR_SUB_STATE_NEW_MOB_LINK) {
                subState = EDITOR_SUB_STATE_NONE;
            } else {
                subState = EDITOR_SUB_STATE_NEW_MOB_LINK;
            }
        }
        setTooltip(
            "Start creating a new object link.\n"
            "Click on the other object you want to link to.",
            "Shift+L"
        );
        
        //Object delete link button.
        if(!mPtr->links.empty()) {
            ImGui::SameLine();
            if(
                ImGui::ImageButton(
                    "delLinkButton", editorIcons[EDITOR_ICON_REMOVE],
                    Point(EDITOR::ICON_BMP_SIZE)
                )
            ) {
                if(mPtr->links.size() == 1) {
                    registerChange("object link deletion");
                    mPtr->links.erase(mPtr->links.begin());
                    mPtr->linkIdxs.erase(mPtr->linkIdxs.begin());
                    homogenizeSelectedMobs();
                } else if(subState == EDITOR_SUB_STATE_DEL_MOB_LINK) {
                    subState = EDITOR_SUB_STATE_NONE;
                } else {
                    subState = EDITOR_SUB_STATE_DEL_MOB_LINK;
                }
            }
            setTooltip(
                "Delete an object link.\n"
                "If there is only one, it gets deleted automatically.\n"
                "Otherwise, you must click on the other object whose\n"
                "link you want to delete, or click the link proper."
            );
        }
        
        ImGui::TreePop();
    }
    
    homogenizeSelectedMobs();
    
}


/**
 * @brief Processes the Dear ImGui mobs control panel for this frame.
 */
void AreaEditor::processGuiPanelMobs() {
    ImGui::BeginChild("mobs");
    
    if(subState == EDITOR_SUB_STATE_NEW_MOB) {
    
        //Creation explanation text.
        ImGui::TextWrapped(
            "Use the canvas to place an object. It'll appear where you click."
        );
        
        //Creation cancel button.
        if(ImGui::Button("Cancel", ImVec2(-1.0f, 32.0f))) {
            setStatus();
            subState = EDITOR_SUB_STATE_NONE;
        }
        setTooltip(
            "Cancel the creation.",
            "Escape"
        );
        
    } else if(subState == EDITOR_SUB_STATE_DUPLICATE_MOB) {
    
        //Duplication explanation text.
        ImGui::TextWrapped(
            "Use the canvas to place the new duplicated object(s). "
            "It/they will appear where you click."
        );
        
        //Duplication cancel button.
        if(ImGui::Button("Cancel", ImVec2(-1.0f, 32.0f))) {
            setStatus();
            subState = EDITOR_SUB_STATE_NONE;
        }
        setTooltip(
            "Cancel the duplication.",
            "Escape"
        );
        
    } else if(subState == EDITOR_SUB_STATE_STORE_MOB_INSIDE) {
    
        //Storing process explanation text.
        ImGui::TextWrapped(
            "Use the canvas to link to an object. Click on the object you "
            "want this one to be stored inside of."
        );
        
        //Storing process cancel button.
        if(ImGui::Button("Cancel", ImVec2(-1.0f, 32.0f))) {
            setStatus();
            subState = EDITOR_SUB_STATE_NONE;
        }
        setTooltip(
            "Cancel the storing process.",
            "Escape"
        );
        
    } else if(subState == EDITOR_SUB_STATE_NEW_MOB_LINK) {
    
        //Link creation explanation text.
        ImGui::TextWrapped(
            "Use the canvas to link to an object. Click on the object you "
            "want this one to link to."
        );
        
        //Link creation cancel button.
        if(ImGui::Button("Cancel", ImVec2(-1.0f, 32.0f))) {
            setStatus();
            subState = EDITOR_SUB_STATE_NONE;
        }
        setTooltip(
            "Cancel the linking.",
            "Escape"
        );
        
    } else if(subState == EDITOR_SUB_STATE_DEL_MOB_LINK) {
    
        //Link deletion explanation text.
        ImGui::TextWrapped(
            "Use the canvas to delete an object link. Click on a linked object "
            "or on its link to delete the corresponding link."
        );
        
        //Link deletion cancel button.
        if(ImGui::Button("Cancel", ImVec2(-1.0f, 32.0f))) {
            setStatus();
            subState = EDITOR_SUB_STATE_NONE;
        }
        setTooltip(
            "Cancel the link removal.",
            "Escape"
        );
        
    } else if(subState == EDITOR_SUB_STATE_MISSION_MOBS) {
    
        //Instructions text.
        ImGui::TextWrapped(
            "Click an object to mark or unmark it as part of the group. "
            "Objects flashing yellow are a part of the group. "
            "Click the finish button when you are done."
        );
        
        //Total objects chosen text.
        ImGui::Text(
            "Total objects chosen: %lu",
            game.curArea->mission.mobGroups[
                curMobGroupIdx
            ].mobIdxs.size()
        );
        
        //Finish button.
        if(ImGui::Button("Finish")) {
            changeState(EDITOR_STATE_MISSION);
        }
        setTooltip("Press here to finish.");
        
    } else {
    
        //Back button.
        if(ImGui::Button("Back")) {
            changeState(EDITOR_STATE_MAIN);
        }
        
        //Panel title text.
        panelTitle("OBJECTS");
        
        //New object button.
        if(
            ImGui::ImageButton(
                "newMobButton", editorIcons[EDITOR_ICON_ADD],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            addNewMobCmd(1.0f);
        }
        setTooltip(
            "Start creating a new object.\n"
            "Click on the canvas where you want the object to be.",
            "N"
        );
        
        if(mobSelection.hasAny()) {
        
            //Delete object button.
            ImGui::SameLine();
            if(
                ImGui::ImageButton(
                    "delMobButton", editorIcons[EDITOR_ICON_REMOVE],
                    Point(EDITOR::ICON_BMP_SIZE)
                )
            ) {
                deleteMobCmd(1.0f);
            }
            setTooltip(
                "Delete all selected objects.\n",
                "Delete"
            );
            
            //Duplicate object button.
            ImGui::SameLine();
            if(
                ImGui::ImageButton(
                    "dupMobButton", editorIcons[EDITOR_ICON_DUPLICATE],
                    Point(EDITOR::ICON_BMP_SIZE)
                )
            ) {
                duplicateMobsCmd(1.0f);
            }
            setTooltip(
                "Start duplicating the selected objects.\n"
                "Click on the canvas where you want the copied objects to be.",
                "Ctrl+D"
            );
            
        }
        
        ImGui::Spacer();
        
        if(mobSelection.hasOne() || mobSelection.isHomogenized()) {
        
            processGuiPanelMob();
            
        } else if(!mobSelection.hasAny()) {
        
            //"No object selected" text.
            ImGui::TextDisabled("(No object selected)");
            
        } else {
        
            //Non-homogenized objects warning.
            ImGui::TextWrapped(
                "Multiple different objects selected. To make all their "
                "properties the same and edit them all together, press here:"
            );
            
            //Homogenize objects button.
            if(ImGui::Button("Edit all together")) {
                registerChange("object combining");
                mobSelection.setHomogenized(true);
                homogenizeSelectedMobs();
            }
        }
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui path link control panel for this frame.
 */
void AreaEditor::processGuiPanelPathLink() {
    EditorPathLink* elPtr =
        &game.curArea->editorPathLinks[pathLinkSelection.getFirstItemIdx()];
        
    //Type combobox.
    vector<string> linkTypeNames;
    linkTypeNames.push_back("Normal");
    linkTypeNames.push_back("Ledge");
    
    int typeI = elPtr->link1->type;
    if(ImGui::Combo("Type", &typeI, linkTypeNames, 15)) {
        registerChange("path link type change");
        elPtr->link1->type = (PATH_LINK_TYPE) typeI;
    }
    setTooltip(
        "What type of link this is."
    );
    
    homogenizeSelectedPathLinks();
}


/**
 * @brief Processes the Dear ImGui paths control panel for this frame.
 */
void AreaEditor::processGuiPanelPaths() {
    ImGui::BeginChild("paths");
    
    if(subState == EDITOR_SUB_STATE_PATH_DRAWING) {
    
        processGuiPanelPathsDrawing();
        
    } else {
    
        //Back button.
        if(ImGui::Button("Back")) {
            changeState(EDITOR_STATE_MAIN);
        }
        
        //Panel title text.
        panelTitle("PATHS");
        
        //New path button.
        if(
            ImGui::ImageButton(
                "newPathButton", editorIcons[EDITOR_ICON_ADD],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            addNewPathCmd(1.0f);
        }
        setTooltip(
            "Start drawing a new path.\n"
            "Click on a path stop to start there, or click somewhere empty "
            "to start on a new stop.\n"
            "Then, click a path stop or somewhere empty to create a "
            "link there.",
            "N"
        );
        
        //Delete path button.
        if(pathStopSelection.hasAny() || pathLinkSelection.hasAny()) {
            ImGui::SameLine();
            if(
                ImGui::ImageButton(
                    "delPathButton", editorIcons[EDITOR_ICON_REMOVE],
                    Point(EDITOR::ICON_BMP_SIZE)
                )
            ) {
                deletePathCmd(1.0f);
            }
            setTooltip(
                "Delete all selected path stops and/or path links.\n",
                "Delete"
            );
        }
        
        //Stop properties node.
        ImGui::Spacer();
        if(saveableTreeNode("paths", "Stop properties")) {
        
            bool okToEdit =
                pathStopSelection.hasOne() ||
                pathStopSelection.isHomogenized();
                
            if(!pathStopSelection.hasAny()) {
            
                //"No stop selected" text.
                ImGui::TextDisabled("(No path stop selected)");
                
            } else if(okToEdit) {
            
                processGuiPanelPathStop();
                
            } else {
            
                //Non-homogenized stops warning.
                ImGui::TextWrapped(
                    "Multiple different path stops selected. "
                    "To make all their properties the same and "
                    "edit them all together, press here:"
                );
                
                //Homogenize stops button.
                if(ImGui::Button("Edit all together")) {
                    registerChange("path stop combining");
                    pathStopSelection.setHomogenized(true);
                    //Unselect path links otherwise those will be considered
                    //homogenized too.
                    pathLinkSelection.clear();
                    homogenizeSelectedPathStops();
                }
            }
            
            
            ImGui::TreePop();
            
        }
        
        //Link properties node.
        ImGui::Spacer();
        if(saveableTreeNode("paths", "Link properties")) {
        
            bool okToEdit =
                (pathLinkSelection.hasOne()) ||
                pathLinkSelection.isHomogenized();
                
            if(!pathLinkSelection.hasAny()) {
            
                //"No link selected" text.
                ImGui::TextDisabled("(No path link selected)");
                
            } else if(okToEdit) {
            
                processGuiPanelPathLink();
                
            } else {
            
                //Non-homogenized links warning.
                ImGui::TextWrapped(
                    "Multiple different path links selected. "
                    "To make all their properties the same and "
                    "edit them all together, press here:"
                );
                
                //Homogenize links button.
                if(ImGui::Button("Edit all together")) {
                    registerChange("path link combining");
                    pathLinkSelection.setHomogenized(true);
                    //Unselect path stops otherwise those will be considered
                    //homogenized too.
                    pathStopSelection.clear();
                    homogenizeSelectedPathLinks();
                }
            }
            
            
            ImGui::TreePop();
            
        }
        
        //Path preview node.
        ImGui::Spacer();
        if(saveableTreeNode("paths", "Path preview")) {
        
            processGuiPanelPathsPreview();
            ImGui::TreePop();
            
        }
        
        //Path tools node.
        ImGui::Spacer();
        if(saveableTreeNode("paths", "Tools")) {
        
            //Show closest stop checkbox.
            ImGui::Checkbox("Show closest stop", &showClosestStop);
            setTooltip(
                "Show the closest stop to the cursor.\n"
                "Useful to know which stop "
                "Pikmin will go to when starting to carry."
            );
            
            //Select stops with label button.
            if(ImGui::Button("Select all stops with label...")) {
                openInputPopup("selectStops");
            }
            setTooltip(
                "Selects all stops that have the specified label.\n"
                "The search is case-sensitive."
            );
            
            //Select stops with label popup.
            static string labelName;
            if(
                processGuiPopupInput("selectStops", "Label:", &labelName, true)
            ) {
                selectPathStopsWithLabel(labelName);
            }
            
            ImGui::TreePop();
            
        }
        
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui drawing widgets in the
 * paths control panel for this frame.
 */
void AreaEditor::processGuiPanelPathsDrawing() {
    //Drawing explanation text.
    ImGui::TextWrapped(
        "Use the canvas to draw path links and path stops. "
        "Each click places a stop and/or connects to a stop. "
        "Use the following widgets the change how new links will be."
    );
    
    //Link settings text.
    ImGui::Spacer();
    ImGui::Text("New path link settings:");
    ImGui::Indent();
    
    int oneWayMode = pathDrawingNormals;
    
    //One-way links radio button.
    ImGui::RadioButton("Draw one-way links", &oneWayMode, 0);
    setTooltip(
        "When drawing, new links drawn will be one-way links.",
        "1"
    );
    
    //Normal links radio button.
    ImGui::RadioButton("Draw normal links", &oneWayMode, 1);
    setTooltip(
        "When drawing, new links drawn will be normal (two-way) links.",
        "2"
    );
    
    pathDrawingNormals = oneWayMode;
    
    //Type combobox.
    vector<string> linkTypeNames;
    linkTypeNames.push_back("Normal");
    linkTypeNames.push_back("Ledge");
    
    int typeI = pathDrawingType;
    if(ImGui::Combo("Type", &typeI, linkTypeNames, 15)) {
        pathDrawingType = (PATH_LINK_TYPE) typeI;
    }
    setTooltip(
        "What type of link to draw."
    );
    ImGui::Unindent();
    
    //Stop settings text.
    ImGui::Spacer();
    ImGui::Text("New path stop settings:");
    
    //Script use only checkbox.
    ImGui::Indent();
    int flagsI = pathDrawingFlags;
    if(
        ImGui::CheckboxFlags(
            "Script use only",
            &flagsI,
            PATH_STOP_FLAG_SCRIPT_ONLY
        )
    ) {
        pathDrawingFlags = flagsI;
    }
    setTooltip(
        "Can only be used by objects if their script tells them to."
    );
    
    //Light load only checkbox.
    if(
        ImGui::CheckboxFlags(
            "Light load only",
            &flagsI,
            PATH_STOP_FLAG_LIGHT_LOAD_ONLY
        )
    ) {
        pathDrawingFlags = flagsI;
    }
    setTooltip(
        "Can only be used by objects that are not carrying anything, "
        "or by objects that only have a weight of 1."
    );
    
    //Airborne only checkbox.
    if(
        ImGui::CheckboxFlags(
            "Airborne only",
            &flagsI,
            PATH_STOP_FLAG_AIRBORNE_ONLY
        )
    ) {
        pathDrawingFlags = flagsI;
    }
    setTooltip(
        "Can only be used by objects that can fly."
    );
    
    //Label text.
    monoInputText("Label", &pathDrawingLabel);
    setTooltip(
        "If the new stop is part of a path that you want\n"
        "to address in a script, write the name here."
    );
    ImGui::Unindent();
    
    //Drawing stop button.
    ImGui::Spacer();
    if(ImGui::Button("Done", ImVec2(-1.0f, 32.0f))) {
        setStatus();
        subState = EDITOR_SUB_STATE_NONE;
    }
    setTooltip(
        "Stop drawing.",
        "Escape"
    );
}


/**
 * @brief Processes the Dear ImGui path preview widgets in the
 * paths control panel for this frame.
 */
void AreaEditor::processGuiPanelPathsPreview() {
    //Show preview path checkbox.
    if(ImGui::Checkbox("Show preview path", &showPathPreview)) {
        if(
            showPathPreview &&
            pathPreviewCheckpoints[0].x == LARGE_FLOAT
        ) {
            //No previous location. Place them on-camera.
            pathPreviewCheckpoints[0].x =
                game.editorsView.cam.center.x - AREA_EDITOR::COMFY_DIST;
            pathPreviewCheckpoints[0].y =
                game.editorsView.cam.center.y;
            pathPreviewCheckpoints[1].x =
                game.editorsView.cam.center.x + AREA_EDITOR::COMFY_DIST;
            pathPreviewCheckpoints[1].y =
                game.editorsView.cam.center.y;
        }
        pathPreviewDist = calculatePreviewPath();
    }
    setTooltip(
        "Show the path objects will take to travel from point A\n"
        "to point B. These points can be dragged in the canvas.\n"
        "Hazards and obstacles will not be taken into consideration\n"
        "when calculating the preview path."
    );
    
    ImGui::Spacer();
    
    if(showPathPreview) {
    
        unsigned int flagsI = pathPreviewSettings.flags;
        
        //Is from script checkbox.
        if(
            ImGui::CheckboxFlags(
                "Is from script",
                &flagsI,
                PATH_FOLLOW_FLAG_SCRIPT_USE
            )
        ) {
            pathPreviewSettings.flags = flagsI;
            pathPreviewDist = calculatePreviewPath();
        }
        setTooltip(
            "Whether the path preview feature is considered to be\n"
            "from a script, meaning it can use script-only stops."
        );
        
        //Has light load checkbox.
        if(
            ImGui::CheckboxFlags(
                "Has light load",
                &flagsI,
                PATH_FOLLOW_FLAG_LIGHT_LOAD
            )
        ) {
            pathPreviewSettings.flags = flagsI;
            pathPreviewDist = calculatePreviewPath();
        }
        setTooltip(
            "Whether the path preview feature is considered to have\n"
            "a light load, meaning it can use light load-only stops."
        );
        
        //Is airborne checkbox.
        if(
            ImGui::CheckboxFlags(
                "Is airborne",
                &flagsI,
                PATH_FOLLOW_FLAG_AIRBORNE
            )
        ) {
            pathPreviewSettings.flags = flagsI;
            pathPreviewDist = calculatePreviewPath();
        }
        setTooltip(
            "Whether the path preview feature is considered to be\n"
            "airborne, meaning it can use airborne-only stops\n"
            "and go up ledges."
        );
        
        //Use stops with this label input.
        if(
            ImGui::InputText(
                "Label",
                &pathPreviewSettings.label
            )
        ) {
            pathPreviewDist = calculatePreviewPath();
        }
        setTooltip(
            "To limit the path preview feature to only use stops with\n"
            "a given label, write its name here, or leave it empty\n"
            "for no label enforcement."
        );
        
        string result;
        float totalDist = 0.0f;
        size_t totalNrStops = 0;
        bool success = false;
        
        if(pathPreviewResult > 0) {
            totalDist = pathPreviewDist;
            totalNrStops = pathPreview.size();
            success = true;
        }
        
        result = pathResultToString(pathPreviewResult);
        
        //Path result header text.
        ImGui::Spacer();
        ImGui::Text("Result:");
        
        //Path result text.
        ImGui::BulletText("%s", result.c_str());
        
        //Path total travel distance text.
        if(success) {
            ImGui::BulletText(
                "Total travel distance: %f", totalDist
            );
        } else {
            ImGui::Text(" ");
        }
        
        //Path total stops visited text.
        if(success) {
            ImGui::BulletText(
                "Total stops visited: %lu", totalNrStops
            );
        } else {
            ImGui::Text(" ");
        }
        
    }
}


/**
 * @brief Processes the Dear ImGui path stop control panel for this frame.
 */
void AreaEditor::processGuiPanelPathStop() {
    PathStop* sPtr =
        game.curArea->pathStops[pathStopSelection.getFirstItemIdx()];
        
    //Radius value.
    float radius = sPtr->radius;
    if(ImGui::DragFloat("Radius", &radius, 0.5f, PATHS::MIN_STOP_RADIUS)) {
        radius = std::max(PATHS::MIN_STOP_RADIUS, radius);
        registerChange("path stop radius change");
        sPtr->radius = radius;
        pathPreviewTimer.start(false);
    }
    setTooltip(
        "Radius of the stop. Used when mobs want to find the closest\n"
        "start/end stop.",
        "", WIDGET_EXPLANATION_DRAG
    );
    
    //Script use only checkbox.
    int flagsI = sPtr->flags;
    if(
        ImGui::CheckboxFlags(
            "Script use only",
            &flagsI,
            PATH_STOP_FLAG_SCRIPT_ONLY
        )
    ) {
        registerChange("path stop property change");
        sPtr->flags = flagsI;
    }
    setTooltip(
        "Can only be used by objects if their script tells them to."
    );
    
    //Light load only checkbox.
    if(
        ImGui::CheckboxFlags(
            "Light load only",
            &flagsI,
            PATH_STOP_FLAG_LIGHT_LOAD_ONLY
        )
    ) {
        registerChange("path stop property change");
        sPtr->flags = flagsI;
    }
    setTooltip(
        "Can only be used by objects that are not carrying anything, "
        "or by objects that only have a weight of 1."
    );
    
    //Airborne only checkbox.
    if(
        ImGui::CheckboxFlags(
            "Airborne only",
            &flagsI,
            PATH_STOP_FLAG_AIRBORNE_ONLY
        )
    ) {
        registerChange("path stop property change");
        sPtr->flags = flagsI;
    }
    setTooltip(
        "Can only be used by objects that can fly."
    );
    
    //Label text.
    monoInputText("Label", &sPtr->label);
    setTooltip(
        "If this stop is part of a path that you want\n"
        "to address in a script, write the name here."
    );
    
    homogenizeSelectedPathStops();
}


/**
 * @brief Processes the Dear ImGui review control panel for this frame.
 */
void AreaEditor::processGuiPanelReview() {
    ImGui::BeginChild("review");
    
    //Back button.
    if(ImGui::Button("Back")) {
        changeState(EDITOR_STATE_MAIN);
    }
    
    //Panel title text.
    panelTitle("REVIEW");
    
    //Problem search node.
    if(saveableTreeNode("review", "Problem search")) {
    
        //Problem search button.
        if(ImGui::Button("Search for problems")) {
            findProblems();
        }
        setTooltip(
            "Search for problems with the area.\n"
            "Only one problem is shown at a time, and higher-priority\n"
            "problems will appear before lower-priority ones."
        );
        
        //Problem texts.
        ImGui::Text("Problem found:");
        
        ImGui::Indent();
        if(problemType == EPT_NONE_YET) {
            ImGui::TextDisabled("Haven't searched yet.");
        } else {
            ImGui::TextWrapped("%s", problemTitle.c_str());
        }
        ImGui::Unindent();
        
        if(!problemDescription.empty()) {
        
            ImGui::Indent();
            ImGui::TextWrapped("%s", problemDescription.c_str());
            
            //Go to problem button.
            if(ImGui::Button("Go to problem")) {
                goToProblem();
            }
            setTooltip(
                "Focus the camera on the problem found, if applicable."
            );
            ImGui::Unindent();
            
        }
        
        ImGui::TreePop();
        
    }
    
    //Reminders node.
    ImGui::Spacer();
    if(saveableTreeNode("review", "Reminders")) {
    
        //Nav box start.
        size_t curReminderIdx = reminderSelection.getSingleItemIdx();
        processGuiNavBoxStart(
            "reminder", "Reminder", "", &curReminderIdx,
        [this] () { return game.curArea->reminders.size(); },
        [this] () { return reminderSelection.getCount(); }
        );
        
        //Previous reminder button.
        if(processGuiNavBoxPrev()) {
            reminderSelection.setSingle(curReminderIdx);
        }
        
        //Current reminder text.
        processGuiNavBoxCur();
        
        //Next reminder button.
        if(processGuiNavBoxNext()) {
            reminderSelection.setSingle(curReminderIdx);
        }
        
        //Nav box second line setup.
        processGuiNavBoxSecondLine(2);
        
        //New reminder button.
        if(
            processGuiNavWidgetNew(
                &curReminderIdx, game.curArea->reminders.size()
            )
        ) {
            registerChange("reminder creation");
            game.curArea->reminders.push_back(AreaMakerReminder());
            reminderSelection.setSingle(curReminderIdx);
        }
        setTooltip(
            "Create a new reminder for yourself.\n"
            "Reminders are saved in your user data, not in the area's data."
        );
        
        //Delete reminder button.
        ImGui::SameLine();
        if(reminderSelection.getCount() > 0) {
            if(
                processGuiNavWidgetDel(
                    &curReminderIdx, game.curArea->reminders.size()
                )
            ) {
                deleteReminderCmd(1.0f);
            }
            setTooltip("Delete the current reminder.");
        } else {
            processGuiNavBoxPlaceholder();
        }
        
        //End the nav box.
        processGuiNavBoxEnd();
        
        if(reminderSelection.hasOne()) {
        
            AreaMakerReminder* curReminder =
                &game.curArea->reminders[
                    reminderSelection.getSingleItemIdx()
                ];
                
            //Reminder position.
            if(ImGui::DragFloat2("Position", (float*) &curReminder->center)) {
                changesMgr.markAsChanged();
            }
            setTooltip(
                "Position of the reminder in the area.",
                "", WIDGET_EXPLANATION_DRAG
            );
            
            //Reminder text.
            if(ImGui::InputText("Text", &curReminder->text)) {
                changesMgr.markAsChanged();
            }
            setTooltip("Text in the reminder.");
        }
        
        ImGui::TreePop();
        
    }
    
    //Preview node.
    ImGui::Spacer();
    if(saveableTreeNode("review", "Preview")) {
    
        //Area preview checkbox.
        ImGui::Checkbox("Preview area", &previewMode);
        setTooltip(
            "Preview how the area will look like, without any of the "
            "area editor's components in the way.",
            "Shift + P"
        );
        
        //Tree shadows checkbox.
        if(!previewMode) {
            ImGui::BeginDisabled();
        }
        ImGui::Indent();
        ImGui::Checkbox("Show tree shadows", &showShadows);
        ImGui::Unindent();
        if(!previewMode) {
            ImGui::EndDisabled();
        }
        
        ImGui::TreePop();
        
    }
    
    //Cross-section node.
    ImGui::Spacer();
    if(saveableTreeNode("review", "Cross-section")) {
    
        //Show cross-section checkbox.
        if(ImGui::Checkbox("Show cross-section", &showCrossSection)) {
            if(showCrossSection) {
                crossSectionWindowStart =
                    game.editorsView.getWindowCorners().tl;
                crossSectionWindowEnd =
                    game.editorsView.windowRect.size / 2.0f;
                crossSectionZWindowStart =
                    Point(
                        crossSectionWindowEnd.x,
                        crossSectionWindowStart.y
                    );
                crossSectionZWindowEnd =
                    Point(
                        crossSectionWindowEnd.x + 48,
                        crossSectionWindowEnd.y
                    );
            }
            
            if(
                showCrossSection &&
                crossSectionCheckpoints[0].x == LARGE_FLOAT
            ) {
                //No previous location. Place them on-camera.
                crossSectionCheckpoints[0].x =
                    game.editorsView.cam.center.x - AREA_EDITOR::COMFY_DIST;
                crossSectionCheckpoints[0].y =
                    game.editorsView.cam.center.y;
                crossSectionCheckpoints[1].x =
                    game.editorsView.cam.center.x + AREA_EDITOR::COMFY_DIST;
                crossSectionCheckpoints[1].y =
                    game.editorsView.cam.center.y;
            }
        }
        setTooltip(
            "Show a 2D cross-section between points A and B."
        );
        
        //Show height grid checkbox.
        if(showCrossSection) {
            ImGui::Indent();
            ImGui::Checkbox("Show height grid", &showCrossSectionGrid);
            setTooltip(
                "Show a height grid in the cross-section window."
            );
            ImGui::Unindent();
        }
        
        ImGui::TreePop();
        
    }
    
    //Tools node.
    ImGui::Spacer();
    if(saveableTreeNode("review", "Tools")) {
    
        //Show blocking sectors checkbox.
        ImGui::Checkbox("Show blocking sectors", &showBlockingSectors);
        setTooltip(
            "Show which sectors are blocking (red) and which\n"
            "are not (green). Useful to make sure the radar works as\n"
            "intended, and that players can't go or throw out-of-bounds."
        );
        
        //Show height grid checkbox.
        if(showCrossSection) {
            ImGui::Indent();
            ImGui::Checkbox("Show height grid", &showCrossSectionGrid);
            setTooltip(
                "Show a height grid in the cross-section window."
            );
            ImGui::Unindent();
        }
        
        ImGui::TreePop();
        
    }
    
    //Stats node.
    ImGui::Spacer();
    if(saveableTreeNode("main", "Stats")) {
    
        //Sector amount text.
        ImGui::BulletText(
            "Sectors: %i", (int) game.curArea->sectors.size()
        );
        setTooltip(
            "Total amount of sectors in the area.\n"
            "Use this to help gauge performance."
        );
        
        //Edge amount text.
        ImGui::BulletText(
            "Edges: %i", (int) game.curArea->edges.size()
        );
        setTooltip(
            "Total amount of edges in the area.\n"
            "Use this to help gauge performance."
        );
        
        //Vertex amount text.
        ImGui::BulletText(
            "Vertexes: %i", (int) game.curArea->vertexes.size()
        );
        setTooltip(
            "Total amount of vertexes in the area.\n"
            "Use this to help gauge performance."
        );
        
        //Object amount text.
        ImGui::BulletText(
            "Objects: %i", (int) game.curArea->mobGenerators.size()
        );
        setTooltip(
            "Total amount of objects in the area.\n"
            "Use this to help gauge performance."
        );
        
        //Path stop amount text.
        ImGui::BulletText(
            "Path stops: %i", (int) game.curArea->pathStops.size()
        );
        setTooltip(
            "Total amount of path stops in the area."
        );
        
        //Path link amount text.
        ImGui::BulletText(
            "Path links: %i", (int) game.curArea->editorPathLinks.size()
        );
        setTooltip(
            "Total amount of path stop links in the area.\n"
            "Normal links and two-way links are all counted as one."
        );
        
        size_t treasureTotal;
        size_t treasurePointTotal;
        game.curArea->getTotalTreasureInfo(&treasureTotal, &treasurePointTotal);
        
        //Treasure amount text.
        ImGui::BulletText(
            "Treasures: %i", (int) treasureTotal
        );
        setTooltip(
            "Total amount of treasure-like objects in the area.\n"
            "This includes treasures, and piles and resources that give\n"
            "treasure points."
        );
        
        //Treasure point amount text.
        ImGui::BulletText(
            "Treasure points: %i", (int) treasurePointTotal
        );
        setTooltip(
            "Total amount of treasure points in the area.\n"
            "See the previous bullet point for more information.\n"
            "This is the raw amount, not multiplied by any mission\n"
            "scoring criterion multipliers."
        );
        
        size_t enemyTotal;
        size_t enemyPointTotal;
        game.curArea->getTotalEnemyInfo(&enemyTotal, &enemyPointTotal);
        
        //Enemy amount text.
        ImGui::BulletText(
            "Enemies: %i", (int) enemyTotal
        );
        setTooltip(
            "Total amount of enemy objects in the area."
        );
        
        //Enemy point amount text.
        ImGui::BulletText(
            "Enemy points: %i", (int) enemyPointTotal
        );
        setTooltip(
            "Total amount of enemy points in the area.\n"
            "This is the raw amount, not multiplied by any mission\n"
            "scoring criterion multipliers."
        );
        
        ImGui::TreePop();
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui sector control panel for this frame.
 */
void AreaEditor::processGuiPanelSector() {
    Sector* sPtr = game.curArea->sectors[sectorSelection.getFirstItemIdx()];
    
    //Sector behavior node.
    if(saveableTreeNode("layout", "Behavior")) {
    
        processGuiPanelSectorBehavior(sPtr);
        ImGui::TreePop();
    }
    
    //Sector appearance node.
    ImGui::Spacer();
    if(saveableTreeNode("layout", "Appearance")) {
    
        processGuiPanelSectorAppearance(sPtr);
        ImGui::TreePop();
    }
    
    homogenizeSelectedSectors();
}


/**
 * @brief Processes the Dear ImGui appearance widgets in the
 * sector control panel for this frame.
 *
 * @param sPtr The sector.
 */
void AreaEditor::processGuiPanelSectorAppearance(Sector* sPtr) {
    int textureType = !sPtr->fade;
    
    //Sector texture fader radio button.
    ImGui::RadioButton("Texture fader", &textureType, 0);
    setTooltip(
        "Makes the surrounding textures fade into each other."
    );
    
    //Sector regular texture radio button.
    ImGui::RadioButton("Regular texture", &textureType, 1);
    setTooltip(
        "Makes the sector use a regular texture."
    );
    
    if(sPtr->fade != (textureType == 0)) {
        registerChange("sector texture type change");
        sPtr->fade = textureType == 0;
        if(!sPtr->fade) {
            updateSectorTexture(sPtr, sPtr->textureInfo.bmpName);
        }
    }
    
    if(!sPtr->fade) {
    
        ImGui::Indent();
        
        //Sector texture button.
        if(ImGui::Button("Choose image...")) {
            vector<PickerItem> pickerButtons;
            
            pickerButtons.push_back(PickerItem("Choose another..."));
            
            forIdx(s, textureSuggestions) {
                pickerButtons.push_back(
                    PickerItem(
                        textureSuggestions[s].name,
                        "", "", nullptr,
                        "",
                        textureSuggestions[s].bmp
                    )
                );
            }
            openPickerDialog(
                "Pick a texture",
                pickerButtons,
                std::bind(
                    &AreaEditor::pickTexture, this,
                    std::placeholders::_1,
                    std::placeholders::_2,
                    std::placeholders::_3,
                    std::placeholders::_4,
                    std::placeholders::_5
                ),
                "Suggestions:", false, true
            );
        }
        setTooltip("Pick a texture to use.");
        
        //Sector texture name text.
        ImGui::SameLine();
        monoText("%s", sPtr->textureInfo.bmpName.c_str());
        setTooltip("Internal name:\n" + sPtr->textureInfo.bmpName);
        
        ImGui::Unindent();
        
    }
    
    //Sector texture effects node.
    ImGui::Spacer();
    if(saveableTreeNode("layout", "Texture effects")) {
    
        //Sector texture offset value.
        Point textureTranslation = sPtr->textureInfo.tf.trans;
        if(ImGui::DragFloat2("Offset", (float*) &textureTranslation)) {
            registerChange("sector texture offset change");
            sPtr->textureInfo.tf.trans = textureTranslation;
            quickPreviewTimer.start();
        }
        setTooltip(
            "Offset the texture horizontally or vertically "
            "by this much.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Sector texture scale value.
        Point textureScale = sPtr->textureInfo.tf.scale;
        if(
            ImGui::DragFloat2(
                "Scale", (float*) &textureScale, 0.01f, 0.001f
            )
        ) {
            registerChange("sector texture scale change");
            sPtr->textureInfo.tf.scale = textureScale;
            quickPreviewTimer.start();
        }
        setTooltip(
            "Scale the texture horizontally or vertically "
            "by this much.\n"
            "The scale's anchor point is at the origin "
            "of the area, at coordinates 0,0.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Sector texture rotation value.
        float textureRotation = normalizeAngle(sPtr->textureInfo.tf.rot);
        if(
            ImGui::SliderAngleWithContext(
                "Angle", &textureRotation, 0, 360, "%.2f"
            )
        ) {
            registerChange("sector texture angle change");
            sPtr->textureInfo.tf.rot = textureRotation;
            quickPreviewTimer.start();
        }
        setTooltip(
            "Rotate the texture by these many degrees.\n"
            "The rotation's center point is at the origin "
            "of the area, at coordinates 0,0.",
            "", WIDGET_EXPLANATION_SLIDER
        );
        
        //Sector texture tint value.
        ALLEGRO_COLOR textureTint = sPtr->textureInfo.tint;
        if(
            ImGui::ColorEdit4(
                "Tint color", (float*) &textureTint,
                ImGuiColorEditFlags_NoInputs
            )
        ) {
            registerChange("sector texture tint change");
            sPtr->textureInfo.tint = textureTint;
            quickPreviewTimer.start();
        }
        setTooltip(
            "Tint the texture with this color. White means no tint."
        );
        
        //On-canvas texture effect editing checkbox.
        bool octeeOn =
            subState == EDITOR_SUB_STATE_OCTEE;
        if(ImGui::Checkbox("On-canvas editing", &octeeOn)) {
            subState =
                octeeOn ?
                EDITOR_SUB_STATE_OCTEE :
                EDITOR_SUB_STATE_NONE;
        }
        setTooltip(
            "Enable on-canvas texture effect editing.\n"
            "With this, you can click and drag on the canvas "
            "to adjust the texture,\n"
            "based on whatever mode is currently active."
        );
        
        if(octeeOn) {
        
            ImGui::Indent();
            
            int octeeModeInt = (int) octeeMode;
            
            //On-canvas texture effect editing offset radio button.
            ImGui::RadioButton(
                "Change offset", &octeeModeInt,
                (int) OCTEE_MODE_OFFSET
            );
            setTooltip(
                "Dragging will change the texture's offset.",
                "1"
            );
            
            //On-canvas texture effect editing scale radio button.
            ImGui::RadioButton(
                "Change scale", &octeeModeInt,
                (int) OCTEE_MODE_SCALE
            );
            setTooltip(
                "Dragging will change the texture's scale.",
                "2"
            );
            
            //On-canvas texture effect editing angle radio button.
            ImGui::RadioButton(
                "Change angle", &octeeModeInt,
                (int) OCTEE_MODE_ANGLE
            );
            setTooltip(
                "Dragging will change the texture's angle.",
                "3"
            );
            
            octeeMode = (OCTEE_MODE) octeeModeInt;
            
            ImGui::Unindent();
            
        }
        
        ImGui::TreePop();
    }
    
    //Sector mood node.
    ImGui::Spacer();
    if(saveableTreeNode("layout", "Sector mood")) {
    
        //Sector brightness value.
        int sectorBrightness = sPtr->brightness;
        ImGui::SetNextItemWidth(180);
        if(ImGui::SliderInt("Brightness", &sectorBrightness, 0, 255)) {
            registerChange("sector brightness change");
            sPtr->brightness = sectorBrightness;
        }
        setTooltip(
            "How bright the sector is. Affects not just the sector's "
            "appearance, but everything inside it.\n"
            "0 is fully dark, 255 is fully lit.",
            "", WIDGET_EXPLANATION_SLIDER
        );
        
        ImGui::Spacer();
        
        ImGui::TreePop();
    }
    
    ImGui::Spacer();
}


/**
 * @brief Processes the Dear ImGui behavior widgets in the
 * sector control panel for this frame.
 *
 * @param sPtr The sector.
 */
void AreaEditor::processGuiPanelSectorBehavior(Sector* sPtr) {
    //Sector height value.
    float sectorZ = sPtr->floorZ;
    if(ImGui::DragFloat("Height", &sectorZ)) {
        registerChange("sector height change");
        sPtr->floorZ = sectorZ;
        updateAllEdgeOffsetCaches();
    }
    if(ImGui::BeginPopupContextItem()) {
        //-50 height selectable.
        if(ImGui::Selectable("-50")) {
            registerChange("sector height change");
            sPtr->floorZ -= 50.0f;
            updateAllEdgeOffsetCaches();
            ImGui::CloseCurrentPopup();
        }
        
        //+50 height selectable.
        if(ImGui::Selectable("+50")) {
            registerChange("sector height change");
            sPtr->floorZ += 50.0f;
            updateAllEdgeOffsetCaches();
            ImGui::CloseCurrentPopup();
        }
        
        //Set to zero selectable.
        if(ImGui::Selectable("Set to 0")) {
            registerChange("sector height change");
            sPtr->floorZ = 0.0f;
            updateAllEdgeOffsetCaches();
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
    setTooltip(
        "Height of the floor. Positive numbers are higher.\n"
        "Right-click for some shortcuts.\n"
        "You can also hold H in the canvas to set a sector's height\n"
        "by moving the cursor up or down.",
        "", WIDGET_EXPLANATION_DRAG
    );
    
    //Sector hazard node.
    ImGui::Spacer();
    if(saveableTreeNode("layout", "Hazard")) {
    
        string hazardIname;
        if(sPtr->hazard) {
            hazardIname = sPtr->hazard->manifest->internalName;
        }
        if(processGuiWidgetsHazardManagement(hazardIname)) {
            registerChange("sector hazard changes");
            sPtr->hazard =
                hazardIname.empty() ?
                nullptr :
                &game.content.hazards.list[hazardIname];
        }
        setTooltip("This sector's hazard, if any.");
        
        if(!hazardIname.empty()) {
            //Sector hazard floor only checkbox.
            bool sectorHazardFloor = sPtr->hazardFloor;
            ImGui::Indent();
            if(ImGui::Checkbox("Floor only", &sectorHazardFloor)) {
                registerChange("sector hazard floor option change");
                sPtr->hazardFloor = sectorHazardFloor;
            }
            ImGui::Unindent();
            setTooltip(
                "Do the hazards only affects objects on the floor,\n"
                "or do they affect airborne objects in the sector too?"
            );
        }
        
        //Sector bottomless pit checkbox.
        bool sectorBottomlessPit = sPtr->isBottomlessPit;
        if(ImGui::Checkbox("Bottomless pit", &sectorBottomlessPit)) {
            registerChange("sector bottomless pit change");
            sPtr->isBottomlessPit = sectorBottomlessPit;
            if(!sectorBottomlessPit) {
                updateSectorTexture(sPtr, sPtr->textureInfo.bmpName);
            }
        }
        setTooltip(
            "Is this sector's floor a bottomless pit?\n"
            "Pikmin die when they fall in pits,\n"
            "and you can see the background (or void)."
        );
        
        if(
            sPtr->hazard && sPtr->hazard->associatedLiquid &&
            sPtr->hazard->associatedLiquid->canFreeze
        ) {
        
            //Freezing point override.
            ScriptVarManager vars(sPtr->varsStr);
            int freezingPointVar = 0;
            vars.getValue(
                LIQUID::FREEZING_POINT_SECTOR_VAR, freezingPointVar
            );
            ImGui::SetNextItemWidth(50);
            if(ImGui::DragInt("Freezing point", &freezingPointVar, 0.1f)) {
                registerChange("sector vars change");
                if(freezingPointVar <= 0) {
                    vars.erase(LIQUID::FREEZING_POINT_SECTOR_VAR);
                } else {
                    vars.setValue(
                        LIQUID::FREEZING_POINT_SECTOR_VAR, freezingPointVar
                    );
                }
                sPtr->varsStr = vars.toString();
            }
            setTooltip(
                "Normally, a liquid's freezing point is determined\n"
                "automatically from its surface area. The closest\n"
                "multiple of 5 is used so the freezing point is a\n"
                "nice round number. You can override it with a manual\n"
                "value here. Use 0 to not override.",
                "", WIDGET_EXPLANATION_DRAG
            );
        }
        
        ImGui::TreePop();
    }
    
    //Sector advanced behavior node.
    ImGui::Spacer();
    if(saveableTreeNode("layout", "Advanced")) {
    
        //Sector type combobox.
        vector<string> typesList;
        for(size_t t = 0; t < enumGetCount(sectorTypeINames); t++) {
            typesList.push_back(
                strToSentence(
                    enumGetName(sectorTypeINames, (SECTOR_TYPE) t)
                )
            );
        }
        int sectorType = sPtr->type;
        if(ImGui::Combo("Type", &sectorType, typesList, 15)) {
            registerChange("sector type change");
            sPtr->type = (SECTOR_TYPE) sectorType;
        }
        setTooltip(
            "What type of sector this is."
        );
        
        ImGui::Spacer();
        
        ImGui::TreePop();
    }
}


/**
 * @brief Processes the Dear ImGui tools control panel for this frame.
 */
void AreaEditor::processGuiPanelTools() {
    ImGui::BeginChild("tools");
    
    //Back button.
    if(ImGui::Button("Back")) {
        saveReference();
        changeState(EDITOR_STATE_MAIN);
    }
    
    //Panel title text.
    panelTitle("TOOLS");
    
    //Reference image node.
    if(saveableTreeNode("tools", "Reference image")) {
    
        //Remove reference image button.
        float remRefAlpha = referenceFilePath.empty() ? 0.20f : 1.0f;
        if(
            ImGui::ImageButton(
                "remRefButton", editorIcons[EDITOR_ICON_REMOVE],
                Point(ImGui::GetTextLineHeight()), Point(), Point(1.0f),
                COLOR_EMPTY, mapAlpha(remRefAlpha * 255)
            )
        ) {
            referenceFilePath.clear();
            updateReference();
        }
        setTooltip(
            "Remove the reference image.\n"
            "This does not delete the file in your disk."
        );
        
        //Browse for a reference image button.
        ImGui::SameLine();
        if(ImGui::Button("Browse...")) {
            vector<string> f =
                promptFileDialog(
                    "",
                    "Please choose the bitmap to use for a reference.",
                    "*.*",
                    ALLEGRO_FILECHOOSER_FILE_MUST_EXIST |
                    ALLEGRO_FILECHOOSER_PICTURES,
                    game.display
                );
                
            if(!f.empty() && !f[0].empty()) {
                referenceFilePath = f[0];
            }
            updateReference();
        }
        setTooltip(
            "Browse for a file in your disk to use."
        );
        
        //Reference image name text.
        string refFileName =
            getPathLastComponent(referenceFilePath);
        ImGui::SameLine();
        monoText("%s", refFileName.c_str());
        setTooltip("Full path:\n" + referenceFilePath);
        
        //Reference center value.
        ImGui::DragFloat2("Center", (float*) &referenceRect.center);
        setTooltip(
            "Center coordinates.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Reference size value.
        processGuiWidgetsSize(
            "Size", referenceRect.size, 1.0f,
            referenceKeepAspectRatio, false,
            AREA_EDITOR::REFERENCE_MIN_SIZE
        );
        setTooltip(
            "Width and height.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Reference keep aspect ratio checkbox.
        ImGui::Indent();
        ImGui::Checkbox(
            "Keep aspect ratio",
            &referenceKeepAspectRatio
        );
        ImGui::Unindent();
        setTooltip("Keep the aspect ratio when resizing the image.");
        
        //Reference tint value.
        ALLEGRO_COLOR tint = referenceTint;
        ImGui::ColorEdit4("Tint", (float*) &tint);
        referenceTint = tint;
        setTooltip(
            "Tint color. You can use this to control how opaque it is."
        );
        
        ImGui::TreePop();
        
    }
    
    //Misc. node.
    ImGui::Spacer();
    if(saveableTreeNode("tools", "Misc.")) {
    
        //Load auto-backup button.
        if(ImGui::Button("Load auto-backup")) {
            changesMgr.askIfUnsaved(
                Point(),
                "loading the auto-backup", "load",
            [this] () {
                bool backupExists = false;
                if(!manifest.internalName.empty()) {
                    string filePath =
                        game.curArea->userDataPath + "/" +
                        FILE_NAMES::AREA_GEOMETRY;
                    if(al_filename_exists(filePath.c_str())) {
                        backupExists = true;
                    }
                }
                
                if(backupExists) {
                    loadBackup();
                } else {
                    setStatus("There is no backup available.");
                }
            },
            [this] () { return saveArea(false); }
            );
        }
        setTooltip(
            "Discard all changes made and load the auto-backup, if any exists."
        );
        
        //Resize everything multiplier value.
        static float resizeMults[2] = { 1.0f, 1.0f };
        ImGui::SetNextItemWidth(128.0f);
        ImGui::DragFloat2("##resizeMult", resizeMults, 0.01f, 0.001f);
        setTooltip(
            "Resize multipliers, vertically and horizontally.",
            "", WIDGET_EXPLANATION_DRAG
        );
        
        //Resize everything button.
        ImGui::SameLine();
        if(ImGui::Button("Resize everything")) {
            if(resizeMults[0] == 0.0f || resizeMults[1] == 0.0f) {
                setStatus(
                    "Can't resize everything to size 0!",
                    true
                );
            } else if(resizeMults[0] == 1.0f && resizeMults[1] == 1.0f) {
                setStatus(
                    "Resizing everything by 1 wouldn't make a difference!",
                    true
                );
            } else {
                registerChange("global resize");
                resizeEverything(resizeMults);
                setStatus(
                    "Resized everything by " + f2s(resizeMults[0]) + ", " +
                    f2s(resizeMults[1]) + "."
                );
                resizeMults[0] = 1.0f;
                resizeMults[1] = 1.0f;
            }
        }
        setTooltip(
            "Resize everything in the area by the specified multiplier.\n"
            "0.5 will resize everything to half size, 2.0 to double, etc."
        );
        
        ImGui::Spacer();
        
        //Enable edge sector patching checkbox.
        ImGui::Checkbox(
            "Enable edge sector patching",
            &enableEdgeSectorPatching
        );
        setTooltip(
            "If checked, the edge tab of the layout panel will contain\n"
            "widgets that let you correct what the sector on each side is.\n"
            "Sectors are defined by their edges, so it's important that the\n"
            "edges store the correct sector numbers. Use this feature in case\n"
            "a sector becomes broken and you can't fix it otherwise.\n"
            "See also: the Editor > Debug > Show sector indexes menu option."
        );
        
        
        ImGui::TreePop();
        
    }
    
    ImGui::EndChild();
}


/**
 * @brief Processes the Dear ImGui status bar for this frame.
 */
void AreaEditor::processGuiStatusBar() {
    //Status bar text.
    processGuiStatusBarText();
    
    //Spacer dummy widget.
    ImGui::SameLine();
    float size =
        canvasSeparatorX - ImGui::GetItemRectSize().x -
        EDITOR::MOUSE_COORDS_TEXT_WIDTH;
    ImGui::Dummy(ImVec2(size, 0));
    
    //Mouse coordinates text.
    if(!isMouseInGui || isM1Pressed) {
        ImGui::SameLine();
        monoText(
            "%s, %s",
            resizeString(
                f2s(game.editorsView.mouseCursorWorldPos.x), 7
            ).c_str(),
            resizeString(
                f2s(game.editorsView.mouseCursorWorldPos.y), 7
            ).c_str()
        );
    }
}


/**
 * @brief Processes the Dear ImGui toolbar for this frame.
 */
void AreaEditor::processGuiToolbar() {
    if(manifest.internalName.empty() || !game.curArea) return;
    
    //Quit button.
    if(
        ImGui::ImageButton(
            "quitButton", editorIcons[EDITOR_ICON_QUIT],
            Point(EDITOR::ICON_BMP_SIZE)
        )
    ) {
        quitWidgetPos = getLastWidgetPost();
        quitCmd(1.0f);
    }
    setTooltip(
        "Quit the area editor.",
        "Ctrl + Q"
    );
    
    //Load button.
    ImGui::SameLine();
    if(
        ImGui::ImageButton(
            "loadButton", editorIcons[EDITOR_ICON_LOAD],
            Point(EDITOR::ICON_BMP_SIZE)
        )
    ) {
        loadWidgetPos = getLastWidgetPost();
        loadCmd(1.0f);
    }
    setTooltip(
        "Pick an area to load, or create a new one.",
        "Ctrl + L"
    );
    
    //Save button.
    ImGui::SameLine();
    if(
        ImGui::ImageButton(
            "saveButton",
            changesMgr.hasUnsavedChanges() ?
            editorIcons[EDITOR_ICON_SAVE_UNSAVED] :
            editorIcons[EDITOR_ICON_SAVE],
            Point(EDITOR::ICON_BMP_SIZE)
        )
    ) {
        saveCmd(1.0f);
    }
    setTooltip(
        "Save the area to your disk.",
        "Ctrl + S"
    );
    
    //Play button.
    ImGui::SameLine();
    if(
        ImGui::ImageButton(
            "playButton", editorIcons[EDITOR_ICON_PLAY],
            Point(EDITOR::ICON_BMP_SIZE)
        )
    ) {
        quickPlayCmd(1.0f);
    }
    setTooltip(
        "Save, quit, and start playing the area. Leaving will return "
        "to the editor.",
        "Ctrl + P"
    );
    
    //Undo button.
    float undoAlpha = undoHistory.empty() ? 0.20f : 1.0f;
    ImGui::SameLine(0, 16);
    if(
        ImGui::ImageButton(
            "undoButton", editorIcons[EDITOR_ICON_UNDO],
            Point(EDITOR::ICON_BMP_SIZE),
            Point(0.0f), Point(1.0f),
            COLOR_EMPTY, mapAlpha(undoAlpha * 255)
        )
    ) {
        undoCmd(1.0f);
    }
    string undoText;
    if(undoHistory.empty()) {
        undoText = "Nothing to undo.";
    } else {
        undoText = "Undo: " + undoHistory.front().second + ".";
    }
    setTooltip(
        undoText,
        "Ctrl + Z"
    );
    
    //Redo button.
    float redoAlpha = redoHistory.empty() ? 0.20f : 1.0f;
    ImGui::SameLine();
    if(
        ImGui::ImageButton(
            "redoButton", editorIcons[EDITOR_ICON_UNDO],
            Point(EDITOR::ICON_BMP_SIZE),
            Point(1.0f, 0.0f), Point(0.0f, 1.0f),
            COLOR_EMPTY, mapAlpha(redoAlpha * 255)
        )
    ) {
        redoCmd(1.0f);
    }
    string redoText;
    if(redoHistory.empty()) {
        redoText =
            "Nothing to redo.";
    } else {
        redoText =
            "Redo: " + redoHistory.front().second + ".";
    }
    setTooltip(
        redoText,
        "Ctrl + Y"
    );
    
    if(!referenceFilePath.empty()) {
    
        //Reference image toggle button.
        ImGui::SameLine();
        if(
            ImGui::ImageButton(
                "refToggleButton", editorIcons[EDITOR_ICON_REFERENCE],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            referenceToggleCmd(1.0f);
        }
        setTooltip(
            "Toggle the visibility of the reference image.",
            "Ctrl + R"
        );
        
        //Reference image alpha value.
        float referenceAlpha = referenceTint.a;
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::Dummy(ImVec2(0.0f, 0.0f));
        ImGui::SetNextItemWidth(48.0f);
        ImGui::SliderFloat("##refAlpha", &referenceAlpha, 0.0f, 1.0f, "");
        setTooltip(
            "Opacity of the reference image.",
            "", WIDGET_EXPLANATION_SLIDER
        );
        ImGui::EndGroup();
        referenceTint.a = referenceAlpha;
        
    }
    
    //Snap mode button.
    ALLEGRO_BITMAP* snapModeBmp = nullptr;
    string snapModeDescription;
    switch(game.options.areaEd.snapMode) {
    case SNAP_MODE_GRID: {
        snapModeBmp = editorIcons[EDITOR_ICON_SNAP_GRID];
        snapModeDescription = "grid. Holding Shift disables snapping.";
        break;
    } case SNAP_MODE_VERTEXES: {
        snapModeBmp = editorIcons[EDITOR_ICON_SNAP_VERTEXES];
        snapModeDescription = "vertexes. Holding Shift disables snapping.";
        break;
    } case SNAP_MODE_EDGES: {
        snapModeBmp = editorIcons[EDITOR_ICON_SNAP_EDGES];
        snapModeDescription = "edges. Holding Shift disables snapping.";
        break;
    } case SNAP_MODE_NOTHING: {
        snapModeBmp = editorIcons[EDITOR_ICON_SNAP_NOTHING];
        snapModeDescription = "off. Holding Shift snaps to grid.";
        break;
    } case N_SNAP_MODES: {
        break;
    }
    }
    
    ImGui::SameLine();
    if(
        ImGui::ImageButton(
            "snapButton", snapModeBmp,
            Point(EDITOR::ICON_BMP_SIZE)
        )
    ) {
        snapModeCmd(1.0f);
    }
    setTooltip(
        "Current snap mode: " + snapModeDescription,
        "X or Shift + X"
    );
    
    if(game.options.areaEd.advancedMode) {
    
        //Layout mode button.
        ImGui::SameLine(0, 16);
        if(
            ImGui::ImageButton(
                "layoutButton", editorIcons[EDITOR_ICON_SECTORS],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            changeState(EDITOR_STATE_LAYOUT);
        }
        setTooltip(
            "Swaps to the layout editing mode.",
            "L"
        );
        
        //Mobs mode button.
        ImGui::SameLine();
        if(
            ImGui::ImageButton(
                "mobsButton", editorIcons[EDITOR_ICON_MOBS],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            changeState(EDITOR_STATE_MOBS);
        }
        setTooltip(
            "Swaps to the objects editing mode.",
            "O"
        );
        
        //Paths mode button.
        ImGui::SameLine();
        if(
            ImGui::ImageButton(
                "pathsButton", editorIcons[EDITOR_ICON_PATHS],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            changeState(EDITOR_STATE_PATHS);
        }
        setTooltip(
            "Swaps to the paths editing mode.",
            "P"
        );
        
        //Details mode button.
        ImGui::SameLine();
        if(
            ImGui::ImageButton(
                "detailsButton", editorIcons[EDITOR_ICON_DETAILS],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            changeState(EDITOR_STATE_DETAILS);
        }
        setTooltip(
            "Swaps to the details editing mode.",
            "D"
        );
        
        //Toggle preview mode button.
        ImGui::SameLine();
        if(
            ImGui::ImageButton(
                "previewButton", editorIcons[EDITOR_ICON_REVIEW],
                Point(EDITOR::ICON_BMP_SIZE)
            )
        ) {
            previewMode = !previewMode;
        }
        setTooltip(
            "Toggles area preview mode. More info in the review panel.",
            "Shift + P"
        );
        
    }
}


/**
 * @brief Processes the Dear ImGui widgets regarding a medal award medal
 * requirement for this frame.
 *
 * @param requirementPtr Points to the requirement value for this medal.
 * @param widgetLabel Label for the value widget.
 * @param widgetMinValue Minimum value for the value widget.
 * @param widgetMaxValue Maximum value for the value widget.
 * @param tooltip Tooltip for the value widget.
 */
void AreaEditor::processGuiWidgetsMedalAwardMedal(
    int* requirementPtr, const string& widgetLabel,
    int widgetMinValue, int widgetMaxValue,
    const string& tooltip
) {
    //Requirement value.
    int req = *requirementPtr;
    ImGui::SetNextItemWidth(90);
    if(
        ImGui::DragInt(
            widgetLabel.c_str(), &req, 1.0f, widgetMinValue, widgetMaxValue
        )
    ) {
        registerChange("mission medal award change");
        *requirementPtr = req;
    }
    setTooltip(tooltip, "", WIDGET_EXPLANATION_DRAG);
}


/**
 * @brief Processes the Dear ImGui widgets regarding a medal award mode
 * for this frame.
 *
 * @param value Internal value for this mode's radio button.
 * @param widgetLabel Label for the radio widget.
 * @param tooltip Tooltip for the radio widget.
 */
void AreaEditor::processGuiWidgetsMedalAwardMode(
    int value, const string& widgetLabel, const string& tooltip
) {
    //Radio button.
    int mode = game.curArea->mission.medalAwardMode;
    if(ImGui::RadioButton(widgetLabel.c_str(), &mode, value)) {
        registerChange("mission medal award change");
        game.curArea->mission.medalAwardMode =
            (MISSION_MEDAL_AWARD_MODE) mode;
    }
    setTooltip(tooltip);
}


/**
 * @brief Process the Dear ImGui widgets that let the user pick a
 * mission metric's information.
 *
 * @param metricTypeVar Pointer to the variable that holds the performance
 * variable type.
 * @param idxParamVar Pointer to the variable that holds the index parameter.
 * @param targetParamVar Pointer to the variable that holds the match/total
 * amount parameter. If nullptr, target amount widgets will not be used.
 * @param descriptor Descriptor to use for the undo/redo history.
 * @param targetIsMatch Whether the target parameter is a match or a total.
 * Used for frontend text only.
 */
void AreaEditor::processGuiWidgetsMetric(
    MISSION_METRIC* metricTypeVar,
    size_t* idxParamVar, size_t* targetParamVar,
    const string& descriptor, bool targetIsMatch
) {
    //Metric type combobox.
    vector<string> metricTypeNames;
    forIdx(v, game.missionMetricTypes) {
        metricTypeNames.push_back(
            game.missionMetricTypes[v]->getInfo().name
        );
    }
    int metricType = *metricTypeVar;
    if(
        ImGui::Combo(
            "Metric type", &metricType, metricTypeNames, 15
        )
    ) {
        registerChange(descriptor + " type change");
        *metricTypeVar = (MISSION_METRIC) metricType;
        if(targetParamVar) {
            if(game.missionMetricTypes[metricType]->getInfo().hasAutoTarget) {
                *targetParamVar = INVALID;
            } else {
                *targetParamVar = 1;
            }
        }
    }
    setTooltip("What metric to check for.");
    
    MissionMetricType::Info pvInfo =
        game.missionMetricTypes[metricType]->getInfo();
        
    if(!pvInfo.idxParamName.empty()) {
    
        //Metric index param value.
        int number = (int) * idxParamVar;
        number++;
        ImGui::SetNextItemWidth(50);
        if(
            ImGui::DragInt(
                (pvInfo.idxParamName + "##idxParam").c_str(),
                &number, 0.1f, 1, INT_MAX
            )
        ) {
            registerChange(descriptor + " number change");
            number--;
            *idxParamVar = (size_t) number;
        }
        setTooltip(
            pvInfo.idxParamDescription,
            "", WIDGET_EXPLANATION_DRAG
        );
        
    }
    
    if(targetParamVar) {
        bool useManualTarget = false;
        if(!pvInfo.hasAutoTarget) useManualTarget = true;
        else if(*targetParamVar != INVALID) useManualTarget = true;
        
        //Target amount label text.
        ImGui::Text(
            "%s amount:",
            targetIsMatch ? "Match" : "Total"
        );
        
        //Use manual target amount radio.
        if(!pvInfo.hasAutoTarget) {
            ImGui::BeginDisabled();
        }
        ImGui::SameLine();
        if(
            ImGui::RadioButton("Manual", useManualTarget)
        ) {
            registerChange(descriptor + " number change");
            *targetParamVar =
                pvInfo.hasAutoTarget ?
                game.missionMetricTypes[metricType]->getTarget(
                    *idxParamVar, *targetParamVar
                ) :
                1;
        }
        setTooltip(
            "Use a manually-written amount."
        );
        
        //Use automatic target amount radio.
        ImGui::SameLine();
        if(
            ImGui::RadioButton("Auto", !useManualTarget)
        ) {
            registerChange(descriptor + " number change");
            *targetParamVar = INVALID;
        }
        setTooltip(
            "Use the amount automatically determined\n"
            "from the metric, if possible."
        );
        if(!pvInfo.hasAutoTarget) {
            ImGui::EndDisabled();
        }
        
        //Metric target amount param value.
        int targetAmount =
            game.missionMetricTypes[metricType]->getTarget(
                *idxParamVar, *targetParamVar
            );
        ImGui::Indent();
        ImGui::SetNextItemWidth(50);
        if(!useManualTarget) ImGui::BeginDisabled();
        if(
            ImGui::DragInt(
                "Amount",
                &targetAmount, 0.1f, 0, INT_MAX
            )
        ) {
            registerChange(descriptor + " number change");
            *targetParamVar = (size_t) targetAmount;
        }
        setTooltip(
            "Amount to check for.",
            "", WIDGET_EXPLANATION_DRAG
        );
        ImGui::Unindent();
        if(!useManualTarget) ImGui::EndDisabled();
        
    }
}


/**
 * @brief Processes the Dear ImGui widgets regarding a song
 * for this frame.
 *
 * @param songNamePtr Points to the song name.
 * @param widgetLabel Label for the widgets.
 * @param widgetDescription Description for the widget.
 */
void AreaEditor::processGuiWidgetsSong(
    string* songNamePtr, const string& widgetLabel,
    const string& widgetDescription
) {
    //Preview song button.
    bool validSongSelected =
        !songNamePtr->empty() &&
        *songNamePtr != NONE_OPTION;
    bool previewing =
        !previewSong.empty() &&
        previewSong == *songNamePtr;
    bool canPreviewSelectedSong =
        validSongSelected &&
        previewSong != *songNamePtr;
    bool canStopPreviewing =
        previewing &&
        (
            !validSongSelected ||
            previewSong == *songNamePtr
        );
    bool previewButtonValid =
        canPreviewSelectedSong || canStopPreviewing;
        
    if(!previewButtonValid) ImGui::BeginDisabled();
    
    if(
        ImGui::ImageButton(
            "previewSongButton" + widgetLabel,
            canStopPreviewing ?
            editorIcons[EDITOR_ICON_STOP] :
            editorIcons[EDITOR_ICON_PLAY],
            Point(ImGui::GetTextLineHeight())
        )
    ) {
        if(canPreviewSelectedSong) {
            previewSong = *songNamePtr;
            game.audio.setCurrentSong(previewSong);
            previewing = true;
        } else if(canStopPreviewing) {
            game.audio.setCurrentSong(
                game.sysContentNames.sngEditors, false
            );
            previewSong.clear();
            previewing = false;
        }
    }
    
    if(!previewButtonValid) ImGui::EndDisabled();
    
    string previewTooltipStr;
    if(previewing) {
        previewTooltipStr +=
            "Currently previewing the song \"" +
            game.content.songs.list[previewSong].name +
            "\".\n";
    }
    if(canPreviewSelectedSong) {
        previewTooltipStr +=
            "Press here to preview the song \"" +
            game.content.songs.list[*songNamePtr].name +
            "\".";
    } else if(canStopPreviewing) {
        previewTooltipStr +=
            "Press here to stop.";
    } else {
        previewTooltipStr +=
            "If you select a song, you can press here to preview it.";
    }
    setTooltip(previewTooltipStr);
    
    //Song combobox.
    ImGui::SameLine();
    vector<string> songInternals;
    vector<string> songNames;
    songInternals.push_back("");
    songNames.push_back(NONE_OPTION);
    for(auto& s : game.content.songs.list) {
        songInternals.push_back(s.first);
        songNames.push_back(s.second.name);
    }
    string songName = *songNamePtr;
    if(
        ImGui::Combo(
            widgetLabel,
            &songName, songInternals, songNames, 15
        )
    ) {
        registerChange("area song change");
        *songNamePtr = songName;
    }
    setTooltip(widgetDescription);
}
