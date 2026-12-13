#pragma once
#include "BoardGame_Framework.h"
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <array>
#include <unordered_set>

class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::shared_ptr<const std::unordered_set<std::string>> dict;

public:
    bool has_word() const;
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    explicit WordBoard(std::shared_ptr<const std::unordered_set<std::string>> dictionary);
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordSmartPlayer : public bgf::Player<char> {
public:
    WordSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<const std::unordered_set<std::string>> dict;

public:
    explicit WordConsoleUI(std::shared_ptr<const std::unordered_set<std::string>> dictionary);
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};