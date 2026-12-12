#include "FourInARow_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

int FourInARowBoard::find_drop_row(int col) const {
    if (col < 0 || col >= columns) return -1;
    for (int r = rows - 1; r >= 0; --r) {
        if (board[r][col] == BLANK) {
            return r;
        }
    }
    return -1;
}

bool FourInARowBoard::check_four_from(int r, int c, int dr, int dc, char sym) const {
    for (int k = 0; k < 4; ++k) {
        int nr = r + k * dr;
        int nc = c + k * dc;
        if (!in_bounds(nr, nc) || board[nr][nc] != sym) {
            return false;
        }
    }
    return true;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = move.get_symbol();

    int drop_row = find_drop_row(col);
    if (drop_row == -1) {
        return false;
    }

    board[drop_row][col] = sym;
    ++n_moves;
    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= columns || n_moves <= 0) {
        return false;
    }

    for (int r = 0; r < rows; ++r) {
        if (board[r][col] != BLANK) {
            board[r][col] = BLANK;
            --n_moves;
            return true;
        }
    }
    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != sym) continue;
            for (const auto& d : dirs) {
                if (check_four_from(r, c, d[0], d[1], sym)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    static constexpr int order[7] = { 3, 2, 4, 1, 5, 0, 6 };

    for (int col : order) {
        int r = find_drop_row(col);
        if (r != -1) {
            moves.emplace_back(r, col, symbol);
        }
    }
    return moves;
}

FourInARowSmartAI::FourInARowSmartAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourInARowSmartAI::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourInARowSmartAI::score_window(const std::array<char, 4>& window, char ai_sym, char opp_sym) const {
    int ai_count = 0;
    int opp_count = 0;
    int empty_count = 0;

    for (char cell : window) {
        if (cell == ai_sym) ++ai_count;
        else if (cell == opp_sym) ++opp_count;
        else ++empty_count;
    }

    if (ai_count == 4) return 100000;
    if (opp_count == 4) return -100000;

    int score = 0;
    if (ai_count == 3 && empty_count == 1) score += 15;
    else if (ai_count == 2 && empty_count == 2) score += 4;

    if (opp_count == 3 && empty_count == 1) score -= 20;
    else if (opp_count == 2 && empty_count == 2) score -= 3;

    return score;
}

int FourInARowSmartAI::evaluate_board(const bgf::Board<char>& board) const {
    const auto& grid = board.get_board_matrix();
    int rows = board.get_rows();
    int cols = board.get_columns();
    char ai_sym = this->symbol;
    char opp_sym = opponent_symbol();

    int score = 0;

    int center_col = cols / 2;
    int center_count = 0;
    for (int r = 0; r < rows; ++r) {
        if (grid[r][center_col] == ai_sym) ++center_count;
    }
    score += center_count * 6;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            std::array<char, 4> w = { grid[r][c], grid[r][c + 1], grid[r][c + 2], grid[r][c + 3] };
            score += score_window(w, ai_sym, opp_sym);
        }
    }

    for (int c = 0; c < cols; ++c) {
        for (int r = 0; r <= rows - 4; ++r) {
            std::array<char, 4> w = { grid[r][c], grid[r + 1][c], grid[r + 2][c], grid[r + 3][c] };
            score += score_window(w, ai_sym, opp_sym);
        }
    }

    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            std::array<char, 4> w = { grid[r][c], grid[r + 1][c + 1], grid[r + 2][c + 2], grid[r + 3][c + 3] };
            score += score_window(w, ai_sym, opp_sym);
        }
    }

    for (int r = 3; r < rows; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            std::array<char, 4> w = { grid[r][c], grid[r - 1][c + 1], grid[r - 2][c + 2], grid[r - 3][c + 3] };
            score += score_window(w, ai_sym, opp_sym);
        }
    }

    return score;
}

int FourInARowSmartAI::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool maximizing) const {
    bgf::Player<char> ai_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(ai_probe)) return 1000000 + depth * 100;
    if (sim_board.is_win(opp_probe)) return -1000000 - depth * 100;
    if (sim_board.is_draw(ai_probe)) return 0;
    if (depth == 0) return evaluate_board(sim_board);

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            int val = minimax(sim_board, depth - 1, alpha, beta, false);
            sim_board.undo_move(move);

            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            int val = minimax(sim_board, depth - 1, alpha, beta, true);
            sim_board.undo_move(move);

            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourInARowSmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    auto moves = sim_board->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = moves.front();
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, MAX_DEPTH - 1, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowSmartAI>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 to 6): ";

    while (!(std::cin >> col) || col < 0 || col > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a column between 0 and 6: ";
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}