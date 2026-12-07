#include "game_state.h"

#include "board/board.h"
#include "board/stone.h"
#include "engine/move.h"
#include <optional>
#include <vector>

GameState::GameState() {
    board_ = Board();
    turn_ = Stone::Black;
    ko_point_ = std::nullopt;
    consecutive_passes_ = 0;
    komi_ = 6.5;
}

const Board& GameState::board() const {
    return board_;
}

Stone GameState::turn() const {
    return turn_;
}

bool GameState::is_legal(const Move& m) const {
    if (is_game_over()) return false;

    if (m.is_pass) return true;

    if (
        !board_.in_bounds(m.row, m.col) ||
        board_.at(m.row, m.col).has_value() ||
        m == ko_point_
    ) return false;

    //checks if the stone played has any liberties
    bool has_liberty= false;
    int dirs_r[4] = {1,0,-1,0}; 
    int dirs_c[4] = {0,1,0,-1}; 
    for(int i = 0; i < 4; i++){
        //checks if there are any empty space in any of the ortogonal direction
        if(board_.in_bounds(m.row+dirs_r[i], m.col + dirs_c[i]) && 
        (!board_.at(m.row+ dirs_r[i], m.col +dirs_c[i]).has_value() || // the neighbour is either empty or is a stone of the same colour with more than one liberty
        (board_.at(m.row+ dirs_r[i], m.col +dirs_c[i]) == turn_ && count_liberties(board_, m.row + dirs_r[i], m.col + dirs_c[i]) > 1) ) ){
            has_liberty = true;
        }
    }
    
    if(has_liberty) return true;

    //the stone has no liberties, is only valid if one of the outside groups is captured (has 0 liberties after playing the move)
    //Note, even if a neighbour stone is of the same colour, if it has one liberty, it still means the move can be ilegal, playing it reduces liberties, if all other neighours are stones of oppsoite color
    for(int i = 0; i < 4; i++){
        //checks if any opponent group in the ortogonal directions has a single liberty (the move would capture that group since it removes its only liberty)
        if(board_.in_bounds(m.row+dirs_r[i], m.col + dirs_c[i]) &&
        board_.at(m.row+ dirs_r[i], m.col +dirs_c[i]) == opponent(turn_) 
        && count_liberties(board_, m.row + dirs_r[i], m.col + dirs_c[i]) == 1){
            return true;
        }
        //a possible improvement is to not count the liberties of the same group multiple times (multiple neighbours can be in the same group)
    }
    return false;
}

std::vector<Move> GameState::legal_moves() const {
    if (is_game_over()) return {};

    std::vector<Move> moves = {};
    //pass is the first move in the vector moves; 
    moves.push_back(pass());
    for (int row = 0; row < board_.size(); row++) {
        for (int col = 0; col < board_.size(); col++) {
            Move m = {row, col};
            if (is_legal(m)) moves.push_back(m);
        }
    }
    

    return moves;
}

bool GameState::is_game_over() const {
    return consecutive_passes_ >= 2;
}

bool GameState::play(const Move& m) {
    // TODO: add captures
    // this already checks the KO point
    if (!is_legal(m)) return false;

    if (m.is_pass) {
        consecutive_passes_++;
    } else {
        board_.place(m.row, m.col, turn_);
        consecutive_passes_ = 0;
    }

    ko_point_ = std::nullopt;
    turn_ = opponent(turn_);

    return true;
}

int GameState::count_liberties(const Board& b, int row, int col) const {
    //TODO, Issue #10
    return 0;
}

Stone GameState::winner() const {
    //TODO
    return Stone::Black; 
}

