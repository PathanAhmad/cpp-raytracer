#ifndef MATERIAL_H
#define MATERIAL_H

#include "vec.h"
#include <algorithm>
#include <string>
#include <cmath>
#include <vector>
#include <iostream>
#include <cstring>
#include "third_party/stb_image.h"

// I set up how surfaces look and react to light, including colors and textures.
class Material {
public:
    // I set up some default material settings in the constructor.
    Material() : ka(0.1f), kd(0.9f), ks(0.2f), phong_exponent(20),
                 reflection(0.0f), transmission(0.0f), ior(1.0f), absorption(0.0f),
                 is_textured(false), texture_width(0), texture_height(0),
                 has_bump_map(false), bump_width(0), bump_height(0), bump_strength(1.0f) {}
    virtual ~Material() {}
    
    // These are the parameters for the Phong shading model.
    float ka, kd, ks, phong_exponent;
    // These control how much light the material reflects or transmits.
    float reflection, transmission;
    // The index of refraction is used for transparent materials.
    float ior;
    // I use this to make see-through materials absorb light as it passes through.
    float absorption;
    
    // If the material has a texture, I store the picture data here.
    bool is_textured;
    int texture_width, texture_height;
    std::vector<unsigned char> texture_data;
    Vec color;
    
    // Bump mapping properties
    bool has_bump_map;
    int bump_width, bump_height;
    std::vector<unsigned char> bump_data;
    float bump_strength;

    // I get the color at this spot on the surface, using a texture picture if I have one.
    virtual Vec get_color( float u, float v ) const {
        // If the material has a texture, I find the color from the texture data.
        if ( is_textured && texture_data.size() > 0 ) {
            // I wrap the texture coordinates so the texture tiles correctly.
            u = u - floorf(u);
            v = v - floorf(v);
            
            // I convert the UV coordinates to pixel locations in the texture.
            float tex_x = u * (texture_width - 1);
            float tex_y = v * (texture_height - 1);
            
            // For smoother textures, I blend the four pixels around the target location (bilinear filtering).
            int x0 = (int)floorf(tex_x);
            int y0 = (int)floorf(tex_y);
            int x1 = x0 + 1;
            int y1 = y0 + 1;
            
            // I make sure the pixel coordinates stay within the texture's bounds.
            x0 = x0 % texture_width;
            y0 = y0 % texture_height;
            x1 = x1 % texture_width;
            y1 = y1 % texture_height;
            
            // These are the weights for blending.
            float fx = tex_x - floorf(tex_x);
            float fy = tex_y - floorf(tex_y);
            
            // This helper gets the color of a specific pixel.
            auto get_pixel = [&](int x, int y) -> Vec {
                int index = (y * texture_width + x) * 3; // Assuming 3 channels (RGB)
                if (index >= 0 && index < texture_width * texture_height * 3) {
                    float r = texture_data[index] / 255.0f;
                    float g = texture_data[index + 1] / 255.0f;
                    float b = texture_data[index + 2] / 255.0f;
                    
                    // Convert sRGB to linear space for proper lighting calculations
                    auto srgb_to_linear = [](float srgb) {
                        if (srgb <= 0.04045f) {
                            return srgb / 12.92f;
                        } else {
                            return std::pow((srgb + 0.055f) / 1.055f, 2.4f);
                        }
                    };
                    
                    r = srgb_to_linear(r);
                    g = srgb_to_linear(g);
                    b = srgb_to_linear(b);
                    
                    return Vec(r, g, b);
                }
                return Vec(0, 0, 0);
            };
            
            // I get the colors of the four surrounding pixels.
            Vec c00 = get_pixel(x0, y0);  // Top-left
            Vec c10 = get_pixel(x1, y0);  // Top-right
            Vec c01 = get_pixel(x0, y1);  // Bottom-left
            Vec c11 = get_pixel(x1, y1);  // Bottom-right
            
            // I perform the bilinear interpolation.
            Vec top = c00 * (1.0f - fx) + c10 * fx;
            Vec bottom = c01 * (1.0f - fx) + c11 * fx;
            Vec result = top * (1.0f - fy) + bottom * fy;
            
            return result;
        }
        
        // If there's no texture, I use the material's color directly from XML.
        // Convert sRGB to linear space for proper lighting calculations
        auto srgb_to_linear = [](float srgb) {
            if (srgb <= 0.04045f) {
                return srgb / 12.92f;
            } else {
                return std::pow((srgb + 0.055f) / 1.055f, 2.4f);
            }
        };
        
        float r = srgb_to_linear(color.x);
        float g = srgb_to_linear(color.y);
        float b = srgb_to_linear(color.z);
        
        return Vec(r, g, b);
    }

