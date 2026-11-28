#ifndef AI_MCTS
#define AI_MCTS

#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>
#include <vector>

#include "../board/stone.h"
#include "../engine/game_state.h"
#include "../engine/move.h"

struct Node {
    Move move{};

    // Whose wins `wins` counts. For the root this is the opponent of the
    // player to move, so that perspective alternates uniformly down the tree.
    Stone perspective = Stone::Black;

    Node* parent = nullptr;
    std::vector<std::unique_ptr<Node>> children{};
    std::vector<Move> unexpanded{};
    std::uint64_t visits = 0;
    //double is convenient for wins for calculations, and there shouldn't be any problems with precision
    double wins = 0.0;
};

class MCTS {
public:
    // GameState owns the turn; Move deliberately does not carry a colour.
    explicit MCTS(GameState root_game, double exploration = 1.41421356237,
                  std::uint32_t seed = 42);

    void run(std::size_t iterations);

    const Node& root() const;

    // Most-visited direct child of the root, or nullptr if there is none.
    // Ties keep the first child encountered. Const view: callers cannot
    // mutate the tree through the returned pointer.
    const Node* best_child() const;

private:
    GameState root_game_;
    std::unique_ptr<Node> root_;
    double exploration_;
    std::mt19937 rng_;

    double uct(const Node& child, std::uint64_t parent_visits) const;
    Node* select(Node& node) const;
    Node* expand(Node& node, GameState& game);
    Stone simulate(GameState game);
    void backpropagate(Node* node, Stone winner);
    void step();
};

#endif  // AI_MCTS
