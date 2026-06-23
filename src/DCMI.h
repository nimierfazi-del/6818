#ifndef __DCMI_H__
#define __DCMI_H__

#include <stdio.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdlib.h>
#include "judge.h"
#define LCD_PATH ("/dev/fb0")

// 显示相册
void photo_run();

#endif