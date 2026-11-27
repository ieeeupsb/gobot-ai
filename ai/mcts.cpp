#include "mcts.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <utility>

namespace {
    // Nodes store moves, not colours. The mover is whatever GameState::turn() was
    // immediately before the move was applied, so replaying a path must happen in
    // exactly the same order in which expansion created it.
    void apply_replay(GameState& game, const Move& move) {
        const bool applied = game.play(move);
        (void)applied;  // keeps Release builds warning-free when NDEBUG removes assert
        assert(applied && "replayed MCTS move must be legal in the current GameState");
    }
}  // namespace

MCTS::MCTS(GameState root_game, double exploration, std::uint32_t seed)
    : root_game_(std::move(root_game)),
      root_(std::make_unique<Node>()),
      exploration_(exploration),
      rng_(seed) {
    const Stone root_player = root_game_.turn();

    // The root has no move. Giving it the opponent's perspective makes the
    // flip in backpropagate() uniform at every level:
    // root = opponent of side to move, children = side to move, etc.
    // The root's own W is not used for selection; only its children's are.
    root_->perspective = opponent(root_player);

    // Legality (bounds, ko, pass, game-over) belongs to GameState, not to the
    // tree. These moves are consumed lazily by expand().
    root_->unexpanded = root_game_.legal_moves();
}

void MCTS::run(std::size_t iterations) {
    for (std::size_t i = 0; i < iterations; ++i) step();
}

const Node& MCTS::root() const {
    return *root_;
}

const Node* MCTS::best_child() const {
    const Node* best = nullptr;
    for (const auto& child : root_->children) {
        if (best == nullptr || child->visits > best->visits) best = child.get();
    }
    return best;
}

double MCTS::uct(const Node& child, std::uint64_t parent_visits) const {
    // select() returns unvisited children before calling this, so n > 0.
    // Dividing by n == 0 is the "infinite exploration" case handled there.
    const double n = static_cast<double>(child.visits);

    // child.wins counts wins for the player who made the move into child,
    // i.e. the player to move at parent. UCT at parent therefore needs this
    // value directly, with no sign flip.
    const double exploitation = child.wins / n;

    // Clamp to 1 so log(0) cannot occur. In practice select() is only called
    // on nodes with at least one visit, but the clamp makes the formula safe.
    const double parent = static_cast<double>(
        std::max<std::uint64_t>(std::uint64_t{1}, parent_visits));

    // Exploration shrinks as this child gets more visits, and grows slowly as
    // the parent gets more visits.
    const double exploration_term = exploration_ * std::sqrt(std::log(parent) / n);
    return exploitation + exploration_term;
}

Node* MCTS::select(Node& node) const {
    Node* best = nullptr;
    double best_value = -std::numeric_limits<double>::infinity();

    for (auto& child : node.children) {
        // UCT divides by child.visits. Mathematically an unvisited child has
        // an infinite exploration bonus, so return it before computing UCT.
        // With this step() design a child is backpropagated in the same
        // iteration it is created, so this is mostly a defensive guard.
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

    const Move m = node.unexpanded.back();
    node.unexpanded.pop_back();

    // Capture the mover BEFORE play() flips GameState's turn. Move itself has
    // no Stone field, so this is the only reliable source of perspective.
    const Stone mover = game.turn();

    auto child = std::make_unique<Node>();
    child->move = m;
    child->perspective = mover;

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

    while (!game.is_game_over() && steps++ < max_steps) {
        // The playout policy is deliberately not implemented here: choosing
        // the next move is a game/AI-layer decision, not a tree concern.
        // When that policy exists it should ask GameState for legal moves and
        // apply them here, e.g.:
        //
        // const std::vector<Move> moves = game.legal_moves();
        // if (moves.empty()) break;
        // game.play(moves[dist(rng_)]);
        //
        // Until then the loop only bounds the number of steps, and the result
        // is supplied by GameState::winner().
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
    // Fresh copy per iteration: replaying the selected path is cheaper in
    // memory than storing a GameState snapshot in every node.
    GameState game = root_game_;
    Node* node = root_.get();

    // Selection stops at the first node that still has unexpanded moves.
    // Those moves were generated from that node's position when it was
    // expanded, so replaying them in order keeps game and node in sync.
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
