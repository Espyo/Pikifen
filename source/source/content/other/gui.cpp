/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * General GUI manager and GUI item classes.
 * These are used during gameplay and menus, and are not related to Dear ImGui,
 * which is the GUI library used for the editors.
 */

#include <algorithm>

#include "gui.hpp"

#include "../../core/drawing.hpp"
#include "../../core/game.hpp"
#include "../../core/misc_functions.hpp"
#include "../../util/string_utils.hpp"


using DrawInfo = GuiItem::DrawInfo;


namespace GUI {

//Interval between auto-repeat activations, at the slowest speed.
const float AUTO_REPEAT_MAX_INTERVAL = 0.3f;

//Interval between auto-repeat activations, at the fastest speed.
const float AUTO_REPEAT_MIN_INTERVAL = 0.011f;

//How long it takes for the auto-repeat activations to reach max speed.
const float AUTO_REPEAT_RAMP_TIME = 0.9f;

//Padding before/after the circle in a bullet point item.
const float BULLET_PADDING = 6.0f;

//Radius of the circle that represents the bullet in a bullet point item.
const float BULLET_RADIUS = 4.0f;

//Drawing layer for custom items meant to be drawn after the normal ones.
const unsigned char DRAWING_LAYER_CUSTOM_AFTER = 159;

//Drawing layer for custom items meant to be drawn after the normal ones.
const unsigned char DRAWING_LAYER_CUSTOM_BEFORE = 95;

//Drawing layer for normal items.
const unsigned char DRAWING_LAYER_NORMAL = 127;

//Speed at which the focus cursor's alpha changes.
const float FOCUS_CURSOR_ALPHA_SPEED = 4.0f;

//The focus cursor's bobbing makes it offset its size by this much at most.
const float FOCUS_CURSOR_BOB_OFFSET = 2.0f;

//The focus cursor's bobbing speed is multiplied by this much.
const float FOCUS_CURSOR_BOB_TIME_MULT = TAU;

//When fading away, the cursor grows these many pixels at most.
const float FOCUS_CURSOR_FADE_GROW_OFFSET = 30.0f;

//The focus cursor's is these many pixels larger than the item.
const float FOCUS_CURSOR_SIZE_ADDER = 10.0f;

//Smoothen the focus cursor's position or size changes by this factor.
const float FOCUS_CURSOR_SMOOTHNESS_FACTOR = 15.0f;

//When an item does a juicy grow, this is the full effect duration.
const float JUICY_GROW_DURATION = 0.3f;

//When an item does a juicy elastic grow, this is the full effect duration.
const float JUICY_GROW_ELASTIC_DURATION = 0.4f;

//Grow scale multiplier for a juicy icon grow animation.
const float JUICY_GROW_ICON_MULT = 5.0f;

//Grow scale multiplier for a juicy text high grow animation.
const float JUICY_GROW_TEXT_HIGH_MULT = 0.15f;

//Grow scale multiplier for a juicy text low grow animation.
const float JUICY_GROW_TEXT_LOW_MULT = 0.02f;

//Grow scale multiplier for a juicy text medium grow animation.
const float JUICY_GROW_TEXT_MEDIUM_MULT = 0.05f;

//Standard size of the content inside of a GUI item, in ratio.
const Point STANDARD_CONTENT_SIZE = Point(0.95f, 0.80f);

}


#pragma region Bullet


/**
 * @brief Constructs a new bullet point GUI item object.
 *
 * @param text Text to display on the bullet point.
 * @param font Font for the button's text.
 * @param color Color of the button's text.
 */
BulletGuiItem::BulletGuiItem(
    const string& text, ALLEGRO_FONT* font, const ALLEGRO_COLOR& color
) :
    GuiItem(true),
    text(text),
    font(font),
    color(color) {
    
    onDrawP =
    [this] (const DrawInfo & draw) {
        this->defDrawCode(draw);
    };
}


/**
 * @brief Default bullet GUI item draw code.
 *
 * @param draw Information on how to draw.
 */
void BulletGuiItem::defDrawCode(const DrawInfo& draw) {
    float itemXStart = draw.center.x - draw.size.x * 0.5;
    float textXOffset =
        GUI::BULLET_RADIUS * 2 +
        GUI::BULLET_PADDING * 2;
    Point textSpace(
        std::max(1.0f, draw.size.x - textXOffset),
        draw.size.y
    );
    
    drawBitmap(
        game.sysContent.bmpHardBubble,
        Point(
            itemXStart + GUI::BULLET_RADIUS + GUI::BULLET_PADDING,
            draw.center.y
        ),
        Point(GUI::BULLET_RADIUS * 2),
        0.0f, tintColor(this->color, draw.tint)
    );
    float juicyGrowAmount = getJuiceValue();
    drawText(
        this->text, this->font,
        Point(itemXStart + textXOffset, draw.center.y),
        textSpace * GUI::STANDARD_CONTENT_SIZE,
        tintColor(this->color, draw.tint),
        ALLEGRO_ALIGN_LEFT, V_ALIGN_MODE_CENTER,
        TEXT_SETTING_FLAG_CANT_GROW,
        Point(1.0 + juicyGrowAmount)
    );
}


#pragma endregion
#pragma region Button


/**
 * @brief Constructs a new button GUI item object.
 *
 * @param text Text to display on the button.
 * @param font Font for the button's text.
 * @param color Color of the button's text.
 */
ButtonGuiItem::ButtonGuiItem(
    const string& text, ALLEGRO_FONT* font, const ALLEGRO_COLOR& color
) :
    GuiItem(true),
    text(text),
    font(font),
    color(color) {
    
    onDrawP =
    [this] (const DrawInfo & draw) {
        this->defDrawCode(draw);
    };
}


/**
 * @brief Default button GUI item draw code.
 *
 * @param draw Information on how to draw.
 */
void ButtonGuiItem::defDrawCode(
    const DrawInfo& draw
) {
    drawButton(
        draw.center, draw.size,
        this->text, this->font, this->color,
        focused, getJuiceValue(), draw.tint
    );
}


#pragma endregion
#pragma region Check


/**
 * @brief Constructs a new check GUI item object.
 *
 * @param value Current value.
 * @param text Text to display on the checkbox.
 * @param font Font for the checkbox's text.
 * @param color Color of the checkbox's text.
 */
CheckGuiItem::CheckGuiItem(
    bool value, const string& text, ALLEGRO_FONT* font,
    const ALLEGRO_COLOR& color
) :
    GuiItem(true),
    value(value),
    text(text),
    font(font),
    color(color) {
    
    onDrawP =
    [this] (const DrawInfo & draw) {
        this->defDrawCode(draw);
    };
    
    onActivate =
    [this] (float, float) {
        this->defActivateCode();
    };
}


/**
 * @brief Constructs a new check GUI item object.
 *
 * @param valuePtr Pointer to the boolean that stores the current value.
 * @param text Text to display on the checkbox.
 * @param font Font for the checkbox's text.
 * @param color Color of the checkbox's text.
 */
CheckGuiItem::CheckGuiItem(
    bool* valuePtr, const string& text, ALLEGRO_FONT* font,
    const ALLEGRO_COLOR& color
) :
    CheckGuiItem(*valuePtr, text, font, color) {
    
    this->valuePtr = valuePtr;
}


/**
 * @brief Default check GUI item activation code.
 */
void CheckGuiItem::defActivateCode() {
    value = !value;
    if(valuePtr) (*valuePtr) = !(*valuePtr);
    startJuiceAnimation(JUICE_TYPE_GROW_TEXT_ELASTIC_MEDIUM);
}


/**
 * @brief Default check GUI item draw code.
 *
 * @param draw Information on how to draw.
 */
void CheckGuiItem::defDrawCode(const DrawInfo& draw) {
    float juicyGrowAmount = getJuiceValue();
    drawText(
        this->text, this->font,
        Point(draw.center.x - draw.size.x * 0.45, draw.center.y),
        Point(draw.size.x * 0.95, draw.size.y) * GUI::STANDARD_CONTENT_SIZE,
        tintColor(this->color, draw.tint),
        ALLEGRO_ALIGN_LEFT, V_ALIGN_MODE_CENTER,
        TEXT_SETTING_FLAG_CANT_GROW,
        Point(1.0f + juicyGrowAmount)
    );
    
    drawBitmap(
        this->value ?
        game.sysContent.bmpCheckboxCheck :
        game.sysContent.bmpCheckboxNoCheck,
        this->text.empty() ?
        draw.center :
        Point((draw.center.x + draw.size.x * 0.5) - 40, draw.center.y),
        Point(32, -1), 0.0f, draw.tint
    );
    
    ALLEGRO_COLOR boxTint =
        focused ?
        tintColor(game.config.guiColors.focusedItem, draw.tint) :
        draw.tint;
        
    drawTexturedBox(
        draw.center, draw.size, game.sysContent.bmpBubbleBox, boxTint
    );
}


#pragma endregion
#pragma region Custom GUI item


/**
 * @brief Clears the custom GUI item definition object's data.
 */
void CustomGuiItemDef::clearBitmap() {
    if(bitmap) {
        game.content.bitmaps.list.free(bitmap);
        bitmapName.clear();
    }
}


#pragma endregion
#pragma region GUI item


/**
 * @brief Constructs a new GUI item object.
 *
 * @param focusable Can the item be focused by the player?
 */
GuiItem::GuiItem(bool focusable) :
    DumbGui::Item(focusable) {
    
}


/**
 * @brief Activates the item.
 *
 * @param cursorPxX Mouse cursor X coordinate, if applicable.
 * @param cursorPxY Mouse cursor Y coordinate, if applicable.
 * @return Whether it could activate it.
 */
