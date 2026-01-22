#ifndef SCENE_H
#define SCENE_H

#include "camera.h"
#include "object.h"
#include "light.h"
#include "material.h"
#include "third_party/stb_image_write.h"
#include "utils.h"
#include <string>
#include <vector>
#include <filesystem>
#include <iostream>
#include <cmath>

class SceneParser;

// I handle all the objects, lights, and camera in the scene and run the picture-making process.
class Scene {
public:
    // The constructor sets a default for the maximum number of ray bounces.
    Scene() : max_bounces(5) {}

    // The destructor cleans up all the dynamically allocated objects, lights, and materials.
    ~Scene() {
        for ( Object* obj : objects ) {
            delete obj;
        }
        for ( Light* light : lights ) {
            delete light;
        }
        for ( Material* mat : materials ) {
            delete mat;
        }
    }

    // I read the scene setup from an XML file.
    bool load( const std::string& filename );

    // I make the final picture by shooting rays through each pixel, using multiple samples for smooth edges.
    void render( const std::string& output_filename ) {
        output_file = output_filename;
        std::vector<Vec> pixels( camera.width * camera.height );
        const int requested_samples_per_pixel = std::max( 1, camera.supersampling_level );
        const int grid_size = std::max( 1, (int)std::round( std::sqrt( (float)requested_samples_per_pixel ) ) );
        const int samples_per_pixel = grid_size * grid_size;

        if ( samples_per_pixel != requested_samples_per_pixel ) {
            std::cout << "Note: supersampling_level=" << requested_samples_per_pixel
                      << " is not a perfect square; using " << samples_per_pixel
                      << " (" << grid_size << "x" << grid_size << ")." << std::endl;
        }

        std::cout << "Rendering " << camera.width << "x" << camera.height
                  << " image with " << samples_per_pixel << " samples/pixel..." << std::endl;

        for ( int y = 0; y < camera.height; y++ ) {
            // I print a progress update every 10% of the way through.
            const int progress_step = std::max( 1, camera.height / 10 );
            if ( y > 0 && y % progress_step == 0 ) {
                std::cout << "Progress: " << ( y * 100 ) / camera.height << "%" << std::endl;
            }
            
            for ( int x = 0; x < camera.width; x++ ) {
                Vec pixel_color( 0, 0, 0 );
                
                // I trace multiple rays per pixel (supersampling) to reduce jagged edges.
                for ( int sy = 0; sy < grid_size; sy++ ) {
                    for ( int sx = 0; sx < grid_size; sx++ ) {
                        float offset_x = ( sx + 0.5f ) / (float)grid_size;
                        float offset_y = ( sy + 0.5f ) / (float)grid_size;
                        
                        Vec sample_color( 0, 0, 0 );

                        // For depth of field, I trace multiple rays through the lens for each sample.
                        if ( camera.aperture > 0.0f ) {
                            const int dof_samples = 16;
                            for ( int i = 0; i < dof_samples; ++i ) {
                                Ray ray = camera.get_ray( x + offset_x, y + offset_y );
                                sample_color = sample_color + trace_ray( ray, 0 );
                            }
                            sample_color = sample_color / dof_samples;
                        } else {
                            // Otherwise, a single ray per sample is sufficient.
                            Ray ray = camera.get_ray( x + offset_x, y + offset_y );
                            sample_color = trace_ray( ray, 0 );
                        }
                        pixel_color = pixel_color + sample_color;
                    }
                }
                
                // After averaging the samples, I assign the final color to the pixel.
                // The y-coordinate is flipped because image files are typically stored from top to bottom.
                int flipped_y = camera.height - 1 - y;
                pixels[flipped_y * camera.width + x] = pixel_color * ( 1.0f / samples_per_pixel );
            }
        }

        std::cout << "Rendering complete. Saving image..." << std::endl;
        save_image( pixels );
        std::cout << "Image saved to: " << output_filename << std::endl;
    }

