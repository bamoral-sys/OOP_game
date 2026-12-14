#ifndef OOP_CONSOLE_RENDERER_H
#define OOP_CONSOLE_RENDERER_H
#include "RendererCore.h"
#include "Config.h"

template<class Palette>
class ConsoleRenderer : public RendererCore {
public:
    explicit ConsoleRenderer(const Config& config);
};

#include "../code/ConsoleRenderer.tpp"

#endif // OOP_CONSOLE_RENDERER_H
