#include "SUS_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_sus_sequences() const {
    int count = 0;

    for (int r = 0; r < 3; ++r) {
        if (board[r][0] == 'S' && board[r][1] == 'U' && board[r][2] == 'S') {
            ++count;
        }
    }

    for (int c = 0; c < 3; ++c) {
        if (board[0][c] == 'S' && board[1][c] == 'U' && board[2][c] == 'S') {
            ++count;
        }
    }

    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') {
        ++count;
    }
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') {
        ++count;
    }

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (sym != 'S' && sym != 'U') {
        return false;
    }

    int before = count_sus_sequences();
    board[x][y] = sym;
    ++n_moves;
    int after = count_sus_sequences();
    int gained = std::max(0, after - before);

    int active_idx = current_player_idx;
    if (active_idx == 0) p1_score += gained;
    else p2_score += gained;

    history.push_back({ x, y, BLANK, active_idx, gained });
    current_player_idx = 1 - current_player_idx;
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    (void)move;
    if (history.empty() || n_moves <= 0) {
        return false;
    }

    MoveRecord rec = history.back();
    history.pop_back();

    board[rec.x][rec.y] = rec.prev_sym;
    --n_moves;
    current_player_idx = rec.player_idx;

    if (rec.player_idx == 0) p1_score -= rec.gained_points;
    else p2_score -= rec.gained_points;

    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < rows * columns) {
        return false;
    }

    int idx = 0;
    if (const auto* sp = dynamic_cast<const SUSPlayer*>(&player)) {
        idx = sp->get_player_index();
    }
    else {
        idx = (player.get_symbol() == 'S') ? 0 : 1;
    }

    if (idx == 0) return p1_score > p2_score;
    return p2_score > p1_score;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == rows * columns && p1_score == p2_score;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 2);

    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    bool allow_both = (sym != 'S' && sym != 'U');

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                if (allow_both) {
                    moves.emplace_back(i, j, 'S');
                    moves.emplace_back(i, j, 'U');
                }
                else {
                    moves.emplace_back(i, j, sym);
                }
            }
        }
    }
    return moves;
}

SUSPlayer::SUSPlayer(std::string name, char default_symbol, bgf::PlayerType type, int idx)
    : bgf::Player<char>(std::move(name), default_symbol, type), player_index(idx) {
}

SUSSmartAI::SUSSmartAI(std::string name, char default_symbol, int idx)
    : SUSPlayer(std::move(name), default_symbol, bgf::PlayerType::AI, idx) {
}

int SUSSmartAI::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta,
    bool maximizing, int ai_idx, int opp_idx) const {
    auto* sus_b = dynamic_cast<SUSBoard*>(&sim_board);
    if (!sus_b) return 0;

    if (sim_board.get_n_moves() == 9 || depth == 0) {
        int ai_pts = (ai_idx == 0) ? sus_b->get_p1_score() : sus_b->get_p2_score();
        int opp_pts = (opp_idx == 0) ? sus_b->get_p1_score() : sus_b->get_p2_score();
        return (ai_pts - opp_pts) * 100;
    }

    auto moves = sim_board.get_valid_moves('\0');

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int val = minimax(sim_board, depth - 1, alpha, beta, false, ai_idx, opp_idx);
            sim_board.undo_move(move);

            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int val = minimax(sim_board, depth - 1, alpha, beta, true, ai_idx, opp_idx);
            sim_board.undo_move(move);

            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> SUSSmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    auto moves = sim_board->get_valid_moves('\0');
    if (moves.empty()) return std::nullopt;

    int ai_idx = get_player_index();
    int opp_idx = 1 - ai_idx;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = moves.front();
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 9 - sim_board->get_n_moves(), alpha, beta, false, ai_idx, opp_idx);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char default_sym, int idx) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, '\0');
        case bgf::PlayerType::AI:
            return std::make_shared<SUSSmartAI>(name, default_sym, idx);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<SUSPlayer>(name, default_sym, bgf::PlayerType::HUMAN, idx);
        }
        };

    return {
        create_player("Player 1", 'S', 0),
        create_player("Player 2", 'U', 1)
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char ch;

    std::cout << "\n" << player.get_name() << ", enter row (0-2), col (0-2), and letter (S or U): ";
    while (!(std::cin >> x >> y >> ch) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), col (0-2), and S or U: ";
    }

    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    while (ch != 'S' && ch != 'U') {
        std::cout << "Letter must be S or U. Try again: ";
        std::cin >> ch;
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }

    return bgf::Move<char>(x, y, ch);
}