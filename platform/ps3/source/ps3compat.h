// Force-included into every PS3 translation unit.
// The PS3 libstdc++ is built without _GLIBCXX_USE_C99_MATH_TR1, so <cmath> does not
// put the C99 functions into std::, even though newlib's math.h has them.
#pragma once
#ifdef __cplusplus
#include <math.h>
#include <cmath>
namespace std {
    using ::exp2;
    using ::exp2f;
    using ::log2;
    using ::log2f;
    using ::round;
    using ::roundf;
    using ::trunc;
    using ::truncf;
    using ::cbrt;
    using ::fmin;
    using ::fmax;
    using ::lround;
}
#endif
