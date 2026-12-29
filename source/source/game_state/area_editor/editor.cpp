/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * General area editor-related functions.
 */

#include <algorithm>

#include "editor.hpp"

#include "../../core/game.hpp"
#include "../../core/load.hpp"
#include "../../core/misc_functions.hpp"
#include "../../lib/imgui/imgui_impl_allegro5.h"
#include "../../util/allegro_utils.hpp"
#include "../../util/container_utils.hpp"
#include "../../util/general_utils.hpp"
#include "../../util/os_utils.hpp"
#include "../../util/string_utils.hpp"


using std::set;
using std::size_t;
using std::string;
using std::unordered_set;
using std::vector;


namespace AREA_EDITOR {

//Color for blocking sectors in the "show blocking sectors" mode.
const ALLEGRO_COLOR BLOCKING_SECTOR_COLOR = al_map_rgba(100, 32, 32, 192);

//A comfortable distance, useful for many scenarios.
const float COMFY_DIST = 32.0f;

//Radius to use when drawing a cross-section point.
const float CROSS_SECTION_POINT_RADIUS = 8.0f;

//The cursor snap for heavy modes updates these many times a second.
const float CURSOR_SNAP_UPDATE_INTERVAL = 0.05f;

//Scale the debug text by this much.
const float DEBUG_TEXT_SCALE = 1.3f;

//Default reference image tint color.
const ALLEGRO_COLOR DEF_REFERENCE_TINT = mapAlpha(128);

//Color to use for new lines when the user is drawing something.
const ALLEGRO_COLOR DRAWING_NEW_LINE_COLOR = al_map_rgb(64, 255, 64);

//Color to use for existing old lines when the user is drawing something.
const ALLEGRO_COLOR DRAWING_OLD_LINE_COLOR = al_map_rgb(128, 255, 128);

//Amount to pan the camera by when using the keyboard.
const float KEYBOARD_PAN_AMOUNT = 32.0f;

//Maximum number of points that a circle sector can be created with.
const unsigned char MAX_CIRCLE_SECTOR_POINTS = 32;

//Maximum grid interval.
const float MAX_GRID_INTERVAL = 4096;

//Maximum number of texture suggestions.
const size_t MAX_TEXTURE_SUGGESTIONS = 20;

//Text color for various measurement labels in the canvas.
const ALLEGRO_COLOR MEASUREMENT_COLOR = al_map_rgb(64, 255, 64);

//Minimum number of points that a circle sector can be created with.
const unsigned char MIN_CIRCLE_SECTOR_POINTS = 3;

//Minimum grid interval.
const float MIN_GRID_INTERVAL = 2.0;

//Thickness to use when drawing a mob link line.
const float MOB_LINK_THICKNESS = 2.0f;

//How long to tint the new sector's line(s) red for.
const float NEW_SECTOR_ERROR_TINT_DURATION = 1.5f;

//Color for non-blocking sectors in the "show blocking sectors" mode.
const ALLEGRO_COLOR NON_BLOCKING_COLOR = al_map_rgba(64, 160, 64, 192);

//Thickness to use when drawing a path link line.
const float PATH_LINK_THICKNESS = 3.0f;

//Radius to use when drawing a path preview checkpoint.
const float PATH_PREVIEW_CHECKPOINT_RADIUS = 8.0f;

//Only fetch the path these many seconds after the player stops the checkpoints.
const float PATH_PREVIEW_TIMER_DUR = 0.1f;

//Scale the letters on the "points" of various features by this much.
const float POINT_LETTER_TEXT_SCALE = 1.5f;

//Quick previewing lasts this long in total, including the fade out.
const float QUICK_PREVIEW_DURATION = 4.0f;

//Minimum width or height that the reference image can have.
const float REFERENCE_MIN_SIZE = 5.0f;

//Width and height of a reminder icon.
const float REMINDER_SIZE = 32.0f;

//Padding for the transformation widget when manipulating the selection.
const float SELECTION_TW_PADDING = 8.0f;

//Wait this long before letting a new repeat undo operation be saved.
const float UNDO_SAVE_LOCK_DURATION = 1.0f;

//Minimum distance between two vertexes for them to merge.
const float VERTEX_MERGE_RADIUS = 10.0f;

//Maximum zoom level possible in the editor.
const float ZOOM_MAX_LEVEL = 8.0f;

//Minimum zoom level possible in the editor.
const float ZOOM_MIN_LEVEL = 0.01f;

}


/**
 * @brief Constructs a new area editor object.
 */
AreaEditor::AreaEditor() :
    backupTimer(game.options.areaEd.backupInterval),
    loadDialogPicker(this) {
    
    //Misc. things.
    enableFlag(pathPreviewSettings.flags, PATH_FOLLOW_FLAG_IGNORE_OBSTACLES);
    pathPreviewTimer =
    Timer(AREA_EDITOR::PATH_PREVIEW_TIMER_DUR, [this] () {
        pathPreviewDist = calculatePreviewPath();
    });
    
    undoSaveLockTimer =
        Timer(
            AREA_EDITOR::UNDO_SAVE_LOCK_DURATION,
    [this] () {undoSaveLockOperation.clear();}
        );
        
    if(game.options.areaEd.backupInterval > 0) {
        backupTimer =
            Timer(
                game.options.areaEd.backupInterval,
        [this] () {saveBackup();}
            );
    }
    
    zoomMaxLevel = AREA_EDITOR::ZOOM_MAX_LEVEL;
    zoomMinLevel = AREA_EDITOR::ZOOM_MIN_LEVEL;
    
    //Register commands.
    auto registerCmd =
    [this] (void (AreaEditor::* func)(float), const string& name) {
        commands.push_back(
            Command(std::bind(func, this, std::placeholders::_1), name)
        );
    };
    
    registerCmd(&AreaEditor::circleSectorCmd, "circle_sector");
    registerCmd(&AreaEditor::copyPropertiesCmd, "copy_properties");
    registerCmd(&AreaEditor::deleteAreaCmd, "delete_area");
    registerCmd(&AreaEditor::deleteCmd, "delete");
    registerCmd(&AreaEditor::deleteDecalCmd, "delete_decal");
    registerCmd(&AreaEditor::deleteEdgeCmd, "delete_edge");
    registerCmd(&AreaEditor::deleteTreeShadowCmd, "delete_tree_shadow");
    registerCmd(&AreaEditor::duplicateMobsCmd, "duplicate_mobs");
    registerCmd(
        &AreaEditor::gridIntervalDecreaseCmd, "grid_interval_decrease"
    );
    registerCmd(
        &AreaEditor::gridIntervalIncreaseCmd, "grid_interval_increase"
    );
    registerCmd(&AreaEditor::layoutDrawingCmd, "layout_drawing");
    registerCmd(&AreaEditor::loadCmd, "load");
    registerCmd(&AreaEditor::addNewDecalCmd, "add_new_decal");
    registerCmd(&AreaEditor::addNewMobCmd, "add_new_mob");
    registerCmd(&AreaEditor::addNewPathCmd, "add_new_path");
    registerCmd(&AreaEditor::addNewRegionCmd, "add_new_region");
    registerCmd(&AreaEditor::addNewTreeShadowCmd, "add_new_tree_shadow");
    registerCmd(&AreaEditor::pastePropertiesCmd, "paste_properties");
    registerCmd(&AreaEditor::pasteTextureCmd, "paste_texture");
    registerCmd(&AreaEditor::quickPlayCmd, "quick_play");
    registerCmd(&AreaEditor::quitCmd, "quit");
    registerCmd(&AreaEditor::redoCmd, "redo");
    registerCmd(&AreaEditor::referenceToggleCmd, "reference_toggle");
    registerCmd(&AreaEditor::reloadCmd, "reload");
    registerCmd(&AreaEditor::saveCmd, "save");
    registerCmd(&AreaEditor::selectAllCmd, "select_all");
    registerCmd(&AreaEditor::selectionFilterCmd, "selection_filter");
    registerCmd(&AreaEditor::snapModeCmd, "snap_mode");
    registerCmd(&AreaEditor::undoCmd, "undo");
    registerCmd(&AreaEditor::zoomAndPosResetCmd, "zoom_and_pos_reset");
    registerCmd(&AreaEditor::zoomEverythingCmd, "zoom_everything");
    registerCmd(&AreaEditor::zoomInCmd, "zoom_in");
    registerCmd(&AreaEditor::zoomOutCmd, "zoom_out");
    
    //Setup the selection managers.
    vertexSelection.onGetInfo =
    [this] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        *outCenter = v2p(game.curArea->vertexes[idx]);
        *outSize = Point();
        *outAngle = 0.0f;
    };
    vertexSelection.onSetInfo =
        [this] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
        game.curArea->vertexes[idx]->x = newCenter.x;
        game.curArea->vertexes[idx]->y = newCenter.y;
    };
    vertexSelection.onGetTotal =
    [this] () {
        return game.curArea->vertexes.size();
    };
    vertexSelection.onIsEligible =
    [this] (size_t idx) {
        return state == EDITOR_STATE_LAYOUT;
    };
    vertexSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    vertexSelection.onCheckUnderCursor =
    [this] (size_t idx, const Point & cursorPos) {
        return game.curArea->vertexes[idx] == highlightedVertex;
    };
    vertexSelection.itemsAreRectangular = true;
    vertexSelection.itemsCanResize = false;
    vertexSelection.itemsCanRotate = false;
    vertexSelection.itemPadding = AREA_EDITOR::SELECTION_TW_PADDING;
    
    edgeSelection.onGetInfo =
    [this] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        Edge* ePtr = game.curArea->edges[idx];
        Point v1 = v2p(ePtr->vertexes[0]);
        Point v2 = v2p(ePtr->vertexes[1]);
        *outCenter = (v1 + v2) / 2.0f;
        *outSize =
            Point(Distance(v1, v2).toFloat(), 0.0f);
        *outAngle = getAngle(v1, v2);
    };
    edgeSelection.onSetInfo =
        [this] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
    };
    edgeSelection.onGetTotal =
    [this] () {
        return game.curArea->edges.size();
    };
    edgeSelection.onIsEligible =
    [this] (size_t idx) {
        return
            state == EDITOR_STATE_LAYOUT &&
            (
                selectionFilter == SELECTION_FILTER_EDGES ||
                selectionFilter == SELECTION_FILTER_SECTORS
            );
    };
    edgeSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    edgeSelection.onCheckUnderCursor =
    [this] (size_t idx, const Point & cursorPos) {
        return game.curArea->edges[idx] == highlightedEdge;
    };
    edgeSelection.itemsAreRectangular = true;
    edgeSelection.itemsCanResize = false;
    edgeSelection.itemsCanRotate = true;
    edgeSelection.disableChanges = true;
    
    sectorSelection.onGetInfo =
    [this] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        Sector* sPtr = game.curArea->sectors[idx];
        sPtr->calculateBoundingBox();
        Rect rect = rectCornersToRect(sPtr->bBox);
        *outCenter = rect.center;
        *outSize = rect.size;
        *outAngle = 0.0f;
    };
    sectorSelection.onSetInfo =
        [this] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
    };
    sectorSelection.onGetTotal =
    [this] () {
        return game.curArea->sectors.size();
    };
    sectorSelection.onIsEligible =
    [this] (size_t idx) {
        return
            state == EDITOR_STATE_LAYOUT &&
            selectionFilter == SELECTION_FILTER_SECTORS;
    };
    sectorSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    sectorSelection.onCheckUnderCursor =
    [this] (size_t idx, const Point & cursorPos) {
        return game.curArea->sectors[idx] == highlightedSector;
    };
    sectorSelection.itemsAreRectangular = true;
    sectorSelection.itemsCanResize = false;
    sectorSelection.itemsCanRotate = false;
    sectorSelection.disableChanges = true;
    
    mobSelection.onGetInfo =
    [this] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        *outCenter = game.curArea->mobGenerators[idx]->center;
        *outSize = getMobGenRadius(game.curArea->mobGenerators[idx]) * 2.0f;
        *outAngle = 0.0f;
    };
    mobSelection.onSetInfo =
        [this] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
        game.curArea->mobGenerators[idx]->center = newCenter;
    };
    mobSelection.onGetTotal =
    [this] () {
        return game.curArea->mobGenerators.size();
    };
    mobSelection.onIsEligible =
    [this] (size_t idx) {
        return state == EDITOR_STATE_MOBS;
    };
    mobSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    mobSelection.onCheckUnderCursor =
    [this] (size_t idx, const Point & cursorPos) {
        return game.curArea->mobGenerators[idx] == highlightedMob;
    };
    mobSelection.itemsAreRectangular = false;
    mobSelection.itemsCanResize = false;
    mobSelection.itemsCanRotate = false;
    
    pathStopSelection.onGetInfo =
    [this] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        *outCenter = game.curArea->pathStops[idx]->center;
        *outSize = Point(game.curArea->pathStops[idx]->radius * 2.0f);
        *outAngle = 0.0f;
    };
    pathStopSelection.onSetInfo =
        [this] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
        game.curArea->pathStops[idx]->center = newCenter;
        game.curArea->pathStops[idx]->radius = newSize.x / 2.0f;
    };
    pathStopSelection.onGetTotal =
    [this] () {
        return game.curArea->pathStops.size();
    };
    pathStopSelection.onIsEligible =
    [this] (size_t idx) {
        return state == EDITOR_STATE_PATHS;
    };
    pathStopSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    pathStopSelection.onCheckUnderCursor =
    [this] (size_t idx, const Point & cursorPos) {
        return game.curArea->pathStops[idx] == highlightedPathStop;
    };
    pathStopSelection.itemsAreRectangular = false;
    pathStopSelection.itemsCanResize = false;
    pathStopSelection.itemsCanRotate = false;
    
    pathLinkSelection.onGetInfo =
    [this] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        EditorPathLink* elPtr = &game.curArea->editorPathLinks[idx];
        PathStop* s1 = elPtr->link1->startPtr;
        PathStop* s2 = elPtr->link1->endPtr;
        Point p1 = s1->center;
        Point p2 = s2->center;
        *outAngle = getAngle(p1, p2);
        Point offset = p1;
        //Transform both points so that p1 is at the origin,
        //and p2 is to its right. Then shrink by the stop radii.
        p1 = p1 - offset;
        p2 = p2 - offset;
        p2 = rotatePoint(p2, -(*outAngle));
        p1.x += s1->radius;
        p2.x -= s2->radius;
        //Transform them back.
        p1 = rotatePoint(p1, (*outAngle));
        p2 = rotatePoint(p2, (*outAngle));
        p1 = p1 + offset;
        p2 = p2 + offset;
        *outCenter = (p1 + p2) / 2.0f;
        *outSize =
            Point(Distance(p1, p2).toFloat(), 0.0f);
    };
    pathLinkSelection.onSetInfo =
        [this] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
    };
    pathLinkSelection.onGetTotal =
    [this] () {
        return game.curArea->editorPathLinks.size();
    };
    pathLinkSelection.onIsEligible =
    [this] (size_t idx) {
        return state == EDITOR_STATE_PATHS;
    };
    pathLinkSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    pathLinkSelection.onCheckUnderCursor =
    [this] (size_t idx, const Point & cursorPos) {
        return &game.curArea->editorPathLinks[idx] == highlightedEditorPathLink;
    };
    pathLinkSelection.itemsAreRectangular = true;
    pathLinkSelection.itemsCanResize = false;
    pathLinkSelection.itemsCanRotate = true;
    pathLinkSelection.disableChanges = true;
    pathLinkSelection.itemPadding = AREA_EDITOR::SELECTION_TW_PADDING;
    
    decalSelection.onGetInfo =
    [this] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        *outCenter = game.curArea->decals[idx]->pose.pos;
        *outSize = game.curArea->decals[idx]->pose.size;
        *outAngle = game.curArea->decals[idx]->pose.angle;
    };
    decalSelection.onSetInfo =
        [this] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
        game.curArea->decals[idx]->pose.pos = newCenter;
        game.curArea->decals[idx]->pose.size = newSize;
        game.curArea->decals[idx]->pose.angle = newAngle;
    };
    decalSelection.onGetTotal =
    [this] () {
        return game.curArea->decals.size();
    };
    decalSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    decalSelection.onIsEligible =
    [this] (size_t idx) {
        return state == EDITOR_STATE_DETAILS;
    };
    decalSelection.itemsAreRectangular = true;
    decalSelection.itemsCanResize = true;
    decalSelection.itemsCanRotate = true;
    
    shadowSelection.onGetInfo =
    [this] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        *outCenter = game.curArea->treeShadows[idx]->pose.pos;
        *outSize = game.curArea->treeShadows[idx]->pose.size;
        *outAngle = game.curArea->treeShadows[idx]->pose.angle;
    };
    shadowSelection.onSetInfo =
        [this] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
        game.curArea->treeShadows[idx]->pose.pos = newCenter;
        game.curArea->treeShadows[idx]->pose.size = newSize;
        game.curArea->treeShadows[idx]->pose.angle = newAngle;
    };
    shadowSelection.onGetTotal =
    [this] () {
        return game.curArea->treeShadows.size();
    };
    shadowSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    shadowSelection.onIsEligible =
    [this] (size_t idx) {
        return state == EDITOR_STATE_DETAILS;
    };
    shadowSelection.itemsAreRectangular = true;
    shadowSelection.itemsCanResize = true;
    shadowSelection.itemsCanRotate = true;
    
    regionSelection.onGetInfo =
    [this] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        *outCenter = game.curArea->regions[idx]->pose.pos;
        *outSize = game.curArea->regions[idx]->pose.size;
        *outAngle = game.curArea->regions[idx]->pose.angle;
    };
    regionSelection.onSetInfo =
        [this] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
        game.curArea->regions[idx]->pose.pos = newCenter;
        game.curArea->regions[idx]->pose.size = newSize;
        game.curArea->regions[idx]->pose.angle = newAngle;
    };
    regionSelection.onGetTotal =
    [this] () {
        return game.curArea->regions.size();
    };
    regionSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    regionSelection.onIsEligible =
    [this] (size_t idx) {
        return state == EDITOR_STATE_GAMEPLAY;
    };
    regionSelection.itemsAreRectangular = true;
    regionSelection.itemsCanResize = true;
    regionSelection.itemsCanRotate = true;
    
    reminderSelection.onGetInfo =
    [] (size_t idx, Point * outCenter, Point * outSize, float * outAngle) {
        *outCenter = game.curArea->reminders[idx].center;
        *outSize = AREA_EDITOR::REMINDER_SIZE;
        *outAngle = 0.0f;
    };
    reminderSelection.onSetInfo =
        [] (
            size_t idx, const Point & newCenter,
            const Point & newSize, Angle newAngle
    ) {
        game.curArea->reminders[idx].center = newCenter;
    };
    reminderSelection.onGetTotal =
    [] () {
        return game.curArea->reminders.size();
    };
    reminderSelection.onSelectionChanged =
    [this] () {
        setSelectionStatusText();
    };
    reminderSelection.itemsAreRectangular = true;
    reminderSelection.itemsCanResize = false;
    reminderSelection.itemsCanRotate = false;
    
    //Setup the selection controllers.
    layoutSelCtrl.managers.push_back(&vertexSelection);
    layoutSelCtrl.managers.push_back(&edgeSelection);
    layoutSelCtrl.managers.push_back(&sectorSelection);
    layoutSelCtrl.onSnapPoint =
    [this] (const Point & p) { return snapPoint(p, true); };
    layoutSelCtrl.twTransformRule = SelectionController::OP_RULE_MULTIPLE_ITEMS;
    layoutSelCtrl.dragMoveRule = SelectionController::OP_RULE_ALWAYS;
    layoutSelCtrl.overlapsCycle = false;
    layoutSelCtrl.clickingSelectedUnselectsOthers = false;
    layoutSelCtrl.allowSelectionRotation = true;
    
    mobsSelCtrl.managers.push_back(&mobSelection);
    mobsSelCtrl.onSnapPoint =
    [this] (const Point & p) { return snapPoint(p); };
    mobsSelCtrl.twTransformRule = SelectionController::OP_RULE_MULTIPLE_ITEMS;
    mobsSelCtrl.dragMoveRule = SelectionController::OP_RULE_ALWAYS;
    mobsSelCtrl.overlapsCycle = true;
    mobsSelCtrl.clickingSelectedUnselectsOthers = false;
    mobsSelCtrl.allowSelectionRotation = true;
    
    pathsSelCtrl.managers.push_back(&pathStopSelection);
    pathsSelCtrl.managers.push_back(&pathLinkSelection);
    pathsSelCtrl.onSnapPoint =
    [this] (const Point & p) { return snapPoint(p); };
    pathsSelCtrl.twTransformRule = SelectionController::OP_RULE_MULTIPLE_ITEMS;
    pathsSelCtrl.dragMoveRule = SelectionController::OP_RULE_ALWAYS;
    pathsSelCtrl.overlapsCycle = true;
    pathsSelCtrl.clickingSelectedUnselectsOthers = false;
    pathsSelCtrl.allowSelectionRotation = true;
    
    decalsSelCtrl.managers.push_back(&decalSelection);
    decalsSelCtrl.onSnapPoint =
    [this] (const Point & p) { return snapPoint(p); };
    decalsSelCtrl.twTransformRule = SelectionController::OP_RULE_ALWAYS;
    decalsSelCtrl.dragMoveRule = SelectionController::OP_RULE_NEVER;
    decalsSelCtrl.overlapsCycle = true;
    decalsSelCtrl.clickingSelectedUnselectsOthers = false;
    decalsSelCtrl.allowSelectionRotation = false;
    
    shadowsSelCtrl.managers.push_back(&shadowSelection);
    shadowsSelCtrl.onSnapPoint =
    [this] (const Point & p) { return snapPoint(p); };
    shadowsSelCtrl.twTransformRule = SelectionController::OP_RULE_ALWAYS;
    shadowsSelCtrl.dragMoveRule = SelectionController::OP_RULE_NEVER;
    shadowsSelCtrl.overlapsCycle = true;
    shadowsSelCtrl.clickingSelectedUnselectsOthers = false;
    shadowsSelCtrl.allowSelectionRotation = false;
    
    gameplaySelCtrl.managers.push_back(&regionSelection);
    gameplaySelCtrl.onSnapPoint =
    [this] (const Point & p) { return snapPoint(p); };
    gameplaySelCtrl.twTransformRule = SelectionController::OP_RULE_ALWAYS;
    gameplaySelCtrl.dragMoveRule = SelectionController::OP_RULE_NEVER;
    gameplaySelCtrl.overlapsCycle = true;
    gameplaySelCtrl.clickingSelectedUnselectsOthers = false;
    gameplaySelCtrl.allowSelectionRotation = false;
    
    reviewSelCtrl.managers.push_back(&reminderSelection);
    reviewSelCtrl.onSnapPoint =
    [this] (const Point & p) { return snapPoint(p); };
    reviewSelCtrl.twTransformRule = SelectionController::OP_RULE_MULTIPLE_ITEMS;
    reviewSelCtrl.dragMoveRule = SelectionController::OP_RULE_ALWAYS;
    reviewSelCtrl.overlapsCycle = true;
    reviewSelCtrl.clickingSelectedUnselectsOthers = false;
    reviewSelCtrl.allowSelectionRotation = true;
    
    selectionControllers.push_back(&layoutSelCtrl);
    selectionControllers.push_back(&mobsSelCtrl);
    selectionControllers.push_back(&pathsSelCtrl);
    selectionControllers.push_back(&decalsSelCtrl);
    selectionControllers.push_back(&shadowsSelCtrl);
    selectionControllers.push_back(&gameplaySelCtrl);
    selectionControllers.push_back(&reviewSelCtrl);
}


