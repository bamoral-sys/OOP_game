#include "../headers/SaveCodec.h"
#include "../headers/AbilityFactory.h"
#include "../headers/SaveValidation.h"
#include "../headers/SlowStatus.h"
#include "../headers/OverloadStatus.h"
#include "../headers/BurnStatus.h"
#include "../headers/ShieldStatus.h"
#include "../headers/ItemDropStatus.h"
#include <algorithm>
#include <sstream>
#include <set>

using json = nlohmann::json;
using SaveValidation::number;
using SaveValidation::require;

namespace {
json positionData(Position position) { return {{"x", position.x()}, {"y", position.y()}}; }
Position readPosition(const json& data, const Field& field) {
    return Position(number(data, "x", 0, field.width() - 1), number(data, "y", 0, field.height() - 1));
}
json itemData(const Item& item) {
    return {{"type", static_cast<int>(item.type)}, {"amount", item.amount}, {"duration", item.duration}};
}
Item readItem(const json& data) {
    Item item{static_cast<ItemType>(number(data, "type", 0, 2)), number(data, "amount", 1, 100000000),
        number(data, "duration", 0, 1000000)};
    require(item.isValid(), "Invalid item");
    return item;
}
json specData(const StatusSpec& spec) {
    json data{{"type", static_cast<int>(spec.type)}, {"amount", spec.amount}, {"damage", spec.damage}, {"item", nullptr}};
    if (spec.item) data["item"] = itemData(*spec.item);
    return data;
}
StatusSpec readSpec(const json& data) {
    StatusSpec spec{static_cast<StatusTypes>(number(data, "type", 0, 4)), number(data, "amount", 0, 100000000), {},
        number(data, "damage", 0, 100000000)};
    if (!data.at("item").is_null()) spec.item = readItem(data.at("item"));
    require(spec.isValid(), "Invalid status specification");
    return spec;
}
std::string randomData(const std::mt19937& generator) {
    std::ostringstream stream;
    stream << generator;
    return stream.str();
}
void readRandom(const json& data, std::mt19937& generator) {
    std::istringstream stream(data.get<std::string>());
    require(static_cast<bool>(stream >> generator), "Invalid random generator");
    stream >> std::ws;
    require(stream.eof(), "Trailing random generator data");
}
}

json SaveCodec::encodeStatus(const IStatus& status) {
    json data{{"type", static_cast<int>(status.type())}};
    switch (status.type()) {
    case StatusTypes::Slow: data["turns"] = static_cast<const SlowStatus&>(status).turns_; break;
    case StatusTypes::Fire: {
        const auto& burn = static_cast<const BurnStatus&>(status);
        data["turns"] = burn.turns_;
        data["damage"] = burn.damage_;
        break;
    }
    case StatusTypes::Shield: data["capacity"] = static_cast<const ShieldStatus&>(status).capacity_; break;
    case StatusTypes::Overload: data["consumed"] = static_cast<const OverloadStatus&>(status).consumed_; break;
    case StatusTypes::ItemDrop: {
        const auto& drop = static_cast<const ItemDropStatus&>(status);
        data["item"] = itemData(drop.item_);
        data["consumed"] = drop.consumed_;
        break;
    }
    }
    return data;
}

std::unique_ptr<IStatus> SaveCodec::decodeStatus(const json& data) {
    const auto type = static_cast<StatusTypes>(number(data, "type", 0, 4));
    switch (type) {
    case StatusTypes::Slow: {
        auto status = std::make_unique<SlowStatus>(1);
        status->turns_ = number(data, "turns", 0, 1000000);
        return status;
    }
    case StatusTypes::Fire: {
        auto status = std::make_unique<BurnStatus>(1, number(data, "damage", 1, 100000000));
        status->turns_ = number(data, "turns", 0, 1000000);
        return status;
    }
    case StatusTypes::Shield: {
        auto status = std::make_unique<ShieldStatus>(1);
        status->capacity_ = number(data, "capacity", 0, 100000000);
        return status;
    }
    case StatusTypes::Overload: {
        auto status = std::make_unique<OverloadStatus>();
        status->consumed_ = data.at("consumed").get<bool>();
        return status;
    }
    case StatusTypes::ItemDrop: {
        auto status = std::make_unique<ItemDropStatus>(readItem(data.at("item")));
        status->consumed_ = data.at("consumed").get<bool>();
        return status;
    }
    }
    throw std::runtime_error("Invalid status type");
}

