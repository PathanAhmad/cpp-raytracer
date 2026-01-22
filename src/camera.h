#ifndef CAMERA_H
#define CAMERA_H

#include "ray.h"
#include "vec.h"
#include "utils.h"
#include <cmath>
#include <cstdio>
#include <random>

#define M_PI 3.14159265358979323846

// I create the camera as the eye that shoots rays through each pixel to make the picture.
class Camera {
public:
    Camera() : width(800), height(600), fov(45.0f), aperture(0.0f), focal_dist(1.0f), supersampling_level(4) {}

    // I shoot a ray from the camera through this pixel, with blur effects for depth.
    Ray get_ray( float x, float y ) const {
        // Treat x,y as continuous pixel coordinates already containing any sub-pixel offset.
        // Convert to normalized device coordinates [0,1].
        float u = x / (float)width;
        float v = y / (float)height;

        // Convert to screen coordinates [-1,1] with +Y up (image space is Y down).
        float screen_x = 2.0f * u - 1.0f;
        float screen_y = 1.0f - 2.0f * v;

        // Apply *horizontal* field-of-view.
        float aspect = (float)width / (float)height;
        float fov_radians = fov * M_PI / 180.0f;
        float half_width = std::tan( fov_radians / 2.0f );
        float half_height = half_width / aspect;

        screen_x *= half_width;
        screen_y *= half_height;

        // Ray direction in camera space (camera looks towards -Z).
        Vec camera_ray_dir = Vec( screen_x, screen_y, -1.0f ).normalize();

        // Transform to world space using camera orientation.
        Vec camera_forward = (look_at - position).normalize();
        Vec camera_right = Vec::cross(camera_forward, up).normalize();
        Vec camera_up = Vec::cross(camera_right, camera_forward).normalize();
        
        // Transform ray direction to world space
        Vec world_ray_dir = camera_ray_dir.x * camera_right + 
                           camera_ray_dir.y * camera_up + 
                           (-camera_ray_dir.z) * camera_forward;
        world_ray_dir = world_ray_dir.normalize();

        // To simulate depth of field, I treat the camera as a thin lens.
        if ( aperture > 0.0f ) {
            // I pick a random point on the lens.
            float lens_radius = aperture / 2.0f;
            Vec rd = random_in_unit_disk() * lens_radius;
            Vec offset = camera_right * rd.x + camera_up * rd.y;
            
            // The ray starts from this point on the lens.
            Vec new_origin = position + offset;
            
            // I point the ray at the focus spot to keep things sharp.
            Vec focal_point = position + world_ray_dir * focal_dist;
            world_ray_dir = ( focal_point - new_origin ).normalize();
            
            return Ray( new_origin, world_ray_dir );
        }

        // For a perfect pinhole camera, the ray originates directly from the camera's position.
        return Ray( position, world_ray_dir );
    }

    // These are the settings that control the camera.
    Vec position;
    Vec look_at;
    Vec up;
    float fov;
    int width;
    int height;
    float aperture;
    float focal_dist;
    int supersampling_level; // Number of samples per pixel (1 = no supersampling, 4 = 2x2, 9 = 3x3, etc.)

private:
    float aspect_ratio() const {
        return ( float )width / height;
    }
};

#endif 