#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int p1_score = 0;
    int p2_score = 0;
    int current_player_idx = 0;

    struct MoveRecord {
        int x;
        int y;
        char prev_sym;
        int player_idx;
        int gained_points;
    };
    std::vector<MoveRecord> history;

    int count_sus_sequences() const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_p1_score() const { return p1_score; }
    int get_p2_score() const { return p2_score; }
};

class SUSPlayer : public bgf::Player<char> {
private:
    int player_index;

public:
    SUSPlayer(std::string name, char default_symbol, bgf::PlayerType type, int idx);
    int get_player_index() const { return player_index; }
};

class SUSSmartAI : public SUSPlayer {
private:
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta,
        bool maximizing, int ai_idx, int opp_idx) const;

public:
    SUSSmartAI(std::string name, char default_symbol, int idx);

    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};