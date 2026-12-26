// SPDX-License-Identifier: GPL-2.0-only
/* Run on a development kernel in an unrestricted CPU cgroup. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <linux/sched.h>
#include <linux/sched/types.h>
#include <signal.h>
#include <sys/syscall.h>

#include "../kselftest.h"

#define HIPHI(name) "/proc/sys/kernel/sched_hiphi_" name
#define MODE HIPHI("mode")
#define FLOOR HIPHI("min_util")
#define PCT HIPHI("slice_pct")

static int saved_mode, saved_floor, saved_pct;

static int read_value(const char *path)
{
	FILE *fp = fopen(path, "r");
	int value = -1;

	if (fp) {
		if (fscanf(fp, "%d", &value) != 1)
			value = -1;
		fclose(fp);
	}
	return value;
}

static int set_value(const char *path, int value)
{
	char buf[32];
	int len, fd, ret;

	fd = open(path, O_WRONLY);
	if (fd < 0)
		return -1;
	len = snprintf(buf, sizeof(buf), "%d\n", value);
	ret = write(fd, buf, len);
	close(fd);
	return ret == len ? 0 : -1;
}

static void restore_sysctls(void)
{
	int failed = set_value(MODE, 0);

	failed |= set_value(FLOOR, saved_floor);
	failed |= set_value(PCT, saved_pct);
	failed |= set_value(MODE, saved_mode);
	if (failed) {
		ksft_print_msg("Could not restore mode=%d min_util=%d slice_pct=%d\n",
			       saved_mode, saved_floor, saved_pct);
		fflush(stdout);
		_exit(KSFT_FAIL);
	}
}

static void check_rejected(const char *path, int value)
{
	int before = read_value(path);

	ksft_test_result(before >= 0 && set_value(path, value) < 0 &&
			 read_value(path) == before, "reject %s = %d\n", path, value);
}

static long long read_slice(void)
{
	char line[256];
	long long ns = -1;
	FILE *fp;

	/* Sleep so the next enqueue places a fresh request. */
	usleep(10000);
	fp = fopen("/proc/self/sched", "r");
	if (!fp)
		return -1;
	while (fgets(line, sizeof(line), fp))
		if (sscanf(line, "se.slice : %lld", &ns) == 1)
			break;
	fclose(fp);
	return ns;
}

static void check_slice(int mode, int policy, int floor, int pct, long long want)
{
	struct sched_attr attr = {
		.size = sizeof(attr),
		.sched_policy = policy,
		.sched_flags = SCHED_FLAG_UTIL_CLAMP,
		.sched_util_min = floor,
		.sched_util_max = 1024,
	};
	long long got;

	if (set_value(MODE, mode) || set_value(PCT, pct) ||
	    syscall(SYS_sched_setattr, 0, &attr, 0))
		ksft_exit_fail_msg("Setting mode or task parameters: %s\n", strerror(errno));

	got = read_slice();
	ksft_test_result(got == want,
			 "mode %d policy %d floor %d pct %d: %lld ns (expected %lld)\n",
			 mode, policy, floor, pct, got, want);
}

int main(void)
{
	long long base;
	sigset_t blocked;

	ksft_print_header();
	saved_mode = read_value(MODE);
	saved_floor = read_value(FLOOR);
	saved_pct = read_value(PCT);
	if (saved_mode < 0 || saved_floor < 0 || saved_pct < 0 ||
	    access(MODE, W_OK) || access(FLOOR, W_OK) || access(PCT, W_OK))
		ksft_exit_skip("Need writable hiphi sysctls\n");
	if (read_slice() <= 0)
		ksft_exit_skip("Need se.slice in /proc/self/sched (SCHED_DEBUG)\n");

	/* Keep terminal signals from interrupting this short global test. */
	sigemptyset(&blocked);
	sigaddset(&blocked, SIGINT);
	sigaddset(&blocked, SIGHUP);
	sigaddset(&blocked, SIGTERM);
	if (sigprocmask(SIG_BLOCK, &blocked, NULL) || atexit(restore_sysctls))
		ksft_exit_fail_msg("Could not arrange cleanup\n");

	if (set_value(MODE, 0) || set_value(FLOOR, 256) || set_value(PCT, 50))
		ksft_exit_fail_msg("Could not set control values\n");
	base = read_slice();
	if (base <= 0)
		ksft_exit_fail_msg("No base slice\n");

	ksft_set_plan(14);
	check_rejected(MODE, 4);
	check_rejected(FLOOR, 0);
	check_rejected(FLOOR, 1025);
	check_rejected(PCT, 24);
	check_rejected(PCT, 101);
	check_slice(0, SCHED_NORMAL, 256, 50, base);
	check_slice(1, SCHED_NORMAL, 255, 50, base);
	check_slice(1, SCHED_NORMAL, 256, 50, base / 2);
	check_slice(2, SCHED_NORMAL, 257, 25, base / 4);
	check_slice(3, SCHED_NORMAL, 256, 100, base);
	check_slice(3, SCHED_NORMAL, 256, 50, base / 2);
	check_slice(3, SCHED_BATCH, 512, 50, base);
	check_slice(3, SCHED_NORMAL, 0, 50, base);
	check_slice(0, SCHED_NORMAL, 512, 50, base);
	ksft_finished();
}