bool GuiItem::activate(float cursorPxX, float cursorPxY) {
    if(!DumbGui::Item::activate(cursorPxX, cursorPxY)) return false;
    
    ALLEGRO_SAMPLE* sample =
        this == ((GuiManager*) manager)->backItem ?
        game.sysContent.sndMenuBack :
        playFailSound ?
        game.sysContent.sndMenuFail :
        game.sysContent.sndMenuActivate;
    game.audio.addNewUiSoundSource(sample, { .volume = 0.75f });
    playFailSound = false;
    
    return true;
}


/**
 * @brief Draws the item, by calling its onDrawP function.
 *
 * @param draw Data to draw with.
 * @return Whether it succeeded.
 */
bool GuiItem::draw(const DumbGui::DrawInfo& draw) {
    if(!onDrawP) return false;
    
    GuiItem::DrawInfo drawP = fromDumbDrawInfo(draw);
    onDrawP(drawP);
    
    return true;
}


/**
 * @brief Converts a DumbGui DrawInfo instance to a GuiItem::DrawInfo instance.
 *
 * @param dumbDraw The DumbGui DrawInfo.
 * @return The GuiItem DrawInfo.
 */
DrawInfo GuiItem::fromDumbDrawInfo(const DumbGui::DrawInfo& dumbDraw) {
    GuiItem::DrawInfo result;
    
    result.center = Point(dumbDraw.centerPxX, dumbDraw.centerPxY);
    result.size = Point(dumbDraw.sizePxW, dumbDraw.sizePxH);
    result.tint =
        al_map_rgba(
            dumbDraw.tint[0], dumbDraw.tint[1], dumbDraw.tint[2],
            dumbDraw.tint[3]
        );
        
    return result;
}


/**
 * @brief Returns the value related to the current juice animation.
 *
 * @return The juice value, or 0 if there's no animation.
 */
float GuiItem::getJuiceValue() const {
    switch(juiceType) {
    case JUICE_TYPE_GROW_TEXT_LOW: {
        float animRatio =
            1.0f - (juiceTimer / GUI::JUICY_GROW_DURATION);
        return
            ease(animRatio, EASE_METHOD_UP_AND_DOWN) *
            GUI::JUICY_GROW_TEXT_LOW_MULT;
    }
    case JUICE_TYPE_GROW_TEXT_MEDIUM: {
        float animRatio =
            1.0f - (juiceTimer / GUI::JUICY_GROW_DURATION);
        return
            ease(animRatio, EASE_METHOD_UP_AND_DOWN) *
            GUI::JUICY_GROW_TEXT_MEDIUM_MULT;
    }
    case JUICE_TYPE_GROW_TEXT_HIGH: {
        float animRatio =
            1.0f - (juiceTimer / GUI::JUICY_GROW_DURATION);
        return
            ease(animRatio, EASE_METHOD_UP_AND_DOWN) *
            GUI::JUICY_GROW_TEXT_HIGH_MULT;
    }
    case JUICE_TYPE_GROW_TEXT_ELASTIC_LOW: {
        float animRatio =
            1.0f - (juiceTimer / GUI::JUICY_GROW_ELASTIC_DURATION);
        return
            ease(animRatio, EASE_METHOD_UP_AND_DOWN_ELASTIC) *
            GUI::JUICY_GROW_TEXT_LOW_MULT;
    }
    case JUICE_TYPE_GROW_TEXT_ELASTIC_MEDIUM: {
        float animRatio =
            1.0f - (juiceTimer / GUI::JUICY_GROW_ELASTIC_DURATION);
        return
            ease(animRatio, EASE_METHOD_UP_AND_DOWN_ELASTIC) *
            GUI::JUICY_GROW_TEXT_MEDIUM_MULT;
    }
    case JUICE_TYPE_GROW_TEXT_ELASTIC_HIGH: {
        float animRatio =
            1.0f - (juiceTimer / GUI::JUICY_GROW_ELASTIC_DURATION);
        return
            ease(animRatio, EASE_METHOD_UP_AND_DOWN_ELASTIC) *
            GUI::JUICY_GROW_TEXT_HIGH_MULT;
    }
    case JUICE_TYPE_GROW_ICON: {
        float animRatio =
            1.0f - (juiceTimer / GUI::JUICY_GROW_DURATION);
        return
            ease(animRatio, EASE_METHOD_UP_AND_DOWN) *
            GUI::JUICY_GROW_ICON_MULT;
    }
    default: {
        return 0.0f;
    }
    }
}


/**
 * @brief Returns the raw center coordinates and size, in parent ratio,
 * as a rectangle.
 *
 * @return The rectangle.
 */
Rect GuiItem::getRawRatioRect() const {
    return
        Rect(
            Point(rawCenterRatioX, rawCenterRatioY),
            Point(rawSizeRatioW, rawSizeRatioH)
        );
}


/**
 * @brief Returns the reference center coordinates and size
 * (used when not animating), as a rectangle.
 *
 * @return The coordinates.
 */
Rect GuiItem::getReferencePxRect() const {
    Rect result;
    getReferencePxCenter(&result.center.x, &result.center.y);
    getReferencePxSize(&result.size.x, &result.size.y);
    return result;
}


/**
 * @brief Sets this item's interactability.
 *
 * @param interactable Whether to make this item interactable.
 */
void GuiItem::setInteractable(bool interactable) {
    focusable = interactable;
    responsive = interactable;
}


/**
 * @brief Sets the raw center coordinates and size, in parent ratio,
 * as a rectangle.
 *
 * @param rect The rectangle.
 */
void GuiItem::setRawRatioRect(const Rect& rect) {
    rawCenterRatioX = rect.center.x;
    rawCenterRatioY = rect.center.y;
    rawSizeRatioW = rect.size.x;
    rawSizeRatioH = rect.size.y;
}


/**
 * @brief Starts some juice animation.
 *
 * @param type Type of juice animation.
 * @return Whether it succeeded.
 */
bool GuiItem::startJuiceAnimation(JUICE_TYPE type) {
    juiceType = type;
    switch(type) {
    case JUICE_TYPE_GROW_TEXT_LOW:
    case JUICE_TYPE_GROW_TEXT_MEDIUM:
    case JUICE_TYPE_GROW_TEXT_HIGH:
    case JUICE_TYPE_GROW_ICON: {
        juiceTimer = GUI::JUICY_GROW_DURATION;
        return true;
        break;
    }
    case JUICE_TYPE_GROW_TEXT_ELASTIC_LOW:
    case JUICE_TYPE_GROW_TEXT_ELASTIC_MEDIUM:
    case JUICE_TYPE_GROW_TEXT_ELASTIC_HIGH: {
        juiceTimer = GUI::JUICY_GROW_ELASTIC_DURATION;
        return true;
        break;
    }
    default: {
        return false;
        break;
    }
    }
}


#pragma endregion
#pragma region GUI manager


/**
 * @brief Constructs a new GUI manager object.
 */
GuiManager::GuiManager() :
    autoRepeater(&autoRepeaterSettings) {
    
    onGetClippingRectangle =
    [] (int* outX1, int* outY1, int* outWidth, int* outHeight) {
        al_get_clipping_rectangle(outX1, outY1, outWidth, outHeight);
    };
    onSetClippingRectangle =
    [] (int x1, int y1, int width, int height) {
        al_set_clipping_rectangle(x1, y1, width, height);
    };
    onGetWindowSizePx =
    [] (int* outWindowSizePxX, int* outWindowSizePxY) {
        *outWindowSizePxX = game.winW;
        *outWindowSizePxY = game.winH;
    };
    
    animTimer =
        Timer(
    0.0f, [this] () {
        switch(animType) {
        case GUI_MANAGER_ANIM_IN_TO_OUT:
        case GUI_MANAGER_ANIM_CENTER_TO_UP:
        case GUI_MANAGER_ANIM_CENTER_TO_DOWN:
        case GUI_MANAGER_ANIM_CENTER_TO_LEFT:
        case GUI_MANAGER_ANIM_CENTER_TO_RIGHT:
        case GUI_MANAGER_ANIM_FADE_OUT: {
            visible = false;
            break;
        }
        default: {
            visible = true;
            break;
        }
        }
    }
        );
}


/**
 * @brief Adds an existing item to the manager's list of items.
 *
 * @param item Pointer to the new item.
 * @param id If this item has an associated ID, specify it here.
 * Empty string if none.
 * @return Whether it succeeded.
 */
bool GuiManager::addItemP(GuiItem* item, const string& id) {
    if(!DumbGui::Manager::addItem(item)) return false;
    
    item->name = id;
    
    return true;
}


/**
 * @brief Changes the duration of the current animation, if any.
 * Keeps the ratio of time left the same.
 *
 * @param newDuration The new duration.
 */
void GuiManager::changeCurAnimationDuration(float newDuration) {
    if(animType == GUI_MANAGER_ANIM_NONE) return;
    float oldRatioLeft = animTimer.getRatioLeft();
    float newTimeLeft = newDuration * oldRatioLeft;
    animTimer.timeLeft = newTimeLeft;
    animTimer.duration = newDuration;
}


/**
 * @brief Creates any registered custom items and adds them to the list.
 *
 * @param startingIdx Create the items starting at this index.
 * @param customChildrenParent Custom items become children of this parent,
 * if not nullptr. Each item itself can override what its parent is, though.
 */
