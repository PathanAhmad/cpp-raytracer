#pragma once
#include "object.h"
#include "vec.h"
#include "material.h"
#include "transform.h"
#include <cmath>

#define M_PI 3.14159265358979323846

// I create spheres as simple round objects in the scene.
class Sphere : public Object {
public:
    Sphere( const Vec& c, float r ) : center(c), radius(r) {}

    // I check if a ray hits this sphere using math to solve where they meet.
    bool intersect( const Ray& ray, Hit& hit ) const override {
        // I move the ray into sphere space to make the math easier.
        Ray local_ray = transform.inverse_transform_ray( ray );

        // I solve the math to find where the ray hits the sphere.
        Vec L = local_ray.origin - center;
        float a = local_ray.direction.dot( local_ray.direction );
        float b = 2 * local_ray.direction.dot( L );
        float c = L.dot( L ) - radius * radius;

        float delta = b * b - 4 * a * c;
        if ( delta < 0 ) return false; // No real solution means no hit.

        // I find the two potential intersection distances.
        float t1 = ( -b - sqrt( delta ) ) / ( 2 * a );
        float t2 = ( -b + sqrt( delta ) ) / ( 2 * a );

        // I choose the closest valid intersection point in front of the ray.
        float t = -1;
        if ( t1 > 0.001f && ( t2 <= 0.001f || t1 < t2 ) ) {
            t = t1;
        } else if ( t2 > 0.001f ) {
            t = t2;
        } else {
            return false; // Both intersections are behind the ray.
        }

        // Calculate hit point and normal in local space
        Vec local_point = local_ray.origin + local_ray.direction * t;
        Vec local_normal = ( local_point - center ).normalize();

        // Transform back to world space
        Vec world_point = transform.transform_point( local_point );
        Vec world_normal = transform.transform_normal( local_normal ).normalize();
        
        // Recalculate t for world space ray
        Vec to_hit = world_point - ray.origin;
        float world_t = Vec::dot( to_hit, ray.direction.normalize() );
        
        if ( world_t < 0.001f ) {
            return false;
        }
        
        hit.t = world_t;
        hit.point = world_point;
        hit.normal = world_normal;
        hit.material = material;

        // Calculate UV coordinates using local normal
        hit.u = 0.5f + atan2( local_normal.z, local_normal.x ) / ( 2.0f * M_PI );
        hit.v = 0.5f - asin( local_normal.y ) / M_PI;

        return true;
    }

    // I get the surface direction at this point, converting from sphere space to world space.
    Vec get_normal( const Vec& point ) const override {
        Vec local_point = transform.inverse_transform_point( point );
        Vec local_normal = ( local_point - center ).normalize();
        return transform.transform_normal( local_normal );
    }

    // I figure out where on the texture this point should be using sphere wrapping.
    Vec2 get_uv( const Vec& point ) const {
        Vec local_point = transform.inverse_transform_point( point );
        Vec local_center = transform.inverse_transform_point( center );
        Vec local_dir = ( local_point - local_center ).normalize();
        float u = 0.5f + std::atan2( local_dir.z, local_dir.x ) / ( 2.0f * M_PI );
        float v = 0.5f - std::asin( local_dir.y ) / M_PI;
        return Vec2( u, v );
    }

    // I provide access to the sphere's center and radius.
    void set_center( const Vec& new_center ) { center = new_center; }
    Vec get_center() const { return center; }

    void set_radius( float new_radius ) { radius = new_radius; }
    float get_radius() const { return radius; }

private:
    // I store the sphere's center point and radius.
    Vec center;
    float radius;
    
public:
    Transform transform;
}; 