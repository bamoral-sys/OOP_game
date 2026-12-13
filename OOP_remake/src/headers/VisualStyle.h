#ifndef OOP_VISUAL_STYLE_H
#define OOP_VISUAL_STYLE_H
#include <array>
#include <map>

struct VisualStyle {
    char symbol = '.';
    short color = 7;
};
using VisualStyles = std::array<std::map<char, VisualStyle>, 4>;

#endif // OOP_VISUAL_STYLE_H