/**
 * @brief Code to run for the new decal command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::addNewDecalCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isSelectionIdle()) {
        return;
    }
    
    if(subState == EDITOR_SUB_STATE_NEW_DECAL) {
        return;
    }
    
    clearSelections();
    setStatus("Use the canvas to place a new decal.");
    subState = EDITOR_SUB_STATE_NEW_DECAL;
}


/**
 * @brief Code to run for the new mob command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::addNewMobCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isSelectionIdle()) {
        return;
    }
    
    if(
        subState == EDITOR_SUB_STATE_NEW_MOB ||
        subState == EDITOR_SUB_STATE_DUPLICATE_MOB ||
        subState == EDITOR_SUB_STATE_STORE_MOB_INSIDE ||
        subState == EDITOR_SUB_STATE_NEW_MOB_LINK ||
        subState == EDITOR_SUB_STATE_DEL_MOB_LINK
    ) {
        return;
    }
    
    clearSelections();
    setStatus("Use the canvas to place a new object.");
    subState = EDITOR_SUB_STATE_NEW_MOB;
}


/**
 * @brief Creates a new mob where the mouse cursor is and adds it to the area.
 *
 * @return The new mob.
 */
MobGen* AreaEditor::addNewMobUnderCursor() {
    registerChange("object creation");
    subState = EDITOR_SUB_STATE_NONE;
    Point hotspot = snapPoint(game.editorsView.mouseCursorWorldPos);
    
    if(lastMobCustomCatName.empty()) {
        lastMobCustomCatName =
            game.config.pikmin.order[0]->customCategoryName;
        lastMobType =
            game.config.pikmin.order[0];
    }
    
    MobGen* newMob = new MobGen(hotspot, lastMobType);
    game.curArea->mobGenerators.push_back(newMob);
    
    mobSelection.setSingle(game.curArea->mobGenerators.size() - 1);
    
    setStatus("Created object.");
    return newMob;
}


/**
 * @brief Code to run for the new path command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::addNewPathCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isSelectionIdle()) {
        return;
    }
    
    if(subState == EDITOR_SUB_STATE_PATH_DRAWING) {
        return;
    }
    
    clearSelections();
    pathDrawingStop1 = nullptr;
    setStatus("Use the canvas to draw a path.");
    subState = EDITOR_SUB_STATE_PATH_DRAWING;
}


/**
 * @brief Code to run for the new region command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::addNewRegionCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isSelectionIdle()) {
        return;
    }
    
    clearSelections();
    registerChange("region creation");
    AreaRegion* newRegion = new AreaRegion();
    newRegion->pose.size = MISSION::EXIT_MIN_SIZE;
    size_t selectedRegionIdx = regionSelection.getFirstItemIdx();
    selectedRegionIdx =
        insertInVector(game.curArea->regions, selectedRegionIdx, newRegion);
    regionSelection.setSingle(selectedRegionIdx);
    setStatus("Created region #" + i2s(selectedRegionIdx + 1) + ".");
}


/**
 * @brief Code to run for the new reminder command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::addNewReminderCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isSelectionIdle()) {
        return;
    }
    
    clearSelections();
    registerChange("reminder creation");
    AreaMakerReminder newReminder;
    game.curArea->reminders.push_back(newReminder);
    reminderSelection.setSingle(game.curArea->reminders.size() - 1);
    setStatus("Created reminder #" + i2s(game.curArea->reminders.size()) + ".");
}


/**
 * @brief Code to run for the new tree shadow command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::addNewTreeShadowCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isSelectionIdle()) {
        return;
    }
    
    if(subState == EDITOR_SUB_STATE_NEW_SHADOW) {
        return;
    }
    
    clearSelections();
    setStatus("Use the canvas to place a new tree shadow.");
    subState = EDITOR_SUB_STATE_NEW_SHADOW;
}


/**
 * @brief Calculates what the day speed should be, taking into account
 * the specified start day time, end day time, and mission duration.
 *
 * @param dayStartMin Day start time, in minutes.
 * @param dayEndMin Day end time, in minutes.
 * @param missionMin Mission duration, in minutes.
 * @return The day speed.
 */
float AreaEditor::calculateDaySpeed(
    float dayStartMin, float dayEndMin, float missionMin
) {
    if(missionMin == 0.0f) return 0.0f;
    float auxDayEndMin = dayEndMin;
    if(dayEndMin < dayStartMin) {
        auxDayEndMin += 24 * 60;
    }
    return (auxDayEndMin - dayStartMin) / missionMin;
}


/**
 * @brief Cancels the circular sector creation operation and returns to normal.
 */
void AreaEditor::cancelCircleSector() {
    clearCircleSector();
    subState = EDITOR_SUB_STATE_NONE;
    setStatus();
}


/**
 * @brief Cancels the edge drawing operation and returns to normal.
 */
void AreaEditor::cancelLayoutDrawing() {
    clearLayoutDrawing();
    subState = EDITOR_SUB_STATE_NONE;
    setStatus();
}


/**
 * @brief Cancels the vertex moving operation.
 */
void AreaEditor::cancelLayoutMoving() {
    const set<size_t>& selectedVertexes = vertexSelection.getItemIdxs();
    for(size_t vIdx : selectedVertexes) {
        Vertex* vPtr = game.curArea->vertexes[vIdx];
        Vertex* oldVPtr = preMoveAreaData->vertexes[vIdx];
        vPtr->x = oldVPtr->x;
        vPtr->y = oldVPtr->y;
    }
    clearLayoutMoving();
}


/**
 * @brief Changes to a new state, cleaning up whatever is needed.
 *
 * @param newState The new state.
 */
void AreaEditor::changeState(const EDITOR_STATE newState) {
    clearSelections();
    state = newState;
    subState = EDITOR_SUB_STATE_NONE;
    setStatus();
    disableAllSelectionControllers(true);
    
    switch(newState) {
    case EDITOR_STATE_LAYOUT: {
        layoutSelCtrl.enable(true);
        break;
    } case EDITOR_STATE_MOBS: {
        mobsSelCtrl.enable(true);
        break;
    } case EDITOR_STATE_PATHS: {
        pathsSelCtrl.enable(true);
        break;
    } case EDITOR_STATE_DETAILS: {
        break;
    } case EDITOR_STATE_GAMEPLAY: {
        gameplaySelCtrl.enable(true);
        break;
    } case EDITOR_STATE_REVIEW: {
        reviewSelCtrl.enable(true);
        break;
    } default: {
        break;
    }
    }
}


/**
 * @brief Code to run for the circle sector command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::circleSectorCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isSelectionIdle()) {
        return;
    }
    
    if(
        subState == EDITOR_SUB_STATE_DRAWING ||
        subState == EDITOR_SUB_STATE_CIRCLE_SECTOR
    ) {
        return;
    }
    
    if(
        !game.curArea->problems.nonSimples.empty() ||
        !game.curArea->problems.loneEdges.empty()
    ) {
        setStatus(
            "Please fix any broken sectors or edges before trying to make "
            "a new sector!",
            true
        );
        return;
    }
    
    clearSelections();
    clearCircleSector();
    setStatus("Use the canvas to place a circular sector.");
    subState = EDITOR_SUB_STATE_CIRCLE_SECTOR;
}


/**
 * @brief Clears the data about the circular sector creation.
 */
void AreaEditor::clearCircleSector() {
    newCircleSectorStep = 0;
    newCircleSectorPoints.clear();
}


/**
 * @brief Clears the currently loaded area data.
 */
void AreaEditor::clearCurrentArea() {
    referenceFilePath.clear();
    updateReference();
    clearSelections();
    clearCircleSector();
    clearLayoutDrawing();
    clearLayoutMoving();
    clearProblems();
    
    clearAreaTextures();
    
    if(game.curArea) {
        forIdx(d, game.curArea->decals) {
            game.content.bitmaps.list.free(
                game.curArea->decals[d]->bmpName
            );
        }
        forIdx(s, game.curArea->treeShadows) {
            game.content.bitmaps.list.free(
                game.curArea->treeShadows[s]->bmpName
            );
        }
    }
    
    game.editorsView.cam.setPos(Point());
    game.editorsView.cam.setZoom(1.0f);
    showCrossSection = false;
    showCrossSectionGrid = false;
    showBlockingSectors = false;
    showPathPreview = false;
    pathPreview.clear();
    //LARGE_FLOAT means they were never given a previous position.
    pathPreviewCheckpoints[0] = Point(LARGE_FLOAT);
    pathPreviewCheckpoints[1] = Point(LARGE_FLOAT);
    crossSectionCheckpoints[0] = Point(LARGE_FLOAT);
    crossSectionCheckpoints[1] = Point(LARGE_FLOAT);
    
    clearTextureSuggestions();
    
    game.content.unloadCurrentArea(CONTENT_LOAD_LEVEL_EDITOR);
    
    changesMgr.reset();
    backupTimer.start(game.options.areaEd.backupInterval);
    
    thumbnailNeedsSaving = false;
    thumbnailBackupNeedsSaving = false;
    
    subState = EDITOR_SUB_STATE_NONE;
    state = EDITOR_STATE_MAIN;
}


/**
 * @brief Clears the data about the layout drawing.
 */
void AreaEditor::clearLayoutDrawing() {
    drawingNodes.clear();
    drawingLineResult = DRAWING_LINE_RESULT_OK;
    sectorSplitInfo.uselessSplitPart2Checkpoint = INVALID;
}


/**
 * @brief Clears the data about the layout moving.
 */
void AreaEditor::clearLayoutMoving() {
    if(preMoveAreaData) {
        forgetPreparedState(preMoveAreaData);
        preMoveAreaData = nullptr;
    }
    clearSelections();
    moving = false;
}


/**
 * @brief Clears the data about the current problems, if any.
 */
void AreaEditor::clearProblems() {
    problemType = EPT_NONE_YET;
    problemTitle.clear();
    problemDescription.clear();
    
    problemDecalPtr = nullptr;
    problemEdgeIntersection.e1 = nullptr;
    problemEdgeIntersection.e2 = nullptr;
    problemMobPtr = nullptr;
    problemPathStopPtr = nullptr;
    problemSectorPtr = nullptr;
    problemShadowPtr = nullptr;
    problemVertexPtr = nullptr;
}


/**
 * @brief Clears the list of texture suggestions. This frees up the bitmaps.
 */
void AreaEditor::clearTextureSuggestions() {
    forIdx(s, textureSuggestions) {
        textureSuggestions[s].destroy();
    }
    textureSuggestions.clear();
}


