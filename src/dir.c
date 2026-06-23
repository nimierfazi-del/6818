#include "dir.h"

//显示目录内容
int show_dir(char *dirpath, char *filename, char (*buf)[256], int filenum)
{
    DIR *dir;
    struct dirent *entry;
    int count = 0;

    //打开目录
    dir = opendir(dirpath);
    if (dir == NULL) {
        perror("opendir");
        return -1;
    }

    //读取目录项
    while ((entry = readdir(dir)) != NULL && count < filenum) {
        //跳过 . 和 ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        //构建完整路径
        snprintf(buf[count], 256, "%s/%s", dirpath, entry->d_name);
        count++;
    }

    //关闭目录
    closedir(dir);
    return count;
}