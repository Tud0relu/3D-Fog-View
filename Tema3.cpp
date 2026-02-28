#include "lab_m1/Tema3/Tema3.h"

#include "core/gpu/mesh.h"

#include <vector>
#include <string>
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <ctime>


using namespace std;
using namespace m1;


Tema3::Tema3()
{
}


Tema3::~Tema3()
{
}

float RandFloat(float minVal, float maxVal)
{
    return minVal + (maxVal - minVal) * (float(rand()) / float(RAND_MAX));
}


void Tema3::Init()
{
    fogMaxDistance = 80.0f;
    fogColor = glm::vec3(0.65f, 0.65f, 0.75f);
    elapsedTime = 0.0f;

    materialKd = 0.7f;
    materialKs = 0.3f;
    materialShininess = 30;

    towerPosition = glm::vec3(0, 0, 0);
    srand((unsigned int)time(nullptr));

    {
        Mesh* mesh = new Mesh("box");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "box.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        Mesh* mesh = new Mesh("sphere");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "sphere.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        Mesh* mesh = new Mesh("plane");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "plane50.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        Mesh* mesh = new Mesh("cone");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "cone.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }
    {
        Mesh* mesh = new Mesh("cylinder");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema3", "textures"), "cylinder.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        Shader* shader = new Shader("Tema3Shader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema3", "shaders", "VertexShader.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema3", "shaders", "FragmentShader.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    {
        Texture2D* texture = new Texture2D();
        texture->Load2D(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema3", "textures", "crate.jpg").c_str(), GL_REPEAT);
        mapTextures["wood"] = texture;
        mapTextures["crate"] = texture;
    }

    {
        Texture2D* texture = new Texture2D();
        texture->Load2D(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema3", "textures", "leave.png").c_str(), GL_REPEAT);
        mapTextures["leaves"] = texture;
    }

    {
        Texture2D* texture = new Texture2D();
        texture->Load2D(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::TEXTURES, "noise.png").c_str(), GL_CLAMP_TO_EDGE);
        mapTextures["cookie"] = texture;
    }
    {
        Texture2D* texture = new Texture2D();
        texture->Load2D(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema3", "textures", "default.png").c_str(), GL_CLAMP_TO_EDGE);
        mapTextures["cookie1"] = texture;
    }
    {
        Texture2D* texture = new Texture2D();
        texture->Load2D(
            PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema3", "textures", "ground.jpg").c_str(),
            GL_REPEAT
        );
        mapTextures["ground"] = texture;
    }

    trees.clear();

    int N = 12;
    for (int i = 0; i < N; i++) {
        TreeData t;

        t.position = glm::vec3(
            RandFloat(-10.0f, 10.0f),
            0.0f,
            RandFloat(-10.0f, 10.0f)
        );

        if (glm::length(t.position - towerPosition) < 3.5f) {
            i--;
            continue;
        }

        t.scale = RandFloat(0.8f, 1.3f);
        t.bendFrequency = RandFloat(0.8f, 1.4f);
        t.bendPhase = RandFloat(0.0f, 6.28f);

        trees.push_back(t);
    }

    for (int i = 0; i < 10; i++) {
        Firefly ff;
        ff.orbitRadius = 5.0f + (i % 5) * 2.0f;
        ff.angularSpeed = 0.3f + (i % 3) * 0.15f;
        ff.initialPhase = (float)i * 0.7f;
        ff.verticalAmp = 0.5f + (i % 4) * 0.2f;
        ff.verticalFreq = 0.8f + (i % 3) * 0.2f;
        ff.verticalPhase = (float)i * 0.5f;
        ff.baseHeight = 2.0f + (i % 5) * 0.6f;

        if (i < 5) {
            ff.color = glm::vec3(
                RandFloat(0.90f, 1.00f),
                RandFloat(0.85f, 0.95f),
                RandFloat(0.10f, 0.20f)
            );
        }
        else {
            ff.color = glm::vec3(
                RandFloat(0.25f, 0.40f),
                RandFloat(0.90f, 1.00f),
                RandFloat(0.15f, 0.25f)
            );
        }

        ff.currentColor = ff.color;

        ff.intensityPhase = (float)i * 0.6f;
        ff.intensityFreq = 2.2f + (i % 3) * 0.35f;

        ff.currentPosition = glm::vec3(0);

        fireflies.push_back(ff);
    }
    enableBeaconBonus = false;
    float platformElevation = 4.0f;
    float platformThickness = 0.35f;
    float baseHalf = 1.0f;
    float platformHalf = baseHalf * 2.6f;

    float spotY = platformElevation - platformThickness * 0.5f - 0.15f;
    float edgeZ = platformHalf * 0.75f;

    float spotAngle = glm::radians(45.0f);

    spotlights.clear();

    SpotlightData spot1;
    spot1.position = towerPosition + glm::vec3(0.0f, spotY, +edgeZ);
    spot1.cutoffAngle = spotAngle;
    spot1.color = glm::vec3(1.0f, 0.95f, 0.8f);
    spot1.baseColor = spot1.color;
    spotlights.push_back(spot1);

    SpotlightData spot2;
    spot2.position = towerPosition + glm::vec3(0.0f, spotY, -edgeZ);
    spot2.cutoffAngle = spotAngle;
    spot2.color = glm::vec3(0.8f, 0.95f, 1.0f);
    spot2.baseColor = spot2.color;
    spotlights.push_back(spot2);
    GetSceneCamera()->SetPosition(glm::vec3(0, 12, 20));
    GetSceneCamera()->SetRotation(glm::vec3(-0.4f, 0, 0));
}


void Tema3::FrameStart()
{
    glClearColor(fogColor.r, fogColor.g, fogColor.b, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::ivec2 resolution = window->GetResolution();
    glViewport(0, 0, resolution.x, resolution.y);
}


void Tema3::UpdateFireflyPositions()
{
    glm::vec3 orbitCenter = towerPosition;

    for (size_t i = 0; i < fireflies.size(); i++) {
        Firefly& ff = fireflies[i];

        float angle = elapsedTime * ff.angularSpeed + ff.initialPhase;
        float x = orbitCenter.x + ff.orbitRadius * cos(angle);
        float z = orbitCenter.z + ff.orbitRadius * sin(angle);

        float y = orbitCenter.y + ff.baseHeight + ff.verticalAmp * sin(elapsedTime * ff.verticalFreq + ff.verticalPhase);

        ff.currentPosition = glm::vec3(x, y, z);
        float pulse = sin(elapsedTime * ff.intensityFreq + ff.intensityPhase);
        float intensity = 0.6f + 0.4f * pulse;
        ff.currentColor = glm::clamp(ff.color * intensity, glm::vec3(0.0f), glm::vec3(1.0f));
    }
}

void Tema3::UpdateSpotlights()
{
    if (spotlights.size() < 2) return;

    float forwardTilt = 1.2f;

    glm::vec3 dir1 = glm::normalize(glm::vec3(0.0f, -1.0f, +forwardTilt));
    glm::vec3 dir2 = glm::normalize(glm::vec3(0.0f, -1.0f, -forwardTilt));

    if (enableBeaconBonus) {
        float maxYaw = glm::radians(35.0f);
        float yaw = maxYaw * sin(elapsedTime * 0.8f);

        float baseTilt = glm::radians(25.0f);
        float tiltAmp = glm::radians(10.0f);
        float tilt = baseTilt + tiltAmp * sin(elapsedTime * 1.2f);

        glm::vec3 down = glm::vec3(0, -1, 0);
        glm::vec3 fwdFront = glm::normalize(glm::vec3(sin(yaw), 0.0f, cos(yaw)));
        glm::vec3 fwdBack = -fwdFront;

        dir1 = glm::normalize(down * cos(tilt) + fwdFront * sin(tilt));
        dir2 = glm::normalize(down * cos(tilt) + fwdBack * sin(tilt));
    }

    spotlights[0].direction = dir1;
    spotlights[1].direction = dir2;

    float glow = 0.75f + 0.25f * sin(elapsedTime * 1.5f);
    spotlights[0].color = spotlights[0].baseColor * glow;
    spotlights[1].color = spotlights[1].baseColor * glow;
}





void Tema3::SetLightingUniforms(Shader* shader)
{
    GLint loc_kd = glGetUniformLocation(shader->program, "material_kd");
    glUniform1f(loc_kd, materialKd);

    GLint loc_ks = glGetUniformLocation(shader->program, "material_ks");
    glUniform1f(loc_ks, materialKs);

    GLint loc_shininess = glGetUniformLocation(shader->program, "material_shininess");
    glUniform1i(loc_shininess, materialShininess);

    const int MAX_PL = 32;
    int nPL = (int)fireflies.size();
    if (nPL > MAX_PL) nPL = MAX_PL;

    GLint loc_num_point_lights = glGetUniformLocation(shader->program, "num_point_lights");
    glUniform1i(loc_num_point_lights, nPL);

    for (int i = 0; i < nPL; i++) {
        std::string posName = "point_light_positions[" + std::to_string(i) + "]";
        std::string colorName = "point_light_colors[" + std::to_string(i) + "]";

        GLint loc_pos = glGetUniformLocation(shader->program, posName.c_str());
        glUniform3fv(loc_pos, 1, glm::value_ptr(fireflies[i].currentPosition));

        GLint loc_color = glGetUniformLocation(shader->program, colorName.c_str());
        glUniform3fv(loc_color, 1, glm::value_ptr(fireflies[i].currentColor));
    }
    GLint loc_num_spotlights = glGetUniformLocation(shader->program, "num_spotlights");
    glUniform1i(loc_num_spotlights, (int)spotlights.size());

    for (size_t i = 0; i < spotlights.size(); i++) {
        std::string posName = "spotlight_positions[" + std::to_string(i) + "]";
        std::string dirName = "spotlight_directions[" + std::to_string(i) + "]";
        std::string cutoffName = "spotlight_cutoffs[" + std::to_string(i) + "]";
        std::string colorName = "spotlight_colors[" + std::to_string(i) + "]";

        GLint loc_pos = glGetUniformLocation(shader->program, posName.c_str());
        glUniform3fv(loc_pos, 1, glm::value_ptr(spotlights[i].position));

        GLint loc_dir = glGetUniformLocation(shader->program, dirName.c_str());
        glUniform3fv(loc_dir, 1, glm::value_ptr(spotlights[i].direction));

        GLint loc_cutoff = glGetUniformLocation(shader->program, cutoffName.c_str());
        glUniform1f(loc_cutoff, spotlights[i].cutoffAngle);

        GLint loc_color = glGetUniformLocation(shader->program, colorName.c_str());
        glUniform3fv(loc_color, 1, glm::value_ptr(spotlights[i].color));
    }

    GLint loc_use_cookie = glGetUniformLocation(shader->program, "use_cookie");
    glUniform1i(loc_use_cookie, 1);

    GLint loc_cookie = glGetUniformLocation(shader->program, "cookie_texture");
    glActiveTexture(GL_TEXTURE1);
    Texture2D* activeCookie = enableBeaconBonus ? mapTextures["cookie1"] : mapTextures["cookie"];

    glBindTexture(GL_TEXTURE_2D, activeCookie->GetTextureID());
    glUniform1i(loc_cookie, 1);

    glActiveTexture(GL_TEXTURE0);


}


void Tema3::Update(float deltaTimeSeconds)
{
    elapsedTime += deltaTimeSeconds;
    UpdateFireflyPositions();
    UpdateSpotlights();
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, glm::vec3(0, 0, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.0f));
        RenderTexturedMesh(meshes["plane"], shaders["Tema3Shader"], modelMatrix,
            mapTextures["ground"], false, glm::vec3(0.75f, 0.85f, 0.65f),
            true, 12.f);

    }
    for (const auto& tree : trees) {
        DrawTree(tree);
    }
    DrawTower();
    DrawFireflies();
}

void Tema3::FrameEnd()
{
}


void Tema3::DrawTree(const TreeData& tree)
{
    float trunkHeight = 5.0f * tree.scale;
    float trunkRadius = 0.5f * tree.scale;
    float totalTreeHeight = 10.0f * tree.scale;

    const float groundOffset = 0.0f;

    Texture2D* woodTexture = mapTextures["wood"];
    Texture2D* leavesTexture = mapTextures["leaves"];
    float foliageStartY = trunkHeight * 0.35f;
    int numLayers = 6;

    float layerSpacing = 0.65f * tree.scale;
    float gap = 0.02f * tree.scale;

    float leafDepth = 0.24f * tree.scale;
    float leafZOffset = 0.0f;

    for (int i = 0; i < numLayers; i++) {
        float layerProgress = (float)i / (float)(numLayers - 1);

        float layerWidth = 2 * (1.5f - layerProgress * 1.1f) * tree.scale;
        float layerHeight = 0.6f * (layerSpacing * 1.3f) * tree.scale;

        float layerY = foliageStartY + i * (layerSpacing + gap);

        float bendStrength = 0.03f + layerProgress * 0.1f;

        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix,
            tree.position + glm::vec3(0, groundOffset + layerY + layerHeight / 2.0f, leafZOffset));

        modelMatrix = glm::scale(modelMatrix, glm::vec3(layerWidth, layerHeight, leafDepth));

        RenderTreeComponent(meshes["box"], shaders["Tema3Shader"], modelMatrix,
            leavesTexture, true, bendStrength,
            tree.bendFrequency, tree.bendPhase, totalTreeHeight,
            glm::vec3(0.3f, 0.8f, 0.2f));
    }

    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix,
            tree.position + glm::vec3(0, groundOffset + trunkHeight / 2.0f, leafZOffset));

        modelMatrix = glm::scale(modelMatrix, glm::vec3(trunkRadius, trunkHeight, trunkRadius));

        glm::vec3 trunkColor = glm::vec3(0.5f, 0.35f, 0.2f);
        RenderTreeComponent(meshes["cylinder"], shaders["Tema3Shader"], modelMatrix,
            woodTexture, false, 0.0f,
            tree.bendFrequency, tree.bendPhase, totalTreeHeight, trunkColor);
    }
}

