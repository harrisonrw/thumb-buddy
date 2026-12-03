//
// Created by Robert Harrison on 12/3/26.
//

#ifndef THUMBBUDDY_IMAGEROTATION_H
#define THUMBBUDDY_IMAGEROTATION_H

#include <thumbbuddy/ImageBuffer.h>

namespace thumbbuddy::detail {
    enum class Rotation { none, clockwise90, clockwise180, clockwise270 };

    // Returns imageBuffer rotated by `rotation`.
    // Passing `none` returns a copy of imageBuffer.
    thumbbuddy::ImageBuffer rotate(const thumbbuddy::ImageBuffer &imageBuffer, Rotation rotation);
}

#endif //THUMBBUDDY_IMAGEROTATION_H