void GuiManager::createAndAddCustomItems(
    size_t startingIdx, GuiItem* customChildrenParent
) {
    for(size_t i = startingIdx; i < customItemDefs.size(); i++) {
        CustomGuiItemDef* infoPtr = &customItemDefs[i];
        infoPtr->rect.center /= 100.0f;
        infoPtr->rect.size /= 100.0f;
        
        GuiItem* guiItem = new GuiItem();
        guiItem->setRawRatioRect(infoPtr->rect);
        guiItem->drawingLayer =
            infoPtr->drawBeforeHardcoded ?
            GUI::DRAWING_LAYER_CUSTOM_BEFORE :
            GUI::DRAWING_LAYER_CUSTOM_AFTER;
        guiItem->clipChildren = infoPtr->clipChildren;
        guiItem->onDrawP =
        [this, i] (const DrawInfo & draw) {
            const CustomGuiItemDef& infoRef = customItemDefs[i];
            const auto getDimensions =
            [] (const DrawInfo & draw, bool square) {
                return
                    square ?
                    Point(std::min(draw.size.x, draw.size.y)) :
                    draw.size;
            };
            
            switch(infoRef.type) {
            case CUSTOM_GUI_ITEM_TYPE_BITMAP: {
                if(infoRef.bitmap) {
                    drawBitmap(
                        infoRef.bitmap, draw.center, draw.size, 0.0f,
                        tintColor(infoRef.color, draw.tint)
                    );
                }
                break;
                
            } case CUSTOM_GUI_ITEM_TYPE_TEXT: {
                int textX = draw.center.x;
                switch(infoRef.textAlignment) {
                case ALLEGRO_ALIGN_LEFT: {
                    textX = draw.center.x - draw.size.x / 2.0f;
                    break;
                } case ALLEGRO_ALIGN_RIGHT: {
                    textX = draw.center.x + draw.size.x / 2.0f;
                    break;
                }
                }
                drawText(
                    infoRef.text, infoRef.font,
                    Point(textX, draw.center.y), draw.size,
                    tintColor(infoRef.color, draw.tint)
                );
                break;
                
            } case CUSTOM_GUI_ITEM_TYPE_9_SLICE: {
                if(infoRef.bitmap) {
                    drawTexturedBox(
                        draw.center, draw.size, infoRef.bitmap,
                        tintColor(infoRef.color, draw.tint)
                    );
                }
                break;
                
            } case CUSTOM_GUI_ITEM_TYPE_RECTANGLE:
            case CUSTOM_GUI_ITEM_TYPE_SQUARE: {
                Point finalSize =
                    getDimensions(
                        draw, infoRef.type ==
                        CUSTOM_GUI_ITEM_TYPE_SQUARE
                    );
                drawRoundedRatioRectangle(
                    draw.center, finalSize, infoRef.rectangleRounding,
                    tintColor(infoRef.color, draw.tint),
                    infoRef.thickness
                );
                break;
                
            } case CUSTOM_GUI_ITEM_TYPE_FILLED_RECTANGLE:
            case CUSTOM_GUI_ITEM_TYPE_FILLED_SQUARE: {
                Point finalSize =
                    getDimensions(
                        draw, infoRef.type ==
                        CUSTOM_GUI_ITEM_TYPE_FILLED_SQUARE
                    );
                drawFilledRoundedRatioRectangle(
                    draw.center, finalSize, infoRef.rectangleRounding,
                    tintColor(infoRef.color, draw.tint)
                );
                break;
                
            } case CUSTOM_GUI_ITEM_TYPE_ELLIPSE:
            case CUSTOM_GUI_ITEM_TYPE_CIRCLE: {
                Point finalSize =
                    getDimensions(
                        draw, infoRef.type ==
                        CUSTOM_GUI_ITEM_TYPE_CIRCLE
                    );
                al_draw_ellipse(
                    draw.center.x, draw.center.y, finalSize.x, finalSize.y,
                    tintColor(infoRef.color, draw.tint),
                    infoRef.thickness
                );
                break;
                
            } case CUSTOM_GUI_ITEM_TYPE_FILLED_ELLIPSE:
            case CUSTOM_GUI_ITEM_TYPE_FILLED_CIRCLE: {
                Point finalSize =
                    getDimensions(
                        draw, infoRef.type ==
                        CUSTOM_GUI_ITEM_TYPE_FILLED_CIRCLE
                    );
                al_draw_filled_ellipse(
                    draw.center.x, draw.center.y, finalSize.x, finalSize.y,
                    tintColor(infoRef.color, draw.tint)
                );
                break;
                
            }
            }
        };
        if(customChildrenParent) customChildrenParent->addChild(guiItem);
        addItemP(guiItem, infoPtr->name);
    }
    
    vector<DumbGui::Item*> itemsToRemove;
    
    for(size_t i = startingIdx; i < customItemDefs.size(); i++) {
        CustomGuiItemDef* infoPtr = &customItemDefs[i];
        if(infoPtr->parent.empty()) continue;
        DumbGui::Item* itemPtr = nullptr;
        
        forIdx(i2, items) {
            if(items[i2]->name == infoPtr->name) {
                itemPtr = items[i2];
                break;
            }
        }
        
        if(!itemPtr) continue;
        
        forIdx(i2, items) {
            if(items[i2]->name == infoPtr->parent) {
                DumbGui::Item* parent = items[i2];
                Rect rectForManager(
                    Point(itemPtr->rawCenterRatioX, itemPtr->rawCenterRatioY),
                    Point(itemPtr->rawSizeRatioW, itemPtr->rawSizeRatioH)
                );
                Rect rectParent(
                    Point(parent->rawCenterRatioX, parent->rawCenterRatioY),
                    Point(parent->rawSizeRatioW, parent->rawSizeRatioH)
                );
                Rect rectRelative(Point(0.5f), Point(1.0f));
                Rect rectForParent = transformRect(rectForManager, rectParent, rectRelative);
                itemPtr->rawCenterRatioX = rectForParent.center.x;
                itemPtr->rawCenterRatioY = rectForParent.center.y;
                itemPtr->rawSizeRatioW = rectForParent.size.x;
                itemPtr->rawSizeRatioH = rectForParent.size.y;
                itemPtr->parent = items[i2];
                break;
            }
        }
        
        if(!itemPtr->parent) itemsToRemove.push_back(itemPtr);
    }
    
    //Remove any custom items whose parents don't exist right now.
    forIdx(i, itemsToRemove) {
        removeItemP((GuiItem*) itemsToRemove[i]);
        delete itemsToRemove[i];
    }
}


/**
 * @brief Destroys and deletes all items and information.
 *
 * @return Whether it succeeded.
 */
bool GuiManager::destroy() {
    DumbGui::Manager::destroy();
    
    backItem = nullptr;
    forIdx(i, customItemDefs) {
        customItemDefs[i].clearBitmap();
    }
    customItemDefs.clear();
    
    return true;
}


/**
 * @brief Draws all items.
 *
 * @return Whether it succeeded.
 */
bool GuiManager::draw() {
    if(!DumbGui::Manager::draw()) return false;
    
    if(focusCursor.alpha > 0.0f) {
        float sizeAddition =
            GUI::FOCUS_CURSOR_SIZE_ADDER +
            sin(game.timePassed * GUI::FOCUS_CURSOR_BOB_TIME_MULT) *
            GUI::FOCUS_CURSOR_BOB_OFFSET +
            GUI::FOCUS_CURSOR_FADE_GROW_OFFSET * (1.0f - focusCursor.alpha);
        drawTexturedBox(
            focusCursor.curRect.center, focusCursor.curRect.size + sizeAddition,
            game.sysContent.bmpFocusBox,
            mapAlpha(
                255 * ease(focusCursor.alpha, EASE_METHOD_OUT) *
                getFadeAnimationAlpha()
            )
        );
    }
    
#ifdef EASY_SPAT_NAV_DEBUG
    const ALLEGRO_COLOR DEBUG_NOT_ACCEPTED_COLOR = al_map_rgba(255, 0, 0, 192);
    const ALLEGRO_COLOR DEBUG_ACCEPTED_COLOR = al_map_rgba(0, 255, 0, 192);
    const ALLEGRO_COLOR DEBUG_FOCUS_COLOR = al_map_rgb(0, 0, 255);
    for(const auto& i : esnInterface.lastNavInfo) {
        al_draw_filled_circle(
            i.second.focusX, i.second.focusY, 3, DEBUG_FOCUS_COLOR
        );
        al_draw_filled_circle(
            i.second.itemX, i.second.itemY, 3,
            i.second.accepted ? DEBUG_ACCEPTED_COLOR : DEBUG_NOT_ACCEPTED_COLOR
        );
        al_draw_text(
            game.sysContent.fntBuiltin,
            i.second.accepted ? DEBUG_ACCEPTED_COLOR : DEBUG_NOT_ACCEPTED_COLOR,
            i.second.itemX, i.second.itemY, ALLEGRO_ALIGN_CENTER,
            ((i.second.looped ? "L" : "") + f2s(i.second.score)).c_str()
        );
    }
#endif
    
    return true;
}


/**
 * @brief Returns the current animation, if any.
 *
 * @return The animation.
 */
GUI_MANAGER_ANIM GuiManager::getAnimation() const {
    return animType;
}


/**
 * @brief Returns the alpha that GUI items should have, based on the
 * current animation, if the animation controls alpha.
 *
 * @return The alpha [0 - 1].
 */
float GuiManager::getFadeAnimationAlpha() const {
    if(animType == GUI_MANAGER_ANIM_FADE_IN) {
        return
            interpolateNumber(
                animTimer.getRatioLeft(), 0.0f, 1.0f, 1.0f, 0
            );
    } else if(animType == GUI_MANAGER_ANIM_FADE_OUT) {
        return
            interpolateNumber(
                animTimer.getRatioLeft(), 0.0f, 1.0f, 0, 1.0f
            );
    }
    return 1.0f;
}


/**
 * @brief Reads hardcoded and custom GUI item definitions from a data file
 * and returns them.
 *
 * @param file File to read from.
 * @param outHardcodedItemDefs The hardcoded item definitions are returned here.
 * @param outCustomItemDefs The custom item definitions are returned here.
 * @return Whether it succeeded.
 */
