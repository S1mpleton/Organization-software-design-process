#pragma once

#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class Animal {
    std::string type;
    std::string name;

public:
    Animal(const std::string& type, const std::string& name)
        : type(type), name(name) {}
    virtual ~Animal() = default;

    const std::string& getType() const { return type; }
    const std::string& getName() const { return name; }

    virtual void print(std::ostream& out) const = 0;
};

using Animals = std::vector<std::unique_ptr<Animal>>;

std::unique_ptr<Animal> readAnimal(std::istringstream& in);
bool removeAnimals(std::istringstream& in, Animals& animals);
bool execute(const std::string& line, Animals& animals, std::ostream& out);
