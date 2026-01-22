#ifndef OBJECT_H
#define OBJECT_H

#include "ray.h"
#include "material.h"
#include "transform.h"
#include "hit.h"

// I set up the basic rules that all objects must follow for ray hits and surface directions.
class Object {
public:
    Object() : material(nullptr) {}
    Object( Material* mat ) : material( mat ) {}
    virtual ~Object() {}

    // All objects must be able to check if a ray hits them.
    virtual bool intersect( const Ray& ray, Hit& hit ) const = 0;
    // They also need to give the surface direction at any point for lighting.
    virtual Vec get_normal( const Vec& point ) const = 0;

    // Each object has a material and a transform.
    Material* material;
    Transform transform;
};

#endif 