/**
 * @brief Clears the undo history, deleting the memory allocated for them.
 */
void AreaEditor::clearUndoHistory() {
    forIdx(h, undoHistory) {
        delete undoHistory[h].first;
    }
    undoHistory.clear();
    forIdx(h, redoHistory) {
        delete redoHistory[h].first;
    }
    redoHistory.clear();
}


/**
 * @brief Code to run when the area picker is closed.
 */
void AreaEditor::closeLoadDialog() {
    if(manifest.internalName.empty() && dialogs.size() == 1) {
        //If nothing got loaded, we can't return to the editor proper.
        //Quit out, since most of the time that's the user's intent. (e.g.
        //they entered the editor and want to leave without doing anything.)
        //Also make sure no other dialogs are trying to show up, like the load
        //failed dialog.
        leave();
    }
}


/**
 * @brief Code to run when the options dialog is closed.
 */
void AreaEditor::closeOptionsDialog() {
    saveOptions(true);
}


/**
 * @brief Code to run for the copy properties command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::copyPropertiesCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    switch(state) {
    case EDITOR_STATE_LAYOUT: {
        if(sectorSelection.hasAny()) {
            copySectorProperties();
        } else {
            copyEdgeProperties();
        }
        break;
    } case EDITOR_STATE_MOBS: {
        copyMobProperties();
        break;
    } case EDITOR_STATE_PATHS: {
        copyPathLinkProperties();
        break;
    }
    }
}


/**
 * @brief Creates a new empty area to work on.
 * This does not create it in the disk.
 *
 * @param requestedAreaPath Path to the requested area's folder.
 */
void AreaEditor::createArea(const string& requestedAreaPath) {
    //Setup.
    setupForNewAreaPre();
    changesMgr.markAsNonExistent();
    
    //Basic area data.
    game.curArea = new Area();
    game.content.areas.pathToManifest(
        requestedAreaPath, &manifest, &game.curArea->type
    );
    game.curArea->manifest = &manifest;
    game.curArea->userDataPath =
        FOLDER_PATHS_FROM_ROOT::AREA_USER_DATA + "/" +
        manifest.pack + "/" +
        (
            game.curArea->type == AREA_TYPE_SIMPLE ?
            FOLDER_NAMES::SIMPLE_AREAS :
            FOLDER_NAMES::MISSION_AREAS
        ) + "/" +
        manifest.internalName;
        
    //Create a sector for it.
    clearLayoutDrawing();
    float r = AREA_EDITOR::COMFY_DIST * 10;
    
    LayoutDrawingNode n;
    n.rawSpot = Point(-r, -r);
    n.snappedSpot = n.rawSpot;
    drawingNodes.push_back(n);
    
    n.rawSpot = Point(r, -r);
    n.snappedSpot = n.rawSpot;
    drawingNodes.push_back(n);
    
    n.rawSpot = Point(r, r);
    n.snappedSpot = n.rawSpot;
    drawingNodes.push_back(n);
    
    n.rawSpot = Point(-r, r);
    n.snappedSpot = n.rawSpot;
    drawingNodes.push_back(n);
    
    finishNewSectorDrawing();
    
    clearSelections();
    
    //Give a texture to give to this sector.
    string textureToUse = findGoodFirstTexture();
    if(!textureToUse.empty()) {
        updateSectorTexture(game.curArea->sectors[0], textureToUse);
        updateTextureSuggestions(textureToUse);
    }
    
    //Now add a leader. The first available.
    game.curArea->mobGenerators.push_back(
        new MobGen(Point(), game.config.leaders.order[0], 0, "")
    );
    
    //Finish up.
    setupForNewAreaPost();
    updateHistory(game.options.areaEd.history, manifest, "");
    
    setStatus(
        "Created area \"" + manifest.internalName + "\" successfully."
    );
}


/**
 * @brief Creates vertexes based on the edge drawing the user has just made,
 * and adds them to the area.
 *
 * Drawing nodes that are already on vertexes don't count, but the other ones
 * either create edge splits, or create simple vertexes inside a sector.
 */
void AreaEditor::createDrawingVertexes() {
    forIdx(n, drawingNodes) {
        LayoutDrawingNode* nPtr = &drawingNodes[n];
        if(nPtr->onVertex) continue;
        Vertex* newVertex = nullptr;
        
        if(nPtr->onEdge) {
            newVertex = splitEdge(nPtr->onEdge, nPtr->snappedSpot);
            
            //The split created new edges, so let's check future nodes
            //and update them, since they could've landed on new edges.
            for(size_t n2 = n; n2 < drawingNodes.size(); n2++) {
                if(drawingNodes[n2].onEdge == nPtr->onEdge) {
                    drawingNodes[n2].onEdge =
                        getEdgeUnderPoint(drawingNodes[n2].snappedSpot);
                }
            }
        } else {
            newVertex = game.curArea->addNewVertex();
            newVertex->x = nPtr->snappedSpot.x;
            newVertex->y = nPtr->snappedSpot.y;
            nPtr->isNewVertex = true;
        }
        
        nPtr->onVertex = newVertex;
    }
}


/**
 * @brief Code to run for the delete current area command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::deleteAreaCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    openDialog(
        "Delete area?",
        std::bind(&AreaEditor::processGuiDialogDeleteArea, this)
    );
    dialogs.back()->customSize = Point(600, 0);
}


/**
 * @brief Code to run for the delete command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::deleteCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    switch(state) {
    case EDITOR_STATE_LAYOUT: {
        deleteEdgeCmd(1.0f);
        break;
    } case EDITOR_STATE_MOBS: {
        deleteMobCmd(1.0f);
        break;
    } case EDITOR_STATE_PATHS: {
        deletePathCmd(1.0f);
        break;
    } case EDITOR_STATE_DETAILS: {
        switch(detailsMode) {
        case DETAILS_MODE_DATA: {
            break;
        } case DETAILS_MODE_DECALS: {
            deleteDecalCmd(1.0f);
            break;
        } case DETAILS_MODE_SHADOWS: {
            deleteTreeShadowCmd(1.0f);
            break;
        }
        }
        break;
    } case EDITOR_STATE_REVIEW: {
        deleteReminderCmd(1.0f);
        break;
    }
    }
}


/**
 * @brief Deletes the current area.
 */
void AreaEditor::deleteCurrentArea() {
    string origInternalName = manifest.internalName;
    bool goToLoadDialog = true;
    bool success = false;
    string messageBoxText;
    
    //Start by deleting the user data, if any.
    vector<string> nonImportantFiles;
    nonImportantFiles.push_back(FILE_NAMES::AREA_MAIN_DATA);
    nonImportantFiles.push_back(FILE_NAMES::AREA_GEOMETRY);
    nonImportantFiles.push_back(FILE_NAMES::AREA_REFERENCE_CONFIG);
    wipeFolder(
        game.curArea->userDataPath,
        nonImportantFiles
    );
    
    if(!changesMgr.existsOnDisk()) {
        //If the area doesn't exist in the disk, since it was never
        //saved, then there's nothing to delete.
        success = true;
        goToLoadDialog = true;
        
    } else {
        //Delete the actual area data.
        nonImportantFiles.clear();
        nonImportantFiles.push_back(FILE_NAMES::AREA_MAIN_DATA);
        nonImportantFiles.push_back(FILE_NAMES::AREA_GEOMETRY);
        FS_DELETE_RESULT result =
            wipeFolder(
                manifest.path,
                nonImportantFiles
            );
            
        switch(result) {
        case FS_DELETE_RESULT_OK: {
            success = true;
            goToLoadDialog = true;
            break;
        } case FS_DELETE_RESULT_NOT_FOUND: {
            success = false;
            messageBoxText =
                "Could not delete area folder \"" + manifest.path +
                "\"! The folder was not found!";
            goToLoadDialog = false;
            break;
        } case FS_DELETE_RESULT_HAS_IMPORTANT: {
            success = true;
            messageBoxText =
                "The area \"" + manifest.path + "\" was deleted "
                "successfully, but the folder still has user files, which "
                "have not been deleted.";
            goToLoadDialog = true;
            break;
        } case FS_DELETE_RESULT_DELETE_ERROR: {
            success = false;
            messageBoxText =
                "Could not delete area folder \"" + manifest.path +
                "\"! Something went wrong. Please make sure there are enough "
                "permissions to delete the folder and try again.";
            goToLoadDialog = false;
            break;
        }
        }
        
    }
    
    //This code will be run after everything is done, be it after the standard
    //procedure, or after the user hits OK on the message box.
    const auto finishUp = [this, goToLoadDialog] () {
        if(goToLoadDialog) {
            setupForNewAreaPre();
            openLoadDialog();
        }
    };
    
    //Update the status bar.
    if(success) {
        setStatus(
            "Deleted area \"" + origInternalName + "\" successfully."
        );
    } else {
        setStatus(
            "Area \"" + origInternalName + "\" deletion failed!", true
        );
    }
    
    //If there's something to tell the user, tell them.
    if(messageBoxText.empty()) {
        finishUp();
    } else {
        openMessageDialog(
            "Area deletion failed!",
            messageBoxText,
            finishUp
        );
    }
}


/**
 * @brief Code to run for the delete decal command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::deleteDecalCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    //Check if the user can delete.
    if(!isSelectionIdle()) {
        return;
    }
    
    if(!decalSelection.hasAny()) {
        setStatus("You have to select decals to delete!", true);
        return;
    }
    
    //Prepare everything.
    registerChange("decal deletion");
    size_t singleDeletionIdx = decalSelection.getSingleItemIdx();
    size_t nDeletions = decalSelection.getCount();
    
    //Delete!
    deleteSelectedDecals();
    
    //Cleanup.
    clearSelections();
    subState = EDITOR_SUB_STATE_NONE;
    
    //Report.
    setStatus(
        "Deleted " +
        getAmountOrIdxDescription(
            singleDeletionIdx, nDeletions, "decal"
        ) + "."
    );
}


/**
 * @brief Code to run for the delete edge command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::deleteEdgeCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    //Check if the user can delete.
    if(!isSelectionIdle()) {
        return;
    }
    
    if(!edgeSelection.hasAny()) {
        setStatus("You have to select edges to delete!", true);
        return;
    }
    
    //Prepare everything.
    registerChange("edge deletion");
    size_t singleDeletionIdx = edgeSelection.getSingleItemIdx();
    size_t nBefore = game.curArea->edges.size();
    size_t nSelected = edgeSelection.getCount();
    
    //Delete!
    bool success = deleteSelectedEdges();
    
    //Cleanup.
    clearSelections();
    subState = EDITOR_SUB_STATE_NONE;
    
    //Report.
    if(success) {
        size_t nDeletions = nBefore - game.curArea->edges.size();
        setStatus(
            "Deleted " +
            getAmountOrIdxDescription(singleDeletionIdx, nDeletions, "edge") +
            " (" + i2s(nSelected) + " were selected)."
        );
    }
}


/**
 * @brief Code to run for the delete mob command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::deleteMobCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    //Check if the user can delete.
    if(!isSelectionIdle()) {
        return;
    }
    
    if(!mobSelection.hasAny()) {
        setStatus("You have to select mobs to delete!", true);
        return;
    }
    
    //Prepare everything.
    registerChange("object deletion");
    size_t singleDeletionIdx = mobSelection.getSingleItemIdx();
    size_t nDeletions = mobSelection.getCount();
    
    //Delete!
    deleteSelectedMobs();
    
    //Cleanup.
    clearSelections();
    subState = EDITOR_SUB_STATE_NONE;
    
    //Report.
    setStatus(
        "Deleted " +
        getAmountOrIdxDescription(singleDeletionIdx, nDeletions, "object") + "."
    );
}


/**
 * @brief Code to run for the delete path command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::deletePathCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    //Check if the user can delete.
    if(!isSelectionIdle()) {
        return;
    }
    
    if(!pathStopSelection.hasAny() && !pathLinkSelection.hasAny()) {
        setStatus("You have to select something to delete!", true);
        return;
    }
    
    //Prepare everything.
    registerChange("path deletion");
    size_t singleStopDeletionIdx = pathStopSelection.getSingleItemIdx();
    size_t singleLinkDeletionIdx = pathLinkSelection.getSingleItemIdx();
    size_t nStopDeletions = pathStopSelection.getCount();
    size_t nLinkDeletions = pathLinkSelection.getCount();
    
    //Delete!
    deleteSelectedPathLinks();
    deleteSelectedPathStops();
    
    //Cleanup.
    clearSelections();
    subState = EDITOR_SUB_STATE_NONE;
    forIdx(s, game.curArea->pathStops) {
        game.curArea->fixPathStopIdxs(game.curArea->pathStops[s]);
    }
    game.curArea->setupEditorPathLinks();
    pathPreview.clear(); //Clear so it doesn't reference deleted stops.
    pathPreviewTimer.start(false);
    
    //Report.
    string description;
    if(
        singleStopDeletionIdx != INVALID &&
        nStopDeletions == 1 && nLinkDeletions == 0
    ) {
        description = "path stop #" + i2s(singleStopDeletionIdx + 1);
    } else if(
        nLinkDeletions != INVALID &&
        nLinkDeletions == 1 && nStopDeletions == 0
    ) {
        description = "path link #" + i2s(singleLinkDeletionIdx + 1);
    } else {
        description =
            amountStr((int) nStopDeletions, "path stop") + ", " +
            amountStr((int) nLinkDeletions, "path link");
    }
    setStatus("Deleted " + description + ".");
}


/**
 * @brief Code to run for the delete region command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::deleteRegionCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    //Check if the user can delete.
    if(!isSelectionIdle()) {
        return;
    }
    
    if(!regionSelection.hasAny()) {
        setStatus("You have to select regions to delete!", true);
        return;
    }
    
    //Prepare everything.
    registerChange("region deletion");
    size_t singleDeletionIdx = regionSelection.getSingleItemIdx();
    size_t nDeletions = regionSelection.getCount();
    
    //Delete!
    deleteSelectedRegions();
    
    //Cleanup.
    clearSelections();
    subState = EDITOR_SUB_STATE_NONE;
    
    //Report.
    setStatus(
        "Deleted " +
        getAmountOrIdxDescription(singleDeletionIdx, nDeletions, "region") + "."
    );
}


/**
 * @brief Code to run for the delete reminder command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::deleteReminderCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    //Check if the user can delete.
    if(!isSelectionIdle()) {
        return;
    }
    
    if(!reminderSelection.hasAny()) {
        setStatus("You have to select a reminder to delete!", true);
        return;
    }
    
    //Prepare everything.
    registerChange("reminder deletion");
    size_t singleDeletionIdx = reminderSelection.getSingleItemIdx();
    size_t nDeletions = reminderSelection.getCount();
    
    //Delete!
    eraseIdxsInVector(
        reminderSelection.getItemIdxs(), game.curArea->reminders
    );
    
    //Cleanup.
    clearSelections();
    
    //Report.
    setStatus(
        "Deleted " +
        getAmountOrIdxDescription(singleDeletionIdx, nDeletions, "reminder") +
        "."
    );
}


/**
 * @brief Code to run for the delete tree shadow command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::deleteTreeShadowCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    //Check if the user can delete.
    if(!isSelectionIdle()) {
        return;
    }
    
    if(!shadowSelection.hasAny()) {
        setStatus("You have to select tree shadows to delete!", true);
        return;
    }
    
    //Prepare everything.
    registerChange("tree shadow deletion");
    size_t singleDeletionIdx = shadowSelection.getSingleItemIdx();
    size_t nDeletions = shadowSelection.getCount();
    
    //Delete!
    deleteSelectedTreeShadows();
    
    //Cleanup.
    clearSelections();
    subState = EDITOR_SUB_STATE_NONE;
    
    //Report.
    setStatus(
        "Deleted " +
        getAmountOrIdxDescription(
            singleDeletionIdx, nDeletions, "tree shadow"
        ) + "."
    );
}


/**
 * @brief Handles the logic part of the main loop of the area editor.
 *
 */
void AreaEditor::doLogic() {
    Editor::doLogicPre();
    
    processGui();
    
    cursorSnapTimer.tick(game.deltaT);
    pathPreviewTimer.tick(game.deltaT);
    quickPreviewTimer.tick(game.deltaT);
    newSectorErrorTintTimer.tick(game.deltaT);
    undoSaveLockTimer.tick(game.deltaT);
    
    if(
        game.curArea &&
        !manifest.internalName.empty() &&
        game.options.areaEd.backupInterval > 0
    ) {
        backupTimer.tick(game.deltaT);
    }
    
    Editor::doLogicPost();
}


/**
 * @brief Splits the sector using the user's final drawing.
 */
