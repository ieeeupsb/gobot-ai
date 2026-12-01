#include <cstdio>
#include <iostream>

#include "board/board.h"
#include "board/stone.h"
#include "engine/game_state.h"
#include "ai/mcts.h"
#include "ai/random_player.h"
int main(void) {
    Board b = Board();
    GameState g = GameState();
    RandomPlayer p = RandomPlayer(42); 
    MCTS m = MCTS(g, p);
    m.run(1000);
    const Node* bestChild = m.best_child();
    
    std::cout << b.to_string() << std::endl;
    std::cout << "size: " << b.size() << " total places: " << b.size()*b.size() << '\n';

    printf("stone: %c\n", to_char(g.turn()));

    if(bestChild != nullptr) std::cout << bestChild->move.row << ","<< bestChild->move.col <<"\n";
    return 0;
}