bool GuiManager::getItemDefsFromDataFile(
    DataNode* file,
    vector<HardcodedGuiItemDef>* outHardcodedItemDefs,
    vector<CustomGuiItemDef>* outCustomItemDefs
) {
    //Read the hardcoded items.
    DataNode* hardcodedDefsNode = file->getChildByName("hardcoded_items");
    size_t nItems = hardcodedDefsNode->getNrOfChildren();
    for(size_t i = 0; i < nItems; i++) {
        DataNode* itemNode = hardcodedDefsNode->getChild(i);
        HardcodedGuiItemDef itemDef;
        
        ReaderSetter rs(itemNode);
        
        rs.set("center", itemDef.rect.center);
        rs.set("size", itemDef.rect.size);
        rs.set("clip_children", itemDef.clipChildren);
        rs.set("description", itemDef.description);
        
        itemDef.name = itemNode->name;
        outHardcodedItemDefs->push_back(itemDef);
    }
    
    //Read custom items.
    DataNode* customNode = file->getChildByName("custom_items");
    size_t nCustomItems = customNode->getNrOfChildren();
    for(size_t i = 0; i < nCustomItems; i++) {
        DataNode* itemNode = customNode->getChild(i);
        CustomGuiItemDef itemDef;
        
        ReaderSetter rs(itemNode);
        
        string typeStr;
        string fontStr;
        DataNode* typeNode;
        DataNode* bitmapNode;
        DataNode* fontNode;
        
        rs.set("center", itemDef.rect.center);
        rs.set("size", itemDef.rect.size);
        rs.set("clip_children", itemDef.clipChildren);
        rs.set("description", itemDef.description);
        rs.set("type", typeStr, &typeNode);
        rs.set("draw_before_hardcoded", itemDef.drawBeforeHardcoded);
        rs.set("parent", itemDef.parent);
        rs.set("color", itemDef.color);
        rs.set("bitmap", itemDef.bitmapName, &bitmapNode);
        rs.set("text", itemDef.text);
        rs.set("font", fontStr, &fontNode);
        rs.set("text_alignment", itemDef.textAlignment);
        rs.set("thickness", itemDef.thickness);
        rs.set("rectangle_rounding", itemDef.rectangleRounding);
        
        if(typeNode) {
            readEnumProp(
                customGuiItemTypeINames, typeStr, &itemDef.type,
                "custom GUI item type", typeNode
            );
        }
        
        if(bitmapNode) {
            itemDef.bitmap =
                game.content.bitmaps.list.get(itemDef.bitmapName, bitmapNode);
        }
        
        itemDef.font = game.sysContent.fntStandard;
        if(fontNode) {
            vector<ALLEGRO_FONT*> fontPtrs = {
                game.sysContent.fntAreaName,
                game.sysContent.fntCounter,
                game.sysContent.fntLeaderCursorCounter,
                game.sysContent.fntSlim,
                game.sysContent.fntStandard,
                game.sysContent.fntValue,
            };
            if(
                readEnumProp(
                    engineFontINames, fontStr, &itemDef.fontType,
                    "custom GUI item font", fontNode
                )
            ) {
                itemDef.font = fontPtrs[itemDef.fontType];
            }
        }
        
        itemDef.name = itemNode->name;
        outCustomItemDefs->push_back(itemDef);
    }
    
    return true;
}


/**
 * @brief Returns a given item's drawing information.
 *
 * @param item What item to check.
 * @param draw The information on how to draw is returned here.
 * @return True if the item exists and is meant to be drawn, false otherwise.
 */
bool GuiManager::getItemDrawInfo(
    DumbGui::Item* item, DumbGui::DrawInfo* draw
) const {
    if(!DumbGui::Manager::getItemDrawInfo(item, draw)) return false;
    
    Rect finalRect = ((GuiItem*) item)->getReferencePxRect();
    float finalAlphaMult = item->getAlphaMultiplier();
    
    if(animTimer.timeLeft > 0.0f) {
        switch(animType) {
        case GUI_MANAGER_ANIM_OUT_TO_IN: {
            Point startCenter;
            Angle angle =
                getAngle(
                    Point(game.winW, game.winH) / 2.0f,
                    finalRect.center
                );
            startCenter.x = finalRect.center.x + cos(angle) * game.winW;
            startCenter.y = finalRect.center.y + sin(angle) * game.winH;
            
            finalRect.center.x =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, startCenter.x, finalRect.center.x
                );
            finalRect.center.y =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, startCenter.y, finalRect.center.y
                );
            break;
            
        } case GUI_MANAGER_ANIM_IN_TO_OUT: {
            Point endCenter;
            Angle angle =
                getAngle(
                    Point(game.winW, game.winH) / 2.0f,
                    finalRect.center
                );
            endCenter.x = finalRect.center.x + cos(angle) * game.winW;
            endCenter.y = finalRect.center.y + sin(angle) * game.winH;
            
            finalRect.center.x =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_IN),
                    0.0f, 1.0f, finalRect.center.x, endCenter.x
                );
            finalRect.center.y =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_IN),
                    0.0f, 1.0f, finalRect.center.y, endCenter.y
                );
            break;
            
        } case GUI_MANAGER_ANIM_UP_TO_CENTER: {
            finalRect.center.y =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, finalRect.center.y - game.winH, finalRect.center.y
                );
            break;
            
        } case GUI_MANAGER_ANIM_CENTER_TO_UP: {
            finalRect.center.y =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, finalRect.center.y, finalRect.center.y - game.winH
                );
            break;
            
        } case GUI_MANAGER_ANIM_DOWN_TO_CENTER: {
            finalRect.center.y =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, finalRect.center.y + game.winH, finalRect.center.y
                );
            break;
            
        } case GUI_MANAGER_ANIM_CENTER_TO_DOWN: {
            finalRect.center.y =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, finalRect.center.y, finalRect.center.y + game.winH
                );
            break;
            
        } case GUI_MANAGER_ANIM_LEFT_TO_CENTER: {
            finalRect.center.x =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, finalRect.center.x - game.winW, finalRect.center.x
                );
            break;
            
        } case GUI_MANAGER_ANIM_CENTER_TO_LEFT: {
            finalRect.center.x =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, finalRect.center.x, finalRect.center.x - game.winW
                );
            break;
            
        } case GUI_MANAGER_ANIM_RIGHT_TO_CENTER: {
            finalRect.center.x =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, finalRect.center.x + game.winW, finalRect.center.x
                );
            break;
            
        } case GUI_MANAGER_ANIM_CENTER_TO_RIGHT: {
            finalRect.center.x =
                interpolateNumber(
                    ease(1.0f - animTimer.getRatioLeft(), EASE_METHOD_OUT),
                    0.0f, 1.0f, finalRect.center.x, finalRect.center.x + game.winW
                );
            break;
            
        } case GUI_MANAGER_ANIM_FADE_IN:
        case GUI_MANAGER_ANIM_FADE_OUT: {
            finalAlphaMult *= getFadeAnimationAlpha();
            break;
            
        } default: {
            break;
            
        }
        }
    }
    
    draw->centerPxX = finalRect.center.x;
    draw->centerPxY = finalRect.center.y;
    draw->sizePxW = finalRect.size.x;
    draw->sizePxH = finalRect.size.y;
    draw->tint[0] = 255;
    draw->tint[1] = 255;
    draw->tint[2] = 255;
    draw->tint[3] = finalAlphaMult * 255;
    
    return true;
}


/**
 * @brief Handles an Allegro event related to user input.
 * Controls are handled in handlePlayerAction.
 *
 * @param ev The event.
 * @return Whether it got handled.
 */
bool GuiManager::handleAllegroInputEvent(const ALLEGRO_EVENT& ev) {
    if(!shouldHandleEvents()) return false;
    
    bool handled = false;
    bool mouseMoved = false;
    
    //Mousing over an item.
    if(
        ev.type == ALLEGRO_EVENT_MOUSE_AXES ||
        ev.type == ALLEGRO_EVENT_MOUSE_WARPED
    ) {
        handled = handleMouseMovement(ev.mouse.x, ev.mouse.y);
        if(handled) mouseMoved = true;
    }
    
    //Pressing down the left mouse button.
    if(
        ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
        ev.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT
    ) {
        handled = handleMouseClick(ev.mouse.x, ev.mouse.y);
        if(handled) {
            mouseMoved = true;
            if(focusedItem) {
                autoRepeater.start();
            }
        }
    }
    
    //Releasing the left mouse button.
    if(
        ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP &&
        ev.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT
    ) {
        autoRepeater.stop();
        mouseMoved = true;
        handled = true;
    }
    
    //Feed the event to the items.
    forIdx(i, items) {
        GuiItem* iPtr = (GuiItem*) items[i];
        if(iPtr->isResponsive() && iPtr->onAllegroInputEvent) {
            iPtr->onAllegroInputEvent(ev);
        }
    }
    
    if(mouseMoved) lastInputWasMouse = true;
    
    return handled;
}


/**
 * @brief Handles an Allegro event not related to user input.
 *
 * @param ev The event.
 * @return Whether it got handled.
 */
bool GuiManager::handleAllegroOtherEvent(const ALLEGRO_EVENT& ev) {
    if(!shouldHandleEvents()) return false;
    
    //Feed the event to the items.
    forIdx(i, items) {
        GuiItem* iPtr = (GuiItem*) items[i];
        if(iPtr->isResponsive() && iPtr->onAllegroOtherEvent) {
            iPtr->onAllegroOtherEvent(ev);
        }
    }
    
    return true;
}


/**
 * @brief Handles a player action.
 *
 * @param action Data about the player action.
 * @return Whether the action was consumed.
 */
bool GuiManager::handlePlayerAction(const Inpution::Action& action) {
    if(!shouldHandleEvents()) return false;
    
    bool isDown = (action.value >= 0.5);
    bool buttonRecognized = true;
    
    switch(action.actionTypeId) {
    case PLAYER_ACTION_TYPE_MENU_RIGHT:
    case PLAYER_ACTION_TYPE_MENU_DOWN:
    case PLAYER_ACTION_TYPE_MENU_LEFT:
    case PLAYER_ACTION_TYPE_MENU_UP: {
        if(isDown) {
            handleSpatialNavigationAction(action);
        }
        break;
        
    } case PLAYER_ACTION_TYPE_MENU_OK: {
        if(focusedItem && isDown) {
            ((GuiItem*) focusedItem)->activate();
            autoRepeater.start();
        } else if(!isDown) {
            autoRepeater.stop();
        }
        break;
        
    } case PLAYER_ACTION_TYPE_MENU_BACK: {
        if(backItem && isDown) {
            backItem->activate();
        }
        break;
        
    } default: {
        buttonRecognized = false;
        break;
        
    }
    }
    
    if(buttonRecognized) {
        lastInputWasMouse = false;
    }
    return buttonRecognized;
}


