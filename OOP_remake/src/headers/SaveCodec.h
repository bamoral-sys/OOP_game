#ifndef OOP_SAVE_CODEC_H
#define OOP_SAVE_CODEC_H
#include "Battle.h"
#include <nlohmann/json.hpp>

// Restores private entity fields through the declared friendship.
class SaveCodec {
public:
    static nlohmann::json encodeBattle(const Battle& battle);
    static Battle decodeBattle(const nlohmann::json& data, const Config& config);
private:
    static nlohmann::json encodeRobot(const Robot& robot);
    static Robot decodeRobot(const nlohmann::json& data, const Config& config);
    static nlohmann::json encodeStatus(const IStatus& status);
    static std::unique_ptr<IStatus> decodeStatus(const nlohmann::json& data);
};

#endif // OOP_SAVE_CODEC_H
