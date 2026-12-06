#ifndef __XR_FACTORY_H__
#define __XR_FACTORY_H__

#ifdef ENABLE_XR

#include "IXr.h"

#include "../core/engine/Config.h"

#include <memory>

namespace prev::xr {
class XrFactory final {
public:
    std::unique_ptr<IXr> Create(const prev::core::engine::Config& config) const;
};
} // namespace prev::xr

#endif

#endif
