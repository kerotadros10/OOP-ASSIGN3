#include "Memory_Tic_Tac_Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            hidden_board[r][c] = BLANK;
            revealed[r][c] = false;
            board[r][c] = BLANK;
        }
    }
}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || hidden_board[x][y] != BLANK) {
        return false;
    }

    hidden_board[x][y] = sym;
    board[x][y] = HIDDEN_MARK;
    revealed[x][y] = false;
    ++n_moves;
    return true;
}

bool MemoryBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || hidden_board[x][y] == BLANK) {
        return false;
    }

    hidden_board[x][y] = BLANK;
    board[x][y] = BLANK;
    revealed[x][y] = false;
    --n_moves;
    return true;
}

bool MemoryBoard::has_three_in_row(char sym) const {
    for (int i = 0; i < 3; ++i) {
        if (hidden_board[i][0] == sym && hidden_board[i][1] == sym && hidden_board[i][2] == sym) {
            return true;
        }
        if (hidden_board[0][i] == sym && hidden_board[1][i] == sym && hidden_board[2][i] == sym) {
            return true;
        }
    }

    if (hidden_board[0][0] == sym && hidden_board[1][1] == sym && hidden_board[2][2] == sym) {
        return true;
    }
    if (hidden_board[0][2] == sym && hidden_board[1][1] == sym && hidden_board[2][0] == sym) {
        return true;
    }

    return false;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool MemoryBoard::is_lose(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return has_three_in_row(opp);
}

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return !is_win(player) && !is_lose(player) && n_moves >= 9;
}

std::unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (hidden_board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }

    return moves;
}

char MemoryBoard::get_hidden_cell(int x, int y) const {
    if (!in_bounds(x, y)) {
        return BLANK;
    }
    return hidden_board[x][y];
}

bool MemoryBoard::is_cell_occupied(int x, int y) const {
    if (!in_bounds(x, y)) {
        return false;
    }
    return hidden_board[x][y] != BLANK;
}

MemorySmartPlayer::MemorySmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char MemorySmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int MemorySmartPlayer::minimax(MemoryBoard& sim, int depth, int alpha, int beta, bool maximizing) const {
    bgf::Player<char> self_p("ai", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_p("opp", opponent_symbol(), bgf::PlayerType::AI);

    if (sim.is_win(self_p)) {
        return 100 + depth;
    }
    if (sim.is_win(opp_p)) {
        return -100 - depth;
    }
    if (sim.is_draw(self_p) || depth == 0) {
        return 0;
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
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            sim.update_board(m);
            best = std::min(best, minimax(sim, depth - 1, alpha, beta, true));
            sim.undo_move(m);
            beta = std::min(beta, best);
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    }
}

std::optional<bgf::Move<char>> MemorySmartPlayer::choose_move() {
    const bgf::Board<char>* board_ptr = get_board_ptr();
    if (!board_ptr) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> copy = board_ptr->clone();
    MemoryBoard* sim = dynamic_cast<MemoryBoard*>(copy.get());
    if (!sim) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> candidates = sim->get_valid_moves(symbol);
    if (candidates.empty()) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& m : candidates) {
        sim->update_board(m);
        int score = minimax(*sim, 9, std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(), false);
        sim->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }

    return best_move;
}

MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<MemorySmartPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}