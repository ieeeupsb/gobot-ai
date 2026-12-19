#include "board.h"

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <optional>
#include <vector>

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

//is not aware of komi, that is a game_state responsability
std::pair<int,int> Board::scoring() const {
    std::pair<int,int> result;

    const int cells = size_ * size_; 
    std::vector<bool> visited(cells, false);
    const int dr[4] = {1, 0, -1, 0};
    const int dc[4] = {0, 1, 0, -1};

    for (int row = 0; row < size_; ++row) {
        for (int col = 0; col < size_; ++col) {
            const int idx = row *size_ + col;
            const std::optional<Stone> stone = board_[idx]; //could also use at(row,col)

            // A stone is always one point of area for its owner.
            if (stone.has_value()) {
                if (*stone == Stone::Black) ++result.first;
                else ++result.second;
                continue;
            }
            if (visited[idx]) continue;

            // Flood-fill this empty region once, noting which colours border it.
            std::vector<int> region{idx};
            visited[idx] = true;
            int region_size = 0;
            bool borders_black = false;
            bool borders_white = false;

            while (!region.empty()) {
                const int cur = region.back();
                region.pop_back();
                ++region_size;

                const int r = cur / size_;
                const int c = cur % size_;
                for (int i = 0; i < 4; ++i) {
                    const int nr = r + dr[i];
                    const int nc = c + dc[i];
                    if (!in_bounds(nr, nc)) continue;

                    const int nidx =
                        nr * size_ + nc;
                    const std::optional<Stone> neighbour = board_[nidx];
                    if (!neighbour.has_value()) {
                        if (!visited[nidx]) {
                            visited[nidx] = true;
                            region.push_back(nidx);
                        }
                    } else if (*neighbour == Stone::Black) {
                        borders_black = true;
                    } else {
                        borders_white = true;
                    }
                }
            }

            // Only a region bordered exclusively by one colour is territory.
            // Neutral regions (both colours, or neither) award 0 points.
            if (borders_black && !borders_white) result.first += region_size;
            else if (borders_white && !borders_black) result.second += region_size;
        }
    }
    return result;
}