
#include "pray_default_components.h"
#include "common_type.h"
#include "pray_component.h"

DEFINE_TYPE(Transform2D);
DEFINE_TYPE(Sprite2D);
DEFINE_TYPE(Shape2D);

void prayRegisterDefaultComponents()
{
    registerComponent(Transform2D, nullptr, nullptr);
    registerComponent(Sprite2D, nullptr, nullptr);
    registerComponent(Shape2D, nullptr, nullptr);
}
