#pragma once
#include "BoardGame_Framework.h"
#include <memory>
#include <vector>
#include <array>
#include <optional>
#include <string>

class MisereBoard : public bgf::Board<char> {
public:
    MisereBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    bool has_three(char symbol) const;
};

class MisereSmartPlayer : public bgf::Player<char> {
public:
    MisereSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
    bool would_lose(int x, int y, char symbol) const;
};

class MisereUI : public bgf::ConsoleUI<char> {
public:
    MisereUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
