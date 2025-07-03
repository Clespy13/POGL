#include "SceneManager.hh"

#include <fstream>
#include "math/Vector.hh"

std::string parseString(const std::string& line) {
    size_t colonPos = line.find(':');
    if (colonPos != std::string::npos) {
        std::string valueStr = line.substr(colonPos + 1);
        valueStr.erase(0, valueStr.find_first_not_of(" \t"));
        valueStr.erase(valueStr.find_last_not_of(" \t") + 1);
        return valueStr;
    }
    return "";
}

void SceneManager::LoadScene(const std::string &fileName, const ImGuiLayer* imguiLayer) {
    // Implement scene loading logic here
    std::ifstream inFile(fileName);
    if (!inFile.is_open()) {
        std::cerr << "Failed to open file for loading scene: " << fileName << std::endl;
        return;
    }
    auto imgui = const_cast<ImGuiLayer*>(imguiLayer);
    SceneManager::NewScene(imgui); // Clear current scene

    std::string line;
    entity::Entity entity;
    while (std::getline(inFile, line)) {
        if (line.find("Entity:") != std::string::npos) {
            entity = imguiLayer->getEntityManager().createEntity();
            imguiLayer->getComponentManager()->AddComponent(entity, entity::IDComponent());
            imguiLayer->getComponentManager()->AddComponent(entity, entity::TagComponent("LoadedEntity"));
            imguiLayer->getComponentManager()->AddComponent(entity, entity::TransformComponent());
            imguiLayer->getTransformSystem().entities.insert(entity);

        } else if (line.find("Transform:") != std::string::npos) {
            auto &transform = imguiLayer->getComponentManager()->getComponent<entity::TransformComponent>(entity);
            std::getline(inFile, line); // position
            sscanf(line.c_str(), "    position: [%f, %f, %f]",
                   &transform.position.x(), &transform.position.y(), &transform.position.z());
                   
            std::getline(inFile, line); // rotation
            float w, x, y, z;
            sscanf(line.c_str(), "    rotation: [%f, %f, %f, %f]",
                   &w, &x, &y, &z);
            transform.rotation = math::quat(w, x, y, z);

            std::getline(inFile, line); // scale
            sscanf(line.c_str(), "    scale: [%f, %f, %f]",
                   &transform.scale.x(), &transform.scale.y(), &transform.scale.z());

        } else if (line.find("Renderable:") != std::string::npos) {
            auto renderable = entity::RenderableComponent(); 
            std::getline(inFile, line); // color
            float r, g, b;
            sscanf(line.c_str(), "    color: [%f, %f, %f]",
                   &r, &g, &b);
            renderable.color = math::vec3(r, g, b);

            std::getline(inFile, line); // visible
            std::string visibleStr = parseString(line);
            renderable.visible = (visibleStr == "true");

            std::getline(inFile, line); // renderLayer
            int renderLayer;
            sscanf(line.c_str(), "    renderLayer: %d", &renderLayer);
            renderable.renderLayer = renderLayer;

            
            imguiLayer->getComponentManager()->AddComponent(entity, renderable);

        } else if (line.find("Material:") != std::string::npos) {
            auto material = entity::MaterialComponent(); 
            material.shader = imguiLayer->getShader();
            std::getline(inFile, line); // ambient
            float r, g, b;
            sscanf(line.c_str(), "    ambient: [%f, %f, %f]",
                   &r, &g, &b);
            material.ambient = math::vec3(r, g, b);

            std::getline(inFile, line); // diffuse
            sscanf(line.c_str(), "    diffuse: [%f, %f, %f]",
                   &r, &g, &b);
            material.diffuse = math::vec3(r, g, b);
            
            std::getline(inFile, line); // specular
            sscanf(line.c_str(), "    specular: [%f, %f, %f]",
                   &r, &g, &b);
            material.specular = math::vec3(r, g, b);
            
            std::getline(inFile, line); // emissive
            sscanf(line.c_str(), "    emissive: [%f, %f, %f]",
                   &r, &g, &b);
            material.emissive = math::vec3(r, g, b);
            
            std::getline(inFile, line); // shininess
            float shininess;
            sscanf(line.c_str(), "    shininess: %f", &shininess);
            material.shininess = shininess;
            
            std::getline(inFile, line); // alpha
            float alpha;
            sscanf(line.c_str(), "    alpha: %f", &alpha);
            material.alpha = alpha;
            
            std::getline(inFile, line); // indexOfRefraction
            float indexOfRefraction;
            sscanf(line.c_str(), "    indexOfRefraction: %f", &indexOfRefraction);
            material.indexOfRefraction = indexOfRefraction;
            
            std::getline(inFile, line); // illuminationModel
            int illuminationModel;
            sscanf(line.c_str(), "    illuminationModel: %d", &illuminationModel);
            material.illuminationModel = illuminationModel;

            imguiLayer->getComponentManager()->AddComponent(entity, material);
            imguiLayer->getRenderSystem().entities.insert(entity);


        } 
        else if (line.find("Mesh:") != std::string::npos) {
            auto mesh = entity::MeshComponent(); 
            std::getline(inFile, line); // vertices
            std::vector<Vertex> vertices;
            std::streampos currentPos = inFile.tellg();
            while (std::getline(inFile, line) && line.find("  -") != std::string::npos) {
                currentPos = inFile.tellg();

                Vertex vertex;
                float x, y, z, r, g, b, u, v;
                sscanf(line.c_str(), "    - position: [%f, %f, %f], normal: [%f, %f, %f], texCoord: [%f, %f]",
                       &x, &y, &z, &r, &g, &b, &u, &v);
                vertex.position = math::vec3(x, y, z);
                vertex.normal = math::vec3(r, g, b);
                vertex.texCoord = math::vec2(u, v);
                vertices.push_back(vertex);
            }
            mesh.vertices = vertices;
            inFile.seekg(currentPos);


            imguiLayer->getComponentManager()->AddComponent(entity, mesh);

        } 
        else if (line.find("ID:") != std::string::npos) {
            auto &id = imguiLayer->getComponentManager()->getComponent<entity::IDComponent>(entity);
            int idValue;
            std::getline(inFile, line); // id
            sscanf(line.c_str(), "    id: %d", &idValue);
            id.id = idValue;

        } else if (line.find("Tag:") != std::string::npos) {
            auto &tag = imguiLayer->getComponentManager()->getComponent<entity::TagComponent>(entity);
            std::getline(inFile, line); // tag
            tag.tag = parseString(line);

        } else if (line.find("Light:") != std::string::npos) {
            auto light = entity::LightComponent();
            
            std::getline(inFile, line); // type
            std::string typeStr = parseString(line);
            
            if (typeStr == "Directional") {
                light.type = entity::LightComponent::DIRECTIONAL;
            } else if (typeStr == "Point") {
                light.type = entity::LightComponent::POINT;
            } else if (typeStr == "Spot") {
                light.type = entity::LightComponent::SPOT;
            }

            std::getline(inFile, line); // color
            float r, g, b;
            sscanf(line.c_str(), "    color: [%f, %f, %f]",
                   &r, &g, &b);
            light.color = math::vec3(r, g, b);

            std::getline(inFile, line); // intensity
            float intensity;
            sscanf(line.c_str(), "    intensity: %f", &intensity);
            light.intensity = intensity;

            std::getline(inFile, line); // constant
            float constant;
            sscanf(line.c_str(), "    constant: %f", &constant);
            light.constant = constant;

            std::getline(inFile, line); // linear
            float linear;
            sscanf(line.c_str(), "    linear: %f", &linear);
            light.linear = linear;

            std::getline(inFile, line); // quadratic
            float quadratic;
            sscanf(line.c_str(), "    quadratic: %f", &quadratic);
            light.quadratic = quadratic;

            if (light.type == entity::LightComponent::SPOT) {
                std::getline(inFile, line); // cutOff
                float cutOff;
                sscanf(line.c_str(), "    cutOff: %f", &cutOff);
                light.cutOff = cutOff;
                std::getline(inFile, line); // outerCutOff
                float outerCutOff;
                sscanf(line.c_str(), "    outerCutOff: %f", &outerCutOff);
                light.outerCutOff = outerCutOff;
            }

            imguiLayer->getComponentManager()->AddComponent(entity, light);
        }
        else if (line.find("Hierarchy:") != std::string::npos) {
            auto hierarchy = entity::HierarchyComponent();
            std::getline(inFile, line); // parent
            int parentId;
            sscanf(line.c_str(), "    parent: %d", &parentId);

            // if (parentId != -1) {
            //     entity::Entity parentEntity = imguiLayer->getEntityManager().getEntityById(parentId);
            //     hierarchy.parent = parentEntity;
            //     imguiLayer->getTransformSystem().SetEntityParent(entity, parentEntity);
            // }

            // std::getline(inFile, line); // children
            // while (std::getline(inFile, line) && line.find("  -") != std::string::npos) {
            //     int childId;
            //     sscanf(line.c_str(), "      - %d", &childId);
            //     entity::Entity childEntity = imguiLayer->getEntityManager().getEntityById(childId);
            //     hierarchy.AddChild(childEntity);
            //     imguiLayer->getTransformSystem().SetEntityParent(childEntity, entity);
            // }

            imguiLayer->getComponentManager()->AddComponent(entity, hierarchy);
        }
        else if (line.find("Texture:") != std::string::npos) {
            auto texture = entity::TextureComponent(); 

            std::getline(inFile, line); // filePath
            std::string filePath = parseString(line);
            texture.filePath = filePath;
            texture.LoadTexture(filePath);

            imguiLayer->getComponentManager()->AddComponent(entity, texture);
        }

        // debugging output
    }

}