/**
 * @brief Handles a spatial navigation-related player action.
 *
 * @param action Data about the player action.
 */
void GuiManager::handleSpatialNavigationAction(const Inpution::Action& action) {
    //Check if the currently-focused item wants to consume the action.
    if(
        focusedItem && ((GuiItem*) focusedItem)->isResponsive() &&
        ((GuiItem*) focusedItem)->onMenuSNAction
    ) {
        if(
            ((GuiItem*) focusedItem)->onMenuSNAction(
                (PLAYER_ACTION_TYPE) action.actionTypeId
            )
        ) {
            //The function returning true means the following logic
            //about changing the current item focus needs to be skipped.
            return;
        }
    }
    
    //Fill in the data for Easy Spatial Navigation.
    esnInterface.reset(false);
    bool hasItems = false;
    EasySpatNav::DIRECTION direction = EasySpatNav::DIRECTION_RIGHT;
    switch(action.actionTypeId) {
    case PLAYER_ACTION_TYPE_MENU_UP: {
        direction = EasySpatNav::DIRECTION_UP;
        break;
    } case PLAYER_ACTION_TYPE_MENU_LEFT: {
        direction = EasySpatNav::DIRECTION_LEFT;
        break;
    } case PLAYER_ACTION_TYPE_MENU_DOWN: {
        direction = EasySpatNav::DIRECTION_DOWN;
        break;
    }
    }
    
    const std::function<void(GuiItem*)> registerItem =
    [this, &registerItem] (GuiItem * iPtr) {
        Rect ref = iPtr->getReferencePxRect();
        esnInterface.addNewItem(
            (EasySpatNav::ItemId) iPtr,
            ref.center.x, ref.center.y, ref.size.x, ref.size.y
        );
        if(iPtr->parent) {
            if(!esnInterface.hasItem(iPtr->parent)) {
                registerItem((GuiItem*) iPtr->parent);
            }
            esnInterface.setParentItem(
                (EasySpatNav::ItemId) iPtr, (EasySpatNav::ItemId) iPtr->parent
            );
        }
    };
    
    forIdx(i, items) {
        GuiItem* iPtr = (GuiItem*) items[i];
        if(!iPtr->isResponsive()) continue;
        if(!iPtr->focusable) continue;
        if(!iPtr->focusableFromSN) continue;
        
        registerItem(iPtr);
        
        hasItems = true;
    }
    
    //If there is no item that can be focused via spatial navigation, give up.
    if(!hasItems) {
        return;
    }
    
    //Navigate.
    esnInterface.settings.limitX1 = 0.0f;
    esnInterface.settings.limitY1 = 0.0f;
    esnInterface.settings.limitX2 = game.winW;
    esnInterface.settings.limitY2 = game.winH;
    esnInterface.settings.loopX =
        !hasFlag(action.flags, Inpution::ACTION_FLAG_REPEAT);
    esnInterface.settings.loopY =
        !hasFlag(action.flags, Inpution::ACTION_FLAG_REPEAT);
    GuiItem* newFocusablePtr =
        (GuiItem*) esnInterface.navigate(
            direction, (EasySpatNav::ItemId) focusedItem
        );
        
    //Set it!
    if(newFocusablePtr) {
        setFocusedItem(newFocusablePtr);
        if(
            focusedItem->parent &&
            ((GuiItem*) focusedItem->parent)->onChildFocusedViaSN
        ) {
            ((GuiItem*) focusedItem->parent)->onChildFocusedViaSN(
                ((GuiItem*) focusedItem)
            );
        }
    }
}


/**
 * @brief Places all hardcoded items according to their names.
 * Then, reads the custom item definitions and creates those items.
 *
 * @param node Data file to read from.
 * @param customChildrenParent If not nullptr, create custom items as
 * children of this item, and only position child items of this item.
 * @return Whether it succeeded.
 */
bool GuiManager::readDataFile(DataNode* node, GuiItem* parent) {
    vector<HardcodedGuiItemDef> hardcodedItemDefs;
    vector<CustomGuiItemDef> newCustomItemDefs;
    bool success =
        getItemDefsFromDataFile(node, &hardcodedItemDefs, &newCustomItemDefs);
        
    if(!success) return false;
    
    //Position the hardcoded items.
    vector<DumbGui::Item*> itemsToPosition = parent ? parent->children : items;
    forIdx(id, hardcodedItemDefs) {
        forIdx(i, itemsToPosition) {
            GuiItem* iPtr = (GuiItem*) itemsToPosition[i];
            if(iPtr->name != hardcodedItemDefs[id].name) continue;
            Rect finalRect = hardcodedItemDefs[id].rect;
            finalRect.center.x /= 100.0f;
            finalRect.center.y /= 100.0f;
            finalRect.size.x /= 100.0f;
            finalRect.size.y /= 100.0f;
            iPtr->setRawRatioRect(finalRect);
            iPtr->clipChildren = hardcodedItemDefs[id].clipChildren;
        }
    }
    
    //Create the custom items.
    size_t newCustomItemDefsIdx = customItemDefs.size();
    customItemDefs.insert(
        customItemDefs.end(),
        newCustomItemDefs.begin(), newCustomItemDefs.end()
    );
    createAndAddCustomItems(newCustomItemDefsIdx, parent);
    
    return true;
}


/**
 * @brief Removes an item from the list, without deleting it.
 *
 * @param item Item to remove.
 * @return Whether it succeeded.
 */
bool GuiManager::removeItemP(GuiItem* item) {
    if(!DumbGui::Manager::removeItem(item)) return false;
    
    if(backItem == item) {
        backItem = nullptr;
    }
    
    return true;
}


/**
 * @brief Sets the given item as the one that is focused, or none.
 *
 * @param item Item to focus, or nullptr for none.
 * @return Whether it succeeded.
 */
bool GuiManager::setFocusedItem(DumbGui::Item* item) {
    return setFocusedItemP((GuiItem*) item, false);
}


/**
 * @brief Sets the given item as the one that is focused, or none.
 *
 * @param item Item to focus, or nullptr for none.
 * @param silent If true, no sound effect will play.
 * Useful if you want the item to be focused not because of user input,
 * but because it's the default focused item when the GUI loads.
 * @return Whether it succeeded.
 */
bool GuiManager::setFocusedItemP(GuiItem* item, bool silent) {
    if(!DumbGui::Manager::setFocusedItem((DumbGui::Item*) item)) {
        return false;
    }
    
    autoRepeater.stop();
    
    if(focusedItem && !silent) {
        game.audio.addNewUiSoundSource(
            game.sysContent.sndMenuFocus,
        { .stackMinPos = 0.01f, .volume = 0.5f, .speedDeviation = 0.1f }
        );
    }
    
    return true;
}


/**
 * @brief Whether it should be handling events right now.
 *
 * @return Whether it should.
 */
bool GuiManager::shouldHandleEvents() const {
    if(!DumbGui::Manager::shouldHandleEvents()) return false;
    if(animTimer.getRatioLeft() > 0.0f && ignoreInputOnAnimation) return false;
    if(game.fadeMgr.isFading()) return false;
    return true;
}


/**
 * @brief Starts an animation that affects all items.
 *
 * @param type Type of animation to start.
 * @param duration Total duration of the animation.
 * @return Whether it succeeded.
 */
bool GuiManager::startAnimation(
    const GUI_MANAGER_ANIM type, float duration
) {
    animType = type;
    animTimer.start(duration);
    visible = true;
    return true;
}


/**
 * @brief Ticks the time of all items by one frame of logic.
 *
 * @param deltaT How long the frame's tick is, in seconds.
 * @return Whether it succeeded.
 */
bool GuiManager::tick(float deltaT) {
    DumbGui::Manager::tick(deltaT);
    
    //Tick the animation.
    animTimer.tick(deltaT);
    
    //Tick all juices.
    forIdx(i, items) {
        GuiItem* iPtr = (GuiItem*) items[i];
        if(iPtr->juiceTimer > 0) {
            iPtr->juiceTimer =
                std::max(0.0f, iPtr->juiceTimer - deltaT);
        } else {
            iPtr->juiceType = GuiItem::JUICE_TYPE_NONE;
        }
    }
    
    //Auto-repeat activations of the focused item, if applicable.
    size_t autoRepeatTriggers = autoRepeater.tick(deltaT);
    if(
        focusedItem &&
        ((GuiItem*) focusedItem)->canAutoRepeat &&
        ((GuiItem*) focusedItem)->onActivate
    ) {
        for(size_t r = 0; r < autoRepeatTriggers; r++) {
            ((GuiItem*) focusedItem)->activate();
        }
    }
    
    //Tick the focus cursor.
    DumbGui::DrawInfo focusedItemDraw;
    bool mustDrawFocusedItem = false;
    if(focusedItem) {
        mustDrawFocusedItem =
            getItemDrawInfo(((GuiItem*) focusedItem), &focusedItemDraw);
    }
    if(
        focusedItem && mustDrawFocusedItem &&
        focusedItem->focusable
    ) {
        focusCursor.intendedRect.center =
            Point(focusedItemDraw.centerPxX, focusedItemDraw.centerPxY);
        focusCursor.intendedRect.size =
            Point(focusedItemDraw.sizePxW, focusedItemDraw.sizePxH);
        if(focusCursor.alpha == 0.0f) {
            //Teleport.
            focusCursor.curRect.center = focusCursor.intendedRect.center;
            focusCursor.curRect.size = focusCursor.intendedRect.size;
        }
        focusCursor.alpha =
            inchTowards(
                focusCursor.alpha, 1.0f, GUI::FOCUS_CURSOR_ALPHA_SPEED * deltaT
            );
    } else {
        focusCursor.alpha =
            inchTowards(
                focusCursor.alpha, 0.0f, GUI::FOCUS_CURSOR_ALPHA_SPEED * deltaT
            );
    }
    
    Point centerDelta =
        focusCursor.intendedRect.center - focusCursor.curRect.center;
    Point sizeDelta =
        focusCursor.intendedRect.size - focusCursor.curRect.size;
    focusCursor.curRect.center +=
        centerDelta * (GUI::FOCUS_CURSOR_SMOOTHNESS_FACTOR * deltaT);
    focusCursor.curRect.size +=
        sizeDelta * (GUI::FOCUS_CURSOR_SMOOTHNESS_FACTOR * deltaT);
        
    return true;
}


