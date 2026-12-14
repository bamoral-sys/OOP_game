#ifndef OOP_SCREEN_RECT_H
#define OOP_SCREEN_RECT_H

struct ScreenRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    bool contains(int column, int row) const;
};

#endif // OOP_SCREEN_RECT_H
