#pragma once
#ifndef OOP_ASSIGN3_OBSTACLES_GAME_H
#define OOP_ASSIGN3_OBSTACLES_GAME_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// 6x6 board for Obstacles Tic-Tac-Toe (spawns two '#' obstacles every round)
class ObstaclesBoard : public bgf::Board<char>
{
private:
    void place_obstacles();
public:
    ObstaclesBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
// Console UI for setting up players and reading Obstacles Tic-Tac-Toe moves
class ObstaclesConsoleUI : public bgf::ConsoleUI<char>
{
private:
    std::shared_ptr<bgf::Player<char>> make_player(std::string label, char symbol);
public:
    ObstaclesConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
#endif //OOP_ASSIGN3_OBSTACLES_GAME_H
