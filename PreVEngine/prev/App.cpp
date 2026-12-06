#include "App.h"

namespace prev {
App::App(const prev::core::engine::Config& config)
    : m_engine{ std::make_unique<prev::core::engine::Engine>(config, *this, *this) }
{
}

void App::Init()
{
    m_engine->Init();
}

void App::Run()
{
    m_engine->MainLoop();
}

void App::ShutDown()
{
    m_engine->ShutDown();
}
} // namespace prev
