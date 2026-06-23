#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "lcd.h"
#include "touch.h"
#include "dir.h"
#include "ui.h"
#include "font.h"

// 全局变量
UIButton exit_button, refresh_button, up_button, down_button;
UIDialog confirm_dialog;
int should_exit = 0;
int should_refresh = 0;
int delete_index = -1;
#include "file_manager.h"

// 定义常量
#define MAX_FILES 100
#define MAX_PATH 256
#define ITEM_HEIGHT 80
#define ITEM_WIDTH 780
#define ITEM_MARGIN 10
#define MAX_VISIBLE_ITEMS 5

// 定义结构体
typedef struct {
    char path[MAX_PATH];
    char name[MAX_PATH];
    int is_dir;
} FileItem;

// 全局变量
FileItem file_items[MAX_FILES];
int file_count = 0;
int scroll_offset = 0;
char current_dir[MAX_PATH] = ".";

// 函数声明
void draw_file_item(int x, int y, FileItem *item, int is_selected);
void draw_delete_button(int x, int y);
void draw_confirm_dialog(char *filename);
int get_file_type(char *path);
void open_file(char *path);
void delete_file(char *path);
void scan_directory(char *dirpath);
void draw_file_list(void);
void handle_touch(void);
void file_manager_app(void);

// 绘制文件项
void draw_file_item(int x, int y, FileItem *item, int is_selected) {
    // 绘制背景
    int color = is_selected ? 0x336699 : COLOR_LIGHT_BLUE;
    ui_draw_round_rect(x, y, ITEM_WIDTH, ITEM_HEIGHT, 10, color);

    // 绘制文件名
    Display_characterX(x + 20, y + 20, item->name, COLOR_BLACK, FONT_SCALE);
}

// 绘制删除按钮
void draw_delete_button(int x, int y) {
    // 绘制删除按钮背景
    ui_draw_round_rect(x, y, 60, ITEM_HEIGHT, 10, COLOR_RED);

    // 绘制删除符号 "X"
    Display_characterX(x + 20, y + 20, "X", COLOR_WHITE, FONT_SCALE);
}



// 获取文件类型
int get_file_type(char *path) {
    struct stat st;
    if (stat(path, &st) == -1) {
        return -1;
    }
    if (S_ISDIR(st.st_mode)) {
        return 1; // 目录
    } else if (S_ISREG(st.st_mode)) {
        // 检查文件扩展名
        char *ext = strrchr(path, '.');
        if (ext) {
            if (strcmp(ext, ".bmp") == 0 || strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) {
                return 2; // 图片
            } else if (strcmp(ext, ".mp4") == 0 || strcmp(ext, ".avi") == 0 || strcmp(ext, ".mov") == 0) {
                return 3; // 视频
            }
        }
        return 4; // 其他文件
    }
    return -1;
}

// 打开文件
void open_file(char *path) {
    int file_type = get_file_type(path);
    switch (file_type) {
        case 1: // 目录
            strcpy(current_dir, path);
            scan_directory(current_dir);
            scroll_offset = 0;
            break;
        case 2: // 图片
            // 调用图片查看器
            printf("Opening image: %s\n", path);
            break;
        case 3: // 视频
            // 调用视频播放器
            printf("Opening video: %s\n", path);
            break;
        default:
            printf("Cannot open file: %s\n", path);
            break;
    }
}

// 删除文件
void delete_file(char *path) {
    if (remove(path) == 0) {
        printf("File deleted: %s\n", path);
        // 重新扫描目录
        scan_directory(current_dir);
    } else {
        perror("delete_file");
    }
}

// 检查文件是否为指定类型
int is_allowed_file(char *path) {
    // 检查是否为允许的文件夹
    char *name = strrchr(path, '/');
    if (name) {
        name++; // 跳过 '/' 字符
    } else {
        name = path;
    }
    
    // 允许的文件夹
    if (strcmp(name, "shot") == 0 || strcmp(name, "music") == 0) {
        return 1;
    }
    
    // 检查是否为允许的文件类型
    char *ext = strrchr(path, '.');
    if (ext) {
        if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".bmp") == 0 || 
            strcmp(ext, ".mp3") == 0 || strcmp(ext, ".mp4") == 0 || 
            strcmp(ext, ".avi") == 0) {
            return 1;
        }
    }
    
    return 0;
}

// 扫描目录
void scan_directory(char *dirpath) {
    char buf[MAX_FILES][256];
    int count = show_dir(dirpath, NULL, buf, MAX_FILES);
    file_count = 0;

    for (int i = 0; i < count; i++) {
        // 检查是否为允许的文件或文件夹
        if (is_allowed_file(buf[i])) {
            strcpy(file_items[file_count].path, buf[i]);
            // 提取文件名
            char *name = strrchr(buf[i], '/');
            if (name) {
                strcpy(file_items[file_count].name, name + 1);
            } else {
                strcpy(file_items[file_count].name, buf[i]);
            }
            // 判断是否为目录
            file_items[file_count].is_dir = (get_file_type(buf[i]) == 1);
            file_count++;
        }
    }
}

