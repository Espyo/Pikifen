/*
 * Copyright (c) Andre 'Espyo' Silva 2013.
 * The following source file belongs to the open-source project Pikifen.
 * Please read the included README and LICENSE files for more information.
 * Pikmin is copyright (c) Nintendo.
 *
 * === FILE DESCRIPTION ===
 * Shader source code.
 */

#include "shaders.hpp"


namespace SHADER_SOURCES {


#pragma region Default vertex shader


//Allegro default vertex shader.
const char* DEFAULT_VERT_SHADER = R"(

#version 130
in vec4 al_pos;
in vec4 al_color;
in vec2 al_texcoord;
uniform mat4 al_projview_matrix;
out vec4 varying_color;
out vec2 varying_texcoord;

void main()
{
varying_color = al_color;
varying_texcoord = al_texcoord;
gl_Position = al_projview_matrix * al_pos;
}

    )";


#pragma endregion
#pragma region Colorizer fragment shader


//Fragment shader for the colorizer.
const char* COLORIZER_FRAG_SHADER = R"(

#version 130

uniform sampler2D al_tex;
uniform bool al_use_tex;
uniform bool al_alpha_test;
uniform int al_alpha_func;
uniform float al_alpha_test_val;
uniform vec4 colorizer_color;
varying vec4 varying_color;
varying vec2 varying_texcoord;

bool alpha_test_func(float x, int op, float compare);

void main() {
  //Setup.
  float colorizer_weight = colorizer_color.a;
  float texture_weight = 1 - colorizer_weight;
  vec4 result;

  //Standard vertex tinting.
  if(al_use_tex) {
    result = varying_color * texture2D(al_tex, varying_texcoord);
  } else {
    result = varying_color;
  }
  if(al_alpha_test && !alpha_test_func(result.a, al_alpha_func, al_alpha_test_val)) {
    discard;
  }
  
  //Colorize it.
  result.r = result.r * texture_weight + colorizer_color.r * colorizer_weight;
  result.g = result.g * texture_weight + colorizer_color.g * colorizer_weight;
  result.b = result.b * texture_weight + colorizer_color.b * colorizer_weight;
  
  //Finish up.
  gl_FragColor = result;
}

bool alpha_test_func(float x, int op, float compare)
{
  if(op == 0) return false;
  else if(op == 1) return true;
  else if(op == 2) return x < compare;
  else if(op == 3) return x == compare;
  else if(op == 4) return x <= compare;
  else if(op == 5) return x > compare;
  else if(op == 6) return x != compare;
  else if(op == 7) return x >= compare;
  return false;
}

    )";


#pragma endregion
#pragma region Lighting fragment shader


const char* LIGHTING_FRAG_SHADER = R"(

#version 330
#extension GL_ARB_shader_storage_buffer_object: enable

uniform sampler2D al_tex;
uniform bool al_use_tex;

//Length of a single entry. Used for indexing.
const int lightBufferSize = 6;

readonly layout(std430, binding = 3) buffer mobLayout
{
    //Formatted as (x, y, radius, r, g, b).
    readonly float light_entries[];
};

//Quantity of lights to render. 
//Should be equal to (size(light_entries) / lightBufferSize).
uniform int light_count;

//Fragment shader input for texture coordinates.
in vec2 varying_texcoord;

//Fragment shader input for the tint.
in vec4 varying_color;

//Fragment shader output for final tint.
out vec4 fragColor;

//Alpha of the blackout effect [0 - 1].
uniform float alpha;

//Dimensions of the lightmap texture.
uniform ivec2 lightmap_size;

