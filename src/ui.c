#include "ui.h"
#include "font.h"

// ===================== 1. 全屏背景色（超高效率）=====================
void ui_set_bg_color(int color) {
    for (int i = 0; i < LCD_W * LCD_H; i++) {
        lcd_buf[i] = color;
    }
}


// ===================== 3. 画实心矩形（超简洁）=====================
void ui_draw_rect(int x0, int y0, int w, int h, int color) {
    for (int y = y0; y < y0 + h; y++) {
        for (int x = x0; x < x0 + w; x++) {
            if (x >= 0 && x < LCD_W && y >= 0 && y < LCD_H) {
                lcd_buf[y * LCD_W + x] = color;
            }
        }
    }
}


// ===================== 4. 画圆角矩形（公式法，高效）=====================
void ui_draw_round_rect(int x0, int y0, int w, int h, int r, int color) {
    // 主体矩形
    ui_draw_rect(x0 + r, y0, w - 2*r, h, color);
    ui_draw_rect(x0, y0 + r, r, h - 2*r, color);
    ui_draw_rect(x0 + w - r, y0 + r, r, h - 2*r, color);


    // 四个圆角（圆公式填充）
    int cx[4] = {x0 + r, x0 + w - r, x0 + r, x0 + w - r};
    int cy[4] = {y0 + r, y0 + r, y0 + h - r, y0 + h - r};


    for (int i = 0; i < 4; i++) {
        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                int x = cx[i] + dx;
                int y = cy[i] + dy;
                if (dx*dx + dy*dy <= r*r && x >= 0 && x < LCD_W && y >= 0 && y < LCD_H) {
                    lcd_buf[y*LCD_W + x] = color;
                }
            }
        }
    }
}

// 显示文本
void ui_display_text(int tx, int ty, char *txt, int color, int scale) {
    // 使用 Display_characterX 函数显示文本
    printf("Displaying text: %s at (%d, %d)\n", txt, tx, ty);
    Display_characterX(tx, ty, txt, color, scale);
}

// 创建按钮
void ui_create_button(UIButton *button, int x, int y, int width, int height, char *text, int text_color, int bg_color, void (*callback)(void)) {
    button->x = x;
    button->y = y;
    button->width = width;
    button->height = height;
    strcpy(button->text, text);
    button->text_color = text_color;
    button->bg_color = bg_color;
    button->is_clicked = 0;
    button->callback = callback;
}

// 绘制按钮
void ui_draw_button(UIButton *button) {
    ui_draw_round_rect(button->x, button->y, button->width, button->height, 10, button->bg_color);
    ui_display_text(button->x + button->width/2 - strlen(button->text)*5, button->y + button->height/2 - 10, button->text, button->text_color, FONT_SCALE);
}

// 检查按钮是否被点击
int ui_is_button_clicked(UIButton *button, int x, int y) {
    return (x >= button->x && x < button->x + button->width && 
            y >= button->y && y < button->y + button->height);
}

// 创建标签
void ui_create_label(UILabel *label, int x, int y, char *text, int color, int scale) {
    label->x = x;
    label->y = y;
    strcpy(label->text, text);
    label->color = color;
    label->scale = scale;
}

// 绘制标签
void ui_draw_label(UILabel *label) {
    ui_display_text(label->x, label->y, label->text, label->color, label->scale);
}

// 创建对话框
void ui_create_dialog(UIDialog *dialog, int x, int y, int width, int height, char *title, char *message, char *ok_text, char *cancel_text, void (*ok_callback)(void), void (*cancel_callback)(void)) {
    dialog->x = x;
    dialog->y = y;
    dialog->width = width;
    dialog->height = height;
    strcpy(dialog->title, title);
    strcpy(dialog->message, message);
    ui_create_button(&dialog->ok_button, x + 50, y + height - 80, 100, 50, ok_text, COLOR_BLACK, COLOR_GREEN, ok_callback);
    ui_create_button(&dialog->cancel_button, x + width - 150, y + height - 80, 100, 50, cancel_text, COLOR_WHITE, COLOR_RED, cancel_callback);
    dialog->is_visible = 1;
}

// 绘制对话框
void ui_draw_dialog(UIDialog *dialog) {
    if (!dialog->is_visible) return;
    
    // 绘制对话框背景
    ui_draw_round_rect(dialog->x, dialog->y, dialog->width, dialog->height, 20, COLOR_WHITE);
    
    // 绘制标题
    ui_display_text(dialog->x + 20, dialog->y + 20, dialog->title, COLOR_BLACK, FONT_SCALE);
    
    // 绘制消息
    ui_display_text(dialog->x + 20, dialog->y + 60, dialog->message, COLOR_BLACK, FONT_SCALE);
    
    // 绘制按钮
    ui_draw_button(&dialog->ok_button);
    ui_draw_button(&dialog->cancel_button);
}

// 处理对话框输入
int ui_handle_dialog_input(UIDialog *dialog, int x, int y) {
    if (!dialog->is_visible) return 0;
    
    if (ui_is_button_clicked(&dialog->ok_button, x, y)) {
        if (dialog->ok_button.callback) {
            dialog->ok_button.callback();
        }
        dialog->is_visible = 0;
        return 1;
    }
    
    if (ui_is_button_clicked(&dialog->cancel_button, x, y)) {
        if (dialog->cancel_button.callback) {
            dialog->cancel_button.callback();
        }
        dialog->is_visible = 0;
        return 1;
    }
    
    return 0;
}

// 处理触摸事件
int ui_handle_touch(int x, int y, UIButton *buttons, int button_count) {
    for (int i = 0; i < button_count; i++) {
        if (ui_is_button_clicked(&buttons[i], x, y)) {
            buttons[i].is_clicked = 1;
            if (buttons[i].callback) {
                buttons[i].callback();
            }
            return 1;
        }
    }
    return 0;
}