#pragma once

#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class Device {
    std::string type;
    std::string manufacturer;
    int year;

public:
    Device(const std::string& type, const std::string& manufacturer, int year)
        : type(type), manufacturer(manufacturer), year(year) {}

    virtual ~Device() = default;

    const std::string& getType() const { return type; }
    const std::string& getManufacturer() const { return manufacturer; }
    int getYear() const { return year; }

    virtual void printDetails(std::ostream& out) const = 0;

    void print(std::ostream& out) const {
        out << type << " | " << manufacturer << " | " << year << " | ";
        printDetails(out);
        out << '\n';
    }
};

using Devices = std::vector<std::unique_ptr<Device>>;

std::unique_ptr<Device> readDevice(std::istringstream& in);
bool removeDevices(std::istringstream& in, Devices& devices, std::ostream& out);
bool execute(const std::string& line, Devices& devices, std::ostream& out);