void AreaEditor::doSectorSplit() {
    //Create the drawing's new edges and connect them.
    vector<Edge*> drawingEdges;
    for(size_t n = 0; n < drawingNodes.size() - 1; n++) {
        LayoutDrawingNode* nPtr = &drawingNodes[n];
        LayoutDrawingNode* nextNode = &drawingNodes[n + 1];
        
        Edge* newNodeEdge = game.curArea->addNewEdge();
        
        game.curArea->connectEdgeToVertex(
            newNodeEdge, nPtr->onVertex, 0
        );
        game.curArea->connectEdgeToVertex(
            newNodeEdge, nextNode->onVertex, 1
        );
        
        drawingEdges.push_back(newNodeEdge);
    }
    
    //Most of the time, the new sector can be made using the drawing edges
    //and the traversed edges from traversal stage 1. However, if the drawing
    //is made against an inner sector of our working sector, then there's a
    //50-50 chance that using the first set of traversed edges would result in
    //a sector that would engulf that inner sector. Instead, we'll have to use
    //the traversed edges from traversal stage 2.
    //Let's figure out which stage to use now.
    vector<Edge*> newSectorEdges = drawingEdges;
    vector<Vertex*> newSectorVertexes;
    forIdx(d, drawingNodes) {
        newSectorVertexes.push_back(drawingNodes[d].onVertex);
    }
    
    //To figure it out, pretend we're using stage 1's data, and gather
    //the vertexes that would make the new sector. Then, check if
    //the result is clockwise or not.
    //Since the new sector is supposed to replace area from the working sector,
    //we can use that orientation and see if it matches with the sides that
    //the working sector belongs to. If not, we need the data from stage 2.
    //Oh, and in this loop, we can skip the last, since it's already
    //the same as the first drawing node.
    for(
        size_t t = 0;
        t < sectorSplitInfo.traversedVertexes[0].size() - 1;
        t++
    ) {
        newSectorVertexes.push_back(
            sectorSplitInfo.traversedVertexes[0][t]
        );
    }
    
    bool isNewClockwise = isPolygonClockwise(newSectorVertexes);
    
    if(isNewClockwise == sectorSplitInfo.isWorkingAtStage1Left) {
        //Darn, the new sector goes clockwise, which means the new sector's to
        //the right of these edges, when traversing them in stage 1's order,
        //but we know from before that the working sector is to the left!
        //(Or vice-versa.) This means that the drawing is against an inner
        //sector (it's the only way this can happen), and that this selection
        //of vertexes would result in a sector that's going around that
        //inner sector. Let's swap to the traversal stage 2 data.
        
        newSectorVertexes.clear();
        forIdx(d, drawingNodes) {
            newSectorVertexes.push_back(drawingNodes[d].onVertex);
        }
        //Same as before, skip the last.
        for(
            size_t t = 0;
            t < sectorSplitInfo.traversedVertexes[1].size() - 1;
            t++
        ) {
            newSectorVertexes.push_back(
                sectorSplitInfo.traversedVertexes[1][t]
            );
        }
        
        forIdx(t, sectorSplitInfo.traversedEdges[1]) {
            newSectorEdges.push_back(
                sectorSplitInfo.traversedEdges[1][t]
            );
        }
        
    } else {
        //We can use stage 1's data!
        //The vertexes are already in place, so let's fill in the edges.
        forIdx(t, sectorSplitInfo.traversedEdges[0]) {
            newSectorEdges.push_back(
                sectorSplitInfo.traversedEdges[0][t]
            );
        }
        
    }
    
    //Organize all edge vertexes such that they follow the same order.
    forIdx(e, newSectorEdges) {
        if(newSectorEdges[e]->vertexes[0] != newSectorVertexes[e]) {
            newSectorEdges[e]->swapVertexes();
        }
    }
    
    //Create the new sector, empty.
    Sector* newSector =
        addNewSectorForLayoutDrawing(sectorSplitInfo.workingSector);
        
    //Connect the edges to the sectors.
    unsigned char newSectorSide = (isNewClockwise ? 1 : 0);
    unsigned char workingSectorSide = (isNewClockwise ? 0 : 1);
    
    forIdx(e, newSectorEdges) {
        Edge* ePtr = newSectorEdges[e];
        
        if(!ePtr->sectors[0] && !ePtr->sectors[1]) {
            //If it's a new edge, set it up properly.
            game.curArea->connectEdgeToSector(
                ePtr, sectorSplitInfo.workingSector, workingSectorSide
            );
            game.curArea->connectEdgeToSector(
                ePtr, newSector, newSectorSide
            );
            
        } else {
            //If not, let's transfer from the working sector to the new one.
            game.curArea->connectEdgeToSector(
                ePtr, newSector, newSectorSide
            );
            
        }
    }
    
    //The new sector is created, but only its outer edges exist.
    //Triangulate these so we can check what's inside.
    triangulateSector(newSector, nullptr, false);
    
    //All sectors inside the new one need to know that
    //their outer sector changed. Since we're only checking from the edges
    //that used to be long to the working sector, the edges that were created
    //with the drawing will not be included.
    updateInnerSectorsOuterSector(
        sectorSplitInfo.workingSectorOldEdges,
        sectorSplitInfo.workingSector,
        newSector
    );
    
    //Finally, update all affected sectors. Only the working sector and
    //the new sector have had their triangles changed, so work only on those.
    unordered_set<Sector*> affectedSectors;
    affectedSectors.insert(sectorSplitInfo.workingSector);
    affectedSectors.insert(newSector);
    updateAffectedSectors(affectedSectors);
    
    //Select one of the two sectors, making it ready for editing.
    //We want to select the smallest of the two, because it's the "most new".
    //If you have a sector that's a really complex shape, and you split
    //such that one of the post-split sectors is a triangle, chances are you
    //had that complex shape, and you wanted to make a new triangle from it,
    //not that you had a "triangle" and wanted to make a complex shape.
    if(!sectorSplitInfo.workingSector) {
        sectorSelection.setSingle(game.curArea->findSectorIdx(newSector));
        updateSelectionRequirements();
    } else {
        float workingSectorArea =
            (
                sectorSplitInfo.workingSector->bBox.br.x -
                sectorSplitInfo.workingSector->bBox.tl.x
            ) * (
                sectorSplitInfo.workingSector->bBox.br.y -
                sectorSplitInfo.workingSector->bBox.tl.y
            );
        float newSectorArea =
            (newSector->bBox.br.x - newSector->bBox.tl.x) *
            (newSector->bBox.br.y - newSector->bBox.tl.y);
            
        if(workingSectorArea < newSectorArea) {
            sectorSelection.setSingle(
                game.curArea->findSectorIdx(sectorSplitInfo.workingSector)
            );
        } else {
            sectorSelection.setSingle(game.curArea->findSectorIdx(newSector));
        }
        updateSelectionRequirements();
    }
    
    clearLayoutDrawing();
    subState = EDITOR_SUB_STATE_NONE;
    
    registerChange("sector split", sectorSplitInfo.preSplitAreaData);
    if(!sectorSplitInfo.workingSector) {
        setStatus(
            "Created sector with " +
            amountStr((int) newSector->edges.size(), "edge") + "."
        );
    } else {
        setStatus(
            "Split sector, creating one with " +
            amountStr((int) newSector->edges.size(), "edge") + ", one with " +
            amountStr(
                (int) sectorSplitInfo.workingSector->edges.size(),
                "edge"
            ) + "."
        );
    }
}


/**
 * @brief Dear ImGui callback for when the canvas needs to be drawn.
 *
 * @param parentList Unused.
 * @param cmd Unused.
 */
void AreaEditor::drawCanvasDearImGuiCallback(
    const ImDrawList* parentList, const ImDrawCmd* cmd
) {
    game.states.areaEd->drawCanvas();
}


/**
 * @brief Code to run for the duplicate mobs command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::duplicateMobsCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(
        subState == EDITOR_SUB_STATE_NEW_MOB ||
        subState == EDITOR_SUB_STATE_DUPLICATE_MOB ||
        subState == EDITOR_SUB_STATE_STORE_MOB_INSIDE ||
        subState == EDITOR_SUB_STATE_NEW_MOB_LINK ||
        subState == EDITOR_SUB_STATE_DEL_MOB_LINK
    ) {
        return;
    }
    
    if(!mobSelection.hasAny()) {
        setStatus("You have to select mobs to duplicate!", true);
    } else {
        setStatus("Use the canvas to place the duplicated objects.");
        subState = EDITOR_SUB_STATE_DUPLICATE_MOB;
    }
}


/**
 * @brief Emits a message onto the status bar, based on the given
 * triangulation error.
 *
 * @param error The triangulation error.
 */
void AreaEditor::emitTriangulationErrorStatusBarMessage(
    const TRIANGULATION_ERROR error
) {
    switch(error) {
    case TRIANGULATION_ERROR_LONE_EDGES: {
        setStatus(
            "Some sectors have lone edges!",
            true
        );
        break;
    } case TRIANGULATION_ERROR_NOT_CLOSED: {
        setStatus(
            "Some sectors are not closed!",
            true
        );
        break;
    } case TRIANGULATION_ERROR_NO_EARS: {
        setStatus(
            "Some sectors could not be triangulated!",
            true
        );
        break;
    } case TRIANGULATION_ERROR_INVALID_ARGS: {
        setStatus(
            "An unknown error has occurred with some sectors!",
            true
        );
        break;
    } case TRIANGULATION_ERROR_NONE: {
        break;
    }
    }
}


/**
 * @brief Finishes drawing a circular sector.
 */
void AreaEditor::finishCircleSector() {
    clearLayoutDrawing();
    forIdx(p, newCircleSectorPoints) {
        LayoutDrawingNode n;
        n.rawSpot = newCircleSectorPoints[p];
        n.snappedSpot = n.rawSpot;
        n.onSector = getSector(n.rawSpot, nullptr, false);
        drawingNodes.push_back(n);
    }
    finishNewSectorDrawing();
    
    clearCircleSector();
    subState = EDITOR_SUB_STATE_NONE;
}


/**
 * @brief Finishes a vertex moving procedure.
 */
void AreaEditor::finishLayoutMoving() {
    unordered_set<Sector*> affectedSectors;
    const set<size_t>& selectedVertexes = vertexSelection.getItemIdxs();
    getAffectedSectors(selectedVertexes, affectedSectors);
    map<Vertex*, Vertex*> merges;
    map<Vertex*, Edge*> edgesToSplit;
    unordered_set<Sector*> mergeAffectedSectors;
    
    //Find merge vertexes and edges to split, if any.
    for(size_t vIdx : selectedVertexes) {
        Vertex* vPtr = game.curArea->vertexes[vIdx];
        Point p = v2p(vPtr);
        
        vector<std::pair<Distance, Vertex*> > mergeVertexes =
            getMergeVertexes(
                p, game.curArea->vertexes,
                AREA_EDITOR::VERTEX_MERGE_RADIUS / game.editorsView.cam.zoom
            );
            
        for(size_t mv = 0; mv < mergeVertexes.size(); ) {
            Vertex* mvPtr = mergeVertexes[mv].second;
            if(
                mvPtr == vPtr ||
                vertexSelection.contains(game.curArea->findVertexIdx(mvPtr))
            ) {
                eraseInVector(mergeVertexes, mv);
            } else {
                mv++;
            }
        }
        
        sort(
            mergeVertexes.begin(), mergeVertexes.end(),
            [] (
                std::pair<Distance, Vertex*> v1, std::pair<Distance, Vertex*> v2
        ) -> bool {
            return v1.first < v2.first;
        }
        );
        
        Vertex* mergeV = nullptr;
        if(!mergeVertexes.empty()) {
            mergeV = mergeVertexes[0].second;
        }
        
        if(mergeV) {
            merges[vPtr] = mergeV;
            
        } else {
            Edge* ePtr = nullptr;
            bool ePtrV1Selected = false;
            bool ePtrV2Selected = false;
            
            do {
                ePtr = getEdgeUnderPoint(p, ePtr);
                if(ePtr) {
                    ePtrV1Selected =
                        vertexSelection.contains(ePtr->vertexIdxs[0]);
                    ePtrV2Selected =
                        vertexSelection.contains(ePtr->vertexIdxs[1]);
                }
            } while(
                ePtr != nullptr &&
                (
                    vPtr->hasEdge(ePtr) ||
                    ePtrV1Selected || ePtrV2Selected
                )
            );
            
            if(ePtr) {
                edgesToSplit[vPtr] = ePtr;
            }
        }
    }
    
    set<Edge*> movedEdges;
    forIdx(e, game.curArea->edges) {
        Edge* ePtr = game.curArea->edges[e];
        bool bothSelected = true;
        for(size_t v = 0; v < 2; v++) {
            if(!vertexSelection.contains(ePtr->vertexIdxs[v])) {
                bothSelected = false;
                break;
            }
        }
        if(bothSelected) {
            movedEdges.insert(ePtr);
        }
    }
    
    //If an edge is moving into a stationary vertex, it needs to be split.
    //Let's find such edges.
    forIdx(v, game.curArea->vertexes) {
        Vertex* vPtr = game.curArea->vertexes[v];
        Point p = v2p(vPtr);
        
        if(vertexSelection.contains(v)) {
            continue;
        }
        bool isMergeTarget = false;
        for(auto const& m : merges) {
            if(m.second == vPtr) {
                //This vertex will have some other vertex merge into it; skip.
                isMergeTarget = true;
                break;
            }
        }
        if(isMergeTarget) continue;
        
        Edge* ePtr = nullptr;
        bool valid = true;
        do {
            ePtr = getEdgeUnderPoint(p, ePtr);
            if(ePtr) {
                if(vPtr->hasEdge(ePtr)) {
                    valid = false;
                }
                if(!isInContainer(movedEdges, ePtr)) {
                    valid = false;
                }
            }
        } while(ePtr && !valid);
        if(ePtr) {
            edgesToSplit[vPtr] = ePtr;
        }
    }
    
    //Before moving on and making changes, check if the move causes problems.
    //Start by checking all crossing edges, but removing all of the ones that
    //come from edge splits or vertex merges.
    vector<EdgeIntersection> intersections =
        getIntersectingEdges();
    for(auto& m : merges) {
        forIdx(e1, m.first->edges) {
            forIdx(e2, m.second->edges) {
                for(size_t i = 0; i < intersections.size();) {
                    if(
                        intersections[i].contains(m.first->edges[e1]) &&
                        intersections[i].contains(m.second->edges[e2])
                    ) {
                        eraseInVector(intersections, i);
                    } else {
                        i++;
                    }
                }
            }
        }
    }
    for(auto& v : edgesToSplit) {
        forIdx(e, v.first->edges) {
            for(size_t i = 0; i < intersections.size();) {
                if(
                    intersections[i].contains(v.first->edges[e]) &&
                    intersections[i].contains(v.second)
                ) {
                    eraseInVector(intersections, i);
                } else {
                    i++;
                }
            }
        }
    }
    
    //If we ended up with any intersection still, abort!
    if(!intersections.empty()) {
        cancelLayoutMoving();
        setStatus("That move would cause edges to intersect!", true);
        return;
    }
    
    //If there's a vertex between any dragged vertex and its merge, and this
    //vertex was meant to be a merge destination itself, then don't do it.
    //When the first merge happens, this vertex will be gone, and we'll be
    //unable to use it for the second merge. There are no plans to support
    //this complex corner case, so abort!
    for(auto& m : merges) {
        Vertex* crushedVertex = nullptr;
        if(m.first->is2ndDegreeNeighbor(m.second, &crushedVertex)) {
            for(auto const& m2 : merges) {
                if(m2.second == crushedVertex) {
                    cancelLayoutMoving();
                    setStatus(
                        "That move would crush an edge that's in the middle!",
                        true
                    );
                    return;
                }
            }
        }
    }
    
    //Merge vertexes and split edges now.
    for(auto v = edgesToSplit.begin(); v != edgesToSplit.end(); ++v) {
        merges[v->first] = splitEdge(v->second, v2p(v->first));
        //This split could've thrown off the edge pointer of a different
        //vertex to merge. Let's re-calculate.
        Edge* newEdge = game.curArea->edges.back();
        auto v2 = v;
        ++v2;
        for(; v2 != edgesToSplit.end(); ++v2) {
            if(v->second != v2->second) continue;
            v2->second =
                getCorrectPostSplitEdge(v2->first, v2->second, newEdge);
        }
    }
    for(auto const& m : merges) {
        mergeVertex(m.first, m.second, &mergeAffectedSectors);
    }
    
    affectedSectors.insert(
        mergeAffectedSectors.begin(), mergeAffectedSectors.end()
    );
    
    //Update all affected sectors.
    updateAffectedSectors(affectedSectors);
    
    registerChange("vertex movement", preMoveAreaData);
    preMoveAreaData = nullptr;
    clearLayoutMoving();
}


/**
 * @brief Finishes creating a new sector.
 */
