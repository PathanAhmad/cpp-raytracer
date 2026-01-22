#include "scene_parser.h"
#include "scene.h"
#include "sphere.h"
#include "mesh.h"
#include "material.h"
#include "light.h"
#include "camera.h"
#include <fstream>
#include <sstream>
#include <string>
#include <tinyxml2.h>
#include <iostream>

// I read the XML scene file and build the scene from it.
bool SceneParser::parse( Scene& scene, const std::string& filename ) {
    // I use the TinyXML2 library to parse the XML file.
    tinyxml2::XMLDocument doc;
    if ( doc.LoadFile( filename.c_str() ) != tinyxml2::XML_SUCCESS ) {
        return false;
    }

    // I start by looking for the root "scene" element.
    tinyxml2::XMLElement* root = doc.RootElement();
    if ( !root || strcmp( root->Name(), "scene" ) != 0 ) {
        return false;
    }

    // I read the output filename from the scene attributes.
    const char* output_file = root->Attribute( "output_file" );
    if ( output_file ) {
        scene.output_file = output_file;
    } else {
        // Try parsing background color directly
        float r = root->FloatAttribute( "r", 0.0f );
        float g = root->FloatAttribute( "g", 0.0f );
        float b = root->FloatAttribute( "b", 0.0f );
        scene.background_color = Vec( r, g, b );
    }

    // I parse the background color for the scene.
    tinyxml2::XMLElement* bg = root->FirstChildElement( "background_color" );
    if ( bg ) {
        float r = bg->FloatAttribute( "r", 0.0f );
        float g = bg->FloatAttribute( "g", 0.0f );
        float b = bg->FloatAttribute( "b", 0.0f );
        scene.background_color = Vec( r, g, b );
    }

    // Next, I parse the camera settings.
    tinyxml2::XMLElement* camera = root->FirstChildElement( "camera" );
    if ( camera ) {
        // I read the camera's position, lookat point, and up vector.
        tinyxml2::XMLElement* pos = camera->FirstChildElement( "position" );
        if ( pos ) {
            scene.camera.position.x = pos->FloatAttribute( "x", 0.0f );
            scene.camera.position.y = pos->FloatAttribute( "y", 0.0f );
            scene.camera.position.z = pos->FloatAttribute( "z", 0.0f );
        }

        tinyxml2::XMLElement* lookat = camera->FirstChildElement( "lookat" );
        if ( lookat ) {
            scene.camera.look_at.x = lookat->FloatAttribute( "x", 0.0f );
            scene.camera.look_at.y = lookat->FloatAttribute( "y", 0.0f );
            scene.camera.look_at.z = lookat->FloatAttribute( "z", -1.0f );
        }

        tinyxml2::XMLElement* up = camera->FirstChildElement( "up" );
        if ( up ) {
            scene.camera.up.x = up->FloatAttribute( "x", 0.0f );
            scene.camera.up.y = up->FloatAttribute( "y", 1.0f );
            scene.camera.up.z = up->FloatAttribute( "z", 0.0f );
        }

        // I also parse the field of view and image resolution.
        tinyxml2::XMLElement* fov = camera->FirstChildElement( "horizontal_fov" );
        if ( fov ) {
            scene.camera.fov = fov->FloatAttribute( "angle", 45.0f );
        }

        tinyxml2::XMLElement* res = camera->FirstChildElement( "resolution" );
        if ( res ) {
            scene.camera.width = res->IntAttribute( "horizontal", 800 );
            scene.camera.height = res->IntAttribute( "vertical", 600 );
        }

        // I set how many times a ray can bounce before stopping.
        tinyxml2::XMLElement* bounces = camera->FirstChildElement( "max_bounces" );
        if ( bounces ) {
            scene.max_bounces = bounces->IntAttribute( "n", 5 );
        }
        
        // If present, I parse the depth of field parameters.
        tinyxml2::XMLElement* dof = camera->FirstChildElement( "dof" );
        if ( dof ) {
            scene.camera.aperture = dof->FloatAttribute( "aperture", 0.0f );
            scene.camera.focal_dist = dof->FloatAttribute( "focal_distance", 1.0f );
        }

        // Parse supersampling configuration
        tinyxml2::XMLElement* anti = camera->FirstChildElement( "anti" );
        if ( anti ) {
            scene.camera.supersampling_level = anti->IntAttribute( "samples", 4 );
        }
    }

    // Now, I parse the lights in the scene.
    tinyxml2::XMLElement* lights = root->FirstChildElement( "lights" );
    if ( lights ) {
        // I start with the ambient light.
        tinyxml2::XMLElement* ambient = lights->FirstChildElement( "ambient_light" );
        if ( ambient ) {
            tinyxml2::XMLElement* color = ambient->FirstChildElement( "color" );
            if ( color ) {
                float r = color->FloatAttribute( "r", 0.1f );
                float g = color->FloatAttribute( "g", 0.1f );
                float b = color->FloatAttribute( "b", 0.1f );
                scene.lights.push_back( new AmbientLight( Vec( r, g, b ) ) );
            }
        }

        // Then I look for all point lights.
        for ( tinyxml2::XMLElement* light = lights->FirstChildElement( "point_light" ); 
              light; 
              light = light->NextSiblingElement( "point_light" ) ) {
            tinyxml2::XMLElement* color = light->FirstChildElement( "color" );
            tinyxml2::XMLElement* pos = light->FirstChildElement( "position" );
            if ( color && pos ) {
                float r = color->FloatAttribute( "r", 1.0f );
                float g = color->FloatAttribute( "g", 1.0f );
                float b = color->FloatAttribute( "b", 1.0f );
                float x = pos->FloatAttribute( "x", 0.0f );
                float y = pos->FloatAttribute( "y", 0.0f );
                float z = pos->FloatAttribute( "z", 0.0f );
                
                // The radius lets me make area lights that create soft shadows.
                float radius = light->FloatAttribute( "radius", 0.0f );
                scene.lights.push_back( new PointLight( Vec( x, y, z ), Vec( r, g, b ), radius ) );
            }
        }

        // I also parse any parallel lights, which simulate a distant light source.
        for ( tinyxml2::XMLElement* light = lights->FirstChildElement( "parallel_light" ); 
              light; 
              light = light->NextSiblingElement( "parallel_light" ) ) {
            tinyxml2::XMLElement* color = light->FirstChildElement( "color" );
            tinyxml2::XMLElement* dir = light->FirstChildElement( "direction" );
            if ( color && dir ) {
                float r = color->FloatAttribute( "r", 1.0f );
                float g = color->FloatAttribute( "g", 1.0f );
                float b = color->FloatAttribute( "b", 1.0f );
                float x = dir->FloatAttribute( "x", 0.0f );
                float y = dir->FloatAttribute( "y", 0.0f );
                float z = dir->FloatAttribute( "z", 0.0f );
                scene.lights.push_back( new ParallelLight( Vec( x, y, z ), Vec( r, g, b ) ) );
            }
        }

        // Finally, I parse any spot lights.
        for ( tinyxml2::XMLElement* light = lights->FirstChildElement( "spot_light" ); 
              light; 
              light = light->NextSiblingElement( "spot_light" ) ) {
            tinyxml2::XMLElement* color = light->FirstChildElement( "color" );
            tinyxml2::XMLElement* pos = light->FirstChildElement( "position" );
            tinyxml2::XMLElement* dir = light->FirstChildElement( "direction" );
            tinyxml2::XMLElement* falloff = light->FirstChildElement( "falloff" );
            if ( color && pos && dir && falloff ) {
                float r = color->FloatAttribute( "r", 1.0f );
                float g = color->FloatAttribute( "g", 1.0f );
                float b = color->FloatAttribute( "b", 1.0f );
                float px = pos->FloatAttribute( "x", 0.0f );
                float py = pos->FloatAttribute( "y", 0.0f );
                float pz = pos->FloatAttribute( "z", 0.0f );
                float dx = dir->FloatAttribute( "x", 0.0f );
                float dy = dir->FloatAttribute( "y", 0.0f );
                float dz = dir->FloatAttribute( "z", 0.0f );
                float a1 = falloff->FloatAttribute( "alpha1", 0.0f );
                float a2 = falloff->FloatAttribute( "alpha2", 0.0f );
                float radius = light->FloatAttribute( "radius", 0.0f );
                scene.lights.push_back( new SpotLight( Vec( px, py, pz ), Vec( dx, dy, dz ), Vec( r, g, b ), a1, a2, radius ) );
            }
        }
    } else {
        // Try parsing ambient light directly from root
        tinyxml2::XMLElement* ambient = root->FirstChildElement( "ambient" );
        if ( ambient ) {
            float r = ambient->FloatAttribute( "r", 0.1f );
            float g = ambient->FloatAttribute( "g", 0.1f );
            float b = ambient->FloatAttribute( "b", 0.1f );
            scene.ambientLight = Vec( r, g, b );
        }
    }

    // Now I parse all the surfaces (objects) in the scene.
    tinyxml2::XMLElement* surfaces = root->FirstChildElement( "surfaces" );
    if ( surfaces ) {
        // I start with spheres.
        for ( tinyxml2::XMLElement* sphere = surfaces->FirstChildElement( "sphere" ); 
              sphere; 
              sphere = sphere->NextSiblingElement( "sphere" ) ) {
            float radius = sphere->FloatAttribute( "radius", 1.0f );
            tinyxml2::XMLElement* pos = sphere->FirstChildElement( "position" );
            if ( pos ) {
                float x = pos->FloatAttribute( "x", 0.0f );
                float y = pos->FloatAttribute( "y", 0.0f );
                float z = pos->FloatAttribute( "z", 0.0f );
                Sphere* s = new Sphere( Vec( x, y, z ), radius );

                // Each object has a material, which I parse next.
                tinyxml2::XMLElement* material = sphere->FirstChildElement( "material_solid" );
                if ( !material ) {
                    material = sphere->FirstChildElement( "material_textured" );
                }
                if ( material ) {
                    // I use a helper to read the material settings.
                    Material* mat = parse_material( material );
                    if ( mat ) {
                        s->material = mat;
                        scene.materials.push_back( mat );
                    }
                }

                // Objects can also have transformations (translation, rotation, scale).
                tinyxml2::XMLElement* transforms = sphere->FirstChildElement( "transform" );
                if ( transforms ) {
                    // I parse the transform chain using a helper function.
                    s->transform = parse_transforms( transforms );
                }

                scene.objects.push_back( s );
            }
        }

        // Then I parse any meshes.
        for ( tinyxml2::XMLElement* mesh = surfaces->FirstChildElement( "mesh" ); 
              mesh; 
              mesh = mesh->NextSiblingElement( "mesh" ) ) {
            const char* name = mesh->Attribute( "name" );
            if ( name ) {
                Mesh* m = new Mesh();
                // The mesh object loads its data from the specified .obj file.
                if ( m->load( name ) ) {
                    // I parse the material for the mesh.
                    tinyxml2::XMLElement* material = mesh->FirstChildElement( "material_solid" );
                    if ( !material ) {
                        material = mesh->FirstChildElement( "material_textured" );
                    }
                    if ( material ) {
                        Material* mat = parse_material( material );
                        if ( mat ) {
                            m->material = mat;
                            scene.materials.push_back( mat );
                        }
                    }

                    // And I parse any transformations.
                    tinyxml2::XMLElement* transforms = mesh->FirstChildElement( "transform" );
                    if ( transforms ) {
                        m->transform = parse_transforms( transforms );
                    }

                    scene.objects.push_back( m );
                }
            }
        }
    } else {
        // I handle a simpler scene format as a fallback option.
        for ( tinyxml2::XMLElement* sphere = root->FirstChildElement( "sphere" ); 
              sphere; 
              sphere = sphere->NextSiblingElement( "sphere" ) ) {
            float radius = sphere->FloatAttribute( "radius", 1.0f );
            tinyxml2::XMLElement* pos = sphere->FirstChildElement( "position" );
            if ( pos ) {
                float x = pos->FloatAttribute( "x", 0.0f );
                float y = pos->FloatAttribute( "y", 0.0f );
                float z = pos->FloatAttribute( "z", 0.0f );
                Sphere* s = new Sphere( Vec( x, y, z ), radius );

                // Parse material
                const char* material_id = sphere->Attribute( "material" );
                if ( material_id ) {
                    // Find material by ID
                    tinyxml2::XMLElement* material = root->FirstChildElement( "material" );
                    while ( material ) {
                        if ( strcmp( material->Attribute( "id" ), material_id ) == 0 ) {
                            Material* mat = parse_material( material );
                            if ( mat ) {
                                s->material = mat;
                                scene.materials.push_back( mat );
                            }
                            break;
                        }
                        material = material->NextSiblingElement( "material" );
                    }
                }

                scene.objects.push_back( s );
            }
        }
    }

    return true;
}