/**
 * @brief Returns whether the last input was a mouse input.
 *
 * @return Whether it was a mouse input.
 */
bool GuiManager::wasLastInputMouse() const {
    return lastInputWasMouse;
}


/**
 * @brief Writes the hardcoded item definitions and custom item definitions
 * to a data file, leaving the rest of the blocks untouched.
 *
 * @param file File to write to.
 * @param hardcodedItemDefs List of hardcoded GUI item definitions.
 * @param customItemDefs List of custom GUI item definitions.
 * @return Whether it succeeded.
 */
bool GuiManager::writeItemDefsToDataFile(
    DataNode* file,
    const vector<HardcodedGuiItemDef>& hardcodedItemDefs,
    const vector<CustomGuiItemDef>& customItemDefs
) {
    const auto writeCoordinates =
    [] (const Rect & rect) {
        return p2s(rect.center) + " " + p2s(rect.size);
    };
    
    //Hardcoded items.
    DataNode* hardcodedNode = file->getChildOrAddNew("hardcoded_items");
    hardcodedNode->clearChildren();
    forIdx(i, hardcodedItemDefs) {
        const HardcodedGuiItemDef* itemPtr = &hardcodedItemDefs[i];
        DataNode* itemNode = hardcodedNode->addNew(itemPtr->name);
        
        string coordsStr = writeCoordinates(itemPtr->rect);
        GetterWriter gw(itemNode);
        
        gw.write("center", itemPtr->rect.center);
        gw.write("size", itemPtr->rect.size);
        gw.write("clip_children", itemPtr->clipChildren);
        gw.write("description", itemPtr->description);
    }
    
    //Custom items.
    DataNode* customNode = file->getChildOrAddNew("custom_items");
    customNode->clearChildren();
    forIdx(i, customItemDefs) {
        const CustomGuiItemDef* itemPtr = &customItemDefs[i];
        DataNode* itemNode = customNode->addNew(itemPtr->name);
        
        GetterWriter gw(itemNode);
        
        gw.write("center", itemPtr->rect.center);
        gw.write("size", itemPtr->rect.size);
        gw.write("clip_children", itemPtr->clipChildren);
        gw.write("description", itemPtr->description);
        gw.write("type", enumGetName(customGuiItemTypeINames, itemPtr->type));
        gw.write("parent", itemPtr->parent);
        gw.write("color", itemPtr->color);
        if(itemPtr->drawBeforeHardcoded) {
            gw.write("draw_before_hardcoded", itemPtr->drawBeforeHardcoded);
        }
        if(itemPtr->bitmap) {
            gw.write("bitmap", itemPtr->bitmapName);
        }
        if(!itemPtr->text.empty()) {
            gw.write("text", itemPtr->text);
            gw.write("font", enumGetName(engineFontINames, itemPtr->fontType));
            gw.write("text_alignment", itemPtr->textAlignment);
        }
        if(itemPtr->thickness != 1.0f) {
            gw.write("thickness", itemPtr->thickness);
        }
        if(itemPtr->rectangleRounding != 0.0f) {
            gw.write("rectangle_rounding", itemPtr->rectangleRounding);
        }
    }
    
    return true;
}


#pragma endregion
#pragma region List


/**
 * @brief Constructs a new list GUI item object.
 */
ListGuiItem::ListGuiItem() :
    GuiItem() {
    
    edgePaddingPx = 8.0f;
    onDrawP =
    [this] (const DrawInfo & draw) {
        this->defDrawCode(draw);
    };
    onTick =
    [this] (float deltaT) {
        this->defTickCode(deltaT);
    };
    onAllegroInputEvent =
    [this] (const ALLEGRO_EVENT & ev) {
        this->defInputEventCode(ev);
    };
    onChildFocusedViaSN =
    [this] (const GuiItem * child) {
        this->defChildFocusedViaSNCode(child);
    };
}


/**
 * @brief Default list GUI item child focused via spatial navigation code.
 *
 * @param child The child item.
 */
void ListGuiItem::defChildFocusedViaSNCode(const GuiItem* child) {
    //Try to center the child.
    float childrenSpan = getChildrenSpanRatio(horizontal);
    float* offsetPtr = !horizontal ? &offsetRatioY : &offsetRatioX;
    float coord =
        !horizontal ?
        child->getRawRatioRect().center.y :
        child->getRawRatioRect().center.x;
        
    if(childrenSpan <= 1.0f && *offsetPtr == 0.0f) return;
    targetOffset = std::clamp(coord - 0.5f, 0.0f, childrenSpan - 1.0f);
}


/**
 * @brief Default list GUI item draw code.
 *
 * @param draw Information on how to draw.
 */
void ListGuiItem::defDrawCode(const DrawInfo& draw) {
    drawTexturedBox(
        draw.center, draw.size, game.sysContent.bmpFrameBox,
        tintColor(COLOR_TRANSPARENT_WHITE, draw.tint)
    );
    ALLEGRO_COLOR cOpaque = tintColor(mapAlpha(64), draw.tint);
    ALLEGRO_COLOR cEmpty = COLOR_EMPTY_WHITE;
    
    if(offsetRatioY > 0.0f && !horizontal) {
        //Shade effect at the top.
        ALLEGRO_VERTEX vertexes[8];
        for(size_t v = 0; v < 8; v++) {
            vertexes[v].z = 0.0f;
        }
        float y1 = draw.center.y - draw.size.y / 2.0f;
        float y2 = y1 + 20.0f;
        vertexes[0].x = draw.center.x - draw.size.x * 0.49;
        vertexes[0].y = y1;
        vertexes[0].color = cEmpty;
        vertexes[1].x = draw.center.x - draw.size.x * 0.49;
        vertexes[1].y = y2;
        vertexes[1].color = cEmpty;
        vertexes[2].x = draw.center.x - draw.size.x * 0.47;
        vertexes[2].y = y1;
        vertexes[2].color = cOpaque;
        vertexes[3].x = draw.center.x - draw.size.x * 0.47;
        vertexes[3].y = y2;
        vertexes[3].color = cEmpty;
        vertexes[4].x = draw.center.x + draw.size.x * 0.47;
        vertexes[4].y = y1;
        vertexes[4].color = cOpaque;
        vertexes[5].x = draw.center.x + draw.size.x * 0.47;
        vertexes[5].y = y2;
        vertexes[5].color = cEmpty;
        vertexes[6].x = draw.center.x + draw.size.x * 0.49;
        vertexes[6].y = y1;
        vertexes[6].color = cEmpty;
        vertexes[7].x = draw.center.x + draw.size.x * 0.49;
        vertexes[7].y = y2;
        vertexes[7].color = cEmpty;
        al_draw_prim(
            vertexes, nullptr, nullptr, 0, 8, ALLEGRO_PRIM_TRIANGLE_STRIP
        );
    }
    float childrenVSpan = getChildrenSpanRatio();
    if(
        childrenVSpan > 1.0f && offsetRatioY < childrenVSpan - 1.0f && !horizontal
    ) {
        //Shade effect at the bottom.
        ALLEGRO_VERTEX vertexes[8];
        for(size_t v = 0; v < 8; v++) {
            vertexes[v].z = 0.0f;
        }
        float y1 = draw.center.y + draw.size.y / 2.0f;
        float y2 = y1 - 20.0f;
        vertexes[0].x = draw.center.x - draw.size.x * 0.49;
        vertexes[0].y = y1;
        vertexes[0].color = cEmpty;
        vertexes[1].x = draw.center.x - draw.size.x * 0.49;
        vertexes[1].y = y2;
        vertexes[1].color = cEmpty;
        vertexes[2].x = draw.center.x - draw.size.x * 0.47;
        vertexes[2].y = y1;
        vertexes[2].color = cOpaque;
        vertexes[3].x = draw.center.x - draw.size.x * 0.47;
        vertexes[3].y = y2;
        vertexes[3].color = cEmpty;
        vertexes[4].x = draw.center.x + draw.size.x * 0.47;
        vertexes[4].y = y1;
        vertexes[4].color = cOpaque;
        vertexes[5].x = draw.center.x + draw.size.x * 0.47;
        vertexes[5].y = y2;
        vertexes[5].color = cEmpty;
        vertexes[6].x = draw.center.x + draw.size.x * 0.49;
        vertexes[6].y = y1;
        vertexes[6].color = cEmpty;
        vertexes[7].x = draw.center.x + draw.size.x * 0.49;
        vertexes[7].y = y2;
        vertexes[7].color = cEmpty;
        al_draw_prim(
            vertexes, nullptr, nullptr, 0, 8, ALLEGRO_PRIM_TRIANGLE_STRIP
        );
    }
    
    if(offsetRatioX > 0.0f && horizontal) {
        //Shade effect at the left.
        ALLEGRO_VERTEX vertexes[8];
        for(size_t v = 0; v < 8; v++) {
            vertexes[v].z = 0.0f;
        }
        float x1 = draw.center.x - draw.size.x / 2.0f;
        float x2 = x1 + 20.0f;
        vertexes[0].x = x1;
        vertexes[0].y = draw.center.y - draw.size.y * 0.49;
        vertexes[0].color = cEmpty;
        vertexes[1].x = x2;
        vertexes[1].y = draw.center.y - draw.size.y * 0.49;
        vertexes[1].color = cEmpty;
        vertexes[2].x = x1;
        vertexes[2].y = draw.center.y - draw.size.y * 0.47;
        vertexes[2].color = cOpaque;
        vertexes[3].x = x2;
        vertexes[3].y = draw.center.y - draw.size.y * 0.47;
        vertexes[3].color = cEmpty;
        vertexes[4].x = x1;
        vertexes[4].y = draw.center.y + draw.size.y * 0.47;
        vertexes[4].color = cOpaque;
        vertexes[5].x = x2;
        vertexes[5].y = draw.center.y + draw.size.y * 0.47;
        vertexes[5].color = cEmpty;
        vertexes[6].x = x1;
        vertexes[6].y = draw.center.y + draw.size.y * 0.49;
        vertexes[6].color = cEmpty;
        vertexes[7].x = x2;
        vertexes[7].y = draw.center.y + draw.size.y * 0.49;
        vertexes[7].color = cEmpty;
        al_draw_prim(
            vertexes, nullptr, nullptr, 0, 8, ALLEGRO_PRIM_TRIANGLE_STRIP
        );
    }
    float childrenHSpan = getChildrenSpanRatio(true);
    if(childrenHSpan > 1.0f && offsetRatioX < childrenHSpan - 1.0f && horizontal) {
        //Shade effect at the right.
        ALLEGRO_VERTEX vertexes[8];
        for(size_t v = 0; v < 8; v++) {
            vertexes[v].z = 0.0f;
        }
        float x1 = draw.center.x + draw.size.x / 2.0f;
        float x2 = x1 - 20.0f;
        vertexes[0].x = x1;
        vertexes[0].y = draw.center.y - draw.size.y * 0.49;
        vertexes[0].color = cEmpty;
        vertexes[1].x = x2;
        vertexes[1].y = draw.center.y - draw.size.y * 0.49;
        vertexes[1].color = cEmpty;
        vertexes[2].x = x1;
        vertexes[2].y = draw.center.y - draw.size.y * 0.47;
        vertexes[2].color = cOpaque;
        vertexes[3].x = x2;
        vertexes[3].y = draw.center.y - draw.size.y * 0.47;
        vertexes[3].color = cEmpty;
        vertexes[4].x = x1;
        vertexes[4].y = draw.center.y + draw.size.y * 0.47;
        vertexes[4].color = cOpaque;
        vertexes[5].x = x2;
        vertexes[5].y = draw.center.y + draw.size.y * 0.47;
        vertexes[5].color = cEmpty;
        vertexes[6].x = x1;
        vertexes[6].y = draw.center.y + draw.size.y * 0.49;
        vertexes[6].color = cEmpty;
        vertexes[7].x = x2;
        vertexes[7].y = draw.center.y + draw.size.y * 0.49;
        vertexes[7].color = cEmpty;
        al_draw_prim(
            vertexes, nullptr, nullptr, 0, 8, ALLEGRO_PRIM_TRIANGLE_STRIP
        );
    }
}


