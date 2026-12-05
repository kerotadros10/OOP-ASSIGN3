#pragma once
#include "BoardGame_Framework.h"
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    bool used[10];
public:
    NumericalBoard();
    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
    bool is_number_used(int n) const;
};

class NumericalUI : public bgf::ConsoleUI<int> {
public:
    NumericalUI();
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
