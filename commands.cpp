#include "commands.h"

#include <iomanip>
#include <utility>

using namespace std;

enum class Habitat { River, Sea, Lake };

class Fish : public Animal {
    Habitat habitat;

public:
    Fish(const string& name, Habitat habitat)
        : Animal("рыба", name), habitat(habitat) {}

    void print(ostream& out) const override {
        out << "Рыба: " << getName() << ", место обитания: ";
        switch (habitat) {
            case Habitat::River: out << "река"; break;
            case Habitat::Sea:   out << "море"; break;
            case Habitat::Lake:  out << "озеро"; break;
        }
        out << '\n';
    }
};

class Bird : public Animal {
    double speed;

public:
    Bird(const string& name, double speed)
        : Animal("птица", name), speed(speed) {}

    void print(ostream& out) const override {
        out << "Птица: " << getName() << ", скорость: " << speed << " км/ч\n";
    }
};

class Insect : public Animal {
    double size;
    string date;

public:
    Insect(const string& name, double size, const string& date)
        : Animal("насекомое", name), size(size), date(date) {}

    void print(ostream& out) const override {
        out << "Насекомое: " << getName() << ", размер: " << size
             << " мм, дата обнаружения: " << date << '\n';
    }
};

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

bool execute(const string& line, Animals& animals, ostream& out) {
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
        out << "Животных: " << animals.size() << '\n';
        for (const auto& animal : animals)
            animal->print(out);
    } else {
        return false;
    }
    return true;
}
