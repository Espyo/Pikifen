/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for program initializer and uninitializer functions.
 */

#pragma once

#include "../content/animation/animation.hpp"
#include "../lib/data_file/data_file.hpp"


void initAllegro();
void initControls();
void initDearImGui();
void initDearImGuiColors();
void initDebugConfig();
void initErrorBitmap();
void initSignalHandlers();
void initEventThings(ALLEGRO_TIMER*& timer, ALLEGRO_EVENT_QUEUE*& queue);
void initFsmEventTypes();
void initInventoryItems();
void initMakerToolTypes();
void initMisc();
void initMiscDatabases();
void initScriptActionTypes();
void initMobCategories();

void destroyAllegro();
void destroyEventThings(ALLEGRO_TIMER*& timer, ALLEGRO_EVENT_QUEUE*& queue);
void destroyImGui();
void destroyMisc();
void destroyMobCategories();
