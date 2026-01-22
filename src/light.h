#ifndef LIGHT_H
#define LIGHT_H

#include "vec.h"
#include <cmath>
#include <limits> // Added for std::numeric_limits

#define M_PI 3.14159265358979323846

class Light {
public:
    Light( const Vec& c ) : color(c) {}
    virtual ~Light() {}

    virtual Vec get_direction( const Vec& point ) const = 0;
    virtual float get_distance( const Vec& point ) const = 0;
    virtual Vec get_intensity( const Vec& point ) const = 0;

    Vec color;
};

class AmbientLight : public Light {
public:
    AmbientLight( const Vec& c ) : Light(c) {}

    Vec get_direction( const Vec& point ) const override { return Vec(0,0,0); }
    float get_distance( const Vec& point ) const override { return std::numeric_limits<float>::max(); }
    Vec get_intensity( const Vec& point ) const override { return color; }
};

class PointLight : public Light {
public:
    PointLight( const Vec& p, const Vec& c, float r = 0.0f ) : Light(c), position(p), radius(r) {}

    Vec get_direction( const Vec& point ) const override {
        return (position - point).normalize();
    }

    float get_distance( const Vec& point ) const override {
        return ( position - point ).length();
    }

    Vec get_intensity( const Vec& point ) const override {
        float dist = get_distance( point );
        return color / ( 1.0f + 0.09f * dist + 0.032f * dist * dist );
    }

    Vec position;
    float radius;
};

class ParallelLight : public Light {
public:
    ParallelLight( const Vec& d, const Vec& c ) : Light(c), direction(d.normalize()) {}

    Vec get_direction( const Vec& point ) const override {
        // For parallel lights, the direction should be FROM the light TO the scene
        // But in lighting calculations, I need the direction FROM the scene TO the light
        return -direction;
    }

    float get_distance( const Vec& point ) const override {
        return std::numeric_limits<float>::max();
    }

    Vec get_intensity( const Vec& point ) const override {
        return color;
    }

    Vec direction;
};

class SpotLight : public PointLight {
public:
    SpotLight( const Vec& p, const Vec& d, const Vec& c, float a1, float a2, float r = 0.0f )
        : PointLight(p, c, r), direction(d.normalize()), falloff_angle1(a1), falloff_angle2(a2) {}

    Vec get_intensity( const Vec& point ) const override {
        Vec dir = get_direction( point );
        float cos_angle = Vec::dot( -dir, direction );
        float angle = std::acos( cos_angle ) * 180.0f / M_PI;
        
        float dist = get_distance( point );
        float attenuation = 1.0f + 0.09f * dist + 0.032f * dist * dist;

        if ( angle <= falloff_angle1 ) {
            return color / attenuation;
        } else if ( angle <= falloff_angle2 ) {
            float t = ( angle - falloff_angle1 ) / ( falloff_angle2 - falloff_angle1 );
            return color * ( 1.0f - t ) / attenuation;
        }
        return Vec( 0, 0, 0 );
    }

    Vec direction;
    float falloff_angle1;
    float falloff_angle2;
};

#endif 