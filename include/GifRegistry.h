#pragma once
#include "GifAsset.h"
#include "gifs/gif_heart.h"
#include "gifs/gif_eyes.h"

constexpr GifAsset GIF_LIBRARY[] = {
    GIF_HEART,
    GIF_EYES
};

constexpr size_t GIF_COUNT = sizeof(GIF_LIBRARY) / sizeof(GIF_LIBRARY[0]);
