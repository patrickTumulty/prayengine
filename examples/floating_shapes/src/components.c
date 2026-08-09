
#include "components.h"
#include "common_type.h"
#include "pray_component.h"
#include "pray_default_components.h"

DEFINE_TYPE(FloatingObject);

void registerComponents()
{
    prayRegisterDefaultComponents();

    REGISTER_TYPE(FloatingObject);
    registerComponent(FloatingObject, nullptr, nullptr);
}
