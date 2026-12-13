#ifndef OOP_CONSOLE_RENDERER_TPP
#define OOP_CONSOLE_RENDERER_TPP
#include "../headers/ConsoleRenderer.h"

template<class Palette>
ConsoleRenderer<Palette>::ConsoleRenderer(const Config& config) : RendererCore(Palette::styles(config),
        config.controls().at("up") + "/" + config.controls().at("left") + "/" + config.controls().at("down") + "/" + config.controls().at("right") + " move | " + config.controls().at("wait") + " wait",
        config.controls().at("save") + " save | " + config.controls().at("load") + " load | " + config.controls().at("menu") + " menu") {}

#endif // OOP_CONSOLE_RENDERER_TPP
