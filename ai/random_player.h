#ifndef RANDOM_PLAYER
#define RANDOM_PLAYER

#include <cstdint>
#include <random>
#include "ai/player.h"

class RandomPlayer : public Player {
    public:
        RandomPlayer();
        explicit RandomPlayer(uint32_t seed);

        [[nodiscard]] Move select_move(const GameState& state) override;

    private:
        std::mt19937 rng_;
};

#endif