json SaveCodec::encodeRobot(const Robot& robot) {
    json data{{"team", static_cast<int>(robot.team_)}, {"rank", robot.rank_}, {"vision", robot.visionDistance_},
        {"health", robot.health_}, {"energy", robot.energy_}, {"experience", robot.experience_},
        {"stands", robot.howLongStands_}, {"slowed", robot.movementSlowed_},
        {"attackBonus", robot.attackBonus_}, {"bonusTurns", robot.attackBonusTurns_},
        {"stats", json::array()}, {"abilities", json::array()}, {"statuses", json::array()}, {"inventory", nullptr}};
    for (const auto& stats : robot.stats_) {
        data["stats"].push_back({{"health", stats.maxHealth}, {"energy", stats.maxEnergy}, {"attack", stats.attack},
            {"speed", stats.speed}, {"experience", stats.experienceToNextRank}});
    }
    for (const auto& ability : robot.abilities_)
        data["abilities"].push_back({{"type", static_cast<int>(ability->type())}, {"upgrades", ability->upgrades()}});
    for (const auto& status : robot.statuses_) data["statuses"].push_back(encodeStatus(*status));
    if (robot.inventory_) {
        data["inventory"] = json::array();
        for (std::size_t i = 0; i < robot.inventory_->size(); ++i) data["inventory"].push_back(itemData(robot.inventory_->at(i)));
    }
    return data;
}

Robot SaveCodec::decodeRobot(const json& data, const Config& config) {
    const auto& profile = data.at("stats");
    require(profile.is_array() && !profile.empty() && profile.size() <= 1000, "Invalid stats profile");
    std::vector<RankStats> stats;
    for (const auto& entry : profile) {
        stats.push_back({number(entry, "health", 1, 100000000), number(entry, "energy", 1, 100000000),
            number(entry, "attack", 1, 100000000), number(entry, "speed", 1, 1000), number(entry, "experience", 0, 100000000)});
        const bool last = stats.size() == profile.size();
        require(last ? stats.back().experienceToNextRank == 0 : stats.back().experienceToNextRank > 0, "Invalid rank experience");
        if (stats.size() > 1) require(stats.back().maxHealth >= stats[stats.size()-2].maxHealth
            && stats.back().maxEnergy >= stats[stats.size()-2].maxEnergy, "Decreasing rank statistics");
    }
    Robot robot(static_cast<Team>(number(data, "team", 0, 1)), number(data, "rank", 1, static_cast<int>(stats.size())),
        stats, number(data, "vision", 0, 1000));
    robot.health_ = number(data, "health", 0, robot.maxHealth_);
    robot.energy_ = number(data, "energy", 0, robot.maxEnergy_);
    robot.experience_ = number(data, "experience", 0, std::max(0, robot.experienceToNextRank_ - 1));
    robot.howLongStands_ = number(data, "stands", 0, 3);
    robot.movementSlowed_ = data.at("slowed").get<bool>();
    robot.attackBonus_ = number(data, "attackBonus", 0, 100000000);
    robot.attackBonusTurns_ = number(data, "bonusTurns", 0, 1000000);
    require((robot.attackBonus_ == 0) == (robot.attackBonusTurns_ == 0), "Invalid temporary attack bonus");
    const auto& abilities = data.at("abilities");
    require(abilities.is_array() && abilities.size() <= 4, "Invalid abilities");
    std::set<int> types;
    for (const auto& entry : abilities) {
        int type = number(entry, "type", 0, 3);
        require(types.insert(type).second, "Duplicate ability");
        auto ability = makeAbility(static_cast<AbilityType>(type), config.getAbilities());
        const int upgrades = number(entry, "upgrades", 0, 1000);
        for (int i = 0; i < upgrades; ++i) ability->applyUpgrade();
        robot.addAbility(std::move(ability));
    }
    const auto& statuses = data.at("statuses");
    require(statuses.is_array() && statuses.size() <= 100, "Invalid statuses");
    // Expired statuses can legitimately remain until the end of the current turn.
    for (const auto& entry : statuses) robot.statuses_.push_back(decodeStatus(entry));
    if (!data.at("inventory").is_null()) {
        const auto& inventory = data.at("inventory");
        require(inventory.is_array() && inventory.size() <= 100000, "Invalid inventory");
        robot.enableInventory();
        for (const auto& entry : inventory) require(robot.addItem(readItem(entry)), "Cannot restore item");
    }
    return robot;
}

json SaveCodec::encodeBattle(const Battle& battle) {
    const auto& state = battle.state_;
    json data{{"energyPerTurn", battle.energyPerTurn_}, {"rewardedRank", battle.lastRewardedRank_},
        {"generator", randomData(battle.generator_)}, {"statusGenerator", randomData(state.statusGenerator_)},
        {"experiencePerKill", state.experiencePerKill_}, {"player", state.playerId()}, {"nextId", state.nextRobotId_},
        {"width", state.field_.width_}, {"height", state.field_.height_}, {"knownWalls", state.knownWalls_},
        {"cells", json::array()}, {"robots", json::array()}, {"factories", json::array()}};
    for (int y = 0; y < state.field_.height(); ++y) {
        for (int x = 0; x < state.field_.width(); ++x) {
            const auto& cell = state.field_.cellAt(Position(x,y));
            json entry{{"type", static_cast<int>(cell.type())}, {"statuses", json::array()}};
            for (const auto& spec : cell.statuses()) entry["statuses"].push_back(specData(spec));
            data["cells"].push_back(entry);
        }
    }
    for (const auto& entry : state.robots_)
        data["robots"].push_back({{"id", entry.first}, {"position", positionData(entry.second.second)}, {"robot", encodeRobot(entry.second.first)}});
    for (const auto& entry : state.factories_) {
        const auto& f = entry.first;
        data["factories"].push_back({{"position", positionData(entry.second)}, {"health", f.health_}, {"maxHealth", f.maxHealth_},
            {"ticks", f.ticksToSpawn_}, {"elapsed", f.elapsedTicks_}, {"size", f.size_}, {"rank", f.robotRank_},
            {"profile", static_cast<int>(f.type_)}, {"team", static_cast<int>(f.team_)}});
    }
    return data;
}

