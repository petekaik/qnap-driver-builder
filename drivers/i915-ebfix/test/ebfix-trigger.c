// SPDX-License-Identifier: GPL-2.0
/*
 * Drive i915 execbuffer down the path the 27 Nov oops took, on purpose:
 * eb_relocate_parse_slow() with have_copy set, followed by a successful
 * eb_parse() that appends the shadow (and, on Gen7, trampoline) VMAs.
 *
 * The relocation array lives in a shared mapping whose page-table entry a
 * second thread keeps zapping with MADV_DONTNEED. The data survives in shmem,
 * but the pagefault-disabled copy in eb_relocate_vma() fails, prefault does not
 * stick, and the slow path falls back to eb_copy_relocations().
 *
 * WITHOUT i915_ebfix loaded this is expected to oops the kernel. Run it only
 * with the module active, and read its hits/clamped counters around the run.
 *
 *   ebfix-trigger [/dev/dri/renderD128] [iterations]
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <drm/i915_drm.h>

static volatile int stop;
static void *page;

static void *racer(void *arg)
{
	(void)arg;
	while (!stop)
		madvise(page, 4096, MADV_DONTNEED);
	return NULL;
}

static uint32_t bo(int fd, const void *data, size_t len)
{
	struct drm_i915_gem_create c = { .size = 4096 };
	struct drm_i915_gem_pwrite w = { 0 };

	if (ioctl(fd, DRM_IOCTL_I915_GEM_CREATE, &c)) { perror("gem_create"); exit(1); }
	w.handle = c.handle; w.size = len; w.data_ptr = (uintptr_t)data;
	if (len && ioctl(fd, DRM_IOCTL_I915_GEM_PWRITE, &w)) { perror("pwrite"); exit(1); }
	return c.handle;
}

int main(int argc, char **argv)
{
	const char *dev = argc > 1 ? argv[1] : "/dev/dri/renderD128";
	long n = argc > 2 ? atol(argv[2]) : 2000, ok = 0, fail = 0, i;
	uint32_t batch[2] = { 0x05000000 /* MI_BATCH_BUFFER_END */, 0 /* MI_NOOP */ };
	struct drm_i915_gem_relocation_entry *r;
	struct drm_i915_gem_exec_object2 obj[2];
	struct drm_i915_gem_execbuffer2 eb;
	pthread_t t;
	int fd = open(dev, O_RDWR), last = 0;

	if (fd < 0) { perror(dev); return 1; }
	page = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	if (page == MAP_FAILED) { perror("mmap"); return 1; }

	memset(obj, 0, sizeof(obj));
	obj[0].handle = bo(fd, NULL, 0);			/* reloc target */
	obj[1].handle = bo(fd, batch, sizeof(batch));		/* batch, last */
	r = page;
	r->target_handle = obj[0].handle;
	r->offset = 64;			/* past MI_BATCH_BUFFER_END: never parsed */
	r->presumed_offset = ~0ull;	/* never matches: always relocate */
	obj[1].relocation_count = 1;
	obj[1].relocs_ptr = (uintptr_t)page;

	memset(&eb, 0, sizeof(eb));
	eb.buffers_ptr = (uintptr_t)obj;
	eb.buffer_count = 2;
	eb.batch_len = sizeof(batch);	/* non-zero: Gen7 runs the command parser */
	eb.flags = I915_EXEC_RENDER;

	pthread_create(&t, NULL, racer, NULL);
	for (i = 0; i < n; i++) {
		/* No userspace touch of the page here: that would map it back in.
		 * The fault point is the copy itself, whatever presumed_offset holds. */
		if (ioctl(fd, DRM_IOCTL_I915_GEM_EXECBUFFER2, &eb)) { fail++; last = errno; }
		else ok++;
	}
	stop = 1;
	pthread_join(t, NULL);
	printf("execbuffer ok=%ld fail=%ld last_errno=%d (%s)\n", ok, fail, last, last ? strerror(last) : "-");
	return fail == n;
}
