#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class MemoryBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char HIDDEN_MARK = '*';

    std::array<std::array<char, 3>, 3> hidden_board{};
    std::array<std::array<bool, 3>, 3> revealed{};

    bool has_three_in_row(char sym) const;

public:
    MemoryBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    char get_hidden_cell(int x, int y) const;
    bool is_cell_occupied(int x, int y) const;
};

class MemorySmartPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(MemoryBoard& sim, int depth, int alpha, int beta, bool maximizing) const;

public:
    MemorySmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class MemoryConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
