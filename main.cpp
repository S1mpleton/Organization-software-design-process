#include "commands.h"

#include <fstream>
#include <iostream>

using namespace std;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Укажите путь к файлу команд.\n";
        return 1;
    }
    ifstream file(argv[1]);
    if (!file) {
        cerr << "Не удалось открыть файл: " << argv[1] << '\n';
        return 1;
    }

    Animals animals;
    string line;
    int number = 0;
    bool hasErrors = false;
    while (getline(file, line)) {
        ++number;
        if (!execute(line, animals, cout)) {
            hasErrors = true;
            cerr << "Ошибка в строке " << number << ": " << line << '\n';
        }
    }
    return hasErrors || file.bad() ? 1 : 0;
}
