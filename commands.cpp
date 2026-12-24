#include "commands.h"

#include <cctype>
#include <iomanip>
#include <iterator>
#include <utility>

using namespace std;

const string keyNames[] = {"до", "ре", "ми", "фа", "соль", "ля", "си"};

optional<Key> parseKey(const string& name) {
    for (size_t i = 0; i < size(keyNames); ++i) {
        if (keyNames[i] == name)
            return static_cast<Key>(i);
    }
    return nullopt;
}

void Instrument::print(ostream& out) const {
    out << type << " | " << keyNames[static_cast<int>(key)] << " | " << year << " | ";
    printDetails(out);
    out << '\n';
}

class Guitar : public Instrument {
    string stringType;
    int strings;

public:
    Guitar(Key key, int year, const string& stringType, int strings)
        : Instrument("гитара", key, year), stringType(stringType), strings(strings) {}

    void printDetails(ostream& out) const override {
        out << "струны: " << stringType << ", количество: " << strings;
    }
};

class Piano : public Instrument {
    int keys;
    string pianoType;

public:
    Piano(Key key, int year, int keys, const string& pianoType)
        : Instrument("фортепиано", key, year), keys(keys), pianoType(pianoType) {}

    void printDetails(ostream& out) const override {
        out << "клавиш: " << keys << ", тип: " << pianoType;
    }
};

class Saxophone : public Instrument {
    string material;
    string saxType;

public:
    Saxophone(Key key, int year, const string& material, const string& saxType)
        : Instrument("саксофон", key, year), material(material), saxType(saxType) {}

    void printDetails(ostream& out) const override {
        out << "материал: " << material << ", тип: " << saxType;
    }
};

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

unique_ptr<Instrument> readInstrument(istringstream& in) {
    string type, keyName;
    int year;
    if (!(in >> type >> keyName) || !readPositive(in, year))
        return nullptr;
    auto key = parseKey(keyName);
    if (!key)
        return nullptr;

    if (type == "гитара") {
        string stringType;
        int strings;
        if (readText(in, stringType) && readPositive(in, strings))
            return make_unique<Guitar>(*key, year, stringType, strings);
    } else if (type == "фортепиано") {
        int keys;
        string pianoType;
        if (readPositive(in, keys) && readText(in, pianoType))
            return make_unique<Piano>(*key, year, keys, pianoType);
    } else if (type == "саксофон") {
        string material, saxType;
        if (readText(in, material) && readText(in, saxType))
            return make_unique<Saxophone>(*key, year, material, saxType);
    }
    return nullptr;
}

bool removeInstruments(istringstream& in, Instruments& instruments, ostream& out) {
    string field, op, type;
    int year = 0;
    optional<Key> key;
    if (!(in >> field >> op))
        return false;

    if (field == "год" && (op == "<" || op == ">" || op == "=")) {
        if (!readPositive(in, year))
            return false;
    } else if (field == "тональность" && op == "=") {
        string name;
        in >> name;
        key = parseKey(name);
        if (!key)
            return false;
    } else if (field == "тип" && op == "=") {
        in >> type;
        if (type != "гитара" && type != "фортепиано" && type != "саксофон")
            return false;
    } else {
        return false;
    }

    // До изменения списка проверяем, что условие прочитано полностью.
    if (!(in >> ws).eof())
        return false;

    int removed = 0;
    for (auto it = instruments.begin(); it != instruments.end();) {
        const Instrument& item = **it;
        bool match = (field == "тип" && item.getType() == type) ||
                     (field == "тональность" && item.getKey() == *key) ||
                     (field == "год" && op == "<" && item.getYear() < year) ||
                     (field == "год" && op == ">" && item.getYear() > year) ||
                     (field == "год" && op == "=" && item.getYear() == year);
        if (match) {
            it = instruments.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }
    out << "Удалено: " << removed << '\n';
    return true;
}

bool execute(const string& line, Instruments& instruments, ostream& out) {
    istringstream in(line);
    string command;
    if (!(in >> command) || command[0] == '#')
        return true;

    if (command == "ADD") {
        auto instrument = readInstrument(in);
        if (!instrument || !(in >> ws).eof())
            return false;
        instruments.push_back(std::move(instrument));
    } else if (command == "REM") {
        return removeInstruments(in, instruments, out);
    } else if (command == "PRINT" && (in >> ws).eof()) {
        out << "Инструментов: " << instruments.size() << '\n';
        for (const auto& instrument : instruments)
            instrument->print(out);
    } else {
        return false;
    }
    return true;
}
