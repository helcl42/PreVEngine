#ifndef __IROOT_RENDERER_FACTORY_H__
#define __IROOT_RENDERER_FACTORY_H__

#include "IRootRenderer.h"

#include <memory>

namespace prev::render {
// Makes the root renderer, again whenever the render pass changes (its pipelines fit one pass)
class IRootRendererFactory {
public:
    virtual std::unique_ptr<IRootRenderer> CreateRootRenderer() const = 0;

public:
    virtual ~IRootRendererFactory() = default;
};
} // namespace prev::render

#endif // !__IROOT_RENDERER_FACTORY_H__
