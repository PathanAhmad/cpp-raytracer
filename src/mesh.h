#ifndef MESH_H
#define MESH_H

#include "object.h"
#include "triangle.h"
#include "material.h"
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include "transform.h"
#include "obj_utils.h"
#include <iostream>
#include <cmath>
#include <limits> // Added for std::numeric_limits

// I create meshes as groups of triangles that can load complex 3D models from files.
class Mesh : public Object {
public:
    Mesh() : Object() { }
    Mesh(Material* mat) : Object(mat) { }

    // I load a 3D model from a file, reading corner points, surface directions, and texture spots.
    bool load(const std::string& filename) {
        ObjMeshData mesh_data;
        // I use a helper in obj_utils to read the file.
        std::string full_path = "scenes/" + filename;
        
        if ( !load_obj_mesh( full_path, mesh_data ) ) {
            std::cerr << "Error: Failed to load mesh file: " << full_path << std::endl;
            return false;
        }
        
        if ( mesh_data.vertices.empty() || mesh_data.faces.empty() ) {
            return false;
        }
        
        // I store the vertex positions, normals, and texture coordinates from the file.
        vertices = mesh_data.vertices;
        normals = mesh_data.normals;
        texcoords = mesh_data.texcoords;
        
        // I go through each face from the file to make Triangle objects.
        for ( const auto& f : mesh_data.faces ) {
            if ( f.v[0] >= 0 && f.v[1] >= 0 && f.v[2] >= 0 && 
                 f.v[0] < vertices.size() && f.v[1] < vertices.size() && f.v[2] < vertices.size() ) {
                
                // I make the triangle using the loaded corner data.
                Triangle* tri = new Triangle( vertices[f.v[0]], vertices[f.v[1]], vertices[f.v[2]], material );
                
                // If the model has normals, I assign them to the triangle for smooth shading.
                if ( !normals.empty() && f.n[0] >= 0 && f.n[1] >= 0 && f.n[2] >= 0 && 
                     f.n[0] < normals.size() && f.n[1] < normals.size() && f.n[2] < normals.size() ) {
                    tri->set_normals( normals[f.n[0]], normals[f.n[1]], normals[f.n[2]] );
                }
                
                // If the model has texture spots, I assign them too.
                if ( !texcoords.empty() && f.t[0] >= 0 && f.t[1] >= 0 && f.t[2] >= 0 && 
                     f.t[0] < texcoords.size() && f.t[1] < texcoords.size() && f.t[2] < texcoords.size() ) {
                    tri->set_tex_coords( texcoords[f.t[0]], texcoords[f.t[1]], texcoords[f.t[2]] );
                }
                
                triangles.push_back( tri );
            }
        }
        
        return triangles.size() > 0;
    }

    // I check if the ray hits any triangle in the mesh and find the closest one.
    bool intersect( const Ray& ray, Hit& hit ) const override {
        Ray local_ray = transform.inverse_transform_ray( ray );

        bool found = false;
        float closest_local_t = INFINITY;
        Hit closest_hit;

        for ( Triangle* tri : triangles ) {
            Hit temp_hit;
            temp_hit.t = INFINITY;
            
            if ( tri->intersect( local_ray, temp_hit ) ) {
                if ( temp_hit.t < closest_local_t && temp_hit.t > 0.001f ) {
                    closest_local_t = temp_hit.t;
                    closest_hit = temp_hit;
                    found = true;
                }
            }
        }

        if ( found ) {
            // Transform back to world space
            Vec world_point = transform.transform_point( closest_hit.point );
            Vec world_normal = transform.transform_normal( closest_hit.normal ).normalize();
            
            // Recalculate t for world space ray
            Vec to_hit = world_point - ray.origin;
            float world_t = Vec::dot( to_hit, ray.direction.normalize() );
            
            if ( world_t > 0.001f ) {
                hit.t = world_t;
                hit.point = world_point;
                hit.normal = world_normal;
                // I assign the material to the hit
                hit.material = this->material;
                
                // I pass through the texture spots
                hit.u = closest_hit.u;
                hit.v = closest_hit.v;
                return true;
            }
        }

        return false;
    }

    // I find which triangle this point is in and get its surface direction.
    Vec get_normal(const Vec& point) const override {
        // I transform the point into local space and find the triangle it belongs to.
        Vec local_point = transform.inverse_transform_point( point );
        
        for ( Triangle* tri : triangles ) {
            if ( tri->contains_point( local_point ) ) {
                // I get the normal from that triangle and transform it back to world space.
                Vec local_normal = tri->get_normal( local_point );
                return transform.transform_normal( local_normal );
            }
        }
        
        return Vec( 0, 1, 0 );  // As a fallback, I return a default normal.
    }

    // The destructor cleans up all the dynamically allocated Triangle objects.
    ~Mesh() {
        for (Triangle* tri : triangles) {
            delete tri;
        }
    }

    std::vector<Vec> vertices;
    std::vector<Vec> normals;
    std::vector<Vec> texcoords;
    std::vector<Triangle*> triangles;
    Transform transform;
};

#endif 