void Tema3::DrawTower()
{
    Texture2D* towerTexture = mapTextures["crate"];
    Texture2D* roofTexture = mapTextures["crate"];
    glm::vec3 towerColor = glm::vec3(1.0f);

    const float foundationHeight = 0.0f;
    const float platformElevation = 6.0f;
    const float platformThickness = 0.75f;
    const float pillarThickness = 0.1f;
    const float roofHeight = 0.5f;
    const float groundPenetration = 4.0f;
    const float roofOverlap = 3.3f;
    const float visiblePillarHeight = 10.0f;
    const float pillarHeight = visiblePillarHeight + groundPenetration;
    const float pillarBaseY = foundationHeight - groundPenetration;
    const float pillarTopY = pillarBaseY + pillarHeight;
    const float pillarCenterY = (pillarBaseY + pillarTopY) / 2.0f;
    const float baseHalf = 1.0f;
    const float platformHalf = baseHalf * 2.6f;
    const float pillarOffset = baseHalf - pillarThickness / 2.0f;
    const float roofRadius = baseHalf + 0.5f;
    const float platformLowerOffset = 0.8f;

    const glm::vec3 pillarCorners[4] = {
        glm::vec3(-pillarOffset, 0, -pillarOffset),
        glm::vec3(pillarOffset, 0, -pillarOffset),
        glm::vec3(-pillarOffset, 0, pillarOffset),
        glm::vec3(pillarOffset, 0, pillarOffset)
    };

    for (int i = 0; i < 4; ++i) {
        glm::mat4 pillarModel = glm::mat4(1);
        pillarModel = glm::translate(pillarModel, towerPosition + pillarCorners[i] + glm::vec3(0, pillarCenterY, 0));
        pillarModel = glm::scale(pillarModel, glm::vec3(pillarThickness, pillarHeight / 2.0f, pillarThickness));
        RenderTexturedMesh(meshes["box"], shaders["Tema3Shader"], pillarModel, towerTexture, false, towerColor);
    }

    glm::mat4 platformModel = glm::mat4(1);
    platformModel = glm::translate(platformModel, towerPosition + glm::vec3(0, foundationHeight + platformElevation - platformLowerOffset, 0));
    platformModel = glm::scale(platformModel, glm::vec3(platformHalf, platformThickness / 2.0f, platformHalf));
    RenderTexturedMesh(meshes["box"], shaders["Tema3Shader"], platformModel, towerTexture, false, towerColor);

    glm::mat4 roofModel = glm::mat4(1);
    float roofBottomY = pillarTopY - roofOverlap;
    float roofCenterY = roofBottomY + roofHeight / 2.0f;
    roofModel = glm::translate(roofModel, towerPosition + glm::vec3(0, roofCenterY, 0));
    roofModel = glm::scale(roofModel, glm::vec3(roofRadius, roofHeight, roofRadius));
    RenderTexturedMesh(meshes["cone"], shaders["Tema3Shader"], roofModel, roofTexture, false, towerColor);

    {
        float yPlatformCenter = foundationHeight + platformElevation - platformLowerOffset;
        float halfT = platformThickness / 2.0f;
        float yBottom = yPlatformCenter - halfT;

        float edgeZ = platformHalf * 0.55f;
        float edgeX = platformHalf * 0.00f;
        float rotX = glm::radians(90.0f);

        float baseRadius = platformThickness * 0.2f;
        float coneLen = 0.25f;
        float yCone = yBottom + 0.04f + baseRadius + halfT / 2.0f;

        {
            glm::mat4 m = glm::mat4(1);
            m = glm::translate(m, towerPosition + glm::vec3(edgeX, yCone, +edgeZ));
            m = glm::rotate(m, rotX, glm::vec3(1, 0, 0));
            m = glm::scale(m, glm::vec3(baseRadius, coneLen, baseRadius));
            RenderTexturedMesh(meshes["cone"], shaders["Tema3Shader"], m, towerTexture, false, glm::vec3(1));
        }

        {
            glm::mat4 m = glm::mat4(1);
            m = glm::translate(m, towerPosition + glm::vec3(edgeX, yCone, -edgeZ));
            m = glm::rotate(m, glm::radians(180.0f), glm::vec3(0, 1, 0));
            m = glm::rotate(m, rotX, glm::vec3(1, 0, 0));
            m = glm::scale(m, glm::vec3(baseRadius, coneLen, baseRadius));
            RenderTexturedMesh(meshes["cone"], shaders["Tema3Shader"], m, towerTexture, false, glm::vec3(1));
        }
    }

}