    // I turn the pixel colors into a PNG file and save it.
    void save_image( const std::vector<Vec>& pixels ) {
        std::vector<unsigned char> data( pixels.size() * 3 );
        for ( size_t i = 0; i < pixels.size(); i++ ) {
            // I clamp the color components to the [0, 1] range.
            Vec p = pixels[i];
            p.x = std::max( 0.0f, std::min( 1.0f, p.x ) );
            p.y = std::max( 0.0f, std::min( 1.0f, p.y ) );
            p.z = std::max( 0.0f, std::min( 1.0f, p.z ) );
            
            // I apply gamma correction (1/2.2) for accurate color display.
            p.x = std::pow( p.x, 1.0f / 2.2f );
            p.y = std::pow( p.y, 1.0f / 2.2f );
            p.z = std::pow( p.z, 1.0f / 2.2f );
            
            data[i * 3]     = (unsigned char)( p.x * 255 );
            data[i * 3 + 1] = (unsigned char)( p.y * 255 );
            data[i * 3 + 2] = (unsigned char)( p.z * 255 );
        }
        
        // I ensure the output directory exists before writing the file.
        std::filesystem::path file_path( output_file );
        std::filesystem::create_directories( file_path.parent_path() );
        
        stbi_write_png( output_file.c_str(), camera.width, camera.height, 3, data.data(), camera.width * 3 );
    }

