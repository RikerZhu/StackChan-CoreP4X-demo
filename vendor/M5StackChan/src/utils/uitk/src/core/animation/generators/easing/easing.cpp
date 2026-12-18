/**
 * @file easing.cpp
 * @author Forairaaaaa
 * @brief
 * @version 0.1
 * @date 2025-03-29
 *
 * @copyright Copyright (c) 2025
 *
 */
#include "easing.hpp"

using namespace uitk_intl;

void Easing::init()
{
    done = false;
    value = start;
    _range = end - start;                          // Cache displacement.
    _inv_duration = 1.0f / easingOptions.duration; // Cache reciprocal duration.
}

void Easing::retarget(float start, float end)
{
    this->start = start;
    this->end = end;
    _range = end - start; // Recompute displacement.
    done = false;
}

bool Easing::next(float t)
{
    if (done) {
        return done;
    }

    float progress = t * _inv_duration;
    if (progress >= 1.0f) {
        value = end;
        done = true;
        return done; // Already finished.
    }

    value = start + _range * easingOptions.easingFunction(progress);
    return done;
}
