#pragma once

#include <memory>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

enum class Key { Do, Re, Mi, Fa, Sol, La, Si };

class Instrument {
    std::string type;
    Key key;
    int year;

public:
    Instrument(const std::string& type, Key key, int year)
        : type(type), key(key), year(year) {}
    virtual ~Instrument() = default;

    const std::string& getType() const { return type; }
    Key getKey() const { return key; }
    int getYear() const { return year; }

    virtual void printDetails(std::ostream& out) const = 0;

    void print(std::ostream& out) const;
};

using Instruments = std::vector<std::unique_ptr<Instrument>>;

std::optional<Key> parseKey(const std::string& name);
std::unique_ptr<Instrument> readInstrument(std::istringstream& in);
bool removeInstruments(std::istringstream& in, Instruments& instruments, std::ostream& out);
bool execute(const std::string& line, Instruments& instruments, std::ostream& out);