// I read material settings like textures, colors, and how light behaves.
Material* SceneParser::parse_material( tinyxml2::XMLElement* material_element ) {
    // I first check if the material has a texture.
    tinyxml2::XMLElement* texture_elem = material_element->FirstChildElement( "texture" );
    Material* mat = new Material();
    
    if ( texture_elem ) {
        const char* texture_name = texture_elem->Attribute( "name" );
        if ( texture_name ) {
            mat->load_texture( texture_name );
        }
    }

    // Check for bump map
    tinyxml2::XMLElement* bump_elem = material_element->FirstChildElement( "bump" );
    if ( bump_elem ) {
        const char* bump_name = bump_elem->Attribute( "name" );
        float strength = bump_elem->FloatAttribute( "strength", 1.0f );
        if ( bump_name ) {
            mat->load_bump_map( bump_name, strength );
        }
    }

    // Parse the material color
    tinyxml2::XMLElement* color_elem = material_element->FirstChildElement( "color" );
    if ( color_elem ) {
        mat->color.x = color_elem->FloatAttribute( "r", 1.0f );
        mat->color.y = color_elem->FloatAttribute( "g", 1.0f );
        mat->color.z = color_elem->FloatAttribute( "b", 1.0f );
    }
    
    // Parse the shading and optical properties.
    tinyxml2::XMLElement* phong = material_element->FirstChildElement( "phong" );
    if ( phong ) {
        mat->ka = phong->FloatAttribute( "ka", 0.3f );
        mat->kd = phong->FloatAttribute( "kd", 0.9f );
        mat->ks = phong->FloatAttribute( "ks", 1.0f );
        mat->phong_exponent = phong->FloatAttribute( "exponent", 200.0f );
    }

    tinyxml2::XMLElement* reflectance = material_element->FirstChildElement( "reflectance" );
    if ( reflectance ) {
        mat->reflection = reflectance->FloatAttribute( "r", 0.0f );
    }

    tinyxml2::XMLElement* transmittance = material_element->FirstChildElement( "transmittance" );
    if ( transmittance ) {
        mat->transmission = transmittance->FloatAttribute( "t", 0.0f );
    }

    tinyxml2::XMLElement* refraction = material_element->FirstChildElement( "refraction" );
    if ( refraction ) {
        mat->ior = refraction->FloatAttribute( "iof", 1.0f );
    }

    return mat;
}