void AreaEditor::finishNewSectorDrawing() {
    if(drawingNodes.size() < 3) {
        cancelLayoutDrawing();
        return;
    }
    
    //This is the basic idea: create a new sector using the
    //vertexes provided by the user, as a "child" of an existing sector.
    
    //Get the outer sector, so we can know where to start working in.
    Sector* outerSector = nullptr;
    if(!getDrawingOuterSector(&outerSector)) {
        //Something went wrong. Abort.
        cancelLayoutDrawing();
        setStatus(
            "That sector wouldn't have a defined parent! Try again.",
            true
        );
        return;
    }
    
    vector<Edge*> outerSectorOldEdges;
    if(outerSector) {
        outerSectorOldEdges = outerSector->edges;
    } else {
        forIdx(e, game.curArea->edges) {
            Edge* ePtr = game.curArea->edges[e];
            if(ePtr->sectors[0] == nullptr || ePtr->sectors[1] == nullptr) {
                outerSectorOldEdges.push_back(ePtr);
            }
        }
    }
    
    registerChange("sector creation");
    
    //First, create vertexes wherever necessary.
    createDrawingVertexes();
    
    //Now that all nodes have a vertex, create the necessary edges.
    vector<Vertex*> drawingVertexes;
    vector<Edge*> drawingEdges;
    forIdx(n, drawingNodes) {
        LayoutDrawingNode* nPtr = &drawingNodes[n];
        size_t prevNodeIdx =
            sumAndWrap((int) n, -1, (int) drawingNodes.size());
        LayoutDrawingNode* prevNode = &drawingNodes[prevNodeIdx];
        
        drawingVertexes.push_back(nPtr->onVertex);
        
        Edge* prevNodeEdge =
            nPtr->onVertex->getEdgeByNeighbor(prevNode->onVertex);
            
        if(!prevNodeEdge) {
            prevNodeEdge = game.curArea->addNewEdge();
            
            game.curArea->connectEdgeToVertex(
                prevNodeEdge, prevNode->onVertex, 0
            );
            game.curArea->connectEdgeToVertex(
                prevNodeEdge, nPtr->onVertex, 1
            );
        }
        
        drawingEdges.push_back(prevNodeEdge);
    }
    
    //Create the new sector, empty.
    Sector* newSector = addNewSectorForLayoutDrawing(outerSector);
    
    //Connect the edges to the sectors.
    bool isClockwise = isPolygonClockwise(drawingVertexes);
    unsigned char innerSectorSide = (isClockwise ? 1 : 0);
    unsigned char outerSectorSide = (isClockwise ? 0 : 1);
    
    forIdx(e, drawingEdges) {
        Edge* ePtr = drawingEdges[e];
        
        game.curArea->connectEdgeToSector(
            ePtr, outerSector, outerSectorSide
        );
        game.curArea->connectEdgeToSector(
            ePtr, newSector, innerSectorSide
        );
    }
    
    //The new sector is created, but only its outer edges exist.
    //Triangulate these so we can check what's inside.
    triangulateSector(newSector, nullptr, false);
    
    //All sectors inside the new one need to know that
    //their outer sector changed.
    updateInnerSectorsOuterSector(
        outerSectorOldEdges, outerSector, newSector
    );
    
    //Finally, update all affected sectors. Only the working sector and
    //the new sector have had their triangles changed, so work only on those.
    unordered_set<Sector*> affectedSectors;
    affectedSectors.insert(newSector);
    affectedSectors.insert(outerSector);
    updateAffectedSectors(affectedSectors);
    
    //Select the new sector, making it ready for editing.
    sectorSelection.setSingle(game.curArea->findSectorIdx(newSector));
    updateSelectionRequirements();
    
    clearLayoutDrawing();
    subState = EDITOR_SUB_STATE_NONE;
    
    setStatus(
        "Created sector with " +
        amountStr((int) newSector->edges.size(), "edge") + ", " +
        amountStr((int) drawingVertexes.size(), "vertex", "vertexes") + "."
    );
}


/**
 * @brief Forgets a pre-prepared area state that was almost ready to be added to
 * the undo history.
 *
 * @param preparedState The prepared state to forget.
 */
void AreaEditor::forgetPreparedState(Area* preparedState) {
    delete preparedState;
}


/**
 * @brief Returns some tooltip text that represents an area folder's manifest.
 *
 * @param path Path to the folder.
 * @param userDataPath Path to the area's user data folder, if applicable.
 * @return The tooltip text.
 */
string AreaEditor::getFolderTooltip(
    const string& path, const string& userDataPath
) const {
    ContentManifest tempManif;
    AREA_TYPE type;
    game.content.areas.pathToManifest(
        path, &tempManif, &type
    );
    string result =
        "Internal name: " + tempManif.internalName + "\n"
        "Area type: " + (type == AREA_TYPE_SIMPLE ? "simple" : "mission") + "\n"
        "Folder path: " + path + "\n"
        "Pack: " + game.content.packs.list[tempManif.pack].name;
    if(!userDataPath.empty()) {
        result +=
            "\nUser data folder path: " + userDataPath;
    }
    return result;
}


/**
 * @brief Returns which layout element the mouse is over, if any.
 * It will only return one of them.
 *
 * @param hoveredVertex If a vertex is hovered, it is returned here.
 * @param hoveredEdge If an edge is hovered, it is returned here.
 * @param hoveredSector If a sector is hovered, it is returned here.
 */
void AreaEditor::getHoveredLayoutElement(
    Vertex** hoveredVertex, Edge** hoveredEdge, Sector** hoveredSector
) const {
    *hoveredVertex = getVertexUnderPoint(game.editorsView.mouseCursorWorldPos);
    *hoveredEdge = nullptr;
    *hoveredSector = nullptr;
    
    if(*hoveredVertex) return;
    
    if(selectionFilter != SELECTION_FILTER_VERTEXES) {
        *hoveredEdge = getEdgeUnderPoint(game.editorsView.mouseCursorWorldPos);
    }
    
    if(*hoveredEdge) return;
    
    if(selectionFilter == SELECTION_FILTER_SECTORS) {
        *hoveredSector =
            getSectorUnderPoint(game.editorsView.mouseCursorWorldPos);
    }
}


/**
 * @brief Returns the name of this state.
 *
 * @return The name.
 */
string AreaEditor::getName() const {
    return "area editor";
}


/**
 * @brief Returns the path to the currently opened content,
 * or an empty string if none.
 *
 * @return The path.
 */
string AreaEditor::getOpenedContentPath() const {
    if(
        game.curArea &&
        game.curArea->manifest &&
        !manifest.internalName.empty()
    ) {
        return manifest.path;
    } else {
        return "";
    }
}


/**
 * @brief Returns the current height offset for the quick sector height set
 * mode.
 *
 * @return The offset.
 */
float AreaEditor::getQuickHeightSetOffset() const {
    float offset = quickHeightSetStartPos.y - game.mouseCursor.winPos.y;
    offset = floor(offset / 2.0f);
    offset = floor(offset / 10.0f);
    offset *= 10.0f;
    return offset;
}


/**
 * @brief Evaluates the user's drawing to figure out how the split is
 * going to work.
 *
 * @return The evaluation result.
 */
AreaEditor::SECTOR_SPLIT_RESULT AreaEditor::getSectorSplitEvaluation() {
    sectorSplitInfo.traversedEdges[0].clear();
    sectorSplitInfo.traversedEdges[1].clear();
    sectorSplitInfo.traversedVertexes[0].clear();
    sectorSplitInfo.traversedVertexes[1].clear();
    
    //Traverse the sector, starting on the last point of the drawing,
    //going edge by edge, until we hit that point again.
    //During traversal, collect a list of traversed edges and vertexes.
    //This traversal happens in two stages. In the first stage, collect them
    //into the first set of vectors. Once the traversal reaches the checkpoint,
    //it restarts and goes in the opposite direction, collecting edges and
    //vertexes into the second set of vectors from here on out. Normally,
    //we only need the data from stage 1 to create a sector, but as we'll see
    //later on, we may need to use data from stage 2 instead.
    traverseSectorForSplit(
        sectorSplitInfo.workingSector,
        drawingNodes.back().onVertex,
        drawingNodes[0].onVertex,
        sectorSplitInfo.traversedEdges,
        sectorSplitInfo.traversedVertexes,
        &sectorSplitInfo.isWorkingAtStage1Left
    );
    
    if(sectorSplitInfo.traversedEdges[0].empty()) {
        //Something went wrong.
        return SECTOR_SPLIT_RESULT_INVALID;
    }
    
    if(sectorSplitInfo.traversedEdges[1].empty()) {
        //If the sector's neighboring edges were traversed entirely
        //without finding the drawing's last point, then that point is in a set
        //of edges different from the drawing's first point. This can happen
        //if the points are in different inner sectors, or if only
        //one of them is in an inner sector.
        //If the user were to split in this way, the sector would still be
        //in one piece, except with a disallowed gash. Cancel.
        return SECTOR_SPLIT_RESULT_USELESS;
    }
    
    return SECTOR_SPLIT_RESULT_OK;
}


/**
 * @brief Focuses the camera on the problem found, if any.
 */
void AreaEditor::goToProblem() {
    switch(problemType) {
    case EPT_NONE:
    case EPT_NONE_YET: {
        return;
        
    } case EPT_INTERSECTING_EDGES: {

        if(
            !problemEdgeIntersection.e1 || !problemEdgeIntersection.e2
        ) {
            //Uh, old information. Try searching for problems again.
            findProblems();
            return;
        }
        
        RectCorners camera(
            v2p(problemEdgeIntersection.e1->vertexes[0]),
            v2p(problemEdgeIntersection.e1->vertexes[0])
        );
        
        updateMinMaxCoords(
            camera, v2p(problemEdgeIntersection.e1->vertexes[1])
        );
        updateMinMaxCoords(
            camera, v2p(problemEdgeIntersection.e2->vertexes[0])
        );
        updateMinMaxCoords(
            camera, v2p(problemEdgeIntersection.e2->vertexes[1])
        );
        
        changeState(EDITOR_STATE_LAYOUT);
        edgeSelection.clear();
        edgeSelection.add(
            game.curArea->findEdgeIdx(problemEdgeIntersection.e1)
        );
        edgeSelection.add(
            game.curArea->findEdgeIdx(problemEdgeIntersection.e2)
        );
        updateSelectionRequirements();
        centerCamera(camera);
        
        break;
        
    } case EPT_BAD_SECTOR: {

        if(game.curArea->problems.nonSimples.empty()) {
            //Uh, old information. Try searching for problems again.
            findProblems();
            return;
        }
        
        changeState(EDITOR_STATE_LAYOUT);
        Sector* sPtr = game.curArea->problems.nonSimples.begin()->first;
        sectorSelection.setSingle(game.curArea->findSectorIdx(sPtr));
        updateSelectionRequirements();
        centerCamera(sPtr->bBox);
        
        break;
        
    } case EPT_LONE_EDGE: {

        if(game.curArea->problems.loneEdges.empty()) {
            //Uh, old information. Try searching for problems again.
            findProblems();
            return;
        }
        
        Edge* ePtr = *game.curArea->problems.loneEdges.begin();
        RectCorners camera(
            v2p(ePtr->vertexes[0]),
            v2p(ePtr->vertexes[0])
        );
        updateMinMaxCoords(camera, v2p(ePtr->vertexes[1]));
        
        changeState(EDITOR_STATE_LAYOUT);
        edgeSelection.setSingle(game.curArea->findEdgeIdx(ePtr));
        updateSelectionRequirements();
        centerCamera(camera);
        
        break;
        
    } case EPT_OVERLAPPING_VERTEXES: {

        if(!problemVertexPtr) {
            //Uh, old information. Try searching for problems again.
            findProblems();
            return;
        }
        
        changeState(EDITOR_STATE_LAYOUT);
        vertexSelection.setSingle(
            game.curArea->findVertexIdx(problemVertexPtr)
        );
        centerCamera(
            RectCorners(
                Point(
                    problemVertexPtr->x - 64.0f,
                    problemVertexPtr->y - 64.0f
                ),
                Point(
                    problemVertexPtr->x + 64.0f,
                    problemVertexPtr->y + 64.0f
                )
            )
        );
        
        break;
        
    } case EPT_UNKNOWN_TEXTURE: {

        if(!problemSectorPtr) {
            //Uh, old information. Try searching for problems again.
            findProblems();
            return;
        }
        
        changeState(EDITOR_STATE_LAYOUT);
        sectorSelection.setSingle(
            game.curArea->findSectorIdx(problemSectorPtr)
        );
        updateSelectionRequirements();
        centerCamera(problemSectorPtr->bBox);
        
        break;
        
    } case EPT_TYPELESS_MOB:
    case EPT_MOB_OOB:
    case EPT_MOB_IN_WALL:
    case EPT_MOB_LINKS_TO_SELF:
    case EPT_MOB_STORED_IN_LOOP:
    case EPT_PILE_BRIDGE_PATH: {

        if(!problemMobPtr) {
            //Uh, old information. Try searching for problems again.
            findProblems();
            return;
        }
        
        changeState(EDITOR_STATE_MOBS);
        mobSelection.setSingle(game.curArea->findMobGenIdx(problemMobPtr));
        centerCamera(
            RectCorners(
                problemMobPtr->center - 64.0f,
                problemMobPtr->center + 64.0f
            )
        );
        
        break;
        
    } case EPT_LONE_PATH_STOP:
    case EPT_PATH_STOPS_TOGETHER:
    case EPT_PATH_STOP_ON_LINK:
    case EPT_PATH_STOP_OOB: {

        if(!problemPathStopPtr) {
            //Uh, old information. Try searching for problems again.
            findProblems();
            return;
        }
        
        changeState(EDITOR_STATE_PATHS);
        pathStopSelection.add(
            game.curArea->findPathStopIdx(problemPathStopPtr)
        );
        centerCamera(
            RectCorners(
                problemPathStopPtr->center - 64.0f,
                problemPathStopPtr->center + 64.0f
            )
        );
        
        break;
        
    } case EPT_UNKNOWN_DECAL: {

        RectCorners camera =
            getRotatedRectangleBBox(
                Rect(problemDecalPtr->pose.pos, problemDecalPtr->pose.size),
                problemDecalPtr->pose.angle
            );
            
        changeState(EDITOR_STATE_DETAILS);
        decalSelection.setSingle(
            game.curArea->findDecalIdx(problemDecalPtr)
        );
        centerCamera(camera);
        
        break;
        
    } case EPT_UNKNOWN_SHADOW: {

        RectCorners camera =
            getRotatedRectangleBBox(
                Rect(problemShadowPtr->pose.pos, problemShadowPtr->pose.size),
                problemShadowPtr->pose.angle
            );
            
        changeState(EDITOR_STATE_DETAILS);
        shadowSelection.setSingle(
            game.curArea->findTreeShadowIdx(problemShadowPtr)
        );
        centerCamera(camera);
        
        break;
        
    } default: {
        //Nowhere to go.
        break;
        
    }
    }
}


/**
 * @brief Code to run for the grid interval decrease command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::gridIntervalDecreaseCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    game.options.areaEd.gridInterval =
        std::max(
            game.options.areaEd.gridInterval * 0.5f,
            AREA_EDITOR::MIN_GRID_INTERVAL
        );
    setStatus(
        "Decreased grid interval to " +
        i2s(game.options.areaEd.gridInterval) + "."
    );
}


/**
 * @brief Code to run for the grid interval increase command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::gridIntervalIncreaseCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    game.options.areaEd.gridInterval =
        std::min(
            game.options.areaEd.gridInterval * 2.0f,
            AREA_EDITOR::MAX_GRID_INTERVAL
        );
    setStatus(
        "Increased grid interval to " +
        i2s(game.options.areaEd.gridInterval) + "."
    );
}


/**
 * @brief Handles an error in the line the user is trying to draw.
 */
void AreaEditor::handleLineError() {
    newSectorErrorTintTimer.start();
    switch(drawingLineResult) {
    case DRAWING_LINE_RESULT_HIT_EDGE_OR_VERTEX: {
        break;
    } case DRAWING_LINE_RESULT_ALONG_EDGE: {
        setStatus(
            "That line is drawn on top of an edge!",
            true
        );
        break;
    } case DRAWING_LINE_RESULT_CROSSES_DRAWING: {
        setStatus(
            "That line crosses other lines in the drawing!",
            true
        );
        break;
    } case DRAWING_LINE_RESULT_CROSSES_EDGES: {
        setStatus(
            "That line crosses existing edges!",
            true
        );
        break;
    } case DRAWING_LINE_RESULT_WAYWARD_SECTOR: {
        setStatus(
            "That line goes out of the sector you're drawing on!",
            true
        );
        break;
    } case DRAWING_LINE_RESULT_OK: {
        break;
    }
    }
}


/**
 * @brief Code to run for the layout drawing command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::layoutDrawingCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isSelectionIdle()) {
        return;
    }
    
    if(
        subState == EDITOR_SUB_STATE_DRAWING ||
        subState == EDITOR_SUB_STATE_CIRCLE_SECTOR
    ) {
        return;
    }
    
    if(
        !game.curArea->problems.nonSimples.empty() ||
        !game.curArea->problems.loneEdges.empty()
    ) {
        setStatus(
            "Please fix any broken sectors or edges before trying to make "
            "a new sector!",
            true
        );
        return;
    }
    
    clearSelections();
    clearLayoutDrawing();
    updateLayoutDrawingStatusText();
    subState = EDITOR_SUB_STATE_DRAWING;
}


/**
 * @brief Loads the area editor.
 */