void SceneManager::SaveScene(const std::string &fileName, const ImGuiLayer* imguiLayer) {
    std::ofstream outFile(fileName);
    if (!outFile.is_open()) {
        std::cerr << "Failed to open file for saving scene: " << fileName << std::endl;
        return;
    }

    outFile.clear();

    auto entities = imguiLayer->getEntityManager().getAllEntities();
    auto componentManager = imguiLayer->getComponentManager();
    for (auto entity : entities) {
        outFile << "Entity: " << entity << "\n";
        outFile << "Components:\n";
        if (componentManager->HasComponent<entity::TransformComponent>(entity)) {
            auto &transform = componentManager->getComponent<entity::TransformComponent>(entity);
            outFile << "  Transform:\n";
            outFile << "    position: [" << transform.position.x() << ", "
                << transform.position.y() << ", "
                << transform.position.z() << "]\n";
            outFile << "    rotation: [" << transform.rotation.w << ", "
                << transform.rotation.x << ", "
                << transform.rotation.y << ", "
                << transform.rotation.z << "]\n";
            outFile << "    scale: [" << transform.scale.x() << ", "
                << transform.scale.y() << ", "
                << transform.scale.z() << "]\n";
        }
        if (componentManager->HasComponent<entity::RenderableComponent>(entity)) {
            auto &renderable = componentManager->getComponent<entity::RenderableComponent>(entity);
            outFile << "  Renderable:\n";
            outFile << "    color: [" << renderable.color.x() << ", "
                << renderable.color.y() << ", "
                << renderable.color.z() << "]\n";
            outFile << "    visible: " << (renderable.visible ? "true" : "false") << "\n";
            outFile << "    renderLayer: " << renderable.renderLayer << "\n";
        }
        if (componentManager->HasComponent<entity::MaterialComponent>(entity)) {
            auto &material = componentManager->getComponent<entity::MaterialComponent>(entity);
            outFile << "  Material:\n";
            outFile << "    ambient: [" << material.ambient.x() << ", "
                << material.ambient.y() << ", "
                << material.ambient.z() << "]\n";
            outFile << "    diffuse: [" << material.diffuse.x() << ", "
                << material.diffuse.y() << ", "
                << material.diffuse.z() << "]\n";
            outFile << "    specular: [" << material.specular.x() << ", "
                << material.specular.y() << ", "
                << material.specular.z() << "]\n";
            outFile << "    emissive: [" << material.emissive.x() << ", "
                << material.emissive.y() << ", "
                << material.emissive.z() << "]\n";
            outFile << "    shininess: " << material.shininess << "\n";
            outFile << "    alpha: " << material.alpha << "\n";
            outFile << "    indexOfRefraction: " << material.indexOfRefraction << "\n";
            outFile << "    illuminationModel: " << material.illuminationModel << "\n";
        }
        if (componentManager->HasComponent<entity::IDComponent>(entity)) {
            auto &id = componentManager->getComponent<entity::IDComponent>(entity);
            outFile << "  ID:\n";
            outFile << "    id: " << id.id << "\n";
        }
        if (componentManager->HasComponent<entity::TagComponent>(entity)) {
            auto &tag = componentManager->getComponent<entity::TagComponent>(entity);
            outFile << "  Tag:\n";
            outFile << "    tag: " << tag.tag << "\n";
        }
        if (componentManager->HasComponent<entity::LightComponent>(entity)) {
            auto &light = componentManager->getComponent<entity::LightComponent>(entity);
            outFile << "  Light:\n";
            outFile << "    type: "
                << (light.type == entity::LightComponent::DIRECTIONAL ? "Directional" :
                light.type == entity::LightComponent::POINT ? "Point" :
                "Spot") << "\n";
            outFile << "    color: [" << light.color.x() << ", "
                << light.color.y() << ", "
                << light.color.z() << "]\n";
            outFile << "    intensity: " << light.intensity << "\n";
            outFile << "    constant: " << light.constant << "\n";
            outFile << "    linear: " << light.linear << "\n";
            outFile << "    quadratic: " << light.quadratic << "\n";
            outFile << "    cutOff: " << light.cutOff << "\n";
            outFile << "    outerCutOff: " << light.outerCutOff << "\n";
        }
        if (componentManager->HasComponent<entity::HierarchyComponent>(entity)) {
            auto &hierarchy = componentManager->getComponent<entity::HierarchyComponent>(entity);
            outFile << "  Hierarchy:\n";
            outFile << "    parent: "
                << (hierarchy.parent != UINT32_MAX ? std::to_string(hierarchy.parent) : "null") << "\n";
            outFile << "    children:\n";
            for (const auto &child : hierarchy.children) {
            outFile << "      - " << child << "\n";
            }
        }
        if (componentManager->HasComponent<entity::TextureComponent>(entity)) {
            auto &texture = componentManager->getComponent<entity::TextureComponent>(entity);
            outFile << "  Texture:\n";
            outFile << "    filePath: " << texture.filePath.string() << "\n";
            outFile << "    loaded: " << (texture.texture ? "true" : "false") << "\n";
        }
        if (componentManager->HasComponent<entity::MeshComponent>(entity)) {
            auto &mesh = componentManager->getComponent<entity::MeshComponent>(entity);
            outFile << "  Mesh:\n";
            outFile << "    vertices:\n";
            for (const auto &vertex : mesh.vertices) {
                outFile << "      - position: [" << vertex.position.x() << ", "
                    << vertex.position.y() << ", "
                    << vertex.position.z() << "], normal: ["
                    << vertex.normal.x() << ", "
                    << vertex.normal.y() << ", "
                    << vertex.normal.z() << "], texCoord: ["
                    << vertex.texCoord.x() << ", "
                    << vertex.texCoord.y() << "]\n";
            }
        }
        outFile << "\n";
    }
    outFile.close();
}

void SceneManager::NewScene(ImGuiLayer* imguiLayer) {
    imguiLayer->getEntityManager().Clear();
    imguiLayer->getComponentManager()->Clear();

    // register components
    imguiLayer->registerComponents();

    imguiLayer->getTransformSystem().entities.clear();
    imguiLayer->getRenderSystem().entities.clear();
    
    imguiLayer->getMainCamera()->Reset();
}