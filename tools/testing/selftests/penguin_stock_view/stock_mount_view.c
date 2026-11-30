#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../../../include/uapi/linux/penguin_stock_view.h"
#include "../kselftest.h"

static int contains_mount(const char *record, const char *target)
{
	char *contents = calloc(1, 1024 * 1024);
	ssize_t length;
	size_t used = 0;
	int descriptor;
	int result = -1;

	if (!contents)
		return -1;
	descriptor = syscall(SYS_openat, AT_FDCWD, record, O_RDONLY | O_CLOEXEC, 0);
	if (descriptor < 0)
		goto free_contents;
	for (;;) {
		if (used == 1024 * 1024 - 1)
			goto close_descriptor;
		length = syscall(SYS_read, descriptor, contents + used,
				 1024 * 1024 - 1 - used);
		if (length < 0) {
			if (errno == EINTR)
				continue;
			goto close_descriptor;
		}
		if (!length)
			break;
		used += length;
	}
	result = strstr(contents, target) != NULL;
close_descriptor:
	close(descriptor);
free_contents:
	free(contents);
	return result;
}

struct thread_view_check {
	const char *target;
	int result;
};

static void *check_thread_view(void *argument)
{
	struct thread_view_check *check = argument;
	char record[128];

	snprintf(record, sizeof(record), "/proc/%d/task/%ld/mountinfo",
		 getpid(), syscall(SYS_gettid));
	check->result = contains_mount(record, check->target);
	return NULL;
}

static int selected_child(const char *target)
{
	char numeric[128];
	char thread[128];
	int descriptor;
	int status;
	pid_t descendant;
	pthread_t reader;
	struct thread_view_check thread_check = { .target = target, .result = -1 };

	errno = 0;
	if (prctl(PR_PENGUIN_STOCK_VIEW, PENGUIN_STOCK_VIEW_PREPARE,
		  0UL, PENGUIN_STOCK_VIEW_MOUNT_RECORDS, 0UL) != -1 || errno != EINVAL)
		return 1;
	if (prctl(PR_PENGUIN_STOCK_VIEW, PENGUIN_STOCK_VIEW_PREPARE,
		  10000UL, PENGUIN_STOCK_VIEW_MOUNT_RECORDS, 0UL))
		return 2;
	descriptor = open(target, O_PATH | O_CLOEXEC | O_NOFOLLOW);
	if (descriptor < 0)
		return 3;
	status = prctl(PR_PENGUIN_STOCK_VIEW, PENGUIN_STOCK_VIEW_MARK_MOUNT,
		       (unsigned long)descriptor, 0UL, 0UL);
	close(descriptor);
	if (status || contains_mount("/proc/self/mountinfo", target) != 1)
		return 4;
	if (setresgid(10000, 10000, 10000) || setresuid(10000, 10000, 10000))
		return 5;
	errno = 0;
	if (prctl(PR_PENGUIN_STOCK_VIEW, PENGUIN_STOCK_VIEW_QUERY,
		  0UL, 0UL, 0UL) != -1 || errno != EINVAL)
		return 6;
	snprintf(numeric, sizeof(numeric), "/proc/%d/mountinfo", getpid());
	snprintf(thread, sizeof(thread), "/proc/%d/task/%ld/mountinfo",
		 getpid(), syscall(SYS_gettid));
	if (contains_mount("/proc/self/mountinfo", target) != 0 ||
	    contains_mount("/proc/self/mounts", target) != 0 ||
	    contains_mount("/proc/self/mountstats", target) != 0 ||
	    contains_mount(numeric, target) != 0 || contains_mount(thread, target) != 0)
		return 7;
	if (pthread_create(&reader, NULL, check_thread_view, &thread_check) ||
	    pthread_join(reader, NULL) || thread_check.result)
		return 10;
	descendant = fork();
	if (descendant < 0)
		return 8;
	if (!descendant) {
		execl("/proc/self/exe", "stock_mount_view", "--check-view", target, (char *)NULL);
		_exit(11);
	}
	if (waitpid(descendant, &status, 0) != descendant || !WIFEXITED(status) ||
	    WEXITSTATUS(status))
		return 9;
	return 0;
}

int main(int argc, char **argv)
{
	char target[] = "/tmp/penguin-stock-view-XXXXXX";
	pid_t child;
	int status = 0;
	bool passed = false;

	if (argc == 3 && !strcmp(argv[1], "--check-view"))
		return contains_mount("/proc/self/mountinfo", argv[2]) == 0 ? 0 : 1;

	ksft_print_header();
	if (geteuid() != 0 ||
	    prctl(PR_PENGUIN_STOCK_VIEW, PENGUIN_STOCK_VIEW_QUERY,
		  0UL, 0UL, 0UL) != PENGUIN_STOCK_VIEW_ABI)
		ksft_exit_skip("Matching experimental kernel and privileged test VM required\n");
	ksft_set_plan(1);
	if (unshare(CLONE_NEWNS) || mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL))
		ksft_exit_skip("Private mount namespace unavailable\n");
	if (!mkdtemp(target))
		ksft_exit_fail_msg("Unable to create temporary target\n");
	if (mount("tmpfs", target, "tmpfs", 0, "mode=0755"))
		goto remove_target;
	if (contains_mount("/proc/self/mountinfo", target) != 1)
		goto unmount_target;
	child = fork();
	if (child < 0)
		goto unmount_target;
	if (!child)
		_exit(selected_child(target));
	if (waitpid(child, &status, 0) == child && WIFEXITED(status) &&
	    !WEXITSTATUS(status) && contains_mount("/proc/self/mountinfo", target) == 1)
		passed = true;
unmount_target:
	umount2(target, MNT_DETACH);
remove_target:
	rmdir(target);
	ksft_test_result(passed,
		"Full-UID isolation, raw syscall aliases and fork/thread/exec inheritance\n");
	if (!passed)
		ksft_exit_fail_msg("Child wait status=%d\n", status);
	ksft_exit_pass();
}