// Exit button callback
void exit_button_callback(void) {
    should_exit = 1;
}

// Refresh button callback
void refresh_button_callback(void) {
    should_refresh = 1;
}

// Up button callback
void up_button_callback(void) {
    if (scroll_offset > 0) {
        scroll_offset--;
        draw_file_list();
    }
}

// Down button callback
void down_button_callback(void) {
    if (scroll_offset < file_count - MAX_VISIBLE_ITEMS) {
        scroll_offset++;
        draw_file_list();
    }
}

// Confirm delete callback
void confirm_delete_callback(void) {
    if (delete_index >= 0 && delete_index < file_count) {
        delete_file(file_items[delete_index].path);
    }
    delete_index = -1;
}

// Cancel delete callback
void cancel_delete_callback(void) {
    delete_index = -1;
}

// 绘制文件列表
void draw_file_list(void) {
    // 设置背景颜色为白色
    ui_set_bg_color(COLOR_WHITE);

    // 绘制顶部栏
    ui_draw_rect(0, 0, 800, 60, 0x336699);
    
    // 创建并绘制退出按钮
    ui_create_button(&exit_button, 20, 10, 80, 40, "Exit", COLOR_WHITE, COLOR_RED, exit_button_callback);
    ui_draw_button(&exit_button);
    
    // 创建并绘制刷新按钮
    ui_create_button(&refresh_button, 500, 10, 80, 40, "Refresh", COLOR_BLACK, COLOR_GREEN, refresh_button_callback);
    ui_draw_button(&refresh_button);
    
    // 创建并绘制上一页按钮
    ui_create_button(&up_button, 600, 10, 80, 40, "Up", COLOR_WHITE, 0x009933, up_button_callback);
    ui_draw_button(&up_button);
    
    // 创建并绘制下一页按钮
    ui_create_button(&down_button, 700, 10, 80, 40, "Down", COLOR_WHITE, 0x009933, down_button_callback);
    ui_draw_button(&down_button);

    // 绘制文件项
    for (int i = 0; i < MAX_VISIBLE_ITEMS; i++) {
        int index = scroll_offset + i;
        if (index < file_count) {
            int y = 80 + i * (ITEM_HEIGHT + ITEM_MARGIN);
            draw_file_item(20, y, &file_items[index], 0);
            draw_delete_button(800 - 80, y);
        }
    }



    // 绘制确认对话框
    if (confirm_dialog.is_visible) {
        ui_draw_dialog(&confirm_dialog);
    }
}

// 处理触摸事件
void handle_touch(void) {
    // 检查点击操作
    TouchPoint point = Get_TouchPosition();
    point.x = point.x * 800 / 1024;
    point.y = point.y * 480 / 600;

    // 处理对话框输入
    if (confirm_dialog.is_visible) {
        if (ui_handle_dialog_input(&confirm_dialog, point.x, point.y)) {
            draw_file_list();
        }
        return;
    }

    // 处理按钮点击
    if (ui_is_button_clicked(&exit_button, point.x, point.y)) {
        exit_button_callback();
        return;
    }
    if (ui_is_button_clicked(&refresh_button, point.x, point.y)) {
        refresh_button_callback();
        scan_directory(current_dir);
        scroll_offset = 0;
        draw_file_list();
        return;
    }
    if (ui_is_button_clicked(&up_button, point.x, point.y)) {
        up_button_callback();
        return;
    }
    if (ui_is_button_clicked(&down_button, point.x, point.y)) {
        down_button_callback();
        return;
    }

    // 检查是否点击了文件项
    for (int i = 0; i < MAX_VISIBLE_ITEMS; i++) {
        int index = scroll_offset + i;
        if (index < file_count) {
            int y = 80 + i * (ITEM_HEIGHT + ITEM_MARGIN);
            // 检查是否点击了文件项
            if (point.x >= 20 && point.x < 20 + ITEM_WIDTH && 
                point.y >= y && point.y < y + ITEM_HEIGHT) {
                // 检查是否点击了删除按钮
                if (point.x >= 800 - 80 && point.x < 800 - 20) {
                    // 显示确认对话框
                    char message[200];
                    sprintf(message, "Are you sure to delete %s?", file_items[index].name);
                    ui_create_dialog(&confirm_dialog, 200, 100, 400, 280, "Confirm Delete", message, "Yes", "No", confirm_delete_callback, cancel_delete_callback);
                    delete_index = index;
                    draw_file_list();
                } else {
                    // 打开文件或目录
                    open_file(file_items[index].path);
                    draw_file_list();
                }
                return;
            }
        }
    }

    // 检查手势操作
    TouchDir dir = GetTouchDir();
    if (dir == TouchRight) {
        // 右滑动退出
        should_exit = 1;
        return;
    }
}

// 文件管理助手应用
void file_manager_app(void) {
    // 初始化LCD和触摸
    lcd_open();
    touch_evntInit();

    // 扫描当前目录
    scan_directory(current_dir);

    // 初始化对话框
    confirm_dialog.is_visible = 0;

    // 主循环
    while (!should_exit) {
        draw_file_list();
        handle_touch();
    }
}