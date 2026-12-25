/*
    chowdsp_core for a current clang on WebAssembly. Same list as the original's header, but:
      - without chowdsp_GraphicsHelpers.h, for use without JUCE: its Rectangle uses members it doesn't have, an error since clang 20
      - moodycamel's atomicops.h, which chowdsp_dsp_data_structures needs, takes the semaphores of POSIX only if it sees __unix__
*/

#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string_view>
#include <tuple>
#include <utility>

#define CHOWDSP_USING_JUCE 1
#include <juce_core/juce_core.h>

#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/third_party/types_list/include/types_list/types_list.hpp"

#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/DataStructures/chowdsp_AtomicHelpers.h"
#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/DataStructures/chowdsp_DoubleBuffer.h"
#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/DataStructures/chowdsp_TupleHelpers.h"
#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/DataStructures/chowdsp_StringHelpers.h"
#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/DataStructures/chowdsp_Iterators.h"
#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/DataStructures/chowdsp_OptionalPointer.h"

#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/Functional/chowdsp_Bindings.h"
#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/Memory/chowdsp_MemoryAliasing.h"
#include "../../../modules/chowdsp_utils/modules/common/chowdsp_core/Types/chowdsp_TypeTraits.h"

#include <cassert>
#include <cerrno>
#include <ctime>
#include <semaphore.h>
#include <type_traits>

#ifndef __unix__
#define __unix__ 1
#include "../../../modules/chowdsp_utils/modules/dsp/chowdsp_dsp_data_structures/third_party/moodycamel/atomicops.h"
#undef __unix__
#endif
