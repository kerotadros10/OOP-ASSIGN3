#pragma once
#include "BoardGame_Framework.h"

class FiveByFiveBoard  : public bgf::Board<char>  {
private:
    static constexpr char BLANK = ' ';
    int x_score = 0;
    int o_score = 0;

    int count_lines(int x, int y, char sym) const;

    public:
    FiveByFiveBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;


};