//Returns the combined lighting effect for a specified UV value.
//Starts with the base lightmap, and additively blends all the lights.
vec4 getColor(vec2 xy) {
    //Standard vertex tinting.
    vec4 fadeVal;
    if(al_use_tex) {
        fadeVal = varying_color * texture2D(al_tex, varying_texcoord);
        xy.x *= lightmap_size.x;
        xy.y = (1 - xy.y) * lightmap_size.y;
    } else {
        fadeVal = varying_color;
    }
    for(int i = 0; i < light_count; i++) {
        vec2 light_pos = vec2(light_entries[lightBufferSize * i], light_entries[(lightBufferSize * i) + 1]);

        float dist = sqrt(pow(light_pos.x - xy.x, 2.0) + pow(light_pos.y - xy.y, 2.0));

        float trans = smoothstep(
            0, 
            light_entries[(lightBufferSize * i) + 2], 
            dist
        );
        fadeVal.r += (1 - trans) * light_entries[(lightBufferSize * i) + 3];
        fadeVal.g += (1 - trans) * light_entries[(lightBufferSize * i) + 4];
        fadeVal.b += (1 - trans) * light_entries[(lightBufferSize * i) + 5];
    }
    return fadeVal;
}

void main() {

    //Get the base color.
    vec4 finalColor = getColor(varying_texcoord);

    //Brighten the image by the alpha.
    //Since this shader should use multiplicative blending,
    //this has the same effect as setting the alpha.
    finalColor.r += 1 - alpha;
    finalColor.g += 1 - alpha;
    finalColor.b += 1 - alpha;

    fragColor = finalColor;
}

    )";


#pragma endregion
#pragma region Liquid fragment shader


//Fragment shader for sector liquids.
const char* LIQUID_FRAG_SHADER = R"(

/*
 * ========================
 * Setup
 * ========================
 */

#version 130
#ifdef GL_ES
precision mediump float;
#endif

//Fragment shader input for texture coordinates.
in vec2 varying_texcoord;

//Fragment shader input for the tint.
in vec4 varying_color;

//Fragment shader output for the final color of the fragment.
out vec4 frag_color;


/*
 * ========================
 * Uniforms
 * ========================
 */

// Time passed in the area.
uniform float area_time;

//Multiply the general distortion by this much.
uniform vec2 distortion_amount;

//Multiply the noise scale by this much.
uniform float distortion_scale;

//Color of the water's surface.
uniform vec4 surface_color;

//Color of the caustic shines.
uniform vec4 shine_color;

//Noise values under this will have no shine [0 - 1].
uniform float shine_min_threshold;

//Noise values above this will have full shine [0 - 1].
uniform float shine_max_threshold;

//Alpha of the liquid [0 - 1].
uniform float alpha;

//Translation of the floor texture underneath the liquid.
uniform vec2 tex_translation;

//Scale of the floor texture underneath the liquid.
uniform vec2 tex_scale;

//Rotation of the floor texture underneath the liquid.
uniform float tex_rotation;

//How far the sector has scrolled by.
uniform vec2 sector_scroll;

//The Allegro texture for the floor underneath the liquid.
uniform sampler2D al_tex;

//Dimensions of the floor texture.
uniform ivec2 bmp_size;

//Whether to render the liquid texture.
uniform bool has_liquid_tex;

//The Allegro texture for the liquid's texture.
//Expected to have tiling set.
uniform sampler2D liquid_tex;

//Color of the water's surface.
uniform vec4 liquid_tex_tint;

//Color of the water's surface.
uniform float liquid_tex_scale;

//Dimensions of the liquid texture.
uniform ivec2 liquid_bmp_size;

//Scroll speed of the liquid texture.
uniform vec2 liquid_bmp_scroll_speed;



/*
 * ========================
 * Simplex noise functions
 * ========================
 */

//
// Description : Array and textureless GLSL 2D/3D/4D simplex
//               noise functions.
//      Author : Ian McEwan, Ashima Arts.
//  Maintainer : stegu
//     Lastmod : 20201014 (stegu)
//     License : Copyright (C) 2011 Ashima Arts. All rights reserved.
//               Distributed under the MIT License. See LICENSE file.
//               https://github.com/ashima/webgl-noise
//               https://github.com/stegu/webgl-noise
//

vec3 mod289(vec3 x) {
    return x - floor(x * (1.0 / 289.0)) * 289.0;
}

vec4 mod289(vec4 x) {
    return x - floor(x * (1.0 / 289.0)) * 289.0;
}

