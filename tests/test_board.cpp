#include "doctest.h"
#include "board/board.h"

#include <stdexcept>

TEST_SUITE("board") {
    TEST_CASE("Test board initialization") {
        Board b;

        REQUIRE(b.size() == 9);

        for (int i = 0; i < b.size(); i++) {
            for (int j = 0; j < b.size(); j++) {
                // this is fine, but funny. because i use the function before explicitly validating
                CHECK(!b.at(i,j).has_value());
            }
        }
    }

    TEST_CASE("Test placing a stone related") {
        Board b;

        // using 2,5 instead of a simple 0,0 for also testing a (possible) bug swapping the row with col

        CHECK(b.place(2, 5, Stone::Black) == true);
        CHECK(b.at(2, 5) == Stone::Black);
        CHECK(b.place(2, 5, Stone::White) == false);
        CHECK(b.at(2, 5) == Stone:: Black);

        b.remove(2, 5);
        CHECK_FALSE(b.at(2, 5).has_value());
        CHECK(b.place(2, 5, Stone::White) == true);

    }

    TEST_CASE("Test using an invalid (e.g. out of bound, used...) position") {
        Board b;

        CHECK_THROWS_AS(b.at(-1, 0), std::out_of_range);

        CHECK_FALSE(b.place(-1, 0, Stone::White));
        CHECK_FALSE(b.place(0, 9, Stone::White));

        CHECK_NOTHROW(b.remove(-1, 0));
        CHECK_NOTHROW(b.remove(0, 0));
    }

    TEST_CASE("Test in_bounds") {
        Board b;

        CHECK(b.in_bounds(0, 0));
        CHECK(b.in_bounds(8, 8));

        CHECK_FALSE(b.in_bounds(-1, 0));
        CHECK_FALSE(b.in_bounds(0, 9));
        CHECK_FALSE(b.in_bounds(9, 0));
    }

    TEST_CASE("Test board copy") {
        Board b;
        Board copy = b;

        copy.place(3, 4, Stone::Black);

        REQUIRE(copy.at(3, 4) == Stone::Black);
        CHECK_FALSE(b.at(3, 4) == Stone::Black);
    }
    TEST_CASE("Test analyze_group and count_liberties") {
        Board b;

        // Isolated stone in the middle: 4 distinct liberties.
        REQUIRE(b.place(4, 4, Stone::Black));
        GroupInfo g = b.analyze_group(4, 4);

        REQUIRE(g.stones.size() == 1);
        CHECK(g.stones[0] == std::pair<int,int>{4, 4});
        CHECK(g.liberties == 4);
        CHECK(b.count_liberties(4, 4) == 4);

        // Connected horizontal group (4,4)-(4,5):
        // liberties = (3,4),(5,4),(4,3),(3,5),(5,5),(4,6) = 6.
        REQUIRE(b.place(4, 5, Stone::Black));
        GroupInfo g2 = b.analyze_group(4, 5);
        CHECK(g2.stones.size() == 2);
        CHECK(g2.liberties == 6);

        // Opposite colour next to the group is NOT a liberty,
        // and is NOT part of the group.
        REQUIRE(b.place(3, 4, Stone::White));
        GroupInfo g3 = b.analyze_group(4, 4);
        CHECK(g3.stones.size() == 2);
        CHECK(g3.liberties == 5); // previous 6 minus occupied (3,4)
    }
}
