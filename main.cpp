#include <algorithm>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using namespace std;

enum class Habitat { River, Sea, Lake, Desert };

struct Fish { Habitat habitat; };
struct Bird { double speed; };
struct Insect { double size; string date; };

struct Animal {
    string name;
    variant<Fish, Bird, Insect> details;
};

using Animals = vector<Animal>;
using Condition = function<bool(const Animal&)>;

optional<Animal> readAnimal(istringstream& in) {
    string type, name;
    if (!(in >> type >> quoted(name)) || name.empty())
        return nullopt;

    if (type == "рыба") {
        string place;
        in >> place;
        if (place == "река")
            return Animal{name, Fish{Habitat::River}};
        if (place == "море")
            return Animal{name, Fish{Habitat::Sea}};
        if (place == "озеро")
            return Animal{name, Fish{Habitat::Lake}};
        if (place == "пустыня")
            return Animal{name, Fish{Habitat::Desert}};
    } else if (type == "птица") {
        double speed;
        if (in >> speed && speed > 0)
            return Animal{name, Bird{speed}};
    } else if (type == "насекомое") {
        double size;
        string date;
        if (in >> size >> date && size > 0)
            return Animal{name, Insect{size, date}};
    }
    return nullopt;
}

// Условие REM превращается в функцию проверки одного животного.
Condition readCondition(istringstream& in) {
    string field, op, value;
    if (!(in >> field >> op >> quoted(value)) || op != "=" || value.empty())
        return {};

    if (field == "название")
        return [value](const Animal& a) { return a.name == value; };
    if (field == "тип") {
        if (value == "рыба")
            return [](const Animal& a) { return holds_alternative<Fish>(a.details); };
        if (value == "птица")
            return [](const Animal& a) { return holds_alternative<Bird>(a.details); };
        if (value == "насекомое")
            return [](const Animal& a) { return holds_alternative<Insect>(a.details); };
    }
    return {};
}

Animals removeMatching(const Animals& animals, const Condition& matches) {
    Animals result;
    remove_copy_if(animals.begin(), animals.end(), back_inserter(result), matches);
    return result;
}

string describe(const Animal& animal) {
    ostringstream out;
    if (const auto* fish = get_if<Fish>(&animal.details)) {
        out << "Рыба: " << animal.name << ", место обитания: ";
        switch (fish->habitat) {
            case Habitat::River: out << "река"; break;
            case Habitat::Sea:   out << "море"; break;
            case Habitat::Lake:  out << "озеро"; break;
            case Habitat::Desert:  out << "пустыня"; break;
        }
    } else if (const auto* bird = get_if<Bird>(&animal.details)) {
        out << "Птица: " << animal.name << ", скорость: " << bird->speed << " км/ч";
    } else {
        const auto& insect = get<Insect>(animal.details);
        out << "Насекомое: " << animal.name << ", размер: " << insect.size
            << " мм, дата обнаружения: " << insect.date;
    }
    return out.str();
}

string formatList(const Animals& animals) {
    ostringstream out;
    out << "Животных: " << animals.size() << '\n';
    transform(animals.begin(), animals.end(), ostream_iterator<string>(out, "\n"), describe);
    return out.str();
}

struct Result {
    Animals animals;
    string output;
    bool valid;
};

// Функция работает с локальным списком и не обращается к файлу или консоли.
Result execute(Animals animals, const string& line) {
    istringstream in(line);
    string command;
    if (!(in >> command))
        return {std::move(animals), "", true};

    string output;
    bool valid = false;
    if (command == "ADD") {
        auto animal = readAnimal(in);
        valid = animal && (in >> ws).eof();
        if (valid)
            animals.push_back(*animal);
    } else if (command == "REM") {
        auto matches = readCondition(in);
        valid = matches && (in >> ws).eof();
        if (valid)
            animals = removeMatching(animals, matches);
    } else if (command == "PRINT" && (in >> ws).eof()) {
        output = formatList(animals);
        valid = true;
    }
    return {std::move(animals), output, valid};
}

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
        Result result = execute(std::move(animals), line);
        animals = std::move(result.animals);
        if (!result.valid) {
            hasErrors = true;
            cerr << "Ошибка в строке " << number << ": " << line << '\n';
        } else {
            cout << result.output;
        }
    }
    return hasErrors || file.bad() ? 1 : 0;
}