void AreaEditor::load() {
    Editor::load();
    
    //Load necessary game content.
    game.content.reloadPacks();
    game.content.loadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_PARTICLE_GEN,
        CONTENT_TYPE_STATUS_TYPE,
    },
    CONTENT_LOAD_LEVEL_BASIC
    );
    game.content.loadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_LIQUID,
    },
    CONTENT_LOAD_LEVEL_EDITOR
    );
    game.content.loadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_SPIKE_DAMAGE_TYPE,
        CONTENT_TYPE_GLOBAL_ANIMATION,
        CONTENT_TYPE_SPRAY_TYPE,
        CONTENT_TYPE_HAZARD,
        CONTENT_TYPE_MOB_ANIMATION,
        CONTENT_TYPE_MOB_TYPE,
        CONTENT_TYPE_WEATHER_CONDITION,
        CONTENT_TYPE_AREA,
    },
    CONTENT_LOAD_LEVEL_BASIC
    );
    
    loadCustomMobCatTypes(true);
    
    //Misc. setup.
    lastMobCustomCatName.clear();
    lastMobType = nullptr;
    selectionEffect = 0.0;
    showClosestStop = false;
    showPathPreview = false;
    previewMode = false;
    quickPreviewTimer.stop();
    previewSong.clear();
    clearProblems();
    clearSelections();
    
    changeState(EDITOR_STATE_MAIN);
    game.audio.setCurrentSong(game.sysContentNames.sngEditors, false);
    
    //Automatically load a file if needed, or show the load dialog.
    if(!game.quickPlay.areaPath.empty()) {
        loadAreaFolder(game.quickPlay.content, false, true);
        game.editorsView.cam.setPos(game.quickPlay.camPos);
        game.editorsView.cam.setZoom(game.quickPlay.camZ);
        game.quickPlay.areaPath.clear();
        
    } else if(!autoLoadFolder.empty()) {
        loadAreaFolder(autoLoadFolder, false, true);
        
    } else {
        openLoadDialog();
        
    }
}


/**
 * @brief Load the area from the disk.
 *
 * @param requestedAreaPath Path to the requested area's folder.
 * @param fromBackup If false, load it normally.
 * If true, load from a backup, if any.
 * @param shouldUpdateHistory If true, this loading process should update
 * the user's folder open history.
 */
void AreaEditor::loadAreaFolder(
    const string& requestedAreaPath,
    bool fromBackup, bool shouldUpdateHistory
) {
    //Setup.
    setupForNewAreaPre();
    changesMgr.markAsNonExistent();
    
    //Load.
    AREA_TYPE requestedAreaType;
    game.content.areas.pathToManifest(
        requestedAreaPath, &manifest, &requestedAreaType
    );
    if(
        !game.content.loadAreaAsCurrent(
            requestedAreaPath, &manifest,
            CONTENT_LOAD_LEVEL_EDITOR, fromBackup, nullptr
        )
    ) {
        openMessageDialog(
            "Load failed!",
            "Could not load the area folder \"" + manifest.path + "\"!",
        [this] () { openLoadDialog(); }
        );
        manifest.clear();
        return;
    }
    
    //Calculate texture suggestions.
    map<string, size_t> textureUsesMap;
    vector<std::pair<string, size_t> > textureUsesVector;
    
    forIdx(s, game.curArea->sectors) {
        const string& n = game.curArea->sectors[s]->textureInfo.bmpName;
        if(n.empty()) continue;
        textureUsesMap[n]++;
    }
    for(auto& u : textureUsesMap) {
        textureUsesVector.push_back(make_pair(u.first, u.second));
    }
    sort(
        textureUsesVector.begin(), textureUsesVector.end(),
    [] (std::pair<string, size_t> u1, std::pair<string, size_t> u2) -> bool {
        return u1.second > u2.second;
    }
    );
    
    for(
        size_t u = 0;
        u < textureUsesVector.size() && u <
        AREA_EDITOR::MAX_TEXTURE_SUGGESTIONS;
        u++
    ) {
        textureSuggestions.push_back(
            TextureSuggestion(textureUsesVector[u].first)
        );
    }
    
    //Other tasks.
    loadReference();
    
    //Finish up.
    changesMgr.reset();
    setupForNewAreaPost();
    if(shouldUpdateHistory) {
        updateHistory(
            game.options.areaEd.history, manifest, game.curArea->name
        );
    }
    setStatus(
        "Loaded area \"" + manifest.internalName + "\" " +
        (fromBackup ? "from a backup " : "") +
        "successfully."
    );
}


/**
 * @brief Loads a backup file.
 */
void AreaEditor::loadBackup() {
    loadAreaFolder(
        manifest.path,
        true, false
    );
    backupTimer.start(game.options.areaEd.backupInterval);
    changesMgr.markAsChanged();
    
    //We don't know if the backup's thumbnail is different from the standard
    //copy's thumbnail. To be safe, just mark it as needing a save. Loading a
    //backup is such a rare operation that it's worth the effort of re-saving
    //the bitmap.
    thumbnailNeedsSaving = true;
}


/**
 * @brief Code to run for the load area command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::loadCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isSelectionIdle()) {
        return;
    }
    
    changesMgr.askIfUnsaved(
        loadWidgetPos,
        "loading an area", "load",
        std::bind(&AreaEditor::openLoadDialog, this),
    [this] () { return saveArea(false); }
    );
}


/**
 * @brief Loads the reference image data from the reference configuration file.
 */
void AreaEditor::loadReference() {
    bool fileWasOpened = false;
    DataNode file(
        game.curArea->userDataPath + "/" +
        FILE_NAMES::AREA_REFERENCE_CONFIG, &fileWasOpened
    );
    
    if(fileWasOpened) {
        ReaderSetter rRS(&file);
        unsigned char alphaC = 0;
        DataNode* alphaNode = nullptr;
        
        //DEPRECATED in 1.2.0 by "tint".
        deprecatedReaderSetter(
            rRS, "alpha", "tint", alphaC
        );
        if(alphaNode) {
            referenceTint.a = alphaC / 255.0f;
        }
        
        rRS.set("file", referenceFilePath);
        rRS.set("center", referenceRect.center);
        rRS.set("size", referenceRect.size);
        rRS.set("tint", referenceTint);
        rRS.set("visible", showReference);
        
    } else {
        referenceFilePath.clear();
        referenceRect.center = Point();
        referenceRect.size = Point();
        referenceTint = COLOR_WHITE;
        showReference = true;
    }
    
    updateReference();
}


/**
 * @brief Code to run for the open externally command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::openExternallyCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!changesMgr.existsOnDisk()) {
        setStatus("The area doesn't exist on disk yet!", true);
        return;
    }
    openFileExplorer(manifest.path);
}


/**
 * @brief Code to run for the open user data externally command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::openUserDataExternallyCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!changesMgr.existsOnDisk()) {
        setStatus("The area doesn't exist on disk yet!", true);
        return;
    }
    openFileExplorer(game.curArea->userDataPath);
}


/**
 * @brief Pans the camera around.
 *
 * @param ev Event to handle.
 */
void AreaEditor::panCam(const ALLEGRO_EVENT& ev) {
    game.editorsView.cam.setPos(
        Point(
            game.editorsView.cam.center.x -
            ev.mouse.dx / game.editorsView.cam.zoom,
            game.editorsView.cam.center.y -
            ev.mouse.dy / game.editorsView.cam.zoom
        )
    );
}


/**
 * @brief Code to run for the paste properties command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::pastePropertiesCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(subState != EDITOR_SUB_STATE_NONE) return;
    switch(state) {
    case EDITOR_STATE_LAYOUT: {
        if(sectorSelection.hasAny()) {
            pasteSectorProperties();
        } else {
            pasteEdgeProperties();
        }
        break;
    } case EDITOR_STATE_MOBS: {
        pasteMobProperties();
        break;
    } case EDITOR_STATE_PATHS: {
        pastePathLinkProperties();
        break;
    }
    }
}


/**
 * @brief Code to run for the paste texture command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::pasteTextureCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(state != EDITOR_STATE_LAYOUT) return;
    if(subState != EDITOR_SUB_STATE_NONE) return;
    pasteSectorTexture();
}


/**
 * @brief Callback for when the user picks an area from the picker.
 *
 * @param name Name of the area.
 * @param topCat Unused.
 * @param secCat Unused.
 * @param info Pointer to the area's manifest.
 * @param isNew Is it a new area, or an existing one?
 */
void AreaEditor::pickAreaFolder(
    const string& name, const string& topCat, const string& secCat,
    void* info, bool isNew
) {
    ContentManifest* tempManif = (ContentManifest*) info;
    
    auto reallyLoad = [this, tempManif] () {
        closeTopDialog();
        loadAreaFolder(tempManif->path, false, true);
    };
    
    if(
        tempManif->pack == FOLDER_NAMES::BASE_PACK &&
        !game.options.advanced.engineDev
    ) {
        openBaseContentWarningDialog(reallyLoad);
    } else {
        reallyLoad();
    }
}


/**
 * @brief Callback for when the user picks a texture from the picker.
 *
 * @param name Name of the texture.
 * @param topCat Unused.
 * @param secCat Unused.
 * @param info Unused.
 * @param isNew Unused.
 */
void AreaEditor::pickTexture(
    const string& name, const string& topCat, const string& secCat,
    void* info, bool isNew
) {
    Sector* sPtr = nullptr;
    if(sectorSelection.hasOne() || sectorSelection.isHomogenized()) {
        sPtr = game.curArea->sectors[sectorSelection.getFirstItemIdx()];
    }
    if(!sPtr) return;
    
    if(name == "Choose another...") {
        openBitmapDialog(
        [this, sPtr] (const string& bmp) {
            if(sPtr->textureInfo.bmpName == bmp) return;
            registerChange("sector texture change");
            updateTextureSuggestions(bmp);
            updateSectorTexture(sPtr, bmp);
            homogenizeSelectedSectors();
            setStatus("Picked an image successfully.");
        },
        FOLDER_NAMES::TEXTURES
        );
    } else {
        if(sPtr->textureInfo.bmpName == name) return;
        registerChange("sector texture change");
        updateTextureSuggestions(name);
        updateSectorTexture(sPtr, name);
        homogenizeSelectedSectors();
    }
}


/**
 * @brief Prepares an area state to be delivered to registerChange() later,
 * or forgotten altogether with forgetPreparedState().
 *
 * @return The prepared state.
 */
Area* AreaEditor::prepareState() {
    Area* newState = new Area();
    game.curArea->clone(*newState);
    return newState;
}


/**
 * @brief Code to run for the quick play command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::quickPlayCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!saveArea(false)) return;
    game.quickPlay.areaPath = manifest.path;
    game.quickPlay.content = manifest.path;
    game.quickPlay.editor = game.states.areaEd;
    game.quickPlay.camPos = game.editorsView.cam.center;
    game.quickPlay.camZ = game.editorsView.cam.zoom;
    leave();
}


/**
 * @brief Code to run for the quit command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::quitCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    changesMgr.askIfUnsaved(
        quitWidgetPos,
        "quitting", "quit",
        std::bind(&AreaEditor::leave, this),
    [this] () { return saveArea(false); }
    );
}


/**
 * @brief Recreates the current drawing's nodes. Useful if the data the nodes
 * were holding is stale, like if the area's state had to be reverted
 * mid-drawing.
 *
 */
void AreaEditor::recreateDrawingNodes() {
    forIdx(n, drawingNodes) {
        drawingNodes[n] = LayoutDrawingNode(this, drawingNodes[n].rawSpot);
    }
}


/**
 * @brief Redoes the latest undone change to the area using the undo history,
 * if available.
 */
void AreaEditor::redo() {
    if(redoHistory.empty()) {
        setStatus("Nothing to redo.");
        return;
    }
    
    //Let's first save the state of things right now so we can feed it into
    //the undo history afterwards.
    Area* newState = new Area();
    game.curArea->clone(*newState);
    string operationName = redoHistory.front().second;
    
    //Change the area state.
    setStateFromUndoOrRedoHistory(redoHistory.front().first);
    
    //Feed the previous state into the undo history.
    undoHistory.push_front(make_pair(newState, operationName));
    delete redoHistory.front().first;
    redoHistory.pop_front();
    
    setStatus("Redo successful: " + operationName + ".");
}


/**
 * @brief Code to run for the redo command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::redoCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(
        subState != EDITOR_SUB_STATE_NONE ||
        !isSelectionIdle() || curTransformationWidget.isMovingHandle()
    ) {
        setStatus("Can't redo in the middle of an operation!", true);
        return;
    }
    
    redo();
}


/**
 * @brief Code to run for the reference toggle command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::referenceToggleCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    showReference = !showReference;
    string stateStr = (showReference ? "Enabled" : "Disabled");
    saveReference();
    setStatus(stateStr + " reference image visibility.");
}


/**
 * @brief Saves the state of the area in the undo history.
 *
 * When this happens, a timer is set. During this timer, if the next change's
 * operation is the same as the previous one's, then it is ignored.
 * This is useful to stop, for instance, a slider
 * drag from saving several dozen operations in the undo history.
 *
 * @param operationName Name of the operation.
 * @param prePreparedState If you have the area state prepared from
 * elsewhere in the code, specify it here.
 * Otherwise, it uses the current area state.
 */
void AreaEditor::registerChange(
    const string& operationName, Area* prePreparedState
) {
    changesMgr.markAsChanged();
    
    if(game.options.areaEd.undoLimit == 0) {
        if(prePreparedState) {
            forgetPreparedState(prePreparedState);
        }
        return;
    }
    
    if(!undoSaveLockOperation.empty()) {
        if(undoSaveLockOperation == operationName) {
            undoSaveLockTimer.start();
            return;
        }
    }
    
    Area* newState = prePreparedState;
    if(!prePreparedState) {
        newState = new Area();
        game.curArea->clone(*newState);
    }
    undoHistory.push_front(make_pair(newState, operationName));
    
    forIdx(h, redoHistory) {
        delete redoHistory[h].first;
    }
    redoHistory.clear();
    
    undoSaveLockOperation = operationName;
    undoSaveLockTimer.start();
    
    updateUndoHistory();
}


/**
 * @brief Reloads all loaded areas.
 */
void AreaEditor::reloadAreas() {
    game.content.unloadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_AREA,
    }
    );
    game.content.loadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_AREA,
    },
    CONTENT_LOAD_LEVEL_BASIC
    );
}


/**
 * @brief Code to run for the reload command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::reloadCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!changesMgr.existsOnDisk()) {
        setStatus(
            "You can't reload this area since it's never been saved!", true
        );
        return;
    }
    
    changesMgr.askIfUnsaved(
        reloadWidgetPos,
        "reloading the current area", "reload",
    [this] () {
        loadAreaFolder(string(manifest.path), false, false);
    },
    [this] () { return saveArea(false); }
    );
}


/**
 * @brief Removes the current area thumbnail, if any.
 */
void AreaEditor::removeThumbnail() {
    game.curArea->thumbnail = nullptr;
}


/**
 * @brief Resets the camera's X and Y coordinates.
 */
void AreaEditor::resetCamXY() {
    game.editorsView.cam.centerTarget = Point();
}


/**
 * @brief Resets the camera's zoom.
 */
void AreaEditor::resetCamZoom() {
    zoomWithCursor(1.0f);
}


/**
 * @brief Returns to a previously prepared area state.
 *
 * @param preparedState Prepared state to return to.
 */
void AreaEditor::rollbackToPreparedState(Area* preparedState) {
    preparedState->clone(*(game.curArea));
}


/**
 * @brief Saves the area to the disk.
 *
 * @param toBackup If false, save normally.
 * If true, save to an auto-backup file.
 * @return Whether it succeeded.
 */
bool AreaEditor::saveArea(bool toBackup) {
    //First, some cleanup.
    bool deletedSectors;
    game.curArea->cleanup(&deletedSectors);
    if(deletedSectors && sectorSelection.hasAny()) {
        clearSelections();
    }
    
    //Store everything into the relevant data nodes.
    DataNode geometryFile("", "");
    DataNode mainDataFile("", "");
    game.curArea->saveGeometryToDataNode(&geometryFile);
    game.curArea->saveMainDataToDataNode(&mainDataFile);
    if(game.curArea->type == AREA_TYPE_MISSION) {
        game.curArea->saveMissionDataToDataNode(&mainDataFile);
    }
    
    //Save the thumbnail, or delete it if none.
    //al_save_bitmap is slow, so let's only write the thumbnail file
    //if there have been changes.
    if(
        (thumbnailNeedsSaving && !toBackup) ||
        (thumbnailBackupNeedsSaving && toBackup)
    ) {
        game.curArea->saveThumbnail(toBackup);
        (toBackup ? thumbnailBackupNeedsSaving : thumbnailNeedsSaving) =
            false;
    }
    
    //Finally, actually save to the disk.
    string baseFolderPath =
        toBackup ? game.curArea->userDataPath : manifest.path;
    string mainDataFilePath =
        baseFolderPath + "/" + FILE_NAMES::AREA_MAIN_DATA;
    string geometryFilePath =
        baseFolderPath + "/" + FILE_NAMES::AREA_GEOMETRY;
        
    bool geoSaveOk = geometryFile.saveFile(geometryFilePath);
    bool mainDataSaveOk = mainDataFile.saveFile(mainDataFilePath);
    
    if(!geoSaveOk || !mainDataSaveOk) {
        showOSMessageBox(
            nullptr, "Save failed!",
            "Could not save the area!",
            (
                "An error occurred while saving the area to the folder \"" +
                baseFolderPath + "\". "
                "Make sure that the folder exists and it is not read-only, "
                "and try again."
            ).c_str(),
            nullptr,
            ALLEGRO_MESSAGEBOX_WARN
        );
        
        setStatus("Could not save the area!", true);
        
    }
    
    //Set up some things post-save.
    backupTimer.start(game.options.areaEd.backupInterval);
    
    saveReference();
    game.content.areas.saveAreaReminders(game.curArea);
    
    bool saveSuccessful = geoSaveOk && mainDataSaveOk;
    if(saveSuccessful && !toBackup) {
        //If this was a normal save, save the backup too, so that the
        //maker doesn't have an outdated backup.
        saveBackup();
        
        changesMgr.markAsSaved();
        setStatus("Saved area successfully.");
        
        updateHistory(
            game.options.areaEd.history, manifest, game.curArea->name
        );
    }
    
    return saveSuccessful;
}


