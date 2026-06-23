#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <string.h>
#include <stdlib.h>
#include <sys/time.h>
#include "picture.h"
#include "touch.h"
#include "font.h"
#include "lcd.h"

#define LCD_W 800
#define LCD_H 480
int *FB;
int ts_x = 0, ts_y = 0;

// ======================== 固定参数 ==========================
#define FONT_SCALE    2
#define CHAR_W        20
#define CHAR_H        24

// ======================== 消抖配置 =====================
#define DEBOUNCE_US        50000   // 50ms debounce
#define DEBOUNCE_RAD       30      // 30px radius

int last_x = -999;
int last_y = -999;
unsigned long last_us = 0;

// ======================== 编辑区 ==============================
#define EDIT_X        30
#define EDIT_Y        30
#define MAX_PER_LINE  32    // 每行32字符
#define MAX_VIEW_LINE  4    // 一屏4行
#define HIGHT_COLOR    0x4224E0

// ======================== 键盘 ==============================
#define NOTE_KEY_W         50
#define NOTE_KEY_H         40
#define KEY_GAP       8
#define KB_X          40
#define KB_Y          (180 + 20)

// ======================== 全局键盘布局 =====================
char *key_table[5][12] = {
    {"1","2","3","4","5","6","7","8","9","0","<-","CLR"},
    {"q","w","e","r","t","y","u","i","o","p","(",")"},
    {"a","s","d","f","g","h","j","k","l","'",":",";"},
    {"CAP","z","x","c","v","b","n","m",",",".","?","/"},
    {"LEFT","DOWN","UP","RIGHT"," ","@","#","$","!","^","&","SV"}
};

// ======================== 链表 ==============================
typedef struct Node {
    char ch;
    struct Node *next;
} Node;

Node *head = NULL;
Node *cur = NULL;
int scroll_line = 0;
int caps_lock = 0;

// ======================== 链表操作 ============================
void list_init() {
    head = malloc(sizeof(Node));
    head->next = NULL;
    cur = head;
}

void list_insert(char c) {
    Node *n = malloc(sizeof(Node));
    n->ch = c;
    n->next = cur->next;
    cur->next = n;
    cur = n;
}

void list_del() {
    if (cur == head) return;
    Node *p = head;
    while (p->next != cur) p = p->next;
    p->next = cur->next;
    free(cur);
    cur = p;
}

void list_clear() {
    Node *p = head->next;
    while (p) {
        Node *t = p->next;
        free(p);
        p = t;
    }
    head->next = NULL;
    cur = head;
    scroll_line = 0;
}

void list_save() {
    FILE *f = fopen("/note.txt", "w");
    if (!f) return;
    Node *p = head->next;
    while (p) {
        fputc(p->ch, f);
        p = p->next;
    }
    fclose(f);
}

void cur_left() {
    if (cur == head) return;
    Node *p = head;
    while (p->next != cur) p = p->next;
    cur = p;
}

void cur_right() {
    if (cur->next) cur = cur->next;
}

// ======================== 极简工具函数 =====================
int get_cursor_index() {
    int idx = 0;
    Node *p = head;
    while (p != cur && p->next) {
        p = p->next;
        idx++;
    }
    return idx;
}

int get_cursor_line() {
    return get_cursor_index() / MAX_PER_LINE;
}

// ======================== 上下键（完美逻辑不动）=====================
void cur_up() {
    int idx = get_cursor_index();
    if (idx >= MAX_PER_LINE) {
        for (int i=0; i<MAX_PER_LINE; i++) cur_left();
    }

    int cursor_line = get_cursor_line();
    if (cursor_line < scroll_line) {
        scroll_line = cursor_line;
    }
}

void cur_down() {
    int idx = get_cursor_index();
    for (int i=0; i<MAX_PER_LINE && cur->next; i++) cur_right();

    int cursor_line = get_cursor_line();
    if (cursor_line > scroll_line + MAX_VIEW_LINE -1) {
        scroll_line = cursor_line - (MAX_VIEW_LINE -1);
    }
}

// ======================== 箭头绘制 ============================
void draw_arrow_up(int x, int y, unsigned long color) {
    Clean_Area(x+22, y+8,  6, 4, color);
    Clean_Area(x+20, y+12, 10,4, color);
    Clean_Area(x+15, y+16, 20,4, color);
}
void draw_arrow_down(int x, int y, unsigned long color) {
    Clean_Area(x+15, y+20, 20,4, color);
    Clean_Area(x+20, y+24, 10,4, color);
    Clean_Area(x+22, y+28, 6, 4, color);
}
void draw_arrow_left(int x, int y, unsigned long color) {
    Clean_Area(x+30, y+18, 4, 4, color);
    Clean_Area(x+34, y+15, 4,10, color);
    Clean_Area(x+38, y+10, 4,20, color);
}
void draw_arrow_right(int x, int y, unsigned long color) {
    Clean_Area(x+8,  y+10, 4,20, color);
    Clean_Area(x+12, y+15, 4,10, color);
    Clean_Area(x+16, y+18, 4, 4, color);
}

// ======================== 键盘绘制 ==============================
void draw_key(int x, int y, char *txt, unsigned long color) {
    Clean_Area(x, y, NOTE_KEY_W, NOTE_KEY_H, 0x444444);
    Clean_Area(x+2, y+2, NOTE_KEY_W-4, NOTE_KEY_H-4, 0x222222);
    int tx = x + (NOTE_KEY_W - strlen(txt)*CHAR_W)/2;
    int ty = y + (NOTE_KEY_H - CHAR_H)/2;
    Display_characterX(tx, ty, txt, color, FONT_SCALE);
}

