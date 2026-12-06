#include <iostream>
#include <memory>
#include "BoardGame_Framework.h"
#include "Numerical_Game.h"
#include "Obstacles_Game.h"

using namespace std;

void run_numerical() {
    auto board = make_shared<NumericalBoard>();
    auto ui = make_shared<NumericalUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();
}

void run_obstacles() {
    auto board = make_shared<ObstaclesBoard>();
    auto ui = make_shared<ObstaclesConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

int main() {
    int choice = 0;

    while (true) {
        cout << "\n--- Board Games Menu ---\n";
        cout << "1. Numerical Tic-Tac-Toe\n";
        cout << "2. Obstacles Tic-Tac-Toe\n";
        cout << "3. Exit\n";
        cout << "Enter choice: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input, try again.\n";
            continue;
        }

        if (choice == 1) {
            run_numerical();
        }
        else if (choice == 2) {
            run_obstacles();
        }
        else if (choice == 3) {
            break;
        }
        else {
            cout << "Invalid choice, enter 1-3.\n";
        }
    }

    return 0;
}