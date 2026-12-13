#include "FourByFour_Game.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

using namespace std;

// Places 4 alternating X and O tokens on the top and bottom rows
FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    char top_row[4] = { 'O', 'X', 'O', 'X' };
    char bottom_row[4] = { 'X', 'O', 'X', 'O' };

    for (int c = 0; c < 4; ++c) {
        board[0][c] = top_row[c];
        board[3][c] = bottom_row[c];
    }
}

// Moves a player's token one step horizontally or vertically to an empty cell
bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }
    if (board[from_x][from_y] != sym || board[to_x][to_y] != BLANK) {
        return false;
    }

    int dist = abs(to_x - from_x) + abs(to_y - from_y);
    if (dist != 1) {
        return false;
    }

    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = sym;
    ++n_moves;
    return true;
}

// Reverses a token move during Minimax simulation
bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }
    if (board[to_x][to_y] != sym || board[from_x][from_y] != BLANK) {
        return false;
    }

    board[to_x][to_y] = BLANK;
    board[from_x][from_y] = sym;
    --n_moves;
    return true;
}

// Checks for 3 aligned tokens horizontally, vertically, or diagonally
bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    int dr[4] = { 0, 1, 1, 1 };
    int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (int d = 0; d < 4; ++d) {
                if (!in_bounds(r + 2 * dr[d], c + 2 * dc[d])) {
                    continue;
                }
                if (board[r][c] == s &&
                    board[r + dr[d]][c + dc[d]] == s &&
                    board[r + 2 * dr[d]][c + 2 * dc[d]] == s) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) {
        return false;
    }
    return n_moves >= 100 || get_valid_moves(player.get_symbol()).empty();
}

unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return make_unique<FourByFourBoard>(*this);
}

// Returns all legal 1-step orthogonal moves for the given symbol
vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    int dr[4] = { -1, 1, 0, 0 };
    int dc[4] = { 0, 0, -1, 1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) {
                continue;
            }
            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d];
                int nc = c + dc[d];
                if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                    moves.emplace_back(nr, nc, symbol, r, c);
                }
            }
        }
    }
    return moves;
}

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Scores non-terminal board states by counting 2-in-a-row threats and center control
int FourByFourMinimaxPlayer::evaluate_board(const bgf::Board<char>& sim_board) const {
    char me = this->symbol;
    char opp = opponent_symbol();
    int score = 0;

    for (int r = 1; r <= 2; ++r) {
        for (int c = 1; c <= 2; ++c) {
            if (sim_board.get_cell(r, c) == me) score += 2;
            else if (sim_board.get_cell(r, c) == opp) score -= 2;
        }
    }

    int dr[4] = { 0, 1, 1, 1 };
    int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            for (int d = 0; d < 4; ++d) {
                if (!sim_board.in_bounds(r + 2 * dr[d], c + 2 * dc[d])) {
                    continue;
                }

                int my_count = 0, opp_count = 0, empty_count = 0;
                for (int k = 0; k < 3; ++k) {
                    char cell = sim_board.get_cell(r + k * dr[d], c + k * dc[d]);
                    if (cell == me) ++my_count;
                    else if (cell == opp) ++opp_count;
                    else ++empty_count;
                }

                if (my_count == 2 && empty_count == 1) score += 10;
                else if (opp_count == 2 && empty_count == 1) score -= 10;
            }
        }
    }
    return score;
}

//  recursive Minimax search up to MAX_DEPTH
int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100;
    if (depth >= MAX_DEPTH) return evaluate_board(sim_board);

    if (is_maximizing) {
        int best_score = numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move = nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return make_shared<FourByFourMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// Reads source (from_x, from_y) and destination (to_x, to_y) coordinates
optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
         << "), enter from_x from_y and to_x to_y (0 to 3): ";

    while (!(cin >> fx >> fy >> tx >> ty) ||
           fx < 0 || fx > 3 || fy < 0 || fy > 3 ||
           tx < 0 || tx > 3 || ty < 0 || ty > 3) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}