/**
 * @brief Saves the area onto a backup file.
 */
void AreaEditor::saveBackup() {

    //Restart the timer.
    backupTimer.start(game.options.areaEd.backupInterval);
    
    saveArea(true);
}


/**
 * @brief Code to run for the save button command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::saveCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!saveArea(false)) {
        return;
    }
}


/**
 * @brief Saves the reference data to the disk, in the area's
 * reference config file.
 */
void AreaEditor::saveReference() {
    string filePath =
        game.curArea->userDataPath + "/" +
        FILE_NAMES::AREA_REFERENCE_CONFIG;
        
    if(!referenceBitmap) {
        //The user doesn't want a reference any more.
        //Delete its config file.
        al_remove_filename(filePath.c_str());
        return;
    }
    
    DataNode referenceFile("", "");
    GetterWriter rGW(&referenceFile);
    
    rGW.write("file", referenceFilePath);
    rGW.write("center", referenceRect.center);
    rGW.write("size", referenceRect.size);
    rGW.write("tint", referenceTint);
    rGW.write("visible", showReference);
    
    referenceFile.saveFile(filePath);
}


/**
 * @brief Code to run for the select all command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::selectAllCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(subState == EDITOR_SUB_STATE_NONE && isSelectionIdle()) {
        if(state == EDITOR_STATE_LAYOUT) {
            vertexSelection.addAll(game.curArea->vertexes.size());
            edgeSelection.addAll(game.curArea->vertexes.size());
            sectorSelection.addAll(game.curArea->sectors.size());
            
        } else if(state == EDITOR_STATE_MOBS) {
            mobSelection.addAll(game.curArea->mobGenerators.size());
            
        } else if(state == EDITOR_STATE_PATHS) {
            pathStopSelection.addAll(game.curArea->pathStops.size());
            pathLinkSelection.addAll(game.curArea->editorPathLinks.size());
            
        } else if(state == EDITOR_STATE_DETAILS) {
            switch(detailsMode) {
            case DETAILS_MODE_DATA: {
                break;
            } case DETAILS_MODE_DECALS: {
                decalSelection.addAll(game.curArea->decals.size());
                break;
            } case DETAILS_MODE_SHADOWS: {
                shadowSelection.addAll(game.curArea->treeShadows.size());
                break;
            }
            }
            
        } else if(state == EDITOR_STATE_GAMEPLAY) {
            regionSelection.addAll(game.curArea->regions.size());
            
        } else if(state == EDITOR_STATE_REVIEW) {
            reminderSelection.addAll(game.curArea->reminders.size());
            
        }
        
    } else if(
        subState == EDITOR_SUB_STATE_MISSION_MOBS
    ) {
        registerChange("mission mob group choice change");
        game.curArea->mission.mobGroups[
            curMobGroupIdx
        ].mobIdxs.clear();
        forIdx(m, game.curArea->mobGenerators) {
            game.curArea->mission.mobGroups[
                curMobGroupIdx
            ].mobIdxs.push_back(m);
        }
    }
}


/**
 * @brief Code to run for the selection filter command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::selectionFilterCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    clearSelections();
    if(!isShiftPressed) {
        selectionFilter =
            (SELECTION_FILTER)
            sumAndWrap(selectionFilter, 1, N_SELECTION_FILTERS);
    } else {
        selectionFilter =
            (SELECTION_FILTER)
            sumAndWrap(selectionFilter, -1, N_SELECTION_FILTERS);
    }
    
    string finalStatusText = "Set selection filter to ";
    switch(selectionFilter) {
    case SELECTION_FILTER_SECTORS: {
        finalStatusText += "sectors + edges + vertexes";
        break;
    } case SELECTION_FILTER_EDGES: {
        finalStatusText += "edges + vertexes";
        break;
    } case SELECTION_FILTER_VERTEXES: {
        finalStatusText += "vertexes";
        break;
    } case N_SELECTION_FILTERS: {
        break;
    }
    }
    finalStatusText += ".";
    setStatus(finalStatusText);
}


/**
 * @brief Selects all path stops with the given label.
 *
 * @param label Label to search for.
 */
void AreaEditor::selectPathStopsWithLabel(const string& label) {
    clearSelections();
    forIdx(s, game.curArea->pathStops) {
        if(game.curArea->pathStops[s]->label == label) {
            pathStopSelection.add(s);
        }
    }
}


/**
 * @brief Sets the vector of points that make up a new circle sector.
 */
void AreaEditor::setNewCircleSectorPoints() {
    Angle anchorAngle =
        getAngle(newCircleSectorCenter, newCircleSectorAnchor);
    Angle cursorAngle =
        getAngle(newCircleSectorCenter, game.editorsView.mouseCursorWorldPos);
    float radius =
        Distance(
            newCircleSectorCenter, newCircleSectorAnchor
        ).toFloat();
    Angle angleDiff =
        getAngleSmallestDiff(cursorAngle, anchorAngle);
        
    size_t nPoints = AREA_EDITOR::MAX_CIRCLE_SECTOR_POINTS;
    if(angleDiff > 0) {
        nPoints = round(TAU / angleDiff);
    }
    nPoints =
        std::clamp(
            (unsigned char) nPoints,
            AREA_EDITOR::MIN_CIRCLE_SECTOR_POINTS,
            AREA_EDITOR::MAX_CIRCLE_SECTOR_POINTS
        );
        
    newCircleSectorPoints.clear();
    for(size_t p = 0; p < nPoints; p++) {
        float deltaA = (TAU / nPoints) * p;
        newCircleSectorPoints.push_back(
            Point(
                newCircleSectorCenter.x +
                radius * cos(anchorAngle + deltaA),
                newCircleSectorCenter.y +
                radius * sin(anchorAngle + deltaA)
            )
        );
    }
    
    newCircleSectorValidEdges.clear();
    for(size_t p = 0; p < nPoints; p++) {
        Point next = getNextInVectorByIdx(newCircleSectorPoints, p);
        bool valid = true;
        
        forIdx(e, game.curArea->edges) {
            Edge* ePtr = game.curArea->edges[e];
            
            if(
                lineSegsIntersect(
                    v2p(ePtr->vertexes[0]), v2p(ePtr->vertexes[1]),
                    newCircleSectorPoints[p], next,
                    nullptr, nullptr
                )
            ) {
                valid = false;
                break;
            }
        }
        
        newCircleSectorValidEdges.push_back(valid);
    }
}


/**
 * @brief Sets the status text based on how many things are selected.
 */
void AreaEditor::setSelectionStatusText() {
    setStatus();
    
    if(game.curArea && !game.curArea->problems.nonSimples.empty()) {
        emitTriangulationErrorStatusBarMessage(
            game.curArea->problems.nonSimples.begin()->second
        );
    }
    
    switch(state) {
    case EDITOR_STATE_LAYOUT: {
        if(vertexSelection.hasAny()) {
            setStatus(
                "Selected " +
                amountStr(
                    (int) sectorSelection.getCount(), "sector"
                ) +
                ", " +
                amountStr(
                    (int) edgeSelection.getCount(), "edge"
                ) +
                ", " +
                amountStr(
                    (int) vertexSelection.getCount(), "vertex", "vertexes"
                ) +
                "."
            );
        }
        break;
        
    } case EDITOR_STATE_MOBS: {
        if(mobSelection.hasAny()) {
            setStatus(
                "Selected " +
                amountStr((int) mobSelection.getCount(), "object") + "."
            );
        }
        break;
        
    } case EDITOR_STATE_PATHS: {
        if(pathStopSelection.hasAny() || pathLinkSelection.hasAny()) {
            setStatus(
                "Selected " +
                amountStr((int) pathStopSelection.getCount(), "path stop") +
                ", " +
                amountStr((int) pathLinkSelection.getCount(), "path link") +
                "."
            );
        }
        break;
        
    } case EDITOR_STATE_DETAILS: {
        switch(detailsMode) {
        case DETAILS_MODE_DATA: {
            break;
        } case DETAILS_MODE_DECALS: {
            if(decalSelection.hasAny()) {
                setStatus(
                    "Selected " +
                    getAmountOrIdxDescription(
                        decalSelection.getSingleItemIdx(),
                        decalSelection.getCount(), "decal"
                    ) + "."
                );
            }
            break;
        } case DETAILS_MODE_SHADOWS: {
            if(shadowSelection.hasAny()) {
                setStatus(
                    "Selected " +
                    getAmountOrIdxDescription(
                        shadowSelection.getSingleItemIdx(),
                        shadowSelection.getCount(), "tree shadow"
                    ) + "."
                );
            }
            break;
        }
        }
        break;
        
    } case EDITOR_STATE_GAMEPLAY: {
        if(regionSelection.hasAny()) {
            setStatus(
                "Selected " +
                getAmountOrIdxDescription(
                    regionSelection.getSingleItemIdx(),
                    regionSelection.getCount(), "region"
                ) + "."
            );
        }
        break;
        
    } case EDITOR_STATE_REVIEW: {
        if(reminderSelection.hasAny()) {
            setStatus(
                "Selected " +
                getAmountOrIdxDescription(
                    reminderSelection.getSingleItemIdx(),
                    reminderSelection.getCount(), "reminder"
                ) + "."
            );
        }
        break;
        
    }
    }
}


/**
 * @brief Changes the state of the area using one of the saved states in the
 * undo history or redo history.
 *
 * @param state State to load.
 */
void AreaEditor::setStateFromUndoOrRedoHistory(Area* state) {
    state->clone(*(game.curArea));
    
    undoSaveLockTimer.stop();
    undoSaveLockOperation.clear();
    updateUndoHistory();
    
    clearSelections();
    clearCircleSector();
    clearLayoutDrawing();
    clearLayoutMoving();
    clearProblems();
    
    updateAllEdgeOffsetCaches();
    
    pathPreview.clear(); //Clear so it doesn't reference deleted stops.
    pathPreviewTimer.start(false);
    
    changesMgr.markAsChanged();
}


/**
 * @brief Sets up the editor for a new area,
 * be it from an existing file or from scratch, after the actual creation/load
 * takes place.
 */
void AreaEditor::setupForNewAreaPost() {
    clearUndoHistory();
    updateUndoHistory();
    updateAllEdgeOffsetCaches();
}


/**
 * @brief Sets up the editor for a new area,
 * be it from an existing file or from scratch, before the actual creation/load
 * takes place.
 */
void AreaEditor::setupForNewAreaPre() {
    clearCurrentArea();
    manifest.clear();
    
    game.editorsView.cam.zoom = 1.0f;
    game.editorsView.cam.center = Point();
    
    state = EDITOR_STATE_MAIN;
    
    //At this point we'll have nearly unloaded some assets like the thumbnail.
    //Since Dear ImGui still hasn't rendered the current frame, which could
    //have had those assets visible, if it tries now it'll crash. So skip.
    game.skipDearImGuiFrame = true;
}


/**
 * @brief Sets up the editor's logic to split a sector.
 */
void AreaEditor::setupSectorSplit() {
    if(drawingNodes.size() < 2) {
        cancelLayoutDrawing();
        return;
    }
    
    sectorSplitInfo.preSplitAreaData = prepareState();
    
    //The idea is as follows: To split the working sector, we create a new
    //sector that takes up some of the same area as the working sector.
    //To do so, we traverse the sector's edges, from the last split point,
    //until we find the first split point. That path, plus the split, make up
    //the new sector.
    //Normally that's all, but if the cut is made against inner sectors of
    //the working sector, things get a bit trickier.
    //If the edges we traversed end up creating a sector that consumers that
    //inner sector, that won't do. Instead, the inner sector will have to be
    //created based on traversal in the opposite direction.
    //At the end, when the new sector is made, check its insides to see if
    //it must adopt some of the working sector's children sectors.
    
    //Figure out what the working sector is.
    //The middle point of two drawing nodes will always be in the working
    //sector, so it's a great place to check.
    sectorSplitInfo.workingSector =
        getSectorUnderPoint(
            (drawingNodes[0].snappedSpot + drawingNodes[1].snappedSpot) /
            2.0f
        );
    sectorSplitInfo.workingSectorOldEdges.clear();
    if(sectorSplitInfo.workingSector) {
        sectorSplitInfo.workingSectorOldEdges =
            sectorSplitInfo.workingSector->edges;
    } else {
        forIdx(e, game.curArea->edges) {
            Edge* ePtr = game.curArea->edges[e];
            if(ePtr->sectors[0] == nullptr || ePtr->sectors[1] == nullptr) {
                sectorSplitInfo.workingSectorOldEdges.push_back(ePtr);
            }
        }
    }
    
    //First, create vertexes wherever necessary.
    createDrawingVertexes();
}


/**
 * @brief Code to run for the snap mode command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::snapModeCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(!isShiftPressed) {
        game.options.areaEd.snapMode =
            (AreaEditor::SNAP_MODE)
            sumAndWrap(game.options.areaEd.snapMode, 1, N_SNAP_MODES);
    } else {
        game.options.areaEd.snapMode =
            (AreaEditor::SNAP_MODE)
            sumAndWrap(game.options.areaEd.snapMode, -1, N_SNAP_MODES);
    }
    
    string finalStatusText = "Set snap mode to ";
    switch(game.options.areaEd.snapMode) {
    case SNAP_MODE_GRID: {
        finalStatusText += "grid";
        break;
    } case SNAP_MODE_VERTEXES: {
        finalStatusText += "vertexes";
        break;
    } case SNAP_MODE_EDGES: {
        finalStatusText += "edges";
        break;
    } case SNAP_MODE_NOTHING: {
        finalStatusText += "nothing";
        break;
    } case N_SNAP_MODES: {
        break;
    }
    }
    finalStatusText += ".";
    setStatus(finalStatusText);
}


/**
 * @brief Procedure to start moving the selected vertexes.
 */
void AreaEditor::startLayoutMoving() {
    if(moving) return;
    
    preMoveAreaData = prepareState();
    
    preMovePivotVertex = nullptr;
    Distance closestDist;
    
    const set<size_t>& selectedVertexes = vertexSelection.getItemIdxs();
    for(size_t idx : selectedVertexes) {
        Distance d(
            game.editorsView.mouseCursorWorldPos,
            v2p(game.curArea->vertexes[idx])
        );
        if(!preMovePivotVertex || d < closestDist) {
            preMovePivotVertex = game.curArea->vertexes[idx];
            closestDist = d;
        }
    }
    
    moving = true;
}


/**
 * @brief Procedure to start moving the selected path stops.
 */
void AreaEditor::startPathStopMove() {
    if(moving) return;
    
    preMovePivotStop = nullptr;
    Distance closestDist;
    
    const set<size_t>& selectedStops = pathStopSelection.getItemIdxs();
    for(size_t idx : selectedStops) {
        Distance d(
            game.editorsView.mouseCursorWorldPos,
            game.curArea->pathStops[idx]->center
        );
        if(!preMovePivotStop || d < closestDist) {
            preMovePivotStop = game.curArea->pathStops[idx];
            closestDist = d;
        }
    }
    
    moving = true;
}


/**
 * @brief Traverses a sector's edges, in order, going from neighbor to neighbor.
 *
 * Traversal starts at a vertex, and during stage 1, the encountered
 * edges/vertexes are saved in the first set of vectors.
 * The direction of travel depends on whatever the first edge is in the
 * list of edges connected to the first vertex.
 * Eventually, we should find the checkpoint vertex during traversal;
 * at this point, the algorithm will switch to stage 2 and start over,
 * this time going in the opposite direction from before, and
 * saving encountered edges/vertexes in the second set of vectors.
 * Finally, the traversal should stop when the checkpoint vertex is hit again.
 * If the sector has inner sectors, not all edges will be encountered, since
 * this algorithm only goes neighbor by neighbor.
 * If the checkpoint vertex is never found, stage 2's data will be empty.
 *
 * @param sPtr Sector to traverse.
 * @param begin Vertex to begin in.
 * @param checkpoint Vertex to switch stages at.
 * @param edges Pointer to an array of two vectors.
 * Edges encountered during each stage are inserted into either one
 * of these vectors.
 * @param vertexes Pointer to an array of two vectors.
 * Vertexes encountered during each stage are inserted into either one
 * of these vectors.
 * @param workingSectorLeft This bool will be set to true if,
 * during stage 1 traversal, the working sector is to the left,
 * and false if to the right.
 */
