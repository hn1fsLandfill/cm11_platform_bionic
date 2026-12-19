// shitty shim that should be replaced with proper backports later
#include <stdint.h>
#include <errno.h>
#include <locale.h>
#include <asm/ioctls.h>
#include <asm/signal.h>
#include <sys/ioctl.h>
#include <sys/_types.h>
#include <limits.h>

extern void* memset(void *s, int c, size_t n);
extern double strtod(const char *nptr, char **endptr);

void *newlocale() {
	errno = -ENOSYS;
	return NULL;
}
void *uselocale() {
	errno = -ENOSYS;
	return NULL;
}
void freelocale() {}

static struct lconv dummy;
struct lconv *localeconv(void) {
	return &dummy;
}

// wchar bullshit
// mbsnrtowcs copied from musl
size_t mbrtowc(wchar_t* pwc, const char* s, size_t n, void*);
size_t mbsrtowcs(wchar_t* dst, const char** src, size_t len, void*);
size_t mbsnrtowcs(wchar_t *wcs, const char **src, size_t n, size_t wn, void *st)
{
	__mbstate_t internal_state[1];
	size_t l, cnt=0, n2;
	wchar_t *ws, wbuf[256];
	const char *s = *src;
	const char *tmp_s;

	if (!st) st = (void *)internal_state;
	if (!wcs) ws = wbuf, wn = sizeof(wbuf)/sizeof(*wbuf);
	else ws = wcs;

	/* making sure output buffer size is at most n/4 will ensure
	 * that mbsrtowcs never reads more than n input bytes. thus
	 * we can use mbsrtowcs as long as it's practical.. */

	while ( s && wn && ( (n2=n/4)>=wn || n2>32 ) ) {
		if (n2>=wn) n2=wn;
		tmp_s = s;
		l = mbsrtowcs(ws, &s, n2, st);
		if (!(l+1)) {
			cnt = l;
			wn = 0;
			break;
		}
		if (ws != wbuf) {
			ws += l;
			wn -= l;
		}
		n = s ? n - (s - tmp_s) : 0;
		cnt += l;
	}
	if (s) while (wn && n) {
		l = mbrtowc(ws, s, n, st);
		if (l+2<=2) {
			if (!(l+1)) {
				cnt = l;
				break;
			}
			if (!l) {
				s = 0;
				break;
			}
			s += n;
			n -= n;
			break;
		}
		s += l; n -= l;
		/* safe - this loop runs fewer than sizeof(wbuf)/8 times */
		ws++; wn--;
		cnt++;
	}
	if (wcs) *src = s;
	return cnt;
}

// should be properly uninlined later
double atof(const char *nptr) {
    return (strtod(nptr, NULL));
}

int getpagesize(void) {
  extern unsigned int __page_size;
  return __page_size;
}

int tcgetattr(int fd, void *s)
{
    return ioctl(fd, TCGETS, s);
}
int tcsetattr(int fd, int __opt, const void *s)
{
    return ioctl(fd, __opt, s);
}
int tcflush(int fd, int __queue)
{
    return ioctl(fd, TCFLSH, (void *)(intptr_t)__queue);
}

int sigfillset(sigset_t* set) {
  if (set == NULL) {
    errno = EINVAL;
    return -1;
  }
  memset(set, ~0, sizeof *set);
  return 0;
}

int sigdelset(sigset_t* set, int signum) {
  int bit = signum - 1; // Signal numbers start at 1, but bit positions start at 0.
  unsigned long* local_set = (unsigned long*) set;
  if (set == NULL || bit < 0 || bit >= (int) (8*sizeof(sigset_t))) {
    errno = EINVAL;
    return -1;
  }
  local_set[bit / LONG_BIT] &= ~(1UL << (bit % LONG_BIT));
  return 0;
}

extern __sighandler_t bsd_signal(int, __sighandler_t);

/* the default is bsd */
__sighandler_t signal(int s, __sighandler_t f)
{
    return bsd_signal(s,f);
}
