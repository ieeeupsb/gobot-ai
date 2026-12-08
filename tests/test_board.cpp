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
}
