#pragma once

// macOS precompiled-header equivalent. Keep this free of Objective-C so that
// plain .cpp files (playback_state.cpp, nowbar_model.cpp, ...) can include it.

#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <map>
#include <set>
#include <functional>
#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>
#include <random>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <ctime>

// foobar2000 SDK (SDK root and SDK root/foobar2000 are on the include path,
// see CMakeLists.txt).
#include <foobar2000/SDK/foobar2000.h>
#include <foobar2000/helpers/helpers.h>

#include "version.h"