/**
 * @brief Default list GUI item Allegro input event code.
 *
 * @param ev The Allegro event.
 */
void ListGuiItem::defInputEventCode(const ALLEGRO_EVENT& ev) {
    if(
        ev.type == ALLEGRO_EVENT_MOUSE_AXES &&
        isMouseOn(ev.mouse.x, ev.mouse.y) &&
        ev.mouse.dz != 0.0f
    ) {
        float childrenSpan = getChildrenSpanRatio(horizontal);
        if(childrenSpan <= 1.0f && offsetRatioY == 0.0f) {
            return;
        }
        targetOffset =
            std::clamp(
                targetOffset + (-ev.mouse.dz) * 0.2f,
                0.0f,
                childrenSpan - 1.0f
            );
    }
}


/**
 * @brief Default list GUI item tick code.
 *
 * @param deltaT How long the frame's tick is, in seconds.
 */
void ListGuiItem::defTickCode(float deltaT) {
    float childrenSpan = getChildrenSpanRatio(horizontal);
    float* offsetPtr = !horizontal ? &offsetRatioY : &offsetRatioX;
    if(childrenSpan < 1.0f) {
        targetOffset = 0.0f;
        *offsetPtr = 0.0f;
    } else {
        targetOffset = std::clamp(targetOffset, 0.0f, childrenSpan - 1.0f);
        *offsetPtr += (targetOffset - *offsetPtr) * (10.0f * deltaT);
        *offsetPtr = std::clamp(*offsetPtr, 0.0f, childrenSpan - 1.0f);
        if(*offsetPtr <= 0.01f) *offsetPtr = 0.0f;
        if(childrenSpan > 1.0f) {
            if(childrenSpan - *offsetPtr - 1.0f <= 0.01f) {
                *offsetPtr = childrenSpan - 1.0f;
            }
        }
    }
}


#pragma endregion
#pragma region Picker


/**
 * @brief Constructs a new picker GUI item object.
 *
 * @param baseText Text to display before the current option's name.
 * @param option Text that matches the current option.
 * @param nrOptions Total amount of options.
 * @param curOptionIdx Index of the currently chosen option.
 */
PickerGuiItem::PickerGuiItem(
    const string& baseText, const string& option,
    size_t nrOptions, size_t curOptionIdx
) :
    GuiItem(true),
    baseText(baseText),
    option(option),
    nrOptions(nrOptions),
    curOptionIdx(curOptionIdx) {
    
    onDrawP =
    [this] (const DrawInfo & draw) {
        this->defDrawCode(draw);
    };
    
    onActivate =
    [this] (float cursorPxX, float cursorPxY) {
        this->defActivateCode(Point(cursorPxX, cursorPxY));
    };
    
    onMenuSNAction =
    [this] (PLAYER_ACTION_TYPE playerActionId) -> bool{
        return this->defMenuSNCode(playerActionId);
    };
    
    onMouseOver =
    [this] (float cursorPxX, float cursorPxY) {
        this->defMouseOverCode(Point(cursorPxX, cursorPxY));
    };
}


/**
 * @brief Default picker GUI item activate code.
 *
 * @param cursorPos Mouse cursor position.
 */
void PickerGuiItem::defActivateCode(const Point& cursorPos) {
    if(cursorPos.x >= getReferencePxRect().center.x) {
        onNext();
    } else {
        onPrevious();
    }
}


/**
 * @brief Default picker GUI item draw code.
 *
 * @param draw Information on how to draw.
 */
void PickerGuiItem::defDrawCode(const DrawInfo& draw) {
    if(this->nrOptions != 0 && focused) {
        Point optionBoxesStart(
            draw.center.x - draw.size.x / 2.0f + 20.0f,
            draw.center.y + draw.size.y / 2.0f - 12.0f
        );
        float optionBoxesInterval =
            (draw.size.x - 40.0f) / (this->nrOptions - 0.5f);
        for(size_t o = 0; o < this->nrOptions; o++) {
            float x1 = optionBoxesStart.x + o * optionBoxesInterval;
            float y1 = optionBoxesStart.y;
            al_draw_filled_rectangle(
                x1, y1,
                x1 + optionBoxesInterval * 0.5f, y1 + 4.0f,
                this->curOptionIdx == o ?
                tintColor(mapAlpha(160), draw.tint) :
                tintColor(mapAlpha(64), draw.tint)
            );
        }
    }
    
    unsigned char realArrowHighlight = 255;
    if(
        focused &&
        manager &&
        ((GuiManager*) manager)->wasLastInputMouse()
    ) {
        realArrowHighlight = arrowHighlight;
    }
    ALLEGRO_COLOR arrowHighlightColor =
        tintColor(game.config.guiColors.focusedItem, draw.tint);
    ALLEGRO_COLOR arrowRegularColor = draw.tint;
    Point arrowHighlightScale = Point(1.4f);
    Point arrowRegularScale = Point(1.0f);
    
    Point arrowBox(
        draw.size.x * 0.10 * GUI::STANDARD_CONTENT_SIZE.x,
        draw.size.y * GUI::STANDARD_CONTENT_SIZE.y
    );
    drawText(
        "<",
        game.sysContent.fntStandard,
        Point(draw.center.x - draw.size.x * 0.45, draw.center.y),
        arrowBox,
        realArrowHighlight == 0 ?
        arrowHighlightColor :
        arrowRegularColor,
        ALLEGRO_ALIGN_CENTER, V_ALIGN_MODE_CENTER,
        TEXT_SETTING_FLAG_CANT_GROW,
        realArrowHighlight == 0 ?
        arrowHighlightScale :
        arrowRegularScale
    );
    drawText(
        ">",
        game.sysContent.fntStandard,
        Point(draw.center.x + draw.size.x * 0.45, draw.center.y),
        arrowBox,
        realArrowHighlight == 1 ?
        arrowHighlightColor :
        arrowRegularColor,
        ALLEGRO_ALIGN_CENTER, V_ALIGN_MODE_CENTER,
        TEXT_SETTING_FLAG_CANT_GROW,
        realArrowHighlight == 1 ?
        arrowHighlightScale :
        arrowRegularScale
    );
    
    float juicyGrowAmount = this->getJuiceValue();
    
    Point textBox(
        draw.size.x * 0.80, draw.size.y * GUI::STANDARD_CONTENT_SIZE.y
    );
    drawText(
        this->baseText + this->option,
        game.sysContent.fntStandard,
        Point(draw.center.x - draw.size.x * 0.40, draw.center.y),
        textBox, draw.tint,
        ALLEGRO_ALIGN_LEFT, V_ALIGN_MODE_CENTER,
        TEXT_SETTING_FLAG_CANT_GROW,
        Point(1.0f + juicyGrowAmount)
    );
    
    ALLEGRO_COLOR boxTint =
        focused ?
        tintColor(game.config.guiColors.focusedItem, draw.tint) :
        draw.tint;
        
    drawTexturedBox(
        draw.center, draw.size, game.sysContent.bmpBubbleBox, boxTint
    );
}