vec4 permute(vec4 x) {
    return mod289(((x*34.0)+10.0)*x);
}

vec4 taylor_inv_sqrt(vec4 r) {
    return 1.79284291400159 - 0.85373472095314 * r;
}

float noise(vec3 v) {
    const vec2  C = vec2(1.0/6.0, 1.0/3.0) ;
    const vec4  D = vec4(0.0, 0.5, 1.0, 2.0);

    // First corner
    vec3 i  = floor(v + dot(v, C.yyy) );
    vec3 x0 =   v - i + dot(i, C.xxx) ;

    // Other corners
    vec3 g = step(x0.yzx, x0.xyz);
    vec3 l = 1.0 - g;
    vec3 i1 = min( g.xyz, l.zxy );
    vec3 i2 = max( g.xyz, l.zxy );

    //   x0 = x0 - 0.0 + 0.0 * C.xxx;
    //   x1 = x0 - i1  + 1.0 * C.xxx;
    //   x2 = x0 - i2  + 2.0 * C.xxx;
    //   x3 = x0 - 1.0 + 3.0 * C.xxx;
    vec3 x1 = x0 - i1 + C.xxx;
    vec3 x2 = x0 - i2 + C.yyy; // 2.0*C.x = 1/3 = C.y
    vec3 x3 = x0 - D.yyy;      // -1.0+3.0*C.x = -0.5 = -D.y

    // Permutations
    i = mod289(i);
    vec4 p = permute( permute( permute(
                i.z + vec4(0.0, i1.z, i2.z, 1.0 ))
            + i.y + vec4(0.0, i1.y, i2.y, 1.0 ))
            + i.x + vec4(0.0, i1.x, i2.x, 1.0 ));

    // Gradients: 7x7 points over a square, mapped onto an octahedron.
    // The ring size 17*17 = 289 is close to a multiple of 49 (49*6 = 294)
    float n_ = 0.142857142857; // 1.0/7.0
    vec3  ns = n_ * D.wyz - D.xzx;

    vec4 j = p - 49.0 * floor(p * ns.z * ns.z);  //  mod(p,7*7)

    vec4 x_ = floor(j * ns.z);
    vec4 y_ = floor(j - 7.0 * x_ );    // mod(j,N)

    vec4 x = x_ *ns.x + ns.yyyy;
    vec4 y = y_ *ns.x + ns.yyyy;
    vec4 h = 1.0 - abs(x) - abs(y);

    vec4 b0 = vec4( x.xy, y.xy );
    vec4 b1 = vec4( x.zw, y.zw );

    //vec4 s0 = vec4(lessThan(b0,0.0))*2.0 - 1.0;
    //vec4 s1 = vec4(lessThan(b1,0.0))*2.0 - 1.0;
    vec4 s0 = floor(b0)*2.0 + 1.0;
    vec4 s1 = floor(b1)*2.0 + 1.0;
    vec4 sh = -step(h, vec4(0.0));

    vec4 a0 = b0.xzyw + s0.xzyw*sh.xxyy ;
    vec4 a1 = b1.xzyw + s1.xzyw*sh.zzww ;

    vec3 p0 = vec3(a0.xy,h.x);
    vec3 p1 = vec3(a0.zw,h.y);
    vec3 p2 = vec3(a1.xy,h.z);
    vec3 p3 = vec3(a1.zw,h.w);

    //Normalize gradients
    vec4 norm = taylor_inv_sqrt(vec4(dot(p0,p0), dot(p1,p1), dot(p2, p2), dot(p3,p3)));
    p0 *= norm.x;
    p1 *= norm.y;
    p2 *= norm.z;
    p3 *= norm.w;

    // Mix final noise value
    vec4 m = max(0.5 - vec4(dot(x0,x0), dot(x1,x1), dot(x2,x2), dot(x3,x3)), 0.0);
    m = m * m;
    return 105.0 * dot( m*m, vec4( dot(p0,x0), dot(p1,x1),
                                    dot(p2,x2), dot(p3,x3) ) );
}