void Tema3::DrawFireflies()
{
    for (size_t i = 0; i < fireflies.size(); i++) {
        const Firefly& ff = fireflies[i];
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, ff.currentPosition);
        modelMatrix = glm::scale(modelMatrix, glm::vec3(0.08f));

        RenderTexturedMesh(meshes["sphere"], shaders["Tema3Shader"], modelMatrix, nullptr, true, ff.currentColor);
    }
}


void Tema3::RenderTexturedMesh(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix,
    Texture2D* texture, bool isEmissive, glm::vec3 objectColor,
    bool isGround, float uvScale)
{
    if (!mesh || !shader || !shader->GetProgramID())
        return;

    glUseProgram(shader->program);
    GLint loc_uv = glGetUniformLocation(shader->program, "uv_scale");
    glUniform1f(loc_uv, uvScale);

    GLint loc_is_ground = glGetUniformLocation(shader->program, "is_ground");
    glUniform1i(loc_is_ground, isGround ? 1 : 0);
    GLint loc_model_matrix = glGetUniformLocation(shader->program, "Model");
    glUniformMatrix4fv(loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));
    glm::mat4 viewMatrix = GetSceneCamera()->GetViewMatrix();
    int loc_view_matrix = glGetUniformLocation(shader->program, "View");
    glUniformMatrix4fv(loc_view_matrix, 1, GL_FALSE, glm::value_ptr(viewMatrix));
    glm::mat4 projectionMatrix = GetSceneCamera()->GetProjectionMatrix();
    int loc_projection_matrix = glGetUniformLocation(shader->program, "Projection");
    glUniformMatrix4fv(loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
    GLint loc_time = glGetUniformLocation(shader->program, "Time");
    glUniform1f(loc_time, elapsedTime);
    GLint loc_fog_max = glGetUniformLocation(shader->program, "fog_max_distance");
    glUniform1f(loc_fog_max, fogMaxDistance);

    GLint loc_fog_color = glGetUniformLocation(shader->program, "fog_color");
    glUniform3fv(loc_fog_color, 1, glm::value_ptr(fogColor));
    glm::vec3 cameraPosition = GetSceneCamera()->m_transform->GetWorldPosition();
    GLint loc_camera_pos = glGetUniformLocation(shader->program, "camera_position");
    glUniform3fv(loc_camera_pos, 1, glm::value_ptr(cameraPosition));
    GLint loc_is_emissive = glGetUniformLocation(shader->program, "is_emissive");
    glUniform1i(loc_is_emissive, isEmissive ? 1 : 0);

    GLint loc_emissive_color = glGetUniformLocation(shader->program, "emissive_color");
    glUniform3fv(loc_emissive_color, 1, glm::value_ptr(objectColor));
    GLint loc_object_color = glGetUniformLocation(shader->program, "object_color");
    glUniform3fv(loc_object_color, 1, glm::value_ptr(objectColor));
    GLint loc_is_leaf = glGetUniformLocation(shader->program, "is_leaf");
    glUniform1i(loc_is_leaf, 0);

    GLint loc_is_trunk = glGetUniformLocation(shader->program, "is_trunk");
    glUniform1i(loc_is_trunk, 0);

    GLint loc_bend_strength = glGetUniformLocation(shader->program, "bend_strength");
    glUniform1f(loc_bend_strength, 0.0f);
    SetLightingUniforms(shader);

    GLint loc_texture = glGetUniformLocation(shader->program, "texture_1");
    glActiveTexture(GL_TEXTURE0);
    if (texture) {
        glBindTexture(GL_TEXTURE_2D, texture->GetTextureID());
        glUniform1i(loc_texture, 0);
        GLint loc_has_texture = glGetUniformLocation(shader->program, "has_texture");
        glUniform1i(loc_has_texture, 1);
    } else {
        glBindTexture(GL_TEXTURE_2D, 0);
        GLint loc_has_texture = glGetUniformLocation(shader->program, "has_texture");
        glUniform1i(loc_has_texture, 0);
    }

    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElements(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, 0);
}


