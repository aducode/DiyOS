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
#include "tar.h"

//#define _WITH_TEST_	//MOVE TO type.h
#ifndef _WITH_TEST_
void init(){
	//为了简化，这里stdin  stdout stderr只是简单的作为FD
	//真正的linux中stdin stdout stderr 是作为FILE *类型存在的
	int stdin = open("/dev/tty0", O_RDWT);
	assert(stdin==0);
	int stdout = open("/dev/tty0", O_RDWT);
	assert(stdout==1);
	int stderr = open("/dev/tty0", O_RDWT);
	assert(stderr==2);
	//创建/root 作为进程目录
	mkdir("/root");
	//设置进程目录
	chdir("/root");
	//由于init进程设置了进程运行时目录，所以所有用户态的进程都会继承这个目录值
	char buf[81];
	int bytes;
	while(1){
		printf("$");
		bytes=read(stdin, buf, 79);
		buf[bytes] = 0;
		if(buf[0]){
			printf(">%s\n", buf);
		}	
	}
}
#else
static void test_fs(int id);
static void test_fs2(int id);
static void test_fork(int id);
static void test_multi_fork(int id);
static void test_sleep(int id);
static void test_mount(int id);
static int get_inode_icnt(const char *pathname);
void init()
{
	int stdin = open("/dev/tty0", O_RDWT);
	assert(stdin==0);
	int stdout = open("/dev/tty0", O_RDWT);
	assert(stdout == 1);
	int stderr = open("/dev/tty0", O_RDWT);
	assert(stderr == 2);
	//创建/root 作为进程目录
	mkdir("/root");
	//设置进程目录
	chdir("/root");
	//test /dev/floppy
	//open("/dev/floppy", O_RDWT);
	//assert(0);
	printf("RUN TESTS...\n");
	test_fs(1);
	test_fs2(2);
	test_fork(3);
	test_multi_fork(4);
	test_sleep(5);
	//test_mount();
	//untar("/cmd.tar");
	char buf[128];
	while(1){
		int status;
		int child = wait(&status);
		if(child>=0){
			printf("child %d exit:%d\n",child, status);	
		}
		printf("$");
		int l = read(stdin, buf, 70);
		buf[l] = 0;
		if(buf[0]){
			printf(">%s\n", buf);	
		}
	}
}


/**
 * @function test_fs
 * @brief 测试文件系统
 *
 * @return  void
 */
void test_fs(int id)
{
	int ret, fd, bytes, pos;
	char buf[50];
	char file_content[] = "123issac!@#$%^&*()_+";
	int file_content_len = strlen(file_content);
	ret = mkdir("/hello");
	assert(ret==0);
	ret = mkdir("/hello/fuckyou");
	assert(ret == 0);
	ret = mkdir("/hello/fuckyou/test");
	assert(ret == 0);
	fd = open("/hello/fuckyou/test/test.txt", O_CREATE|O_RDWT);
	assert(fd==3);
	bytes = write(fd,file_content, file_content_len);
	assert(bytes == file_content_len);
	pos = tell(fd);
	assert(pos == file_content_len);
	ret = seek(fd,0,SEEK_START);
	assert(ret == 0);
	pos = tell(fd);
	assert(pos == 0);
	ret = close(fd);
	assert(ret == 0);
	fd = open("/hello/fuckyou/test/test.txt", O_RDWT);
	assert(fd == 3);
	bytes = read(fd, buf, file_content_len);
	assert(bytes == file_content_len);
	buf[bytes]=0;
	assert(strcmp(buf,file_content) == 0); 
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

/**
 * @function test_fs2
 * @brief 测试用例
 *
 * @return void
 */
void test_fs2(int id)
{
	int ret, fd;
	//1. test for mkdir
	ret = mkdir("/dir");
	//here is should success
	assert(ret==0);
	//2. test for create file
	fd = open("/dir/yoo", O_CREATE);
	//fd should be gt 0
	assert(fd>0);
	//3. test for close file	
	ret = close(fd);
	//ret should success
	assert(ret == 0);
	//4. test for delte not empty directory
	ret = rmdir("/dir");
	//should fail, because it not empty
	assert(ret == -1);
	//5. test for delete file
	ret = unlink("/dir/yoo");
	//should success
	assert(ret == 0);
	//6. test open not exists file 	
	fd = open("/dir/yoo", O_RDWT);
	//should fail
	assert(fd == -1);
	//7. test remove empty directory
	ret = rmdir("/dir");
	//should success
	assert(ret == 0);
	//8. test create file in not existed directory
	fd = open("/dir/yoo", O_CREATE);
	//should fail
	assert(fd == -1);
	printf("[%d]TEST DIRECTORY SUCCESS!!\n", id);
}

void test_fork(int id)
{
	int pid = fork();
	assert(pid>=0);
        if(pid!=0){
                int s;
                int cpid = wait(&s);
		assert(s == 2333);
        } else {
                exit(2333);
        }
	printf("[%d]TEST FORK/EXIT SUCCESS!!\n", id);

}

/**
 * 验证同时 fork 多个子进程（超过 4 个，确保不会与 6MB 处的 fsbuf 内存冲突）
 * 以及子进程执行文件 I/O 与共享 fd 退出时的正确性
 */
void test_multi_fork(int id)
{
	int i;
	for (i = 0; i < 5; i++) {
		int pid = fork();
		assert(pid >= 0);
		if (pid == 0) {
			/* 子进程触发文件 stat 与短睡眠，验证不会破坏 fsbuf */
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
	/* 100+101+102+103+104 = 510 */
	assert(sum == 510);
	printf("[%d]TEST MULTI-FORK SUCCESS!!\n", id);
}

/**
 * 验证事件驱动 sleep 与 8253 PIT 计时精度（同时覆盖并发最小堆出队）
 */
void test_sleep(int id)
{
	/* 先验证 2 个进程并发 sleep 的最小堆排序与唤醒 */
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

	/* 计时测试：累计 sleep(1000) + sleep(2000) = 3000ms */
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

void test_mount(int id)
{
	printf("test\n");
	int ret;
	ret = mount("/dev/floppy", "/tmp");
	printf("ret=%d\n", ret);
	ret = unmount("/tmp");
	printf("ret=%d\n", ret);
}

int get_inode_icnt(const char *pathname)
{
	struct stat statbuf;
	int ret = stat(pathname, &statbuf);
	assert(ret == 0);
	return statbuf.i_cnt;
}
#endif