float color(vec2 xy, float time_scale) { return noise(vec3(1.5*xy, time_scale * area_time)); }

float simplex_noise(vec2 xy, float noise_scale, vec2 step, float time_scale) {
    float x = 0;
    x += 0.5 * color(xy * 2.0 * noise_scale - step, time_scale);
    x += 0.25 * color(xy * 4.0 * noise_scale - 2.0 * step, time_scale);
    x += 0.125 * color(xy * 8.0 * noise_scale - 4.0 * step, time_scale);
    x += 0.0625 * color(xy * 16.0 * noise_scale - 6.0 * step, time_scale);
    x += 0.03125 * color(xy * 32.0 * noise_scale - 8.0 * step, time_scale);
    return x;
}


/*
 * ========================
 * Utility functions
 * ========================
 */

//Rotates some coordinates by a given angle.
vec2 rotate(vec2 xy, float rotation) {
    vec2 result = xy;
    float c = cos(rotation);
    float s = sin(rotation);
    result.x = xy.x * c - xy.y * s;
    result.y = xy.x * s + xy.y * c;
    return result;
}

//Converts texture coordinates to world coordinates.
vec2 floor_tex_to_world_coords(vec2 xy) {
    vec2 result = xy;
    result += tex_translation;
    result *= tex_scale;
    result = rotate(result, tex_rotation);
    return result;
}

//Converts world coordinates to texture coordinates.
vec2 world_to_floor_tex_coords(vec2 xy, vec2 size) {
    vec2 rotatedCoords = rotate(xy, tex_rotation);
    return
        vec2(
            (varying_texcoord.x + rotatedCoords.x) / float(size.x),
            (-varying_texcoord.y + rotatedCoords.y) / float(size.y)
        );
}

/*
 * ========================
 * Main function
 * ========================
 */

