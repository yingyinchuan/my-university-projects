#pragma once

#include "noncopyable.hpp"

#include <iostream>
#include <unordered_map>
#include <vector>

#include <memory>
#include <thread>
#include <mutex>
#include <atomic>
#include <stdexcept>

#include <cstdlib>
#include <cstdint>
#include <cstddef>
#include <cassert>

using namespace std;
static const size_t PageShift = 13;
static const size_t NumBucket = 5;

#include <type_traits>

#ifdef _WIN64
typedef unsigned long long page_t;
#elif _WIN32
typedef size_t page_t;
#else
#endif