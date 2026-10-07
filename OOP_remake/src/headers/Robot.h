#ifndef OOP_ROBOT_H
#define OOP_ROBOT_H

#include "GameTypes.h"
#include "RankStats.h"

#include <vector>


class Robot {
public:
	Robot(Team team, int rank, const std::vector<RankStats>& stats,
		int visionDistance = 5);

	int visionDistance() const { return visionDistance_; }
	Team team() const { return team_; };
	int health() const { return health_; };
	int maxHealth() const { return maxHealth_; };
	int attack() const { return attack_; };
	int speed() const { return statsForRank(rank_).speed; }
	int energy() const { return energy_; };
	int maxEnergy() const { return maxEnergy_; };
	int experience() const { return experience_; };
	int experienceToNextRank() const { return experienceToNextRank_; };
	int rank() const { return rank_; };
	int howLongStands() const { return howLongStands_; };

	bool needHeal() const { return health() != maxHealth(); };
	bool isAlive() const { return health() != 0; };
	bool isEnemyOf(const Robot& other) const { return team() != other.team(); };

	void takeDamage(int amount);
	void heal(int amount);
	bool spendEnergy(int amount);
	void restoreEnergy(int amount);
	void gainExperience(int amount);
	void resetHowLongStands() { howLongStands_ = 0; };
	void addHowLongStands() { howLongStands_++; };

	InteractionResult interactWith(Robot& other);

private:
	const RankStats& statsForRank(int rank) const;

	void set_team(Team team);
	void set_max_health(int maxHealth);
	void set_max_energy(int maxEnergy);
	void set_experience_to_next(int experienceToNext);
	void set_attack(int attack);

	int visionDistance_;
	int howLongStands_ = 0;
	Team team_;
	int health_;
	int maxHealth_;
	int attack_;
	int energy_;
	int maxEnergy_;
	int experience_;
	int experienceToNextRank_;
	int rank_;
	std::vector<RankStats> stats_;
};

#endif // !OOP_ROBOT_H
