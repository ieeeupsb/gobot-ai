#ifndef PLAYER
#define PLAYER

#include "engine/game_state.h"
#include "engine/move.h"

class Player {
    public:
        virtual ~Player() = default;
        [[nodiscard]] virtual Move select_move(const GameState& state) = 0;
};

#endif
