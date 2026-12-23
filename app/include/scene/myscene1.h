#pragma once

#include "core/include/app/app.h"
#include "core/include/app/scene.h"

using namespace std;
using namespace engine;


class MyScene1 final : public Scene
{
private:
    const string FONT_PATH{ "fonts/Antonio-Regular.ttf" };

    UIText textFPSCount{};
    //UIText textElapsedFramesCount{};
    //UIText textPolyCount{};
    //UIText textMeshCount{};
    //UIText textPrimitiveCount{};
    //UIText textDrawnCount{};
    //UIText textTotalCount{};

    //UIRectangle rect{}; // temp test
    //UISprite ourSprite{}; // temp test

    float rotation{};

public:
    MyScene1(const string& _title, std::weak_ptr<App> _app);
    ~MyScene1() override;

    void init() override;
    void update(std::unique_ptr<Shader>& shader) override;
    void updateUI() override;
    void clean() override;

    void onInputUpdate() override;

    void framebuffer_size_callback(int newWidth, int newHeight);
};