    // I add surface bumps by changing the surface direction based on a height picture.
    Vec get_bump_normal(float u, float v, const Vec& original_normal) const {
        if (!has_bump_map || bump_data.empty()) {
            return original_normal;
        }

        // Wrap texture coordinates
        u = u - floorf(u);
        v = v - floorf(v);
        
        // Convert UV to pixel coordinates
        float bump_x = u * (bump_width - 1);
        float bump_y = v * (bump_height - 1);
        
        // Get height values using bilinear interpolation
        int x0 = (int)floorf(bump_x);
        int y0 = (int)floorf(bump_y);
        int x1 = x0 + 1;
        int y1 = y0 + 1;
        
        x0 = x0 % bump_width;
        y0 = y0 % bump_height;
        x1 = x1 % bump_width;
        y1 = y1 % bump_height;
        
        float fx = bump_x - floorf(bump_x);
        float fy = bump_y - floorf(bump_y);
        
        auto get_bump_height = [&](int x, int y) -> float {
            int index = (y * bump_width + x) * 3;
            if (index >= 0 && index < bump_width * bump_height * 3) {
                return bump_data[index] / 255.0f; // Use red channel as height
            }
            return 0.0f;
        };
        
        float h00 = get_bump_height(x0, y0);
        float h10 = get_bump_height(x1, y0);
        float h01 = get_bump_height(x0, y1);
        float h11 = get_bump_height(x1, y1);
        
        float top = h00 * (1.0f - fx) + h10 * fx;
        float bottom = h01 * (1.0f - fx) + h11 * fx;
        float height = top * (1.0f - fy) + bottom * fy;
        
        // Calculate tangent and bitangent vectors
        Vec tangent, bitangent;
        
        // For spheres, I can figure out tangent and bitangent based on texture spots
        if (original_normal.y > 0.9f || original_normal.y < -0.9f) {
            // Near poles, use a different approach
            tangent = Vec::cross(original_normal, Vec(1, 0, 0)).normalize();
        } else {
            tangent = Vec::cross(original_normal, Vec(0, 1, 0)).normalize();
        }
        bitangent = Vec::cross(original_normal, tangent).normalize();
        
        // Calculate height gradients
        float du = 1.0f / bump_width;
        float dv = 1.0f / bump_height;
        
        float height_u = get_bump_height((x0 + 1) % bump_width, y0) - get_bump_height((x0 - 1 + bump_width) % bump_width, y0);
        float height_v = get_bump_height(x0, (y0 + 1) % bump_height) - get_bump_height(x0, (y0 - 1 + bump_height) % bump_height);
        
        // Calculate perturbed normal
        Vec perturbed_normal = original_normal + 
                              tangent * (height_u * bump_strength) + 
                              bitangent * (height_v * bump_strength);
        
        return perturbed_normal.normalize();
    }

    // I load a picture file to use as a surface pattern.
    bool load_texture(const std::string& filename) {
        std::cout << "Loading texture: " << filename << std::endl;
        
        texture_data.clear();
        
        // The texture files are located in the 'scenes' folder.
        std::string full_path = "scenes/" + filename;
        
        // I use the stb_image library to load the image data.
        int width, height, channels;
        unsigned char* loaded_data = stbi_load(full_path.c_str(), &width, &height, &channels, 3);
        
        if (loaded_data) {
            std::cout << "Successfully loaded texture: " << filename << " (" << width << "x" << height << ", " << channels << " channels)" << std::endl;
            
            texture_width = width;
            texture_height = height;
            // I copy the loaded image data into the material's data buffer.
            texture_data.resize(texture_width * texture_height * 3);
            memcpy(&texture_data[0], loaded_data, texture_width * texture_height * 3);
            
            stbi_image_free(loaded_data);
            
            is_textured = true;
            return true;
        } else {
            std::cout << "Failed to load texture: " << filename << " - using default color" << std::endl;
            is_textured = false;
            return false;
        }
    }

