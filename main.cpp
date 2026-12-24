#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <functional>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

enum class Key { Do, Re, Mi, Fa, Sol, La, Si };
const string keyNames[] = {"до", "ре", "ми", "фа", "соль", "ля", "си"};

optional<Key> parseKey(const string& name) {
    for (size_t i = 0; i < size(keyNames); ++i) {
        if (keyNames[i] == name)
            return static_cast<Key>(i);
    }
    return nullopt;
}

struct Guitar { string stringType; int strings; };
struct Piano { int keys; string pianoType; };
struct Saxophone { string material; string saxType; };

struct Instrument {
    Key key;
    int year;
    variant<Guitar, Piano, Saxophone> details;
};

using Instruments = vector<Instrument>;
using Condition = function<bool(const Instrument&)>;

string typeOf(const Instrument& item) {
    if (holds_alternative<Guitar>(item.details))
        return "гитара";
    if (holds_alternative<Piano>(item.details))
        return "фортепиано";
    return "саксофон";
}

// Поля разделяются пробелами. Например, «2020нейлон» не является годом.
bool endOfField(istringstream& in) {
    int next = in.peek();
    return next == char_traits<char>::eof() || isspace(next);
}

bool readPositive(istringstream& in, int& value) {
    return (in >> value) && value > 0 && endOfField(in);
}

bool readText(istringstream& in, string& value) {
    return (in >> quoted(value)) && !value.empty() && endOfField(in);
}

optional<Instrument> readInstrument(istringstream& in) {
    string type, keyName;
    int year;
    if (!(in >> type >> keyName) || !readPositive(in, year))
        return nullopt;
    auto key = parseKey(keyName);
    if (!key)
        return nullopt;

    if (type == "гитара") {
        string stringType;
        int strings;
        if (readText(in, stringType) && readPositive(in, strings))
            return Instrument{*key, year, Guitar{stringType, strings}};
    } else if (type == "фортепиано") {
        int keys;
        string pianoType;
        if (readPositive(in, keys) && readText(in, pianoType))
            return Instrument{*key, year, Piano{keys, pianoType}};
    } else if (type == "саксофон") {
        string material, saxType;
        if (readText(in, material) && readText(in, saxType))
            return Instrument{*key, year, Saxophone{material, saxType}};
    }
    return nullopt;
}

// Каждое корректное условие задаёт функцию проверки одной записи.
Condition readCondition(istringstream& in) {
    string field, op;
    if (!(in >> field >> op))
        return {};

    if (field == "год") {
        int year;
        if (!readPositive(in, year))
            return {};
        if (op == "<")
            return [year](const Instrument& item) { return item.year < year; };
        if (op == ">")
            return [year](const Instrument& item) { return item.year > year; };
        if (op == "=")
            return [year](const Instrument& item) { return item.year == year; };
    } else if (op == "=") {
        string value;
        in >> value;
        if (field == "тональность") {
            auto key = parseKey(value);
            if (key)
                return [key](const Instrument& item) { return item.key == *key; };
        }
        if (field == "тип" && (value == "гитара" || value == "фортепиано" || value == "саксофон"))
            return [value](const Instrument& item) { return typeOf(item) == value; };
    }
    return {};
}

Instruments removeMatching(const Instruments& items, const Condition& matches) {
    Instruments result;
    remove_copy_if(items.begin(), items.end(), back_inserter(result), matches);
    return result;
}

string describe(const Instrument& item) {
    ostringstream out;
    out << typeOf(item) << " | " << keyNames[static_cast<int>(item.key)] << " | " << item.year << " | ";
    if (const auto* guitar = get_if<Guitar>(&item.details)) {
        out << "струны: " << guitar->stringType << ", количество: " << guitar->strings;
    } else if (const auto* piano = get_if<Piano>(&item.details)) {
        out << "клавиш: " << piano->keys << ", тип: " << piano->pianoType;
    } else {
        const auto& sax = get<Saxophone>(item.details);
        out << "материал: " << sax.material << ", тип: " << sax.saxType;
    }
    return out.str();
}

string formatList(const Instruments& items) {
    ostringstream out;
    out << "Инструментов: " << items.size() << '\n';
    transform(items.begin(), items.end(), ostream_iterator<string>(out, "\n"), describe);
    return out.str();
}

struct Result {
    Instruments instruments;
    string output;
    bool valid;
};

// Команда преобразует состояние списка и возвращает готовый ответ для main.
Result execute(Instruments items, const string& line) {
    istringstream in(line);
    string command;
    if (!(in >> command) || command[0] == '#')
        return {std::move(items), "", true};

    string output;
    bool valid = false;
    if (command == "ADD") {
        auto instrument = readInstrument(in);
        valid = instrument && (in >> ws).eof();
        if (valid)
            items.push_back(*instrument);
    } else if (command == "REM") {
        auto matches = readCondition(in);
        valid = matches && (in >> ws).eof();
        if (valid) {
            auto before = items.size();
            items = removeMatching(items, matches);
            output = "Удалено: " + to_string(before - items.size()) + "\n";
        }
    } else if (command == "PRINT" && (in >> ws).eof()) {
        output = formatList(items);
        valid = true;
    }
    return {std::move(items), output, valid};
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    if (argc != 2) {
        cerr << "Укажите путь к файлу команд.\n";
        return 1;
    }
    ifstream file(argv[1]);
    if (!file) {
        cerr << "Не удалось открыть файл: " << argv[1] << '\n';
        return 1;
    }

    Instruments instruments;
    string line;
    int number = 0;
    bool hasErrors = false;
    while (getline(file, line)) {
        ++number;
        if (number == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
            line.erase(0, 3);  // Метка UTF-8 BOM в начале файла.
        Result result = execute(std::move(instruments), line);
        instruments = std::move(result.instruments);
        if (!result.valid) {
            hasErrors = true;
            cerr << "Ошибка в строке " << number << ": " << line << '\n';
        } else {
            cout << result.output;
        }
    }
    return hasErrors || file.bad() ? 1 : 0;
}