// I read a series of moves, turns, and size changes and combine them into one big change.
Transform SceneParser::parse_transforms( tinyxml2::XMLElement* transforms ) {
    Transform result; // I start with an identity matrix.
    // I loop through all the transformation elements in order.
    for ( tinyxml2::XMLElement* transform = transforms->FirstChildElement(); 
          transform; 
          transform = transform->NextSiblingElement() ) {
        const char* type = transform->Name();
                        // I make a matrix for each type of change...
        if ( strcmp( type, "translate" ) == 0 ) {
            float x = transform->FloatAttribute( "x", 0.0f );
            float y = transform->FloatAttribute( "y", 0.0f );
            float z = transform->FloatAttribute( "z", 0.0f );
            // ...and multiply it into the final transformation matrix.
            // The order matters here.
            result = result * Transform::translate( Vec( x, y, z ) );
        } else if ( strcmp( type, "scale" ) == 0 ) {
            float x = transform->FloatAttribute( "x", 1.0f );
            float y = transform->FloatAttribute( "y", 1.0f );
            float z = transform->FloatAttribute( "z", 1.0f );
            result = result * Transform::scale( Vec( x, y, z ) );
        } else if ( strcmp( type, "rotateX" ) == 0 ) {
            float angle = transform->FloatAttribute( "theta", 0.0f );
            result = result * Transform::rotateX( angle );
        } else if ( strcmp( type, "rotateY" ) == 0 ) {
            float angle = transform->FloatAttribute( "theta", 0.0f );
            result = result * Transform::rotateY( angle );
        } else if ( strcmp( type, "rotateZ" ) == 0 ) {
            float angle = transform->FloatAttribute( "theta", 0.0f );
            result = result * Transform::rotateZ( angle );
        }
    }
    return result;
} 