#ifndef FLYFF_REQUEST_VALIDATION_H
#define FLYFF_REQUEST_VALIDATION_H

#include <float.h>

// Pure request policy, shared by the handlers and the focused native tests.
namespace FlyffRequestValidation
{
    inline bool Finite(float value)
    {
        return value == value && value >= -FLT_MAX && value <= FLT_MAX;
    }

    inline bool Fresh(unsigned int now, unsigned int issued, unsigned int lifetime)
    {
        // Unsigned subtraction intentionally supports GetTickCount wraparound.
        return static_cast<unsigned int>(now - issued) <= lifetime;
    }

    inline bool InRange(float ax, float ay, float az,
                        float bx, float by, float bz, float range)
    {
        if (!Finite(ax) || !Finite(ay) || !Finite(az) ||
            !Finite(bx) || !Finite(by) || !Finite(bz) ||
            !Finite(range) || range <= 0.0f)
            return false;
        const double dx = static_cast<double>(ax) - bx;
        const double dy = static_cast<double>(ay) - by;
        const double dz = static_cast<double>(az) - bz;
        return dx * dx + dy * dy + dz * dz <= static_cast<double>(range) * range;
    }
}

#endif
