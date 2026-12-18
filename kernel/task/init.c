#include "type.h"
#include "stdio.h"
#include "stat.h"
#include "mount.h"
#include "assert.h"
#include "fork.h"
#include "getpid.h"
#include "wait.h"
#include "exit.h"
#include "concurrent.h"
#include "systicks.h"
#include "string.h"
#include "fs.h"
#include "proc.h"
#include "tar.h"

#define SHELL_LINE_MAX   128
#define SHELL_MAX_ARGS   16
#define SHELL_MAX_DIRENT 64

static char shell_cwd[MAX_PATH];

static int is_space(char ch)
{
	return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

static int parse_int(const char *s)
{
	int sign = 1;
	int val = 0;
	if (!s) {
		return 0;
	}
	if (*s == '-') {
		sign = -1;
		s++;
	}
	while (*s >= '0' && *s <= '9') {
		val = val * 10 + (*s - '0');
		s++;
	}
	return sign * val;
}

static char mode_to_char(u32 mode)
{
	u32 t = mode & I_TYPE_MASK;
	if (t == I_DIRECTORY) return 'd';
	if (t == I_CHAR_SPECIAL) return 'c';
	if (t == I_BLOCK_SPECIAL) return 'b';
	return '-';
}

static const char *mode_to_name(u32 mode)
{
	u32 t = mode & I_TYPE_MASK;
	if (t == I_DIRECTORY) return "directory";
	if (t == I_CHAR_SPECIAL) return "char_dev";
	if (t == I_BLOCK_SPECIAL) return "block_dev";
	return "regular";
}

static const char *flags_to_state(int flags)
{
	if (flags == 0) return "RUN ";
	if (flags & SENDING) return "SEND";
	if (flags & RECEIVING) return "RECV";
	if (flags & WAITING) return "WAIT";
	if (flags & HANGING) return "ZOMB";
	return "UNKN";
}

/**
 * 将相对/绝对路径基于 cwd 规范化为绝对路径（支持 . 与 ..）
 */
static void resolve_path(const char *cwd, const char *arg, char *out, int out_size)
{
	char segs[16][32];
	int nseg = 0;
	const char *sources[2];
	int nsrc = 0;
	int s, i;

	if (!arg || !arg[0]) {
		sources[nsrc++] = cwd;
	} else if (arg[0] == '/') {
		sources[nsrc++] = arg;
	} else {
		sources[nsrc++] = cwd;
		sources[nsrc++] = arg;
	}

	for (s = 0; s < nsrc; s++) {
		const char *p = sources[s];
		while (*p) {
			while (*p == '/') p++;
			if (!*p) break;
			char seg[32];
			int k = 0;
			while (*p && *p != '/') {
				if (k < 31) {
					seg[k++] = *p;
				}
				p++;
			}
			seg[k] = 0;
			if (strcmp(seg, ".") == 0) {
				continue;
			} else if (strcmp(seg, "..") == 0) {
				if (nseg > 0) nseg--;
			} else if (nseg < 16) {
				strcpy(segs[nseg++], seg);
			}
		}
	}

	if (nseg == 0) {
		out[0] = '/';
		out[1] = 0;
		return;
	}

	int pos = 0;
	for (i = 0; i < nseg; i++) {
		int len = strlen(segs[i]);
		if (pos + 1 + len >= out_size) {
			break;
		}
		out[pos++] = '/';
		memcpy(out + pos, segs[i], len);
		pos += len;
	}
	out[pos] = 0;
}

static int split_args(char *line, char *argv[], int max_args)
{
	int argc = 0;
	char *p = line;
	while (*p && argc < max_args) {
		while (*p && is_space(*p)) p++;
		if (!*p) break;
		argv[argc++] = p;
		while (*p && !is_space(*p)) p++;
		if (*p) {
			*p++ = 0;
		}
	}
	return argc;
}

static const char *skip_tokens(const char *raw, int count)
{
	const char *p = raw;
	int i;
	for (i = 0; i < count; i++) {
		while (*p && is_space(*p)) p++;
		while (*p && !is_space(*p)) p++;
	}
	while (*p && is_space(*p)) p++;
	return p;
}

static void cmd_help(void)
{
	printf("DiyOS Mini-Shell commands:\n");
	printf("  help                 Show this help message\n");
	printf("  ls [path]            List directory entries (alias: dir)\n");
	printf("  pwd                  Print current working directory\n");
	printf("  cd [path]            Change directory (default: /root)\n");
	printf("  mkdir <path>         Create directory\n");
	printf("  rmdir <path>         Remove empty directory\n");
	printf("  touch <path>         Create an empty file\n");
	printf("  write <path> <text>  Create/overwrite file with text\n");
	printf("  cat <path>           Print file contents\n");
	printf("  rm <path>            Remove file\n");
	printf("  mv <old> <new>       Rename or move file/directory\n");
	printf("  stat <path>          Show file metadata\n");
	printf("  echo [text...]       Print text\n");
	printf("  sleep <ms>           Sleep for <ms> milliseconds\n");
	printf("  ticks                Show system uptime (ms)\n");
	printf("  pid                  Show current process PID\n");
	printf("  ps                   Show process table\n");
	printf("  clear                Clear screen\n");
	printf("  poweroff / exit      Shutdown & exit VM (alias: shutdown, quit)\n");
}

static void cmd_ls(const char *arg)
{
	char path[MAX_PATH];
	struct dirent_info entries[SHELL_MAX_DIRENT];
	resolve_path(shell_cwd, arg, path, sizeof(path));
	int n = listdir(path, entries, SHELL_MAX_DIRENT);
	if (n < 0) {
		printf("ls: cannot access '%s'\n", path);
		return;
	}
	int i;
	for (i = 0; i < n; i++) {
		char t = mode_to_char(entries[i].mode);
		printf("%c  %d\t%s%s\n", t, (int)entries[i].size, entries[i].name, t == 'd' ? "/" : "");
	}
}

static void cmd_cd(const char *arg)
{
	char path[MAX_PATH];
	resolve_path(shell_cwd, arg ? arg : "/root", path, sizeof(path));
	if (chdir(path) == 0) {
		strcpy(shell_cwd, path);
	} else {
		printf("cd: no such directory: %s\n", path);
	}
}

static void cmd_cat(const char *arg)
{
	if (!arg) {
		printf("usage: cat <path>\n");
		return;
	}
	char path[MAX_PATH];
	resolve_path(shell_cwd, arg, path, sizeof(path));
	int fd = open(path, O_RDWT);
	if (fd < 0) {
		printf("cat: cannot open '%s'\n", path);
		return;
	}
	char buf[256];
	int total = 0;
	int n;
	while ((n = read(fd, buf, sizeof(buf) - 1)) > 0) {
		buf[n] = 0;
		printf("%s", buf);
		total += n;
	}
	if (total > 0 && buf[0] != 0) {
		/* 确保结尾换行 */
		if (total < (int)sizeof(buf) && buf[total - 1] != '\n') {
			printf("\n");
		}
	}
	close(fd);
}

static void cmd_touch(const char *arg)
{
	if (!arg) {
		printf("usage: touch <path>\n");
		return;
	}
	char path[MAX_PATH];
	resolve_path(shell_cwd, arg, path, sizeof(path));
	struct stat st;
	if (stat(path, &st) == 0) {
		return;
	}
	int fd = open(path, O_CREATE | O_RDWT);
	if (fd < 0) {
		printf("touch: cannot create '%s'\n", path);
		return;
	}
	close(fd);
}

static void cmd_write(const char *arg, const char *text)
{
	if (!arg || !text || !text[0]) {
		printf("usage: write <path> <text...>\n");
		return;
	}
	char path[MAX_PATH];
	resolve_path(shell_cwd, arg, path, sizeof(path));
	struct stat st;
	if (stat(path, &st) == 0) {
		if ((st.st_mode & I_TYPE_MASK) != I_REGULAR) {
			printf("write: '%s' is not a regular file\n", path);
			return;
		}
		unlink(path);
	}
	int fd = open(path, O_CREATE | O_RDWT);
	if (fd < 0) {
		printf("write: cannot create '%s'\n", path);
		return;
	}
	int len = strlen(text);
	write(fd, text, len);
	write(fd, "\n", 1);
	close(fd);
}

static void cmd_stat(const char *arg)
{
	if (!arg) {
		printf("usage: stat <path>\n");
		return;
	}
	char path[MAX_PATH];
	resolve_path(shell_cwd, arg, path, sizeof(path));
	struct stat st;
	if (stat(path, &st) != 0) {
		printf("stat: cannot stat '%s'\n", path);
		return;
	}
	printf("path : %s\n", path);
	printf("inode: %d\n", st.st_ino);
	printf("type : %s\n", mode_to_name((u32)st.st_mode));
	printf("size : %d bytes\n", st.st_size);
}

static void cmd_ps(void)
{
	struct proc_info list[MAX_PROCESS_COUNT];
	int n = get_procs(list, MAX_PROCESS_COUNT);
	printf("PID\tPPID\tSTATE\tPRIO\tNAME\n");
	int i;
	for (i = 0; i < n; i++) {
		int ppid = (list[i].parent == NO_TASK) ? -1 : list[i].parent;
		printf("%d\t%d\t%s\t%d\t%s\n",
			list[i].pid,
			ppid,
			flags_to_state(list[i].flags),
			list[i].priority,
			list[i].name);
	}
}

static void run_shell_command(const char *raw_line)
{
	char work[SHELL_LINE_MAX];
	char *argv[SHELL_MAX_ARGS];
	int len = strlen(raw_line);
	if (len >= (int)sizeof(work)) {
		len = (int)sizeof(work) - 1;
	}
	memcpy(work, raw_line, len);
	work[len] = 0;

	int argc = split_args(work, argv, SHELL_MAX_ARGS);
	if (argc == 0) {
		return;
	}

	const char *cmd = argv[0];
	if (strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
		cmd_help();
	} else if (strcmp(cmd, "ls") == 0 || strcmp(cmd, "dir") == 0) {
		cmd_ls(argc > 1 ? argv[1] : 0);
	} else if (strcmp(cmd, "pwd") == 0) {
		printf("%s\n", shell_cwd);
	} else if (strcmp(cmd, "cd") == 0) {
		cmd_cd(argc > 1 ? argv[1] : "/root");
	} else if (strcmp(cmd, "mkdir") == 0) {
		if (argc < 2) {
			printf("usage: mkdir <path>\n");
		} else {
			char path[MAX_PATH];
			resolve_path(shell_cwd, argv[1], path, sizeof(path));
			if (mkdir(path) != 0) {
				printf("mkdir: failed to create '%s'\n", path);
			}
		}
	} else if (strcmp(cmd, "rmdir") == 0) {
		if (argc < 2) {
			printf("usage: rmdir <path>\n");
		} else {
			char path[MAX_PATH];
			resolve_path(shell_cwd, argv[1], path, sizeof(path));
			if (rmdir(path) != 0) {
				printf("rmdir: failed to remove '%s' (not empty or missing)\n", path);
			}
		}
	} else if (strcmp(cmd, "touch") == 0) {
		cmd_touch(argc > 1 ? argv[1] : 0);
	} else if (strcmp(cmd, "write") == 0) {
		cmd_write(argc > 1 ? argv[1] : 0, argc > 2 ? skip_tokens(raw_line, 2) : 0);
	} else if (strcmp(cmd, "cat") == 0) {
		cmd_cat(argc > 1 ? argv[1] : 0);
	} else if (strcmp(cmd, "rm") == 0) {
		if (argc < 2) {
			printf("usage: rm <path>\n");
		} else {
			char path[MAX_PATH];
			resolve_path(shell_cwd, argv[1], path, sizeof(path));
			if (unlink(path) != 0) {
				printf("rm: cannot remove '%s'\n", path);
			}
		}
	} else if (strcmp(cmd, "mv") == 0) {
		if (argc < 3) {
			printf("usage: mv <old> <new>\n");
		} else {
			char oldp[MAX_PATH], newp[MAX_PATH];
			resolve_path(shell_cwd, argv[1], oldp, sizeof(oldp));
			resolve_path(shell_cwd, argv[2], newp, sizeof(newp));
			if (rename(oldp, newp) != 0) {
				printf("mv: failed to move '%s' -> '%s'\n", oldp, newp);
			}
		}
	} else if (strcmp(cmd, "stat") == 0) {
		cmd_stat(argc > 1 ? argv[1] : 0);
	} else if (strcmp(cmd, "echo") == 0) {
		printf("%s\n", skip_tokens(raw_line, 1));
	} else if (strcmp(cmd, "sleep") == 0) {
		if (argc < 2) {
			printf("usage: sleep <ms>\n");
		} else {
			int ms = parse_int(argv[1]);
			if (ms <= 0) {
				printf("sleep: invalid ms '%s'\n", argv[1]);
			} else {
				long long t0 = get_ticks();
				sleep(ms);
				printf("slept %d ms\n", (int)(get_ticks() - t0));
			}
		}
	} else if (strcmp(cmd, "ticks") == 0) {
		printf("uptime: %d ms\n", (int)get_ticks());
	} else if (strcmp(cmd, "pid") == 0) {
		printf("pid: %d\n", getpid());
	} else if (strcmp(cmd, "ps") == 0) {
		cmd_ps();
	} else if (strcmp(cmd, "clear") == 0) {
		printf("\f");
	} else if (strcmp(cmd, "poweroff") == 0 || strcmp(cmd, "shutdown") == 0 ||
	           strcmp(cmd, "exit") == 0 || strcmp(cmd, "quit") == 0) {
		poweroff();
	} else {
		printf("unknown command: '%s' (type 'help' for commands)\n", cmd);
	}
}

static void shell_loop(int stdin_fd)
{
	char line[SHELL_LINE_MAX];
	printf("Welcome to DiyOS! Type 'help' for commands, 'poweroff' or 'exit' to quit.\n");
	while (1) {
		printf("diyos:%s$ ", shell_cwd);
		int bytes = read(stdin_fd, line, sizeof(line) - 1);
		if (bytes < 0) {
			continue;
		}
		line[bytes] = 0;
		run_shell_command(line);
	}
}

#ifndef _WITH_TEST_
void init()
{
	int stdin = open("/dev/tty0", O_RDWT);
	assert(stdin == 0);
	int stdout = open("/dev/tty0", O_RDWT);
	assert(stdout == 1);
	int stderr = open("/dev/tty0", O_RDWT);
	assert(stderr == 2);

	mkdir("/root");
	assert(chdir("/root") == 0);
	strcpy(shell_cwd, "/root");

	shell_loop(stdin);
}
#else
static void test_fs(int id);
static void test_fs2(int id);
static void test_fork(int id);
static void test_multi_fork(int id);
static void test_sleep(int id);
static void test_shell_syscalls(int id);
static int get_inode_icnt(const char *pathname);

void init()
{
	int stdin = open("/dev/tty0", O_RDWT);
	assert(stdin == 0);
	int stdout = open("/dev/tty0", O_RDWT);
	assert(stdout == 1);
	int stderr = open("/dev/tty0", O_RDWT);
	assert(stderr == 2);

	mkdir("/root");
	assert(chdir("/root") == 0);
	strcpy(shell_cwd, "/root");

	printf("RUN TESTS...\n");
	test_fs(1);
	test_fs2(2);
	test_fork(3);
	test_multi_fork(4);
	test_sleep(5);
	test_shell_syscalls(6);

	/* 验证 poweroff 能让 QEMU 正常断电退出 */
	poweroff();
	shell_loop(stdin);
}

void test_fs(int id)
{
	int ret, fd, bytes, pos;
	char buf[50];
	char file_content[] = "123issac!@#$%^&*()_+";
	int file_content_len = strlen(file_content);
	ret = mkdir("/hello");
	assert(ret == 0);
	ret = mkdir("/hello/fuckyou");
	assert(ret == 0);
	ret = mkdir("/hello/fuckyou/test");
	assert(ret == 0);
	fd = open("/hello/fuckyou/test/test.txt", O_CREATE | O_RDWT);
	assert(fd == 3);
	bytes = write(fd, file_content, file_content_len);
	assert(bytes == file_content_len);
	pos = tell(fd);
	assert(pos == file_content_len);
	ret = seek(fd, 0, SEEK_START);
	assert(ret == 0);
	pos = tell(fd);
	assert(pos == 0);
	ret = close(fd);
	assert(ret == 0);
	fd = open("/hello/fuckyou/test/test.txt", O_RDWT);
	assert(fd == 3);
	/* 故意请求大于文件长度的字节数，验证 EOF 截断 */
	bytes = read(fd, buf, sizeof(buf) - 1);
	assert(bytes == file_content_len);
	buf[bytes] = 0;
	assert(strcmp(buf, file_content) == 0);
	/* 再次读应返回 0 (EOF) */
	assert(read(fd, buf, sizeof(buf) - 1) == 0);
	ret = close(fd);
	assert(ret == 0);
	struct stat statbuf;
	ret = stat("/hello/fuckyou/test/test.txt", &statbuf);
	assert(ret == 0);
	assert(statbuf.st_size == file_content_len);
	ret = stat("/hello", &statbuf);
	assert(ret == 0);
	printf("[%d]TEST FILE SUCCESS!!\n", id);
}

void test_fs2(int id)
{
	int ret, fd;
	ret = mkdir("/dir");
	assert(ret == 0);
	fd = open("/dir/yoo", O_CREATE);
	assert(fd > 0);
	ret = close(fd);
	assert(ret == 0);
	ret = rmdir("/dir");
	assert(ret == -1);
	ret = unlink("/dir/yoo");
	assert(ret == 0);
	fd = open("/dir/yoo", O_RDWT);
	assert(fd == -1);
	ret = rmdir("/dir");
	assert(ret == 0);
	fd = open("/dir/yoo", O_CREATE);
	assert(fd == -1);
	printf("[%d]TEST DIRECTORY SUCCESS!!\n", id);
}

void test_fork(int id)
{
	int pid = fork();
	assert(pid >= 0);
	if (pid != 0) {
		int s;
		int cpid = wait(&s);
		assert(cpid == pid);
		assert(s == 2333);
	} else {
		exit(2333);
	}
	printf("[%d]TEST FORK/EXIT SUCCESS!!\n", id);
}

void test_multi_fork(int id)
{
	int i;
	for (i = 0; i < 5; i++) {
		int pid = fork();
		assert(pid >= 0);
		if (pid == 0) {
			struct stat st;
			assert(stat("/hello/fuckyou/test/test.txt", &st) == 0);
			sleep(50 * (i + 1));
			exit(100 + i);
		}
	}
	int sum = 0;
	for (i = 0; i < 5; i++) {
		int s = 0;
		int cpid = wait(&s);
		assert(cpid >= 0);
		sum += s;
	}
	assert(sum == 510);
	printf("[%d]TEST MULTI-FORK SUCCESS!!\n", id);
}

void test_sleep(int id)
{
	int pid = fork();
	assert(pid >= 0);
	if (pid == 0) {
		sleep(300);
		exit(42);
	}
	sleep(600);
	int s = 0;
	int cpid = wait(&s);
	assert(cpid == pid && s == 42);

	printf("[SLEEP_TEST_BEGIN]\n");
	long long t0 = get_ticks();
	sleep(1000);
	sleep(2000);
	long long elapsed_ms = get_ticks() - t0;
	printf("[SLEEP_TICKS:%d]\n", (int)elapsed_ms);
	printf("[SLEEP_TEST_END]\n");
	assert(elapsed_ms >= 2950 && elapsed_ms <= 3300);
	printf("[%d]TEST SLEEP SUCCESS!!\n", id);
}

void test_shell_syscalls(int id)
{
	/* 1. 测试 listdir("/") 与 listdir("/dev") */
	struct dirent_info entries[32];
	int n = listdir("/", entries, 32);
	assert(n >= 4);
	int found_dev = 0, found_root = 0, i;
	for (i = 0; i < n; i++) {
		if (strcmp(entries[i].name, "dev") == 0) found_dev = 1;
		if (strcmp(entries[i].name, "root") == 0) found_root = 1;
	}
	assert(found_dev && found_root);

	/* 2. 测试 get_procs() */
	struct proc_info procs[MAX_PROCESS_COUNT];
	int pn = get_procs(procs, MAX_PROCESS_COUNT);
	assert(pn >= TASKS_COUNT + 1);

	/* 3. 测试 shell 内置命令执行（write / cat / mv / rm / ls / ps） */
	run_shell_command("write note.txt hello diyos shell");
	run_shell_command("mv note.txt note2.txt");
	struct stat st;
	assert(stat("/root/note2.txt", &st) == 0);
	assert(st.st_size > 0);
	run_shell_command("cat note2.txt");
	run_shell_command("rm note2.txt");
	assert(stat("/root/note2.txt", &st) == -1);
	run_shell_command("ls /");
	run_shell_command("ps");
	printf("[%d]TEST SHELL/SYS SUCCESS!!\n", id);
}

int get_inode_icnt(const char *pathname)
{
	struct stat statbuf;
	int ret = stat(pathname, &statbuf);
	assert(ret == 0);
	return statbuf.i_cnt;
}
#endif
