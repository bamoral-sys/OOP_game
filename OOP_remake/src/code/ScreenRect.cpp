#include "../headers/ScreenRect.h"

bool ScreenRect::contains(int column, int row) const {
    return width > 0 && height > 0 && column >= x && row >= y
        && static_cast<long long>(column) - x < width
        && static_cast<long long>(row) - y < height;
}
