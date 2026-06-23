#ifndef __UI_H__
#define __UI_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lcd.h"
#include "touch.h"

// 定义常量
#define LCD_W 800
#define LCD_H 480
#define FONT_SCALE 1

// 颜色定义
#define COLOR_WHITE 0xFFFFFF
#define COLOR_BLACK 0x000000
#define COLOR_RED 0xFF0000
#define COLOR_GREEN 0x00FF00
#define COLOR_BLUE 0x0000FF
#define COLOR_LIGHT_BLUE 0xE6F3FF
#define COLOR_GRAY 0x808080

// 结构体定义
typedef struct {
    int x;
    int y;
    int width;
    int height;
    char text[100];
    int text_color;
    int bg_color;
    int is_clicked;
    void (*callback)(void);
} UIButton;

typedef struct {
    int x;
    int y;
    char text[100];
    int color;
    int scale;
} UILabel;

typedef struct {
    int x;
    int y;
    int width;
    int height;
    char title[100];
    char message[200];
    UIButton ok_button;
    UIButton cancel_button;
    int is_visible;
} UIDialog;

// 函数声明
// 基础绘图函数
void ui_set_bg_color(int color);
void ui_draw_rect(int x0, int y0, int w, int h, int color);
void ui_draw_round_rect(int x0, int y0, int w, int h, int r, int color);
void ui_display_text(int tx, int ty, char *txt, int color, int scale);

// 按钮相关函数
void ui_create_button(UIButton *button, int x, int y, int width, int height, char *text, int text_color, int bg_color, void (*callback)(void));
void ui_draw_button(UIButton *button);
int ui_is_button_clicked(UIButton *button, int x, int y);

// 标签相关函数
void ui_create_label(UILabel *label, int x, int y, char *text, int color, int scale);
void ui_draw_label(UILabel *label);

// 对话框相关函数
void ui_create_dialog(UIDialog *dialog, int x, int y, int width, int height, char *title, char *message, char *ok_text, char *cancel_text, void (*ok_callback)(void), void (*cancel_callback)(void));
void ui_draw_dialog(UIDialog *dialog);
int ui_handle_dialog_input(UIDialog *dialog, int x, int y);

// 触摸事件处理
int ui_handle_touch(int x, int y, UIButton *buttons, int button_count);

#endif