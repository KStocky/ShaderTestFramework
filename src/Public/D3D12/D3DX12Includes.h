#pragma once

#ifdef __clang__
// Agility SDK's LayoutGuid initializers trigger this warning; see https://github.com/microsoft/DirectX-Headers/pull/309.
// Remove this once the PR is merged and the Agility SDK is updated to use the new headers.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#endif

#include <d3dx12/d3dx12.h>

#ifdef __clang__
#pragma clang diagnostic pop
#endif