/**
 * @brief Default picker GUI item menu spatial navigation code.
 *
 * @param actionId ID of the player action.
 */
bool PickerGuiItem::defMenuSNCode(PLAYER_ACTION_TYPE actionId) {
    if(actionId == PLAYER_ACTION_TYPE_MENU_RIGHT) {
        onNext();
        return true;
    } else if(actionId == PLAYER_ACTION_TYPE_MENU_LEFT) {
        onPrevious();
        return true;
    }
    return false;
}


/**
 * @brief Default picker GUI item mouse over code.
 *
 * @param cursorPos Mouse cursor position.
 */
void PickerGuiItem::defMouseOverCode(const Point& cursorPos) {
    arrowHighlight =
        cursorPos.x >= getReferencePxRect().center.x ? 1 : 0;
}


#pragma endregion
#pragma region Scroll


/**
 * @brief Constructs a new scroll GUI item object.
 */
ScrollGuiItem::ScrollGuiItem() :
    GuiItem() {
    
    onDrawP =
    [this] (const DrawInfo & draw) {
        this->defDrawCode(draw);
    };
    onAllegroInputEvent =
    [this] (const ALLEGRO_EVENT & ev) {
        this->defInputEventCode(ev);
    };
}


/**
 * @brief Default scroll GUI item draw code.
 *
 * @param draw Information on how to draw.
 */
void ScrollGuiItem::defDrawCode(const DrawInfo& draw) {
    if(!horizontal) {
        float barY = 0.0f; //Top, in height ratio.
        float barH = 0.0f; //In height ratio.
        float listBottom = listItem->getChildrenSpanRatio();
        float alpha = 0.20f;
        if(listBottom > 1.0f) {
            float offset = std::min(listItem->offsetRatioY, listBottom - 1.0f);
            barY = offset / listBottom;
            barH = 1.0f / listBottom;
            alpha = 0.50f;
        }
        
        drawTexturedBox(
            draw.center, draw.size, game.sysContent.bmpFrameBox,
            tintColor(mapAlpha(alpha * 255), draw.tint)
        );
        
        if(barH != 0.0f) {
            drawTexturedBox(
                Point(
                    draw.center.x,
                    (draw.center.y - draw.size.y * 0.5f) +
                    (draw.size.y * barY) +
                    (draw.size.y * barH * 0.5f)
                ),
                Point(draw.size.x, (draw.size.y * barH)),
                game.sysContent.bmpBubbleBox, draw.tint
            );
        }
    } else {
        float barX = 0.0f; //Left, in width ratio.
        float barW = 0.0f; //In width ratio.
        float listDepth = listItem->getChildrenSpanRatio(true);
        float alpha = 0.20f;
        if(listDepth > 1.0f) {
            float offset = std::min(listItem->offsetRatioX, listDepth - 1.0f);
            barX = offset / listDepth;
            barW = 1.0f / listDepth;
            alpha = 0.50f;
        }
        
        drawTexturedBox(
            draw.center, draw.size, game.sysContent.bmpFrameBox,
            tintColor(mapAlpha(alpha * 255), draw.tint)
        );
        
        if(barW != 0.0f) {
            drawTexturedBox(
                Point(
                    (draw.center.x - draw.size.x * 0.5f) +
                    (draw.size.x * barX) +
                    (draw.size.x * barW * 0.5f),
                    draw.center.y
                ),
                Point((draw.size.x * barW), draw.size.y),
                game.sysContent.bmpBubbleBox, draw.tint
            );
        }
    }
}


/**
 * @brief Default scroll GUI item Allegro input event code.
 *
 * @param ev The Allegro event.
 */
void ScrollGuiItem::defInputEventCode(const ALLEGRO_EVENT& ev) {
    if(
        ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
        ev.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT &&
        isMouseOn(ev.mouse.x, ev.mouse.y)
    ) {
        isMouseDragging = true;
        setOffsetFromMouse(ev.mouse.x, ev.mouse.y);
        
    } else if(
        ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP &&
        ev.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT
    ) {
        isMouseDragging = false;
        
    } else if(
        ev.type == ALLEGRO_EVENT_MOUSE_AXES &&
        isMouseDragging
    ) {
        setOffsetFromMouse(ev.mouse.x, ev.mouse.y);
    }
}


/**
 * @brief Sets the list box's offset based on where the mouse cursor is
 * pointing in the scroll item.
 *
 * @param x Mouse's X coordinate, in window coordinates.
 * @param y Mouse's Y coordinate, in window coordinates.
 */
void ScrollGuiItem::setOffsetFromMouse(float x, float y) {
    if(!horizontal) {
        float listBottom = listItem->getChildrenSpanRatio();
        isMouseDragging = true;
        
        if(listBottom <= 1.0f) {
            return;
        }
        
        Rect ref = getReferencePxRect();
        float barH = (1.0f / listBottom) * ref.size.y;
        float y1 = (ref.center.y - ref.size.y / 2.0f) + barH / 2.0f;
        float y2 = (ref.center.y + ref.size.y / 2.0f) - barH / 2.0f;
        float click = (y - y1) / (y2 - y1);
        click = std::clamp(click, 0.0f, 1.0f);
        
        listItem->targetOffset = click * (listBottom - 1.0f);
        
    } else {
        float listDepth = listItem->getChildrenSpanRatio(true);
        isMouseDragging = true;
        
        if(listDepth <= 1.0f) {
            return;
        }
        
        Rect ref = getReferencePxRect();
        float barW = (1.0f / listDepth) * ref.size.x;
        float x1 = (ref.center.x - ref.size.x / 2.0f) + barW / 2.0f;
        float x2 = (ref.center.x + ref.size.x / 2.0f) - barW / 2.0f;
        float click = (x - x1) / (x2 - x1);
        click = std::clamp(click, 0.0f, 1.0f);
        
        listItem->targetOffset = click * (listDepth - 1.0f);
        
    }
}


#pragma endregion
#pragma region Text


/**
 * @brief Constructs a new text GUI item object.
 *
 * @param text Text to display.
 * @param font Font to use for the text.
 * @param color Color to use for the text.
 * @param flags Allegro text flags to use.
 */
TextGuiItem::TextGuiItem(
    const string& text, ALLEGRO_FONT* font, const ALLEGRO_COLOR& color,
    int flags
) :
    GuiItem(),
    text(text),
    font(font),
    color(color),
    flags(flags) {
    
    onDrawP =
    [this] (const DrawInfo & draw) {
        this->defDrawCode(draw);
    };
}


/**
 * @brief Default text GUI item draw code.
 *
 * @param draw Information on how to draw.
 */
void TextGuiItem::defDrawCode(const DrawInfo& draw) {
    int textX = draw.center.x;
    switch(this->flags) {
    case ALLEGRO_ALIGN_LEFT: {
        textX = draw.center.x - draw.size.x * 0.5;
        break;
    } case ALLEGRO_ALIGN_RIGHT: {
        textX = draw.center.x + draw.size.x * 0.5;
        break;
    }
    }
    
    float juicyGrowAmount = getJuiceValue();
    int textY = draw.center.y;
    
    if(lineWrap) {
        textY = draw.center.y - draw.size.y / 2.0f;
        int lineHeight = al_get_font_line_height(this->font);
        vector<StringToken> tokens =
            tokenizeString(this->text);
        setStringTokenWidths(
            tokens, this->font, game.sysContent.fntSlim,
            lineHeight, controlCondensed
        );
        vector<vector<StringToken> > tokensPerLine =
            splitLongStringWithTokens(tokens, draw.size.x);
            
        forIdx(l, tokensPerLine) {
            drawStringTokens(
                tokensPerLine[l], this->font, game.sysContent.fntSlim,
                controlCondensed,
                Point(
                    textX,
                    textY + l * lineHeight
                ),
                this->flags,
                Point(draw.size.x, lineHeight),
                Point(1.0f + juicyGrowAmount), draw.tint
            );
        }
        
    } else {
        drawText(
            this->text, this->font, Point(textX, textY), draw.size,
            tintColor(this->color, draw.tint),
            this->flags, V_ALIGN_MODE_CENTER,
            TEXT_SETTING_FLAG_CANT_GROW,
            Point(1.0 + juicyGrowAmount)
        );
        
    }
}


#pragma endregion
#pragma region Tooltip


/**
 * @brief Constructs a new tooltip GUI item object.
 *
 * @param gui Pointer to the GUI it belongs to.
 */
TooltipGuiItem::TooltipGuiItem(GuiManager* gui) :
    GuiItem(),
    gui(gui) {
    
    onDrawP =
    [this] (const DrawInfo & draw) {
        this->defDrawCode(draw);
    };
}


/**
 * @brief Default tooltip GUI item draw code.
 *
 * @param draw Information on how to draw.
 */
void TooltipGuiItem::defDrawCode(const DrawInfo& draw) {
    string curText = this->gui->getCurrentTooltip();
    if(curText != this->prevText) {
        this->startJuiceAnimation(JUICE_TYPE_GROW_TEXT_LOW);
        this->prevText = curText;
    }
    float juicyGrowAmount = getJuiceValue();
    drawText(
        curText, game.sysContent.fntStandard,
        draw.center, draw.size, draw.tint,
        ALLEGRO_ALIGN_CENTER, V_ALIGN_MODE_CENTER,
        TEXT_SETTING_FLAG_CANT_GROW,
        Point(1.0f + juicyGrowAmount)
    );
}


#pragma endregion
