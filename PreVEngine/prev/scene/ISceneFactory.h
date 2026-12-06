#ifndef __ISCENE_FACTORY_H__
#define __ISCENE_FACTORY_H__

#include "IScene.h"

#include <memory>

namespace prev::scene {
class ISceneFactory {
public:
    virtual std::unique_ptr<IScene> CreateScene() const = 0;

public:
    virtual ~ISceneFactory() = default;
};
} // namespace prev::scene

#endif // !__ISCENE_FACTORY_H__