    // I load a height picture to add surface bumps and wrinkles.
    bool load_bump_map(const std::string& filename, float strength = 1.0f) {
        std::cout << "Loading bump map: " << filename << std::endl;
        
        bump_data.clear();
        
        // The bump map files are located in the 'scenes' folder
        std::string full_path = "scenes/" + filename;
        
        int width, height, channels;
        unsigned char* loaded_data = stbi_load(full_path.c_str(), &width, &height, &channels, 3);
        
        if (loaded_data) {
            std::cout << "Successfully loaded bump map: " << filename << " (" << width << "x" << height << ", " << channels << " channels)" << std::endl;
            
            bump_width = width;
            bump_height = height;
            bump_strength = strength;
            bump_data.resize(bump_width * bump_height * 3);
            memcpy(&bump_data[0], loaded_data, bump_width * bump_height * 3);
            
            stbi_image_free(loaded_data);
            
            has_bump_map = true;
            return true;
        } else {
            std::cout << "Failed to load bump map: " << filename << std::endl;
            has_bump_map = false;
            return false;
        }
    }

private:
    // I removed the math-based textures to only use picture textures.

public:
    // I calculate the three parts of lighting: background light, surface light, and shiny highlights.
    Vec shade ( const Vec& light_color, const Vec& normal, const Vec& light_dir, const Vec& view_dir ) const {
        // I calculate the ambient, diffuse, and specular components of the Phong model.
        Vec ambient = color * ka;
        Vec diffuse = color * kd * std::max( 0.0f, Vec::dot( normal, light_dir ) );
        
        Vec R = normal * ( 2.0f * Vec::dot( normal, light_dir ) ) - light_dir;
        float rdotv = std::max( 0.0f, Vec::dot( R, view_dir ) );
        Vec specular = color * ks * std::pow( rdotv, phong_exponent );
        
        // I combine the components to get the final color.
        return light_color * ( ambient + diffuse + specular );
    }

    // I figure out which way light bends when it goes through see-through materials.
    Vec refract ( const Vec& I, const Vec& N, float ior ) const {
        float cosi = std::max( -1.0f, std::min( 1.0f, Vec::dot( I, N ) ) );
        float etai = 1, etat = ior;
        Vec n = N;
        
        if ( cosi < 0 ) {
            cosi = -cosi;
        } else {
            std::swap( etai, etat );
            n = -N;
        }
        
        float eta = etai / etat;
        float k = 1 - eta * eta * ( 1 - cosi * cosi );
        
        if ( k < 0 ) {
            // This means light gets trapped inside, so no bending occurs.
            return Vec( 0, 0, 0 );
        }
        
        return I * eta + n * ( eta * cosi - std::sqrt( k ) );
    }

    // I figure out which way light bounces off shiny surfaces.
    Vec reflect ( const Vec& I, const Vec& N ) const {
        return I - N * ( 2.0f * Vec::dot( I, N ) );
    }

    // I figure out how much light bounces versus goes through at the surface.
    float fresnel ( const Vec& I, const Vec& N ) const {
        float cosi = std::max( -1.0f, std::min( 1.0f, Vec::dot( I, N ) ) );
        float etai = 1, etat = ior;
        
        if ( cosi > 0 ) {
            std::swap( etai, etat );
        }
        
        // I use Snell's Law to find the angle of refraction.
        float sint = etai / etat * std::sqrt( std::max( 0.0f, 1 - cosi * cosi ) );
        
        if ( sint >= 1 ) {
            // This is light trapped inside.
            return 1;
        }
        
        float cost = std::sqrt( std::max( 0.0f, 1 - sint * sint ) );
        cosi = std::abs( cosi );
        
        // I use the Schlick approximation for the Fresnel equation.
        float Rs = ( ( etat * cosi ) - ( etai * cost ) ) / ( ( etat * cosi ) + ( etai * cost ) );
        float Rp = ( ( etai * cosi ) - ( etat * cost ) ) / ( ( etai * cosi ) + ( etat * cost ) );
        
        return ( Rs * Rs + Rp * Rp ) / 2;
    }

    // I check if light gets trapped inside a see-through material.
    bool is_tir ( const Vec& I, const Vec& N ) const {
        float cosi = std::max ( -1.0f, std::min ( 1.0f, Vec::dot( I, N ) ) );
        float etai = 1, etat = ior;
        if ( cosi > 0 ) {
            std::swap ( etai, etat );
        }
        float sint = etai / etat * std::sqrt ( std::max ( 0.0f, 1 - cosi * cosi ) );
        return sint >= 1;
    }

    // These are simple getter functions.
    Vec get_diffuse ( ) const {
        return Vec(1,1,1); // Assuming color is Vec(1,1,1) for now
    }

    Vec get_reflection ( ) const {
        return Vec::reflect ( Vec ( 0, 0, 0 ), Vec ( 0, 0, 0 ) );
    }

    float get_shininess ( ) const {
        return phong_exponent;
    }
};

// A simple helper for making a textured material.
class TexturedMaterial : public Material {
public:
    TexturedMaterial(const std::string& texture_file) {
        is_textured = true;
        load_texture(texture_file);
    }
};

#endif 