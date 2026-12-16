#include "Numerical_Game.h"

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, 0) {
    for (int i = 0; i < 10; i++) used[i] = false;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int n = move.get_symbol();
    if (!in_bounds(x, y)) return false;
    if (board[x][y] != 0) return false;
    if (n < 1 || n > 9) return false;
    if (used[n]) return false;
    if (n_moves % 2 == 0 && n % 2 == 0) return false;
    if (n_moves % 2 == 1 && n % 2 == 1) return false;
    board[x][y] = n;
    used[n] = true;
    n_moves++;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    (void)player;
    for (int i = 0; i < 3; i++) {
        if (board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0 && board[i][0] + board[i][1] + board[i][2] == 15) return true;
        if (board[0][i] != 0 && board[1][i] != 0 && board[2][i] != 0 && board[0][i] + board[1][i] + board[2][i] == 15) return true;
    }
    if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0 && board[0][0] + board[1][1] + board[2][2] == 15) return true;
    if (board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0 && board[0][2] + board[1][1] + board[2][0] == 15) return true;
    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    (void)player;
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    for (int x = 0; x < 3; x++) {
        for (int y = 0; y < 3; y++) {
            if (board[x][y] != 0) continue;
            for (int n = 1; n <= 9; n++) {
                if (used[n]) continue;
                if (symbol == 1 && n % 2 == 0) continue;
                if (symbol == 2 && n % 2 == 1) continue;
                moves.push_back(bgf::Move<int>(x, y, n));
            }
        }
    }
    return moves;
}

bool NumericalBoard::is_number_used(int n) const {
    if (n < 1 || n > 9) return true;
    return used[n];
}

NumericalUI::NumericalUI() : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalUI::setup_players() {
    auto ask_type = [](const std::string& label) {
        std::cout << "Choose " << label << " type:\n"
            << "1. Human\n"
            << "2. Random Computer\n> ";
        int choice = 1;
        while (!(std::cin >> choice) || choice < 1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "Invalid choice. Enter 1 or 2: ";
        }
        if (choice == 2) return bgf::PlayerType::RANDOM;
        return bgf::PlayerType::HUMAN;
    };

    std::string name1 = prompt_player_name("Player 1 (Odd)");
    bgf::PlayerType type1 = ask_type("Player 1");
    std::string name2 = prompt_player_name("Player 2 (Even)");
    bgf::PlayerType type2 = ask_type("Player 2");
    std::shared_ptr<bgf::Player<int>> p1;
    std::shared_ptr<bgf::Player<int>> p2;
    if (type1 == bgf::PlayerType::HUMAN) p1 = std::make_shared<bgf::Player<int>>(name1, 1, bgf::PlayerType::HUMAN);
    else p1 = std::make_shared<bgf::RandomPlayer<int>>(name1, 1);
    if (type2 == bgf::PlayerType::HUMAN) p2 = std::make_shared<bgf::Player<int>>(name2, 2, bgf::PlayerType::HUMAN);
    else p2 = std::make_shared<bgf::RandomPlayer<int>>(name2, 2);
    return { p1, p2 };
}

std::optional<bgf::Move<int>> NumericalUI::get_human_move(const bgf::Player<int>& player) {
    const NumericalBoard* nb = dynamic_cast<const NumericalBoard*>(player.get_board_ptr());
    std::cout << player.get_name() << " turn. ";
    if (player.get_symbol() == 1) std::cout << "Odd numbers\n";
    else std::cout << "Even numbers\n";
    if (nb) {
        std::cout << "Available: ";
        for (int n = 1; n <= 9; n++) {
            if (player.get_symbol() == 1 && n % 2 == 0) continue;
            if (player.get_symbol() == 2 && n % 2 == 1) continue;
            if (!nb->is_number_used(n)) std::cout << n << " ";
        }
        std::cout << "\n";
    }
    int x, y, n;
    std::cout << "Row (0-2): ";
    if (!(std::cin >> x)) { std::cin.clear(); std::cin.ignore(10000, '\n'); return std::nullopt; }
    std::cout << "Column (0-2): ";
    if (!(std::cin >> y)) { std::cin.clear(); std::cin.ignore(10000, '\n'); return std::nullopt; }
    std::cout << "Number: ";
    if (!(std::cin >> n)) { std::cin.clear(); std::cin.ignore(10000, '\n'); return std::nullopt; }
    return bgf::Move<int>(x, y, n);
}