Battle SaveCodec::decodeBattle(const json& data, const Config& config) {
    Field_config dimensions{};
    dimensions.field_width = number(data, "width", 3, 200);
    dimensions.field_height = number(data, "height", 3, 200);
    dimensions.field_min_width = dimensions.field_min_height = 3;
    dimensions.field_max_width = dimensions.field_max_height = 200;
    Field field(dimensions);
    const auto& cells = data.at("cells");
    require(cells.is_array() && cells.size() == static_cast<std::size_t>(field.width()) * field.height(), "Invalid cell count");
    for (int y = 0; y < field.height(); ++y) {
        for (int x = 0; x < field.width(); ++x) {
            const auto& entry = cells.at(y * field.width() + x);
            auto& cell = field.cellAt(Position(x,y));
            cell = Cell(static_cast<CellType>(number(entry, "type", 0, 4)));
            require(entry.at("statuses").is_array() && entry.at("statuses").size() <= 5, "Invalid cell statuses");
            for (const auto& spec : entry.at("statuses")) require(cell.addStatus(readSpec(spec)), "Duplicate cell status");
        }
    }
    GameState state(std::move(field), number(data, "experiencePerKill", 0, 100000000));
    readRandom(data.at("statusGenerator"), state.statusGenerator_);
    const auto& robots = data.at("robots");
    require(robots.is_array() && !robots.empty() && robots.size() <= 100000, "Invalid robot count");
    for (const auto& entry : robots) {
        const auto id = static_cast<RobotId>(number(entry, "id", 0, 1000000000));
        const auto position = readPosition(entry.at("position"), state.field());
        auto robot = decodeRobot(entry.at("robot"), config);
        require(state.field().isPassable(position), "Robot inside wall");
        require(!robot.isAlive() || !state.robotAt(position), "Overlapping robots");
        require(state.robots_.emplace(id, std::make_pair(std::move(robot), position)).second, "Duplicate robot ID");
    }
    state.nextRobotId_ = static_cast<RobotId>(number(data, "nextId", 1, 1000000001));
    require(state.nextRobotId_ > state.robots_.rbegin()->first, "Invalid next robot ID");
    const auto playerId = static_cast<RobotId>(number(data, "player", 0, 1000000000));
    require(state.robots_.count(playerId) != 0, "Missing player");
    require(state.robot(playerId).isAlive() && state.robot(playerId).team() == Team::Allies && state.robot(playerId).inventory(), "Invalid player");
    state.playerId_ = playerId;
    const auto& factories = data.at("factories");
    require(factories.is_array() && factories.size() <= 40000, "Invalid factories");
    for (const auto& entry : factories) {
        const int maxHealth = number(entry, "maxHealth", 1, 100000000);
        const int ticks = number(entry, "ticks", 1, 1000000);
        const auto profile = static_cast<StatsType>(number(entry, "profile", 0, 1));
        Factory factory(maxHealth, ticks, number(entry, "size", 1, 200),
            number(entry, "rank", 1, static_cast<int>(config.getStats(profile).size())), profile,
            static_cast<Team>(number(entry, "team", 0, 1)));
        factory.health_ = number(entry, "health", 0, maxHealth);
        factory.elapsedTicks_ = number(entry, "elapsed", 0, ticks - 1);
        const auto position = readPosition(entry.at("position"), state.field());
        require(position.x() + factory.size() <= state.field().width() && position.y() + factory.size() <= state.field().height(), "Factory outside map");
        if (factory.isAlive()) state.addFactory(std::move(factory), position);
        else state.factories_.emplace_back(std::move(factory), position);
    }
    const auto& walls = data.at("knownWalls");
    require(walls.is_array() && walls.size() == cells.size(), "Invalid visibility map");
    state.knownWalls_ = walls.get<std::vector<bool>>();
    for (int y = 0; y < state.field().height(); ++y) {
        for (int x = 0; x < state.field().width(); ++x) {
            Position position(x,y);
            require(!state.isWallKnown(position) || !state.field().isPassable(position), "Known wall is passable");
        }
    }
    Battle battle(std::move(state), number(data, "energyPerTurn", 0, 100000000), 0, config.getAbilities());
    battle.lastRewardedRank_ = number(data, "rewardedRank", 1, battle.state_.robot(playerId).rank());
    readRandom(data.at("generator"), battle.generator_);
    return battle;
}
