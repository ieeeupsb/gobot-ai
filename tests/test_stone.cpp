#include "doctest.h"
#include "board/stone.h"

#include <optional>

TEST_SUITE("stone") {
    TEST_CASE("Test opponent") {
        CHECK(opponent(Stone::Black) == Stone::White);
        CHECK(opponent(Stone::White) == Stone::Black);
    }

    TEST_CASE("Test to_char") {
        CHECK(to_char(Stone::Black) == 'B');
        CHECK(to_char(Stone::White) == 'W');
        CHECK(to_char(std::nullopt) == 'O');
    }
}
