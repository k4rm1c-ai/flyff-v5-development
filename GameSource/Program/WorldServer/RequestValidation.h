#ifndef FLYFF_REQUEST_VALIDATION_H
#define FLYFF_REQUEST_VALIDATION_H

#include <float.h>
#include <limits.h>

// Pure request policy, shared by the handlers and the focused native tests.
namespace FlyffRequestValidation
{
    inline bool Finite(float value)
    {
        return value == value && value >= -FLT_MAX && value <= FLT_MAX;
    }

    // Preserve the existing gross-credit admission cap; compute a checked net result.
    inline bool TradeGoldResult(int balance, unsigned long long give,
                                unsigned long long receive, int& result)
    {
        if(balance<0 || give>(unsigned long long)balance ||
           receive>(unsigned long long)(INT_MAX-balance))return false;
        result=balance-(int)give+(int)receive;
        return true;
    }

    // The V5 wire uses exactly three character-bank slots and two modes.
    inline bool BankTransferHeader(unsigned int mode, unsigned int from, unsigned int to)
    {
        return mode<=1 && from<3 && to<3 && from!=to;
    }

    // Keep the native partial-transfer rule, but validate both balances and cap
    // before producing a positive, representable transfer amount.
    inline bool BankGoldTransfer(unsigned long long source, unsigned long long destination,
                                 unsigned long long requested, int& amount)
    {
        if(source>(unsigned long long)INT_MAX || destination>(unsigned long long)INT_MAX ||
           requested==0 || requested>(unsigned long long)INT_MAX)return false;
        const unsigned long long actual=requested<source?requested:source;
        if(!actual || actual>(unsigned long long)INT_MAX-destination)return false;
        amount=(int)actual;
        return true;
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
