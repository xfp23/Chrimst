#ifndef MIDDLEWARE_UTILS_H
#define MIDDLEWARE_UTILS_H

#ifdef __cplusplus
extern "C"
{
#endif

#define MIDDLEWARE_TIMER_MS_CHECK(x)              \
    do                                            \
    {                                             \
        static uint32_t MiddleTimer_##x##_ms = 0;  \
        if (++MiddleTimer_##x##_ms < (x))          \
        {                                         \
            return;                               \
        }                                         \
        MiddleTimer_##x##_ms = 0;                  \
    } while (0)


#ifdef __cplusplus
}
#endif

#endif
