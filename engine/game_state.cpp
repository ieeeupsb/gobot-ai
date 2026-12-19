#include "game_state.h"

#include "board/board.h"
#include "board/stone.h"
#include "engine/move.h"
#include <optional>
#include <vector>
#include <utility> 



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
    ko_point_ = std::nullopt;
    if (m.is_pass) {
        consecutive_passes_++;
    } else {
        board_.place(m.row, m.col, turn_);
        consecutive_passes_ = 0;
        
        //capturing logic
        int dirs_r[4] = {1,0,-1,0}; 
        int dirs_c[4] = {0,1,0,-1}; 
        int count_captured = 0; 
        Move possible_ko_point = pass(); //initalized just to avoid compiler warnings
        for(int i = 0; i < 4; i++){
            if(board_.in_bounds(m.row+dirs_r[i], m.col + dirs_c[i]) &&
                board_.at(m.row+ dirs_r[i], m.col +dirs_c[i]) == opponent(turn_)){
                    GroupInfo neighbour_group = analyze_group(board_, m.row +dirs_r[i], m.col+ dirs_c[i]); 
                    if(neighbour_group.liberties == 0){ //neighbouring group has 0 liberties
                        for(std::pair<int,int> p : neighbour_group.stones){
                            board_.remove(p.first, p.second); 
                        }
                        count_captured+= neighbour_group.stones.size(); 
                        if(count_captured == 1){
                            possible_ko_point = Move(neighbour_group.stones[0].first,neighbour_group.stones[0].second);
                        }
                    }
            }
        }
        //the ko rule only applys (the repetition of a board states): 
        // - the placed stone is not part of a bigger group
        // - the placed stone has 1 liberties
        // - only one stone was captured by the placed stone
        if(count_captured == 1){
            GroupInfo placed_group = analyze_group(board_, m.row, m.col); 
            if(placed_group.stones.size() == 1 && placed_group.liberties == 1){
                ko_point_ = possible_ko_point;
            }
        }

    }
    

    turn_ = opponent(turn_);

    return true;
}

GroupInfo GameState::analyze_group(const Board& b, int row, int col) const{
    //TODO, Issue #10
    return {{}, 0}; 
}

int GameState::count_liberties(const Board& b, int row, int col) const{
    //TODO, Issue #10
    return 0;
}

Stone GameState::winner() const {
    auto score = board_.scoring(); 
    return static_cast<double>(score.first) > (static_cast<double>(score.second) + komi_) ? Stone::Black : Stone::White; 
}

