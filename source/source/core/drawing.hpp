/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for the drawing-related functions.
 */

#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include "../content/other/liquid.hpp"
#include "controls_mediator.hpp"
#include "misc_structs.hpp"


namespace BIND_INPUT_ICON {
extern const ALLEGRO_COLOR BASE_OUTLINE_COLOR;
extern const ALLEGRO_COLOR BASE_RECT_COLOR;
extern const ALLEGRO_COLOR BASE_TEXT_COLOR;
extern const float PADDING;
extern const float OUTLINE_THICKNESS;
}


namespace DRAWING {
extern const float CAM_SHAKE_DROPOFF_DIST;
extern const float CAM_SHAKE_MAX_OFFSET;
extern const float DEF_HEALTH_WHEEL_RADIUS;
extern const ALLEGRO_COLOR HITBOX_COLOR_ATTACK;
extern const ALLEGRO_COLOR HITBOX_COLOR_DISABLED;
extern const ALLEGRO_COLOR HITBOX_COLOR_NORMAL;
extern const ALLEGRO_COLOR HITBOX_OUTLINE_COLOR_ATTACK;
extern const ALLEGRO_COLOR HITBOX_OUTLINE_COLOR_DISABLED;
extern const ALLEGRO_COLOR HITBOX_OUTLINE_COLOR_NORMAL;
extern const float INVENTORY_SHORTCUT_DISPLAY_DURATION;
extern const float LEADER_CURSOR_PTS_ALPHA_SPEED;
extern const float LIQUID_WOBBLE_DELTA_X;
extern const float LIQUID_WOBBLE_TIME_SCALE;
extern const int LOADING_SCREEN_PADDING;
extern const float LOADING_SCREEN_SUBTEXT_SCALE;
extern const float LOADING_SCREEN_TEXT_HEIGHT;
extern const float LOADING_SCREEN_TEXT_WIDTH;
extern const ALLEGRO_COLOR UNRESPONSIVE_BUTTON_TINT;
}


//Icons for the menu buttons.
enum MENU_ICON {
    //Main menu play button.
    MENU_ICON_PLAY,
    
    //Main menu make button.
    MENU_ICON_MAKE,
    
    //Main menu help button.
    MENU_ICON_HELP,
    
    //Main menu options button.
    MENU_ICON_OPTIONS,
    
    //Main menu statistics button.
    MENU_ICON_STATISTICS,
    
    //Main menu quit button.
    MENU_ICON_QUIT,
    
    //Main menu simple areas button.
    MENU_ICON_SIMPLE_AREAS,
    
    //Main menu missions button.
    MENU_ICON_MISSIONS,
    
    //Main menu animation editor button.
    MENU_ICON_ANIM_EDITOR,
    
    //Main menu area editor button.
    MENU_ICON_AREA_EDITOR,
    
    //Main menu particle editor button.
    MENU_ICON_PARTICLE_EDITOR,
    
    //Main menu GUI editor button.
    MENU_ICON_GUI_EDITOR,
    
    //Options menu controls button.
    MENU_ICON_CONTROLS,
    
    //Options menu graphics button.
    MENU_ICON_GRAPHICS,
    
    //Options menu audio button.
    MENU_ICON_AUDIO,
    
    //Options menu packs button.
    MENU_ICON_PACKS,
    
    //Options menu misc. button.
    MENU_ICON_OPTIONS_MISC,
};


void drawAreaBackgroundTexture(
    const Viewport& view, float alpha, ALLEGRO_BITMAP* bmpOutput
);
void drawBackgroundLogos(
    float timeSpent, size_t rows, size_t cols,
    const Point& logoSize, const ALLEGRO_COLOR& tint,
    const Point& speed, float rotationSpeed
);
void drawBitmapWithEffects(
    ALLEGRO_BITMAP* bmp, const BitmapEffect& effects
);
void drawButton(
    const Point& center, const Point& size, const string& text,
    const ALLEGRO_FONT* font, const ALLEGRO_COLOR& textColor, bool focused,
    float juicyGrowAmount = 0.0f, const ALLEGRO_COLOR& tint = COLOR_WHITE
);
void drawFraction(
    const Point& bottom, size_t valueNr,
    size_t requirementNr, const ALLEGRO_COLOR& color, float scale
);
void drawHealth(
    const Point& center, float ratio,
    float alpha = 1.0f,
    float radius = DRAWING::DEF_HEALTH_WHEEL_RADIUS,
    bool justChart = false
);
void drawLiquid(
    Sector* sPtr, LiquidType* lPtr, const Point& where, float scale,
    float time, float drainAlpha
);
void drawLoadingScreen(
    const string& areaName, const string& subtitle, const string& maker,
    float alpha
);
void drawMenuButtonIcon(
    MENU_ICON icon, const Point& buttonCenter, const Point& buttonSize,
    bool leftSide, const ALLEGRO_COLOR& tint
);
void drawMouseCursor(const ALLEGRO_COLOR& color);
void drawPlayerActionInputSourceIcon(
    PLAYER_ACTION_TYPE actionTypeId, const Point& where, const Point& maxSize,
    bool condensed = true, const ALLEGRO_FONT* font = nullptr,
    const ALLEGRO_COLOR& tint = COLOR_WHITE, bool skipIfNone = true,
    bool mandatory = false
);
void drawInputSourceIcon(
    const Inpution::InputSource& s, const Point& where, const Point& maxSize,
    bool condensed = true, const ALLEGRO_FONT* font = nullptr,
    const ALLEGRO_COLOR& tint = COLOR_WHITE
);
void drawSectorLighting(
    Sector* sPtr, const Point& where, float scale, float alpha
);
void drawSectorTexture(
    Sector* sPtr, const Point& where, float scale, float alpha
);
void drawSectorIce(
    Sector* sPtr, LiquidType* lPtr, const Point& where, float scale, float alpha,
    float thawEffectAlpha, float flashEffectAlpha, bool cracked
);
void drawSectorEdgeOffsets(
    Sector* sPtr, ALLEGRO_BITMAP* buffer, float alpha, const Viewport& view
);
void drawMobShadow(
    const Mob* m,
    float deltaZ, float shadowStretch
);
void drawStatusEffectBmp(const Mob* m, BitmapEffect& effects);
void drawStringTokens(
    const vector<StringToken>& tokens, const ALLEGRO_FONT* const textFont,
    const ALLEGRO_FONT* const inputFont, bool inputCondensed,
    const Point& where, int flags, const Point& maxSize,
    const Point& scale = Point(1.0f), const ALLEGRO_COLOR& tint = COLOR_WHITE
);
void drawHighlightedRectRegion(
    const Point& center, const Point& size, Angle angle,
    const ALLEGRO_COLOR& color, float timeSpent
);

float getInputSourceIconWidth(
    const Inpution::InputSource& s, const ALLEGRO_FONT* font,
    bool condensed, float maxBitmapHeight = 0
);
