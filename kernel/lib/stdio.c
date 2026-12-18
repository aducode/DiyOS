#include "type.h"
#include "stdio.h"
#include "string.h"
#include "syscall.h"
#include "assert.h"
int printf(const char *fmt, ...)
{
	int i;
	char buf[512];
	va_list arg;
	va_start(arg, fmt);
	i = vsprintf(buf, fmt, arg);
	va_end(arg);
	int c = write(1, buf, i);  //调用之前必须保证进程打开stdout
	assert(c == i);
	return i;
}
/**
 *printf
 */
int fprintf(int fd, const char *fmt, ...)
{
	assert(fd != -1);
	int i;
	char buf[1024];
	va_list arg;
	va_start(arg, fmt);
	i = vsprintf(buf, fmt, arg);
	va_end(arg);
	int c = write(fd, buf, i);
	assert(c == i);
	return i;
}
/**
 *格式化输出到字符串
 */
int sprintf(char *buffer, const char *fmt, ...)
{
	int i;
	va_list arg;
	va_start(arg, fmt);
	i = vsprintf(buffer, fmt, arg);
	va_end(arg);
	return i;
}
int vsprintf(char *buf, const char * fmt, va_list args)
{
	char *p;
	char tmp[256];
	for(p=buf;*fmt;fmt++){
		if(*fmt!='%'){
			*p++ = *fmt;
			continue;
		}
		fmt++;
		switch(*fmt){
			case 'x':
				itoa(va_arg(args, int), tmp, 16);
				strcpy(p, tmp);
				p += strlen(tmp);
				break;
			case 'd':
				itoa(va_arg(args, int), tmp, 10);
				strcpy(p, tmp);
				p += strlen(tmp);
				break;
			case 'o':
				itoa(va_arg(args, int), tmp, 8);
				strcpy(p, tmp);
				p += strlen(tmp);
				break;
			case 'b':
				itoa(va_arg(args, int), tmp, 2);
				strcpy(p, tmp);
				p += strlen(tmp);
				break;
			case 'c':
				*p++ = (char)va_arg(args, int);
				break;
			case 's': {
				char *s = va_arg(args, char *);
				if (!s) s = "(null)";
				strcpy(p, s);
				p += strlen(s);
				break;
			}
			case '%':
				*p++ = '%';
				break;
			default:
				break;
		}
	}
	*p=0;
	return (p-buf);
}

/**
 * @function open
 * @brief 打开文件
 * @param pathname 文件名
 * @param flags 读写标志
 */
int open(const char *pathname, int flags)   //0x1b7c
{
	struct message msg;
	reset_msg(&msg);
	msg.type = OPEN;
	msg.PATHNAME = (void*)pathname;
	msg.FLAGS = flags;
	msg.NAME_LEN = strlen(pathname);
	send_recv(BOTH, TASK_FS, &msg);
	assert(msg.type == SYSCALL_RET);
	return msg.FD;
}

/**
 * @function close
 * @brief 关闭文件
 * 
 * @param fd 要关闭的文件句柄
 *
 * @return zero if successful, otherwise -1.
 */
int close(int fd)
{
	assert(fd!=-1);
	struct message msg;
	reset_msg(&msg);
	msg.type = CLOSE;
	msg.FD = fd;
	send_recv(BOTH, TASK_FS, &msg);
	return msg.RETVAL;
}


/**
 * @function read
 * @brief 读文件
 * 
 * @param fd 文件句柄
 * @param buf 缓冲
 * @param count
 *
 * @return 读的byte数
 */
int read(int fd, void *buf, int count)
{
	assert(fd!=-1);
	struct message msg;
	reset_msg(&msg);
	msg.type = READ;
	msg.FD = fd;
	msg.BUF = buf;
	msg.CNT = count;
	send_recv(BOTH, TASK_FS, &msg);
	assert(msg.type==SYSCALL_RET);
	return msg.CNT;
}

/**
 * @function write
 * @brief  写文件
 * 
 * @param fd 文件句柄
 * @param buf 数据
 * @param count
 *
 * @return  写入的字节数
 */
int write(int fd, const void * buf, int count)
{
	assert(fd!=-1);
	struct message msg;
	reset_msg(&msg);
	msg.type = WRITE;
	msg.FD = fd;
	msg.BUF = (void*)buf;
	msg.CNT = count;
	send_recv(BOTH, TASK_FS, &msg);
	assert(msg.type == SYSCALL_RET);
	return msg.CNT;
}

/**
 * @function seek
 * @brief 设置文件内部指针位置
 * @param fd
 * @param offset 偏移
 * @param where 起始位置SEEK_SET:相对于当前位置 SEEK_START: 相对于开始位置 SEEK_END:相对于结束位置
 * @return 0 成功
 */
int seek(int fd, int offset, int where)
{
	assert(fd!=-1);
	struct message msg;
	reset_msg(&msg);
	msg.type = SEEK;
	msg.FD = fd;
	msg.OFFSET = offset;
	msg.WHERE = where;
	send_recv(BOTH, TASK_FS, &msg);
	assert(msg.type == SYSCALL_RET);
	return msg.RETVAL;
}

/**
 * @function tell
 * @brief 文件指针当前位置
 * @param fd
 * @return 位置
 */
long tell(int fd)
{
	assert(fd!=-1);
	struct message msg;
	reset_msg(&msg);
	msg.type = TELL;
	msg.FD = fd;
	send_recv(BOTH, TASK_FS, &msg);
	assert(msg.type == SYSCALL_RET);	
	return msg.POSITION;
}

/**
 * @function unlink
 * @brief 删除文件
 * @param pathanem  文件名
 * 
 * @return 0 successful -1 error
 */
int unlink(const char * pathname)
{
	struct message msg;
	reset_msg(&msg);
	msg.type = UNLINK;
	msg.PATHNAME = (void*)pathname;
	msg.NAME_LEN = strlen(pathname);
	send_recv(BOTH, TASK_FS, &msg);
	assert(msg.type == SYSCALL_RET);
	return msg.RETVAL;
}

/**
 * @function rename
 * @brief 重命名文件，可以用来实现移动文件功能
 * @param oldname 旧文件名
 * @param newname 新文件名
 * @return 0 if success
 */
int rename(const char *oldname, const char *newname)
{
	struct message msg;
	reset_msg(&msg);
	msg.type = RENAME;
	msg.OLDNAME = (void*)oldname;
	msg.OLDNAME_LEN = strlen(oldname);
	msg.NEWNAME = (void*)newname;
	msg.NEWNAME_LEN = strlen(newname);
	send_recv(BOTH, TASK_FS, &msg);
	assert(msg.type == SYSCALL_RET);
	return msg.RETVAL;
}