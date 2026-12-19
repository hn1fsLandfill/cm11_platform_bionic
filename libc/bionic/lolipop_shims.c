// shitty shim that should be replaced with proper backports later
#include <errno.h>

extern double strtod(const char *nptr, char **endptr);
#define NULL (void *)0

double atof(const char *nptr) {
    return (strtod(nptr, NULL));
}

int getpagesize(void) {
  extern unsigned int __page_size;
  return __page_size;
}

void *newlocale() {
	errno = -ENOSYS;
	return NULL;
}
void *uselocale() {
	errno = -ENOSYS;
	return NULL;
}
void freelocale() {}
