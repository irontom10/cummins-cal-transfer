/* CalTransfer compatibility names; timing is implemented by errs-lib. */
#include "ct_platform.h"
#include "j_time.h"
#ifdef _WIN32
#include <string.h>
#else
#include <strings.h>
#endif

unsigned long
ct_monotonic_ms(void)
{
    return j_monotonic_ms();
}

void
ct_sleep_ms(unsigned long ms)
{
    j_sleep_ms(ms);
}

int
ct_stricmp(const char *a, const char *b)
{
#ifdef _WIN32
    return _stricmp(a, b);
#else
    return strcasecmp(a, b);
#endif
}

void
ct_get_local_date(unsigned int *year, unsigned int *month, unsigned int *day)
{
    j_get_local_date(year, month, day);
}
