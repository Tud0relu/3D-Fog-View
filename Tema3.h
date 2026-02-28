#pragma once

#include <string>
#include <vector>
#include <unordered_map>

#include "components/simple_scene.h"
#include "components/transform.h"


namespace m1
{
    struct TreeData {
        glm::vec3 position;
        float bendPhase;
        float bendFrequency;
        float scale;
    };

    struct Firefly {
        float orbitRadius;
        float angularSpeed;
        float initialPhase;
        float verticalAmp;
        float verticalFreq;
        float verticalPhase;
        float baseHeight;
        glm::vec3 color;
        glm::vec3 currentPosition;
        glm::vec3 currentColor;
        float intensityPhase;
        float intensityFreq;
    };

    struct SpotlightData {
        glm::vec3 position;
        glm::vec3 direction;
        float cutoffAngle;
        glm::vec3 color;
        glm::vec3 baseColor;
    };

    class Tema3 : public gfxc::SimpleScene
    {
    public:
        Tema3();
        ~Tema3();

        void Init() override;

    private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;


        void RenderTexturedMesh(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix,
            Texture2D* texture = nullptr, bool isEmissive = false,
            glm::vec3 objectColor = glm::vec3(1.0f),
            bool isGround = false, float uvScale = 1.0f);

        void RenderTreeComponent(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix,
            Texture2D* texture, bool isLeaf, float bendStrength,
            float bendFrequency, float bendPhase, float treeHeight,
            glm::vec3 objectColor = glm::vec3(1.0f));

        void DrawTree(const TreeData& tree);

        void DrawTower();

        void DrawFireflies();

        void UpdateFireflyPositions();

        void UpdateSpotlights();

        void SetLightingUniforms(Shader* shader);

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

        std::unordered_map<std::string, Texture2D*> mapTextures;

        std::vector<TreeData> trees;
        std::vector<Firefly> fireflies;
        std::vector<SpotlightData> spotlights;

        glm::vec3 towerPosition;
        float spotlightRadius;
        float spotlightRotationSpeed;
        float spotlightHeight;
        bool enableBeaconBonus;
        float fogMaxDistance;
        glm::vec3 fogColor;

        float elapsedTime;

        float materialKd;
        float materialKs;
        int materialShininess;
    };
}