    // Scene properties that are loaded from the XML file.
    std::string output_file;
    Vec background_color;
    Camera camera;
    std::vector<Object*> objects;
    std::vector<Light*> lights;
    std::vector<Material*> materials;
    Vec ambientLight;
    int max_bounces;

private:
    // I follow a ray through the scene, adding up light, reflections, and see-through effects.
    Vec trace_ray( const Ray& ray, int depth ) {
        // I stop tracing if the ray has bounced too many times, to prevent infinite recursion.
        if ( depth > max_bounces ) {
            return background_color;
        }

        // I find the first object the ray intersects with.
        Hit hit = find_first_intersection( ray );
        if ( !hit.material ) {
            // If there's no hit, the ray sees the background.
            return background_color;
        }

        // If there is a hit, I get the hit details.
        Vec point = hit.point;
        Vec normal = hit.normal.normalize();
        Vec view_dir = ( -ray.direction ).normalize();
        
        // Apply bump mapping if the material has a bump map
        if (hit.material && hit.material->has_bump_map) {
            normal = hit.material->get_bump_normal(hit.u, hit.v, normal).normalize();
        }

        Vec local_lighting_color( 0, 0, 0 );

        // Determine whether we hit the front face (outside) or back face (inside).
        // Use a consistently oriented normal for shading and for ray offsets.
        const Vec outward_normal = normal;
        const bool front_face = Vec::dot( ray.direction, outward_normal ) < 0.0f;
        const Vec shading_normal = front_face ? outward_normal : -outward_normal;

        // --- Direct Lighting ---
        
        // I start with ambient light, which illuminates everything uniformly.
        for ( Light* light_ptr : lights ) {
            if ( auto* ambient = dynamic_cast<AmbientLight*>( light_ptr ) ) {
                if ( hit.material ) {
                    Vec surface_color = hit.material->get_color( hit.u, hit.v );
                    Vec ambient_contribution = surface_color * hit.material->ka * ambient->color;
                    local_lighting_color = local_lighting_color + ambient_contribution;
                }
            }
        }

        // Next, I calculate the effect of all other light sources.
        for ( Light* light : lights ) {
            if ( dynamic_cast<AmbientLight*>( light ) ) {
                continue; // Ambient light is already handled.
            }
            
            // For area lights, I trace multiple shadow rays to create soft shadows.
            int num_samples = 1;
            if ( auto* pl = dynamic_cast<PointLight*>( light ); pl && pl->radius > 0.0f ) {
                num_samples = 16;
            }

            Vec accumulated_light_color( 0.0f, 0.0f, 0.0f );
            for ( int i = 0; i < num_samples; ++i ) {
                Vec light_dir, light_intensity;
                float light_dist;

                // I get the light's direction and intensity at the hit point.
                if ( auto* point_light = dynamic_cast<PointLight*>( light ) ) {
                    Vec light_pos = point_light->position;
                    // For area lights, I pick a random point on the light's surface.
                    if ( point_light->radius > 0.0f ) {
                        Vec random_offset = random_in_unit_disk() * point_light->radius;
                        light_pos = light_pos + random_offset;
                    }
                    light_dir = ( light_pos - point ).normalize();
                    light_intensity = point_light->get_intensity( point );
                    light_dist = ( light_pos - point ).length();
                } else if ( auto* parallel_light = dynamic_cast<ParallelLight*>( light ) ) {
                    light_dir = parallel_light->get_direction( point );
                    light_intensity = parallel_light->get_intensity( point );
                    light_dist = std::numeric_limits<float>::max();
                } else {
                    continue;
                }

                // I cast a ray towards the light to check for shadows.
                Ray shadow_ray( point + shading_normal * 1e-4f, light_dir );
                shadow_ray.max_t = light_dist;
                
                // If the path to the light is clear, I calculate the shading.
                if ( !find_first_intersection( shadow_ray ).material ) {
                    Vec surface_color = hit.material->get_color( hit.u, hit.v );
                    
                    // The diffuse component depends on the light's angle to the surface normal.
                    float diffuse_factor = std::max( 0.0f, shading_normal.dot( light_dir ) );
                    Vec diffuse_color = surface_color * hit.material->kd * diffuse_factor * light_intensity;
                    
                    // The specular component creates highlights based on the view direction.
                    Vec reflect_dir = Vec::reflect( -light_dir, shading_normal ).normalize();
                    float specular_factor = std::pow( std::max( 0.0f, view_dir.dot( reflect_dir ) ), hit.material->phong_exponent );
                    Vec specular_color = light_intensity * hit.material->ks * specular_factor;

                    accumulated_light_color = accumulated_light_color + diffuse_color + specular_color;
                }
            }
            local_lighting_color = local_lighting_color + ( accumulated_light_color / num_samples );
        }
        
        Vec final_color = local_lighting_color;

        // --- Reflections and Refractions ---

        // If the material is reflective, trace a reflection ray.
        if (hit.material && hit.material->reflection > 0) {
            Vec reflect_dir = Vec::reflect( ray.direction.normalize(), shading_normal ).normalize();
            Ray reflect_ray( point + shading_normal * 1e-4f, reflect_dir );
            Vec reflected_color = trace_ray(reflect_ray, depth + 1);
            
            // I blend local illumination with reflected light based on the material's reflection coefficient.
            final_color = local_lighting_color * (1.0f - hit.material->reflection) + 
                          reflected_color * hit.material->reflection;
        }

        // If the material is see-through, I handle reflection and bending.
        if (hit.material && hit.material->transmission > 0) {
            // Fresnel (Schlick) based on whether we're entering or exiting.
            const float etai = front_face ? 1.0f : hit.material->ior;
            const float etat = front_face ? hit.material->ior : 1.0f;
            const float eta = etai / etat;

            const Vec unit_dir = ray.direction.normalize();
            const float cos_theta = std::min( Vec::dot( -unit_dir, shading_normal ), 1.0f );
            const float sin2_theta = std::max( 0.0f, 1.0f - cos_theta * cos_theta );
            const bool cannot_refract = ( eta * eta * sin2_theta ) > 1.0f;

            const float r0 = std::pow( ( etat - etai ) / ( etat + etai ), 2.0f );
            const float fresnel_reflectance = r0 + ( 1.0f - r0 ) * std::pow( 1.0f - cos_theta, 5.0f );

            Vec reflected_color(0, 0, 0);
            Vec refracted_color(0, 0, 0);

            // A portion of the light is always reflected.
            if ( fresnel_reflectance > 0.0f ) {
                Vec reflect_dir = Vec::reflect( unit_dir, shading_normal ).normalize();
                Ray reflect_ray( point + shading_normal * 1e-4f, reflect_dir );
                reflected_color = trace_ray(reflect_ray, depth + 1);
            }

            // I handle the portion of light that refracts through the material.
            if ( fresnel_reflectance < 1.0f && !cannot_refract ) {
                Vec refract_dir = Vec::refract( unit_dir, shading_normal, eta ).normalize();
                Ray refract_ray( point - shading_normal * 1e-4f, refract_dir );
                refracted_color = trace_ray( refract_ray, depth + 1 );

                // Light can be absorbed as it passes through the material (Beer's Law).
                if ( !front_face && hit.material->absorption > 0.0f ) {
                    float attenuation = std::exp( -hit.material->absorption * hit.t );
                    refracted_color = refracted_color * attenuation;
                }
            }
            
            // I blend reflected and refracted light using Fresnel coefficients, since transparent materials
            // derive their color from what's seen through or reflected by them.
            Vec glass_color = reflected_color * fresnel_reflectance +
                              refracted_color * ( 1.0f - fresnel_reflectance );
            final_color = final_color * ( 1.0f - hit.material->transmission ) +
                          glass_color * hit.material->transmission;
        }

        return final_color;
    }

    // I find the first object the ray hits.
    Hit find_first_intersection( const Ray& ray ) {
        Hit closest_hit;
        closest_hit.t = std::numeric_limits<float>::max();
        closest_hit.material = nullptr;

        for ( Object* obj : objects ) {
            Hit hit;
            if ( obj->intersect( ray, hit ) ) {
                if ( hit.t < closest_hit.t && hit.t > 0.001f ) {
                    closest_hit = hit;
                }
            }
        }
        return closest_hit;
    }
};

#endif