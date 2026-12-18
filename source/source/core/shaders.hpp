/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Header for shader related functions.
 */

#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

namespace SHADER_SOURCES {
extern const char* COLORIZER_FRAG_SHADER;
extern const char* DEFAULT_VERT_SHADER;
extern const char* LIGHTING_FRAG_SHADER;
extern const char* LIQUID_FRAG_SHADER;
extern const char* ONION_FRAG_SHADER;
};


//Types of shaders.
enum SHADER_TYPE {

    //Colorizer. Blends between the input and a solid color.
    SHADER_TYPE_COLORIZER,

    //Lighting. Colors sections around lights in the world.
    SHADER_TYPE_LIGHTING,
    
    //Liquid sectors, like bodies of water.
    SHADER_TYPE_LIQUID,
    
    //Onion swirls, used for the Onion menu's background.
    SHADER_TYPE_ONION,
    
    //Total number of shader types.
    N_SHADER_TYPES
    
};


/**
 * @brief Manages everything regarding shaders.
 */
class ShaderManager {

public:

    //--- Public members ---
    
    //Array of compiled shaders,
    ALLEGRO_SHADER* compiledShaders[N_SHADER_TYPES];
    
    
    //--- Public function declarations ---
    
    ALLEGRO_SHADER* getShader(SHADER_TYPE shaderType);
    void compileShaders();
    
    
    private:
    
    //--- Private function declarations ---
    
    void compileShader(
        SHADER_TYPE type,
        const char* fragShaderSource, const char* vertShaderSource
    );
    void tryAttachShader(
        ALLEGRO_SHADER* shader, ALLEGRO_SHADER_TYPE type, const char* source
    );
    
};
