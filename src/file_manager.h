#ifndef __FILE_MANAGER_H__
#define __FILE_MANAGER_H__

#include <stdio.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdlib.h>

// 文件管理助手应用
void file_manager_app(void);

#endif