void draw_keyboard(void) {
    for (int i=0; i<5; i++) {
        for (int j=0; j<12; j++) {
            int x = KB_X + j*(NOTE_KEY_W+KEY_GAP);
            int y = KB_Y + i*(NOTE_KEY_H+KEY_GAP);
            if (!strcmp(key_table[i][j],"UP"))    {Clean_Area(x,y,NOTE_KEY_W,NOTE_KEY_H,0x444444);draw_arrow_up(x,y,0xffffff);continue;}
            if (!strcmp(key_table[i][j],"DOWN"))  {Clean_Area(x,y,NOTE_KEY_W,NOTE_KEY_H,0x444444);draw_arrow_down(x,y,0xffffff);continue;}
            if (!strcmp(key_table[i][j],"LEFT"))  {Clean_Area(x,y,NOTE_KEY_W,NOTE_KEY_H,0x444444);draw_arrow_left(x,y,0xffffff);continue;}
            if (!strcmp(key_table[i][j],"RIGHT")) {Clean_Area(x,y,NOTE_KEY_W,NOTE_KEY_H,0x444444);draw_arrow_right(x,y,0xffffff);continue;}
            draw_key(x, y, key_table[i][j], 0xffffff);
        }
    }
}

// ======================== 时间 ==============================
unsigned long get_us(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000000 + tv.tv_usec;
}

// ======================== 触摸消抖 =====================
int is_valid_touch(int x, int y) {
    unsigned long now = get_us();
    int dx = abs(x - last_x);
    int dy = abs(y - last_y);

    // 简化消抖逻辑：只要触摸位置在合理范围内且时间间隔足够，就认为有效
    if (dx <= DEBOUNCE_RAD && dy <= DEBOUNCE_RAD) {
        // 位置变化不大，认为是有效触摸
        last_x = x;
        last_y = y;
        last_us = now;
        return 1;
    }

    // 位置变化较大，但时间间隔足够，也认为是新的有效触摸
    if ((now - last_us) > DEBOUNCE_US) {
        last_x = x;
        last_y = y;
        last_us = now;
        return 1;
    }

    // 更新最后触摸信息
    last_x = x;
    last_y = y;
    last_us = now;
    return 0;
}

// ======================== 编辑区刷新 ======================
void update_edit(void) {
    Clean_Area(EDIT_X, EDIT_Y, 740, 150, 0x000000);
    int x = EDIT_X, y = EDIT_Y;
    int idx = 0;

    int show_start = scroll_line * MAX_PER_LINE;
    int show_end = show_start + MAX_PER_LINE * MAX_VIEW_LINE;

    Node *p = head->next;
    Node *mark = head;

    while (p) {
        if (idx >= show_start && idx < show_end) {
            char buf[2] = {p->ch, 0};
            if (mark == cur) {
                Clean_Area(x, y, CHAR_W, CHAR_H, HIGHT_COLOR);
            }
            Display_characterX(x, y, buf, 0xFFFFFF, FONT_SCALE);
            x += CHAR_W;
            if (x >= EDIT_X + MAX_PER_LINE * CHAR_W) {
                x = EDIT_X;
                y += CHAR_H + 4;
            }
        }
        idx++;
        mark = p;
        p = p->next;
    }
}

// ======================== 按键检测 ==============================
int get_key(int tx, int ty, char *key_name) {
    if (tx < KB_X || ty < KB_Y) return 0;
    int j = (tx - KB_X) / (NOTE_KEY_W + KEY_GAP);
    int i = (ty - KB_Y) / (NOTE_KEY_H + KEY_GAP);
    if (i<0||i>=5||j<0||j>=12) return 0;
    strcpy(key_name, key_table[i][j]);
    return 1;
}

// ============================================================
// ✅ 打包成独立函数：记事本APP
// 调用 note_app() 就进入记事本
// 点击 SV 就保存并退出，回到桌面
// ============================================================
void note_app(void)
{
    // Use the existing LCD buffer from lcd.c
    FB = lcd_buf;

    list_init();
    Clean_Area(0,0, LCD_W, LCD_H, 0x000000);
    draw_keyboard();
    update_edit();

    char key[16];
    while (1) {
        // Check for swipe up to exit
        TouchDir dir = GetTouchDir();
        if (dir == TouchUp) {
            printf("Swipe up detected, exiting note app...\n");
            list_save();
            break;
        }
        
        TouchPoint touch_pos = Get_TouchPosition();
        // Scale touch coordinates to match LCD resolution
        ts_x = touch_pos.x * 800 / 1024;
        ts_y = touch_pos.y * 480 / 600;

        if (!is_valid_touch(ts_x, ts_y)) continue;
        if (!get_key(ts_x, ts_y, key)) continue;

        // ======================== SV = 退出 ========================
        if (!strcmp(key,"SV")){
            list_save();   // 先保存
            break;         // 退出循环 = 退出记事本
        }

        if (strlen(key) == 1) {
            char c = key[0];
            if (caps_lock && c>='a'&&c<='z') c -= 32;
            list_insert(c);
        } else if (!strcmp(key,"<-"))  list_del();
        else if (!strcmp(key,"CLR")) list_clear();
        else if (!strcmp(key,"CAP")) caps_lock = !caps_lock;
        else if (!strcmp(key,"LEFT"))cur_left();
        else if (!strcmp(key,"RIGHT"))cur_right();
        else if (!strcmp(key,"UP"))  cur_up();
        else if (!strcmp(key,"DOWN"))cur_down();

        update_edit();
        usleep(50000);
    }

    // 退出前清理
    list_clear();
    // Do not uninitialize font or close LCD - these are managed by main()
}

// ======================== 主函数（外部调用）==============================
// int main() {
//     note_app();

//     // 退出记事本后，回到桌面
//     Clean_Area(0,0,LCD_W,LCD_H,0x000000);
//     return 0;
// }