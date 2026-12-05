#include "Obstacles_Game.h"
#include <iostream>
#include <random>
#include <utility>
using namespace std;

ObstaclesBoard::ObstaclesBoard() : bgf::Board<char>(6, 6, ' ')
{

}
// Randomly blocks up to 2 empty cells with '#' after each full round
void ObstaclesBoard::place_obstacles()
{
    vector<pair<int, int>> empty_cells;
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < columns; c++)
        {
            if (board[r][c] == ' ')
                empty_cells.push_back({ r, c });
        }
    }
    static mt19937 rng
    {
        random_device{}()
    };
    for (int k = 0; k < 2 && !empty_cells.empty(); k++)
    {
        uniform_int_distribution<size_t> dist(0, empty_cells.size() - 1);
        size_t idx = dist(rng);
        board[empty_cells[idx].first][empty_cells[idx].second] = '#';
        empty_cells.erase(empty_cells.begin() + idx);
    }
}
// Places player's mark and triggers obstacle spawning every 2 moves
bool ObstaclesBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != ' ')
        return false;

    board[x][y] = move.get_symbol();
    n_moves++;
    if (n_moves % 2 == 0)
        place_obstacles();

    return true;
}
// Checks for 4 consecutive marks horizontally, vertically, or diagonally
bool ObstaclesBoard::is_win(const bgf::Player<char>& player) const
{
    char s = player.get_symbol();
    int dr[4] = { 0, 1, 1, 1 };
    int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < columns; c++)
        {
            for (int d = 0; d < 4; d++)
            {
                if (!in_bounds(r + 3 * dr[d], c + 3 * dc[d]))
                    continue;
                if (board[r][c] == s &&
                    board[r + dr[d]][c + dc[d]] == s &&
                    board[r + 2 * dr[d]][c + 2 * dc[d]] == s &&
                    board[r + 3 * dr[d]][c + 3 * dc[d]] == s)
                    return true;
            }
        }
    }
    return false;
}
// Draw when no empty playable cells remain and nobody won
bool ObstaclesBoard::is_draw(const bgf::Player<char>& player) const
{
    if (is_win(player))
        return false;
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < columns; c++)
        {
            if (board[r][c] == ' ')
                return false;
        }
    }
    return true;
}
vector<bgf::Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < columns; c++)
        {
            if (board[r][c] == ' ')
                moves.push_back(bgf::Move<char>(r, c, symbol));
        }
    }
    return moves;
}
ObstaclesConsoleUI::ObstaclesConsoleUI() : bgf::ConsoleUI<char>(3)
{

}
// Creates a Human or Random player for the group game
shared_ptr<bgf::Player<char>> ObstaclesConsoleUI::make_player(string label, char symbol)
{
    string name = prompt_player_name(label);

    int choice;
    cout << "Choose " << label << " type:\n1. Human\n2. Random Computer\n> ";
    while (!(cin >> choice) || choice < 1 || choice > 2)
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid choice. Enter 1 or 2: ";
    }

    if (choice == 2)
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

array<shared_ptr<bgf::Player<char>>, 2> ObstaclesConsoleUI::setup_players()
{
    return { make_player("Player X", 'X'), make_player("Player O", 'O') };
}
// Reads target coordinates (0-5) from a human player
optional<bgf::Move<char>> ObstaclesConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter x and y (0-5): ";

    while (!(cin >> x >> y) || x < 0 || x > 5 || y < 0 || y > 5)
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid input. Enter two numbers between 0 and 5: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}