#ifndef __APP_H__
#define __APP_H__

#include "core/engine/Engine.h"
#include "render/IRootRendererFactory.h"
#include "scene/ISceneFactory.h"

namespace prev {
class App : public prev::scene::ISceneFactory, public prev::render::IRootRendererFactory {
public:
    App(const prev::core::engine::Config& config);

    virtual ~App() = default;

public:
    void Init();

    void Run();

    void ShutDown();

protected:
    std::unique_ptr<prev::core::engine::Engine> m_engine{};
};
} // namespace prev

#endif