void main() {
    //--- Basics ---

    //Define some variables that'll be used throughout the shader.
    vec2 world_coords = floor_tex_to_world_coords(varying_texcoord);
    vec2 noise_func_step = vec2(1.3, 1.7);
    float noise_func_scale = 0.002 * distortion_scale;

    //Calculate simplex noise effects.
    float raw_noise_value = simplex_noise(world_coords - sector_scroll * area_time, noise_func_scale, noise_func_step, 0.3);

    vec2 final_noise_value = vec2(raw_noise_value, raw_noise_value);
    final_noise_value.x *= distortion_amount.x;
    final_noise_value.x *= alpha;
    final_noise_value.y *= distortion_amount.y;
    final_noise_value.y *= alpha;

    //Now that we have the noise value, let's fetch the texture coords.
    vec2 target_tex_coords = world_to_floor_tex_coords(final_noise_value * 0.5f, bmp_size);

    //Get our base texture, and tint it with the sector's tint.
    vec4 final_pixel = texture(al_tex, target_tex_coords);
    final_pixel.r *= varying_color.r;
    final_pixel.g *= varying_color.g;
    final_pixel.b *= varying_color.b;
    final_pixel.a *= varying_color.a;

    //Liquid tint.
    float liq_alpha = surface_color.a;
    liq_alpha *= alpha;

    //And add it to the final output!
    final_pixel.r = final_pixel.r + (surface_color.r - final_pixel.r) * liq_alpha;
    final_pixel.g = final_pixel.g + (surface_color.g - final_pixel.g) * liq_alpha;
    final_pixel.b = final_pixel.b + (surface_color.b - final_pixel.b) * liq_alpha;

    //Put the texture over top. This uses normal blending.
    if(has_liquid_tex) {
        vec2 coords = vec2 (
            (world_coords.x + final_noise_value.x - area_time * liquid_bmp_scroll_speed.x) / (float(liquid_bmp_size.x) * liquid_tex_scale),
            (world_coords.y + final_noise_value.y - area_time * liquid_bmp_scroll_speed.y) / (float(liquid_bmp_size.y) * liquid_tex_scale)
        );
        vec4 overlay_tex = texture(liquid_tex, fract(coords));
        overlay_tex.r *= liquid_tex_tint.r;
        overlay_tex.g *= liquid_tex_tint.g;
        overlay_tex.b *= liquid_tex_tint.b;
        overlay_tex.a *= liquid_tex_tint.a;

        final_pixel.r = overlay_tex.r * overlay_tex.a + final_pixel.r * (1 - overlay_tex.a);
        final_pixel.g = overlay_tex.g * overlay_tex.a + final_pixel.g *  (1 - overlay_tex.a);
        final_pixel.b = overlay_tex.b * overlay_tex.a + final_pixel.b *  (1 - overlay_tex.a);
        final_pixel.a = overlay_tex.a + (1 - overlay_tex.a) * final_pixel.a;
    }


    //--- Random caustic shines ---

    //This value has a range of [-1 - 1]. Let's convert it to [0 - 1].
    float shine_scale = raw_noise_value;
    shine_scale += 1;
    shine_scale /= 2;

    //Scale this range to be 0 whenever shine_scale is below shine_min_threshold, 
    //and 1 whenever it is above shine_max_threshold.
    //This formula was made through too much desmos tinkering.
    shine_scale = 
        (1 / (shine_max_threshold - shine_min_threshold)) * 
        min(max(shine_min_threshold, shine_scale) - shine_min_threshold, shine_max_threshold - shine_min_threshold);

    //Anything below `shine_amount` will be below 0, resulting in it not showing.
    //This puts our scale from 0 - `shine_amount`
    shine_scale -= max(0.0, min(shine_min_threshold, 1.0));

    //Now that we're below the threshold, multiply it to return it to a [0 - 1] scale.
    //Multiply by the reciprocal to bring it back to [0 - 1].
    //Add a min value of 0.1 to prevent divide by 0 errors.
    shine_scale *= (1 / max(0.1, shine_min_threshold));

    //Do this again, but for the max threshold.
    shine_scale += max(0.0, min(shine_max_threshold, 1.0));
    shine_scale = min(1.0, shine_scale);


    //Since we haven't actually restricted negative values yet, do that now.
    shine_scale = max(shine_scale, 0.0);

    //Multiply by alpha and brightness after, since we want these to apply no matter what.
    shine_scale *= shine_color.a;
    shine_scale *= alpha;

    //Add the shine!
    final_pixel.r = final_pixel.r + (shine_color.r - final_pixel.r) * shine_scale;
    final_pixel.g = final_pixel.g + (shine_color.g - final_pixel.g) * shine_scale;
    final_pixel.b = final_pixel.b + (shine_color.b - final_pixel.b) * shine_scale;

    frag_color = final_pixel;
}

    )";


#pragma endregion
#pragma region Onion fragment shader


//Fragment shader for the Onion menu's background.
const char* ONION_FRAG_SHADER = R"(

/*
 * ========================
 * Setup
 * ========================
 */

#version 130
#ifdef GL_ES
precision mediump float;
#endif

//Fragment shader input for texture coordinates.
in vec2 varying_texcoord;

//Fragment shader input for the tint.
in vec4 varying_color;

//Fragment shader output for the final color of the fragment.
out vec4 frag_color;


/*
 * ========================
 * Uniforms
 * ========================
 */

// Time passed in the area.
uniform float area_time;

//Multiply the general distortion by this much.
uniform vec2 distortion_amount;

//Alpha of the liquid [0 - 1].
uniform float alpha;

//Texture for the colormap.
uniform sampler2D colormap;

//Brightness to use.
uniform float brightness;


/*
 * ========================
 * Simplex noise functions
 * ========================
 */

// psrdnoise (c) Stefan Gustavson and Ian McEwan,
// ver. 2021-12-02, published under the MIT license:
// https://github.com/stegu/psrdnoise/

vec4 permute(vec4 i) {
     vec4 im = mod(i, 289.0);
     return mod(((im*34.0)+10.0)*im, 289.0);
}

