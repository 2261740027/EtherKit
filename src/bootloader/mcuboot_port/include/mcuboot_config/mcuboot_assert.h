#ifndef MCUBOOT_ASSERT_H_
#define MCUBOOT_ASSERT_H_

#include <assert.h>

#ifdef assert
#undef assert
#endif
#define assert(x)    do { if (!(x)) { while (1) {} } } while (0)

#endif /* MCUBOOT_ASSERT_H_ */
