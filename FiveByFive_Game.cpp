#include "FiveByFive_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    board[x][y] = sym;
    ++n_moves;

    int gained = count_lines(x, y, sym);

    if (sym == 'X') {
        x_score += gained;
    } else {
        o_score += gained;
    }

    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    char sym = board[x][y];
    int lost = count_lines(x, y, sym);
    if (sym == 'X') x_score -= lost; else o_score -= lost;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 24) {
        return false;
    }
    int mine   = (player.get_symbol() == 'X') ? x_score : o_score;
    int theirs = (player.get_symbol() == 'X') ? o_score : x_score;
    return mine > theirs;
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 24) {
        return false;
    }
    int mine   = (player.get_symbol() == 'X') ? x_score : o_score;
    int theirs = (player.get_symbol() == 'X') ? o_score : x_score;
    return mine < theirs;
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves != 24) {
        return false;
    }
    int mine   = (player.get_symbol() == 'X') ? x_score : o_score;
    int theirs = (player.get_symbol() == 'X') ? o_score : x_score;
    return mine == theirs;
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

int FiveByFiveBoard::get_score(char sym) const {
    return (sym == 'X') ? x_score : o_score;
}

int FiveByFiveBoard::count_lines(int x, int y, char sym) const {
    int count = 0;
    int dirs[4][2] = { {1, 0}, {0, 1}, {1, 1}, {-1, 1} };

    for (int i = 0; i < 4; i++) {
        int dx = dirs[i][0];
        int dy = dirs[i][1];

        for (int k = 0; k < 3; k++) {
            int startX = x - k * dx;
            int startY = y - k * dy;

            int endX = startX + 2 * dx;
            int endY = startY + 2 * dy;

            if (!in_bounds(startX, startY) || !in_bounds(endX, endY)) {
                continue;
            }
            if (board[startX][startY] == sym &&
                board[startX + dx][startY + dy] == sym &&
                board[endX][endY] == sym) {
                count++;
            }
        }
    }

    return count;
}

FiveByFiveSmartPlayer::FiveByFiveSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FiveByFiveSmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int FiveByFiveSmartPlayer::minimax(FiveByFiveBoard& sim, int depth, int alpha, int beta, bool maximizing) const {
    if (depth == 0 || sim.get_n_moves() >= 24) {
        return sim.get_score(symbol) - sim.get_score(opponent_symbol());
    }

    char current = maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim.get_valid_moves(current);

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            sim.update_board(m);
            best = std::max(best, minimax(sim, depth - 1, alpha, beta, false));
            sim.undo_move(m);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            sim.update_board(m);
            best = std::min(best, minimax(sim, depth - 1, alpha, beta, true));
            sim.undo_move(m);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FiveByFiveSmartPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> copy = board->clone();
    FiveByFiveBoard* sim = dynamic_cast<FiveByFiveBoard*>(copy.get());
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& m : candidates) {
        sim->update_board(m);
        int score = minimax(*sim, SEARCH_DEPTH - 1,
                            std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(), false);
        sim->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FiveByFiveSmartPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}