//Output is [-1, 1]
//Alpha and period parameters cut from the source, as they are unused by the shader.
float psrdnoise(vec3 x)
{
  const mat3 M = mat3(0.0, 1.0, 1.0, 1.0, 0.0, 1.0,  1.0, 1.0, 0.0);
  const mat3 Mi = mat3(-0.5, 0.5, 0.5, 0.5,-0.5, 0.5, 0.5, 0.5,-0.5);
  vec3 uvw = M * x;
  vec3 i0 = floor(uvw), f0 = fract(uvw);
  vec3 g_ = step(f0.xyx, f0.yzz), l_ = 1.0 - g_;
  vec3 g = vec3(l_.z, g_.xy), l = vec3(l_.xy, g_.z);
  vec3 o1 = min( g, l ), o2 = max( g, l );
  vec3 i1 = i0 + o1, i2 = i0 + o2, i3 = i0 + vec3(1.0);
  vec3 v0 = Mi * i0, v1 = Mi * i1, v2 = Mi * i2, v3 = Mi * i3;
  vec3 x0 = x - v0, x1 = x - v1, x2 = x - v2, x3 = x - v3;
  vec4 hash = permute( permute( permute( 
              vec4(i0.z, i1.z, i2.z, i3.z ))
            + vec4(i0.y, i1.y, i2.y, i3.y ))
            + vec4(i0.x, i1.x, i2.x, i3.x ));
  vec4 theta = hash * 3.883222077;
  vec4 sz = hash * -0.006920415 + 0.996539792;
  vec4 psi = hash * 0.108705628;
  vec4 Ct = cos(theta), St = sin(theta);
  vec4 sz_prime = sqrt( 1.0 - sz*sz );
  vec4 gx = Ct * sz_prime; 
  vec4 gy = St * sz_prime; 
  vec4 gz = sz;  
  vec3 g0 = vec3(gx.x, gy.x, gz.x), g1 = vec3(gx.y, gy.y, gz.y);
  vec3 g2 = vec3(gx.z, gy.z, gz.z), g3 = vec3(gx.w, gy.w, gz.w);
  vec4 w = 0.5-vec4(dot(x0,x0), dot(x1,x1), dot(x2,x2), dot(x3,x3));
  w = max(w, 0.0); vec4 w2 = w * w, w3 = w2 * w;
  vec4 gdotx = vec4(dot(g0,x0), dot(g1,x1), dot(g2,x2), dot(g3,x3));
  float n = dot(w3, gdotx);
  return 39.5 * n;
}

float color(vec2 xy, float time_scale) { return psrdnoise(vec3(xy, time_scale * area_time)); }

float simplex_noise(vec2 xy, float noise_scale, vec2 step, float time_scale) {
    float x = 0;
    x += 0.5 * color(xy * 3.0 * noise_scale - step, time_scale);
    x += 0.25 * color(xy * 6.0 * noise_scale - 3.0 * step, time_scale);
    x += 0.125 * color(xy * 12.0 * noise_scale - 4.5 * step, time_scale);
    //x += 0.0625 * color(xy * 24.0 * noise_scale - 6.0 * step, time_scale);
    return x;
}


/*
 * ========================
 * Main function
 * ========================
 */

void main() {
    //--- Basics ---

    //Define some variables that'll be used throughout the shader.
    vec2 noise_func_step = vec2(1.3, 1.7);
    float noise_func_scale = 0.1;

    //Calculate simplex noise effects.
    float raw_noise_value = simplex_noise(varying_texcoord, noise_func_scale, noise_func_step, 0.02);
    raw_noise_value = simplex_noise(varying_texcoord + raw_noise_value, noise_func_scale, noise_func_step, 0.02);
    
    //Even though simplex noise returns [-1, 1], multiplying and keeping the fraction lets more colors appear at once.
    vec4 final_pixel = texture(colormap, vec2(fract(raw_noise_value * 2), 0));
    final_pixel.a = alpha;
    final_pixel.r *= brightness;
    final_pixel.g *= brightness;
    final_pixel.b *= brightness;
    frag_color = final_pixel;

}

    )";
}


#pragma endregion
