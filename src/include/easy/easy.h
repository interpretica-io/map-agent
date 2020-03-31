#ifndef EASY_H
#define EASY_H

#if __GNUC__ >= 4
#define LIBEASY_API	__attribute__((visibility("default")))
#else
#define LIBEASY_API
#endif

#include "event.h"
#include "utils.h"

#endif /* EASY_H */
