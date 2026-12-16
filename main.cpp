#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

class Animal {
    string type;
    string name;

public:
    Animal(const string& type, const string& name)
        : type(type), name(name) {}
    virtual ~Animal() = default;

    const string& getType() const { return type; }
    const string& getName() const { return name; }

    virtual void print() const = 0;
};

enum class Habitat { River, Sea, Lake };

class Fish : public Animal {
    Habitat habitat;

public:
    Fish(const string& name, Habitat habitat)
        : Animal("рыба", name), habitat(habitat) {}

    void print() const override {
        cout << "Рыба: " << getName() << ", место обитания: ";
        switch (habitat) {
            case Habitat::River: cout << "река"; break;
            case Habitat::Sea:   cout << "море"; break;
            case Habitat::Lake:  cout << "озеро"; break;
        }
        cout << '\n';
    }
};

class Bird : public Animal {
    double speed;

public:
    Bird(const string& name, double speed)
        : Animal("птица", name), speed(speed) {}

    void print() const override {
        cout << "Птица: " << getName() << ", скорость: " << speed << " км/ч\n";
    }
};

class Insect : public Animal {
    double size;
    string date;

public:
    Insect(const string& name, double size, const string& date)
        : Animal("насекомое", name), size(size), date(date) {}

    void print() const override {
        cout << "Насекомое: " << getName() << ", размер: " << size
             << " мм, дата обнаружения: " << date << '\n';
    }
};

using Animals = vector<unique_ptr<Animal>>;

unique_ptr<Animal> readAnimal(istringstream& in) {
    string type, name;
    if (!(in >> type >> quoted(name)) || name.empty())
        return nullptr;

    if (type == "рыба") {
        string place;
        in >> place;
        if (place == "река")
            return make_unique<Fish>(name, Habitat::River);
        if (place == "море")
            return make_unique<Fish>(name, Habitat::Sea);
        if (place == "озеро")
            return make_unique<Fish>(name, Habitat::Lake);
    } else if (type == "птица") {
        double speed;
        if (in >> speed && speed > 0)
            return make_unique<Bird>(name, speed);
    } else if (type == "насекомое") {
        double size;
        string date;
        if (in >> size >> date && size > 0)
            return make_unique<Insect>(name, size, date);
    }
    return nullptr;
}

bool removeAnimals(istringstream& in, Animals& animals) {
    string field, op, value;
    if (!(in >> field >> op >> quoted(value)) || op != "=" || value.empty())
        return false;
    if (!(in >> ws).eof() || (field != "тип" && field != "название"))
        return false;
    if (field == "тип" && value != "рыба" && value != "птица" && value != "насекомое")
        return false;

    for (auto it = animals.begin(); it != animals.end();) {
        const Animal& animal = **it;
        bool match = (field == "тип" && animal.getType() == value) ||
                     (field == "название" && animal.getName() == value);

        // erase возвращает итератор на следующий элемент.
        if (match)
            it = animals.erase(it);
        else
            ++it;
    }
    return true;
}

bool execute(const string& line, Animals& animals) {
    istringstream in(line);
    string command;
    if (!(in >> command))
        return true;

    if (command == "ADD") {
        auto animal = readAnimal(in);
        if (!animal || !(in >> ws).eof())
            return false;
        animals.push_back(std::move(animal));
    } else if (command == "REM") {
        return removeAnimals(in, animals);
    } else if (command == "PRINT" && (in >> ws).eof()) {
        cout << "Животных: " << animals.size() << '\n';
        for (const auto& animal : animals)
            animal->print();
    } else {
        return false;
    }
    return true;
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
        if (!execute(line, animals)) {
            hasErrors = true;
            cerr << "Ошибка в строке " << number << ": " << line << '\n';
        }
    }
    return hasErrors || file.bad() ? 1 : 0;
}
