#include "board.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <optional>
#include <vector>
#include <unordered_set>
#include <stack>

Board::Board() {
    board_.assign(size_ * size_, std::nullopt);
}

std::string Board::to_string() const {
    std::string out = "";
    out += "[\n";
    for (int row = 0; row < size_; row++) {
        std::string line = "  ";
        for (int col = 0; col < size_; col ++) {
            if (col > 0) line += ' ';
            line += to_char(at(row, col));
        }
        line += '\n';
        out += line;
    }
    out += "]";

    return out;
}

void Board::print() const {
    std::cout << to_string() << '\n';
}

int Board::size() const {
    return size_;
}

void Board::set(int row, int col, std::optional<Stone> val) {
    board_[row * size_ + col] = val;
}

std::optional<Stone> Board::at(int row, int col) const {
    if (!in_bounds(row, col)) throw std::out_of_range("Accessing inexistent board intersection");

    return board_[row * size_ + col];
}

bool Board::place(int row, int col, Stone s) {
    if (!in_bounds(row, col)) return false;

    std::optional<Stone> curr = at(row, col);
    if (!curr.has_value()) {
        set(row, col, s);
        return true;
    }

    return false;
}

void Board::remove(int row, int col) {
    if (!in_bounds(row, col)) return;

    std::optional<Stone> st = at(row, col);

    if (st.has_value()) {
        set(row, col, std::nullopt);
    }
}

bool Board::in_bounds(int row, int col) const {
    return (row < size_ && row >= 0) && (col < size_ && col >= 0);
}

GroupInfo Board::analyze_group(int row, int col) const{
    if(!in_bounds(row,col)) return {{}, -1};
    std::optional<Stone> first = at(row, col);
    if(!first.has_value()) return {{}, -1}; 
    std::vector<std::pair<int,int>> stones;
    std::unordered_set<int> visited; 
    //maybe there is a more efficient of counting the liberties
    std::unordered_set<int> liberties; 
    std::stack<int> st; 
    st.push(row * size_ + col);
    visited.insert(row * size_ + col); 
    stones.push_back({row,col});
    int dir_x[4] = {1,0,-1,0};
    int dir_y[4] = {0,1,0,-1};
    while(!st.empty()){
        int cur_r = st.top()/size_;
        int cur_c = st.top()%size_;
        st.pop();
        std::optional<Stone> cur = at(cur_r, cur_c);
        for(int i = 0; i < 4; i++){
            int next_r = cur_r + dir_x[i]; 
            int next_c = cur_c + dir_y[i]; 
            if(!in_bounds(next_r, next_c) || visited.contains(next_r * size_ + next_c)) continue; 
            std::optional<Stone> next = at(next_r, next_c);
            if(!next.has_value()) liberties.insert(next_r * size_ + next_c); 
            else if(next.value() == cur.value()){ //same stone color
                st.push(next_r * size_ + next_c); 
                visited.insert(next_r * size_ + next_c);
                stones.push_back({next_r,next_c});
            }
        }
    }

    return {stones, (int) liberties.size()}; 
}

int Board::count_liberties(int row, int col) const{
    return analyze_group(row,col).liberties; 
}