void AreaEditor::traverseSectorForSplit(
    const Sector* sPtr, Vertex* begin, const Vertex* checkpoint,
    vector<Edge*>* edges, vector<Vertex*>* vertexes,
    bool* workingSectorLeft
) {
    Edge* firstEPtr = nullptr;
    unsigned char firstEdgeVisits = 0;
    
    for(unsigned char s = 0; s < 2; s++) {
        Vertex* vPtr = begin;
        Vertex* prevVPtr = nullptr;
        Angle prevEAngle = TAU / 2.0f;
        
        while(true) {
            Edge* nextEPtr = nullptr;
            Angle nextEAngle = 0.0f;
            Vertex* nextVPtr = nullptr;
            
            findTraceEdge(
                vPtr, prevVPtr, sPtr, prevEAngle, s == 0,
                &nextEPtr, &nextEAngle, &nextVPtr, nullptr
            );
            
            if(!nextEPtr) {
                return;
            }
            
            if(!firstEPtr) {
                firstEPtr = nextEPtr;
                //In stage 1, traveling in this direction, is the
                //working sector to the left or to the right?
                if(nextEPtr->vertexes[0] == begin) {
                    //This edge travels in the same direction as us. Side 0 is
                    //to the left, side 1 is to the right, so just check if the
                    //working sector is to the left.
                    *workingSectorLeft = (nextEPtr->sectors[0] == sPtr);
                } else {
                    //This edge travels the opposite way. Same logic as above,
                    //but reversed.
                    *workingSectorLeft = (nextEPtr->sectors[1] == sPtr);
                }
            }
            
            prevVPtr = vPtr;
            prevEAngle = nextEAngle;
            vPtr = nextVPtr;
            
            edges[s].push_back(nextEPtr);
            vertexes[s].push_back(nextVPtr);
            
            if(nextVPtr == checkpoint) {
                //Enter stage 2, or quit.
                break;
            }
            
            if(nextEPtr == firstEPtr) {
                firstEdgeVisits++;
                if(firstEdgeVisits == 2) {
                    //We retreaded old ground without finding the checkpoint?
                    //Finish the algorithm right now.
                    return;
                }
            }
        }
    }
}


/**
 * @brief Undoes the last change to the area using the undo history,
 * if available.
 */
void AreaEditor::undo() {
    if(undoHistory.empty()) {
        setStatus("Nothing to undo.");
        return;
    }
    
    //Let's first save the state of things right now so we can feed it into
    //the redo history afterwards.
    Area* newState = new Area();
    game.curArea->clone(*newState);
    string operationName = undoHistory.front().second;
    
    //Change the area state.
    setStateFromUndoOrRedoHistory(undoHistory.front().first);
    
    //Feed the previous state into the redo history.
    redoHistory.push_front(make_pair(newState, operationName));
    delete undoHistory.front().first;
    undoHistory.pop_front();
    
    setStatus("Undo successful: " + operationName + ".");
}


/**
 * @brief Code to run for the undo command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::undoCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(
        subState != EDITOR_SUB_STATE_NONE ||
        !isSelectionIdle() || curTransformationWidget.isMovingHandle()
    ) {
        setStatus("Can't undo in the middle of an operation!", true);
        return;
    }
    
    undo();
}


/**
 * @brief Undoes the last placed layout drawing node.
 */
void AreaEditor::undoLayoutDrawingNode() {
    if(drawingNodes.empty()) return;
    eraseInVector(drawingNodes, drawingNodes.size() - 1);
    if(
        sectorSplitInfo.uselessSplitPart2Checkpoint != INVALID &&
        drawingNodes.size() < sectorSplitInfo.uselessSplitPart2Checkpoint
    ) {
        //Back to before useless split part 2. Remove the checkpoint.
        sectorSplitInfo.uselessSplitPart2Checkpoint = INVALID;
    }
    updateLayoutDrawingStatusText();
}


/**
 * @brief Unloads the editor from memory.
 */
void AreaEditor::unload() {
    Editor::unload();
    
    clearUndoHistory();
    
    if(copyBufferSector) {
        delete copyBufferSector;
        copyBufferSector = nullptr;
    }
    if(copyBufferEdge) {
        delete copyBufferEdge;
        copyBufferEdge = nullptr;
    }
    if(copyBufferMob) {
        delete copyBufferMob;
        copyBufferMob = nullptr;
    }
    if(copyBufferPathLink) {
        delete copyBufferPathLink;
        copyBufferPathLink = nullptr;
    }
    
    clearCurrentArea();
    
    game.content.unloadAll(
    vector<CONTENT_TYPE> {
        CONTENT_TYPE_AREA,
        CONTENT_TYPE_WEATHER_CONDITION,
        CONTENT_TYPE_MOB_TYPE,
        CONTENT_TYPE_MOB_ANIMATION,
        CONTENT_TYPE_HAZARD,
        CONTENT_TYPE_SPRAY_TYPE,
        CONTENT_TYPE_LIQUID,
        CONTENT_TYPE_GLOBAL_ANIMATION,
        CONTENT_TYPE_SPIKE_DAMAGE_TYPE,
        CONTENT_TYPE_STATUS_TYPE,
        CONTENT_TYPE_PARTICLE_GEN,
    }
    );
}


/**
 * @brief Updates all edge offset caches relevant to the area editor.
 */
void AreaEditor::updateAllEdgeOffsetCaches() {
    game.wallSmoothingEffectCaches.clear();
    game.wallSmoothingEffectCaches.insert(
        game.wallSmoothingEffectCaches.begin(),
        game.curArea->edges.size(),
        EdgeOffsetCache()
    );
    updateOffsetEffectCaches(
        game.wallSmoothingEffectCaches,
        unordered_set<Vertex*>(
            game.curArea->vertexes.begin(),
            game.curArea->vertexes.end()
        ),
        doesEdgeHaveLedgeSmoothing,
        getLedgeSmoothingLength,
        getLedgeSmoothingColor
    );
    game.wallShadowEffectCaches.clear();
    game.wallShadowEffectCaches.insert(
        game.wallShadowEffectCaches.begin(),
        game.curArea->edges.size(),
        EdgeOffsetCache()
    );
    updateOffsetEffectCaches(
        game.wallShadowEffectCaches,
        unordered_set<Vertex*>(
            game.curArea->vertexes.begin(),
            game.curArea->vertexes.end()
        ),
        doesEdgeHaveWallShadow,
        getWallShadowLength,
        getWallShadowColor
    );
    game.liquidLimitEffectCaches.clear();
    game.liquidLimitEffectCaches.insert(
        game.liquidLimitEffectCaches.begin(),
        game.curArea->edges.size(),
        EdgeOffsetCache()
    );
    updateOffsetEffectCaches(
        game.liquidLimitEffectCaches,
        unordered_set<Vertex*>(
            game.curArea->vertexes.begin(),
            game.curArea->vertexes.end()
        ),
        doesEdgeHaveLiquidLimit,
        getLiquidLimitLength,
        getLiquidLimitColor
    );
}


/**
 * @brief Updates the status text according to what's going on in the current
 * sector drawing.
 *
 */
void AreaEditor::updateLayoutDrawingStatusText() {
    bool uselessSplitPart2 = false;
    if(
        sectorSplitInfo.uselessSplitPart2Checkpoint !=
        INVALID &&
        drawingNodes.size() >=
        sectorSplitInfo.uselessSplitPart2Checkpoint
    ) {
        uselessSplitPart2 = true;
    }
    
    if(uselessSplitPart2) {
        setStatus(
            "To split this sector, continue your "
            "drawing to make a new sector."
        );
    } else {
        setStatus("Use the canvas to draw a sector.");
    }
}


/**
 * @brief Updates the reference image's bitmap, since its file name
 * just changed.
 */
void AreaEditor::updateReference() {
    if(referenceBitmap && referenceBitmap != game.bmpError) {
        al_destroy_bitmap(referenceBitmap);
    }
    referenceBitmap = nullptr;
    
    if(!referenceFilePath.empty()) {
        referenceBitmap =
            loadBmp(referenceFilePath, nullptr, false, true, true);
            
        if(
            referenceRect.size.x == 0 ||
            referenceRect.size.y == 0
        ) {
            //Let's assume this is a new reference. Reset sizes and tint.
            referenceRect.size = getBitmapDimensions(referenceBitmap);
            referenceTint = AREA_EDITOR::DEF_REFERENCE_TINT;
        }
    } else {
        referenceRect.center = Point();
        referenceRect.size = Point();
    }
}


/**
 * @brief Updates a sector's texture.
 *
 * @param sPtr Sector to update.
 * @param internalName Internal name of the new texture.
 */
void AreaEditor::updateSectorTexture(
    Sector* sPtr, const string& internalName
) {
    game.content.bitmaps.list.free(sPtr->textureInfo.bmpName);
    sPtr->textureInfo.bmpName = internalName;
    sPtr->textureInfo.bitmap = game.content.bitmaps.list.get(internalName);
}


/**
 * @brief Used when the user changed the selection, in order to select some
 * other things the managers may decide as requirements.
 */
void AreaEditor::updateSelectionRequirements() {
    const set<size_t>& selectedSectors = sectorSelection.getItemIdxs();
    for(size_t sIdx : selectedSectors) {
        Sector* sPtr = game.curArea->sectors[sIdx];
        forIdx(e, sPtr->edges) {
            edgeSelection.add(game.curArea->findEdgeIdx(sPtr->edges[e]));
        }
    }
    
    const set<size_t>& selectedEdges = edgeSelection.getItemIdxs();
    for(size_t eIdx : selectedEdges) {
        vertexSelection.add(game.curArea->edges[eIdx]->vertexIdxs[0]);
        vertexSelection.add(game.curArea->edges[eIdx]->vertexIdxs[1]);
    }
}


/**
 * @brief Updates the list of texture suggestions, adding a new one or
 * bumping it up.
 *
 * @param n Name of the chosen texture.
 */
void AreaEditor::updateTextureSuggestions(const string& n) {
    //First, check if it exists.
    size_t pos = INVALID;
    
    forIdx(s, textureSuggestions) {
        if(textureSuggestions[s].name == n) {
            pos = s;
            break;
        }
    }
    
    if(pos == 0) {
        //Already #1? Never mind.
        return;
    } else if(pos == INVALID) {
        //If it doesn't exist, create it and add it to the top.
        textureSuggestions.insert(
            textureSuggestions.begin(),
            TextureSuggestion(n)
        );
    } else {
        //Otherwise, remove it from its spot and bump it to the top.
        TextureSuggestion s = textureSuggestions[pos];
        eraseInVector(textureSuggestions, pos);
        textureSuggestions.insert(textureSuggestions.begin(), s);
    }
    
    if(textureSuggestions.size() > AREA_EDITOR::MAX_TEXTURE_SUGGESTIONS) {
        textureSuggestions[textureSuggestions.size() - 1].destroy();
        eraseInVector(textureSuggestions, textureSuggestions.size() - 1);
    }
}


/**
 * @brief Updates the state and description of the undo button based on
 * the undo history.
 */
void AreaEditor::updateUndoHistory() {
    while(undoHistory.size() > game.options.areaEd.undoLimit) {
        undoHistory.pop_back();
    };
}


/**
 * @brief Code to run for the zoom and position reset command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::zoomAndPosResetCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    if(game.editorsView.cam.zoomTarget == 1.0f) {
        game.editorsView.cam.centerTarget = Point();
    } else {
        game.editorsView.cam.zoomTarget = 1.0f;
    }
}


/**
 * @brief Code to run for the zoom everything command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::zoomEverythingCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    bool gotSomething = false;
    RectCorners camera;
    
    forIdx(v, game.curArea->vertexes) {
        Vertex* vPtr = game.curArea->vertexes[v];
        if(vPtr->x < camera.tl.x || !gotSomething) {
            camera.tl.x = vPtr->x;
        }
        if(vPtr->y < camera.tl.y || !gotSomething) {
            camera.tl.y = vPtr->y;
        }
        if(vPtr->x > camera.br.x || !gotSomething) {
            camera.br.x = vPtr->x;
        }
        if(vPtr->y > camera.br.y || !gotSomething) {
            camera.br.y = vPtr->y;
        }
        gotSomething = true;
    }
    
    forIdx(m, game.curArea->mobGenerators) {
        MobGen* mPtr = game.curArea->mobGenerators[m];
        if(mPtr->center.x < camera.tl.x || !gotSomething) {
            camera.tl.x = mPtr->center.x;
        }
        if(mPtr->center.y < camera.tl.y || !gotSomething) {
            camera.tl.y = mPtr->center.y;
        }
        if(mPtr->center.x > camera.br.x || !gotSomething) {
            camera.br.x = mPtr->center.x;
        }
        if(mPtr->center.y > camera.br.y || !gotSomething) {
            camera.br.y = mPtr->center.y;
        }
        gotSomething = true;
    }
    
    forIdx(s, game.curArea->pathStops) {
        PathStop* sPtr = game.curArea->pathStops[s];
        if(sPtr->center.x < camera.tl.x || !gotSomething) {
            camera.tl.x = sPtr->center.x;
        }
        if(sPtr->center.y < camera.tl.y || !gotSomething) {
            camera.tl.y = sPtr->center.y;
        }
        if(sPtr->center.x > camera.br.x || !gotSomething) {
            camera.br.x = sPtr->center.x;
        }
        if(sPtr->center.y > camera.br.y || !gotSomething) {
            camera.br.y = sPtr->center.y;
        }
        gotSomething = true;
    }
    
    if(!gotSomething) return;
    
    centerCamera(camera);
}


/**
 * @brief Code to run for the zoom in command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::zoomInCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    game.editorsView.cam.zoomTarget =
        std::clamp(
            game.editorsView.cam.zoomTarget +
            game.editorsView.cam.zoom * EDITOR::KEYBOARD_CAM_ZOOM,
            zoomMinLevel, zoomMaxLevel
        );
}


/**
 * @brief Code to run for the zoom out command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::zoomOutCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    game.editorsView.cam.zoomTarget =
        std::clamp(
            game.editorsView.cam.zoomTarget -
            game.editorsView.cam.zoom * EDITOR::KEYBOARD_CAM_ZOOM,
            zoomMinLevel, zoomMaxLevel
        );
}


/**
 * @brief Code to run for the zoom selection command.
 *
 * @param inputValue Value of the player input for the command.
 */
void AreaEditor::zoomSelectionCmd(float inputValue) {
    if(inputValue < 0.5f) return;
    
    Editor::zoomToSelection();
}


/**
 * @brief Constructs a new layout drawing node object.
 *
 * @param aePtr Pointer to the area editor instance in charge.
 * @param mouseClick Coordinates of the mouse click.
 */
AreaEditor::LayoutDrawingNode::LayoutDrawingNode(
    const AreaEditor* aePtr, const Point& mouseClick
) :
    rawSpot(mouseClick),
    snappedSpot(mouseClick) {
    
    vector<std::pair<Distance, Vertex*> > mergeVertexes =
        getMergeVertexes(
            mouseClick, game.curArea->vertexes,
            AREA_EDITOR::VERTEX_MERGE_RADIUS / game.editorsView.cam.zoom
        );
    if(!mergeVertexes.empty()) {
        sort(
            mergeVertexes.begin(), mergeVertexes.end(),
            [] (
                std::pair<Distance, Vertex*> v1, std::pair<Distance, Vertex*> v2
        ) -> bool {
            return v1.first < v2.first;
        }
        );
        onVertex = mergeVertexes[0].second;
        onVertexIdx = game.curArea->findVertexIdx(onVertex);
    }
    
    if(onVertex) {
        snappedSpot.x = onVertex->x;
        snappedSpot.y = onVertex->y;
        
    } else {
        onEdge = aePtr->getEdgeUnderPoint(mouseClick);
        
        if(onEdge) {
            onEdgeIdx = game.curArea->findEdgeIdx(onEdge);
            snappedSpot =
                getClosestPointInLineSeg(
                    v2p(onEdge->vertexes[0]), v2p(onEdge->vertexes[1]),
                    mouseClick
                );
                
        } else {
            onSector = getSector(mouseClick, &onSectorIdx, false);
            
        }
    }
}


/**
 * @brief Constructs a new layout drawing node object.
 *
 */
AreaEditor::LayoutDrawingNode::LayoutDrawingNode() {
}


/**
 * @brief Constructs a new texture suggestion object.
 *
 * @param n File name of the texture.
 */
AreaEditor::TextureSuggestion::TextureSuggestion(
    const string& n
) :
    bmp(nullptr),
    name(n) {
    
    bmp = game.content.bitmaps.list.get(name, nullptr, false);
}


/**
 * @brief Destroys a texture suggestion.
 */
void AreaEditor::TextureSuggestion::destroy() {
    game.content.bitmaps.list.free(name);
}
