#pragma once

#include "runtime\function\world\components\decal_renderer_component.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const DecalRendererComponent& instance);

template<>
DecalRendererComponent& Serializer::read(const Json& json_context, DecalRendererComponent& instance);

} // namespace dodoe


