
#include "pray_default_components.h"
#include "common_type.h"
#include "pray_component.h"

DEFINE_TYPE(Transform2D);
DEFINE_TYPE(Sprite2D);
DEFINE_TYPE(Shape2D);

void prayRegisterDefaultComponents(void)
{
    registerComponent(Transform2D, NULL, NULL);
    registerComponent(Sprite2D, NULL, NULL);
    registerComponent(Shape2D, NULL, NULL);
}
