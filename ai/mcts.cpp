#include "mcts.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <utility>

namespace {
    // This simply plays a move in the current GameState, and verifies it actually played
    // not sure if actually needed, depends on what happens if someone plays an illegal move
    void apply_replay(GameState& game, const Move& move) {
        const bool applied = game.play(move);
        (void)applied;  // keeps Release builds warning-free when NDEBUG removes assert
        assert(applied && "replayed MCTS move must be legal in the current GameState");
    }
} 

MCTS::MCTS(GameState root_game, Player& player, double exploration)
    : root_game_(std::move(root_game)),
      root_(std::make_unique<Node>()),
      player_(player),
      exploration_(exploration)
      {
    const Stone root_player = root_game_.turn();

    // The root has no move. Giving it the opponent's perspective makes the
    // flip in backpropagate() uniform at every level:
    // root = opponent of side to move, children = side to move, etc.
    // The root's own W is not used for selection; only its children's are.
    root_->perspective = opponent(root_player);

    // The legality of moves is treated by GameState
    root_->unexpanded = root_game_.legal_moves();
}

void MCTS::run(std::size_t iterations) {
    for (std::size_t i = 0; i < iterations; ++i) step();
}

const Node& MCTS::root() const {
    return *root_;
}

// in the case of a tie, keep the one with the most wins, last case keeps the first encountered
// if needed more tie breaker aspects can be introduced to reduce bias towars the first encontered
const Node* MCTS::best_child() const {
    const Node* best = nullptr;
    for (const auto& child : root_->children) {
        if (best == nullptr || child->visits > best->visits || 
            (child->visits = best->visits && child->wins > best->wins)
        ) best = child.get();
    }
    return best;
}

double MCTS::uct(const Node& child, std::uint64_t parent_visits) const {
    // n > 0 at this point
    const double n = static_cast<double>(child.visits);
    
    // child.wins counts wins for the player who made the move into child,
    // i.e. the player to move at parent. UCT at parent therefore needs this
    // value directly, with no sign flip.
    const double exploitation = child.wins / n;

    // make 'parent' at least 1 so log(0) doesn't happen 
    const double parent = static_cast<double>(
        std::max<std::uint64_t>(std::uint64_t{1}, parent_visits));

    // Exploration shrinks as this child gets more visits, and grows slowly as
    // the parent gets more visits.
    const double exploration_term = exploration_ * std::sqrt(std::log(parent) / n);
    return exploitation + exploration_term;
}
//selects the 'best' children using uct as a score
Node* MCTS::select(Node& node) const {
    Node* best = nullptr;
    double best_value = -std::numeric_limits<double>::infinity();

    for (auto& child : node.children) {
        // an unvisited child has maximum priority, so it gets returned immediately
        // also prevents n== 0 case in uct calculation
        // with current design should not happen since nodes are backpropagated (thus visited) immediately
        if (child->visits == 0) return child.get();

        const double value = uct(*child, node.visits);
        if (value > best_value) {
            best_value = value;
            best = child.get();
        }
    }
    return best;
}

Node* MCTS::expand(Node& node, GameState& game) {
    if (node.unexpanded.empty()) return &node;
    //The current implementation of gameState guarantees that pass is the first element
    //of legal_moves, so here it is processed last
    const Move m = node.unexpanded.back();
    node.unexpanded.pop_back();

    // Capture the player BEFORE play() flips GameState's turn. Move itself has
    // no Stone field, so this is the only reliable source of the player.
    const Stone player = game.turn();

    auto child = std::make_unique<Node>();
    child->move = m;
    child->perspective = player;

    // Raw parent pointer stays valid when `children` reallocates: the vector
    // moves unique_ptr objects, not the Node objects they own.
    child->parent = &node;

    apply_replay(game, m);

    // `game` now describes the child's position, so its legal moves belong to
    // the child. Nodes intentionally do not store full GameStates; each step
    // replays a fresh copy from root_game_ instead.
    child->unexpanded = game.legal_moves();

    Node* ptr = child.get();
    node.children.push_back(std::move(child));
    return ptr;
}

Stone MCTS::simulate(GameState game) {
    const int size = game.board().size();
    const std::size_t max_steps =
        static_cast<std::size_t>(size) * static_cast<std::size_t>(size) + 2;
    std::size_t steps = 0;

    while (!game.is_game_over() && steps < max_steps) {
        steps++;
        game.play(player_.select_move(game));
    }

    return game.winner();
}

void MCTS::backpropagate(Node* node, Stone winner) {
    bool reward = (winner == node->perspective);

    for (Node* n = node; n != nullptr; n = n->parent) {
        ++n->visits;
        n->wins += reward ? 1.0 : 0.0;

        // Go is zero-sum and turns alternate. GameState::play() flips the turn
        // even on a pass, so perspectives alternate uniformly up the path and
        // a single boolean flip is enough at every level.
        reward = !reward;
    }
}

void MCTS::step() {
    // Fresh copy per iteration: replaying the selected path is (supposably) cheaper in
    // memory than storing a GameState snapshot in every node.
    GameState game = root_game_;
    Node* node = root_.get();

    // Traverses to a node with unexpanded moves and with children, by selecting the best children
    // while traversing brings game to the state of that node by playing the moves step by step
    // The loop stops when either:
    //  - unexpanded is non-empty → we found a leaf that still has moves to try, or
    //  - children is empty → the node is terminal/unexpanded, so there is nothing to descend into.
    while (node->unexpanded.empty() && !node->children.empty()) {
        node = select(*node);
        apply_replay(game, node->move);
    }

    // Expansion adds at most one child per iteration. If there is nothing to
    // expand, expand() returns the same terminal node.
    node = expand(*node, game);

    // Simulation produces the result consumed by backpropagation.
    const Stone winner = simulate(game);

    backpropagate(node, winner);
}
