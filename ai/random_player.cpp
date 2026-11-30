#include "ai/random_player.h"
#include <cassert>
#include <vector>

RandomPlayer::RandomPlayer() : rng_(std::random_device{}()) {}

RandomPlayer::RandomPlayer(uint32_t seed) : rng_(seed) {}

Move RandomPlayer::select_move(const GameState& state) {
    assert(!state.is_game_over() && "select_move called on a terminal state");
    const std::vector<Move> legal = state.legal_moves();

    //filter pass moves so the bot only passes when forced
    std::vector<Move> board_moves;
    board_moves.reserve(legal.size());

    for (const Move& move : legal) {
        if (!move.is_pass) {
            board_moves.push_back(move);
        }
    }

    //pass only when no board moves exist
    if (board_moves.empty()) {
        return pass();
    }

    std::uniform_int_distribution<std::size_t> dist(0, board_moves.size() - 1);
    return board_moves[dist(rng_)];
}
