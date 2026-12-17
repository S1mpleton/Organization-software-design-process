#include "commands.h"

#include <iomanip>
#include <utility>

using namespace std;

class Smartphone : public Device {
    string os;
    int memory;

public:
    Smartphone(const string& manufacturer, int year, const string& os, int memory)
        : Device("smartphone", manufacturer, year), os(os), memory(memory) {}

    void printDetails(ostream& out) const override {
        out << "OS: " << os << ", memory: " << memory << " GB";
    }
};

class Laptop : public Device {
    string cpu;
    int ram;

public:
    Laptop(const string& manufacturer, int year, const string& cpu, int ram)
        : Device("laptop", manufacturer, year), cpu(cpu), ram(ram) {}

    void printDetails(ostream& out) const override {
        out << "CPU: " << cpu << ", RAM: " << ram << " GB";
    }
};

class Tablet : public Device {
    double screen;
    int battery;

public:
    Tablet(const string& manufacturer, int year, double screen, int battery)
        : Device("tablet", manufacturer, year), screen(screen), battery(battery) {}

    void printDetails(ostream& out) const override {
        out << "screen: " << screen << " inches, battery: " << battery << " mAh";
    }
};

unique_ptr<Device> readDevice(istringstream& in) {
    string type, manufacturer;
    int year;
    if (!(in >> type >> quoted(manufacturer) >> year) || manufacturer.empty() || year <= 0)
        return nullptr;

    if (type == "smartphone") {
        string os;
        int memory;
        if (in >> quoted(os) >> memory && !os.empty() && memory > 0)
            return make_unique<Smartphone>(manufacturer, year, os, memory);
    } else if (type == "laptop") {
        string cpu;
        int ram;
        if (in >> quoted(cpu) >> ram && !cpu.empty() && ram > 0)
            return make_unique<Laptop>(manufacturer, year, cpu, ram);
    } else if (type == "tablet") {
        double screen;
        int battery;
        if (in >> screen >> battery && screen > 0 && battery > 0)
            return make_unique<Tablet>(manufacturer, year, screen, battery);
    }
    return nullptr;
}

bool removeDevices(istringstream& in, Devices& devices, ostream& out) {
    string field, op, value;
    int year = 0;
    if (!(in >> field >> op))
        return false;

    if (field == "year" && (op == "<" || op == ">" || op == "=")) {
        if (!(in >> year))
            return false;
    } else if ((field == "manufacturer" || field == "type") && op == "=") {
        if (!(in >> quoted(value)) || value.empty())
            return false;
    } else {
        return false;
    }
    if (!(in >> ws).eof())
        return false;

    int removed = 0;
    for (auto it = devices.begin(); it != devices.end();) {
        const Device& device = **it;
        bool match = (field == "type" && device.getType() == value) ||
                     (field == "manufacturer" && device.getManufacturer() == value) ||
                     (field == "year" && op == "<" && device.getYear() < year) ||
                     (field == "year" && op == ">" && device.getYear() > year) ||
                     (field == "year" && op == "=" && device.getYear() == year);

        // После удаления итератор указывает на следующий элемент.
        if (match) {
            it = devices.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }
    out << "Removed: " << removed << '\n';
    return true;
}

bool execute(const string& line, Devices& devices, ostream& out) {
    istringstream in(line);
    string command;
    if (!(in >> command) || command[0] == '#')
        return true;

    if (command == "ADD") {
        auto device = readDevice(in);
        if (!device || !(in >> ws).eof())
            return false;
        devices.push_back(std::move(device));
    } else if (command == "REM") {
        return removeDevices(in, devices, out);
    } else if (command == "PRINT" && (in >> ws).eof()) {
        out << "--- Devices ---\n";
        if (devices.empty())
            out << "Storage is empty\n";
        for (const auto& device : devices)
            device->print(out);
    } else {
        return false;
    }
    return true;
}