void Tema3::RenderTreeComponent(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix,
    Texture2D* texture, bool isLeaf, float bendStrength,
    float bendFrequency, float bendPhase, float treeHeight,
    glm::vec3 objectColor)
{
    if (!mesh || !shader || !shader->GetProgramID())
        return;

    glUseProgram(shader->program);
    GLint loc_uv = glGetUniformLocation(shader->program, "uv_scale");
    glUniform1f(loc_uv, 1.0f);

    GLint loc_model_matrix = glGetUniformLocation(shader->program, "Model");
    glUniformMatrix4fv(loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));

    glm::mat4 viewMatrix = GetSceneCamera()->GetViewMatrix();
    int loc_view_matrix = glGetUniformLocation(shader->program, "View");
    glUniformMatrix4fv(loc_view_matrix, 1, GL_FALSE, glm::value_ptr(viewMatrix));

    glm::mat4 projectionMatrix = GetSceneCamera()->GetProjectionMatrix();
    int loc_projection_matrix = glGetUniformLocation(shader->program, "Projection");
    glUniformMatrix4fv(loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));

    GLint loc_time = glGetUniformLocation(shader->program, "Time");
    glUniform1f(loc_time, elapsedTime);

    GLint loc_fog_max = glGetUniformLocation(shader->program, "fog_max_distance");
    glUniform1f(loc_fog_max, fogMaxDistance);

    GLint loc_fog_color = glGetUniformLocation(shader->program, "fog_color");
    glUniform3fv(loc_fog_color, 1, glm::value_ptr(fogColor));

    glm::vec3 cameraPosition = GetSceneCamera()->m_transform->GetWorldPosition();
    GLint loc_camera_pos = glGetUniformLocation(shader->program, "camera_position");
    glUniform3fv(loc_camera_pos, 1, glm::value_ptr(cameraPosition));

    GLint loc_is_emissive = glGetUniformLocation(shader->program, "is_emissive");
    glUniform1i(loc_is_emissive, 0);

    GLint loc_object_color = glGetUniformLocation(shader->program, "object_color");
    glUniform3fv(loc_object_color, 1, glm::value_ptr(objectColor));

    GLint loc_is_leaf = glGetUniformLocation(shader->program, "is_leaf");
    glUniform1i(loc_is_leaf, isLeaf ? 1 : 0);

    GLint loc_is_trunk = glGetUniformLocation(shader->program, "is_trunk");
    glUniform1i(loc_is_trunk, isLeaf ? 0 : 1);


    GLint loc_bend_strength = glGetUniformLocation(shader->program, "bend_strength");
    glUniform1f(loc_bend_strength, bendStrength);

    GLint loc_bend_freq = glGetUniformLocation(shader->program, "bend_frequency");
    glUniform1f(loc_bend_freq, bendFrequency);

    GLint loc_bend_phase = glGetUniformLocation(shader->program, "bend_phase");
    glUniform1f(loc_bend_phase, bendPhase);

    GLint loc_tree_height = glGetUniformLocation(shader->program, "tree_height");
    glUniform1f(loc_tree_height, treeHeight);

    SetLightingUniforms(shader);

    GLint loc_texture = glGetUniformLocation(shader->program, "texture_1");
    glActiveTexture(GL_TEXTURE0);
    if (texture) {
        glBindTexture(GL_TEXTURE_2D, texture->GetTextureID());
        glUniform1i(loc_texture, 0);

        GLint loc_has_texture = glGetUniformLocation(shader->program, "has_texture");
        glUniform1i(loc_has_texture, 1);
    }
    else {
        glBindTexture(GL_TEXTURE_2D, 0);
        GLint loc_has_texture = glGetUniformLocation(shader->program, "has_texture");
        glUniform1i(loc_has_texture, 0);
    }

    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElements(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, 0);
}


void Tema3::OnInputUpdate(float deltaTime, int mods)
{
}


void Tema3::OnKeyPress(int key, int mods)
{
    if (key == GLFW_KEY_B) {
        enableBeaconBonus = !enableBeaconBonus;
    }
}


void Tema3::OnKeyRelease(int key, int mods)
{
}


void Tema3::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
}


void Tema3::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
}


void Tema3::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
}


void Tema3::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}


void Tema3::OnWindowResize(int width, int height)
{
}
