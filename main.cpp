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

struct Smartphone { string os; int memory; };
struct Laptop { string cpu; int ram; };
struct Tablet { double screen; int battery; };

struct Device {
    string manufacturer;
    int year;
    variant<Smartphone, Laptop, Tablet> details;
};

using Devices = vector<Device>;
using Condition = function<bool(const Device&)>;

string typeOf(const Device& device) {
    if (holds_alternative<Smartphone>(device.details))
        return "smartphone";
    if (holds_alternative<Laptop>(device.details))
        return "laptop";
    return "tablet";
}

optional<Device> readDevice(istringstream& in) {
    string type, manufacturer;
    int year;
    if (!(in >> type >> quoted(manufacturer) >> year) || manufacturer.empty() || year <= 0)
        return nullopt;

    if (type == "smartphone") {
        string os;
        int memory;
        if (in >> quoted(os) >> memory && !os.empty() && memory > 0)
            return Device{manufacturer, year, Smartphone{os, memory}};
    } else if (type == "laptop") {
        string cpu;
        int ram;
        if (in >> quoted(cpu) >> ram && !cpu.empty() && ram > 0)
            return Device{manufacturer, year, Laptop{cpu, ram}};
    } else if (type == "tablet") {
        double screen;
        int battery;
        if (in >> screen >> battery && screen > 0 && battery > 0)
            return Device{manufacturer, year, Tablet{screen, battery}};
    }
    return nullopt;
}

// Условие REM превращается в функцию проверки одного устройства.
Condition readCondition(istringstream& in) {
    string field, op;
    if (!(in >> field >> op))
        return {};

    if (field == "year") {
        int year;
        if (!(in >> year))
            return {};
        if (op == "<")
            return [year](const Device& d) { return d.year < year; };
        if (op == ">")
            return [year](const Device& d) { return d.year > year; };
        if (op == "=")
            return [year](const Device& d) { return d.year == year; };
    } else if (op == "=") {
        string value;
        if (!(in >> quoted(value)) || value.empty())
            return {};
        if (field == "manufacturer")
            return [value](const Device& d) { return d.manufacturer == value; };
        if (field == "type")
            return [value](const Device& d) { return typeOf(d) == value; };
    }
    return {};
}

Devices removeMatching(const Devices& devices, const Condition& matches) {
    Devices result;
    remove_copy_if(devices.begin(), devices.end(), back_inserter(result), matches);
    return result;
}

string describe(const Device& device) {
    ostringstream out;
    out << typeOf(device) << " | " << device.manufacturer << " | " << device.year << " | ";
    if (const auto* phone = get_if<Smartphone>(&device.details)) {
        out << "OS: " << phone->os << ", memory: " << phone->memory << " GB";
    } else if (const auto* laptop = get_if<Laptop>(&device.details)) {
        out << "CPU: " << laptop->cpu << ", RAM: " << laptop->ram << " GB";
    } else {
        const auto& tablet = get<Tablet>(device.details);
        out << "screen: " << tablet.screen << " inches, battery: " << tablet.battery << " mAh";
    }
    return out.str();
}

string formatList(const Devices& devices) {
    ostringstream out;
    out << "--- Devices ---\n";
    if (devices.empty())
        out << "Storage is empty\n";
    transform(devices.begin(), devices.end(), ostream_iterator<string>(out, "\n"), describe);
    return out.str();
}

struct Result {
    Devices devices;
    string output;
    bool valid;
};

// Функция работает с локальным списком и не обращается к файлу или консоли.
Result execute(Devices devices, const string& line) {
    istringstream in(line);
    string command;
    if (!(in >> command) || command[0] == '#')
        return {std::move(devices), "", true};

    string output;
    bool valid = false;
    if (command == "ADD") {
        auto device = readDevice(in);
        valid = device && (in >> ws).eof();
        if (valid)
            devices.push_back(*device);
    } else if (command == "REM") {
        auto matches = readCondition(in);
        valid = matches && (in >> ws).eof();
        if (valid) {
            const auto before = devices.size();
            devices = removeMatching(devices, matches);
            output = "Removed: " + to_string(before - devices.size()) + "\n";
        }
    } else if (command == "PRINT" && (in >> ws).eof()) {
        output = formatList(devices);
        valid = true;
    }
    return {std::move(devices), output, valid};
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

    Devices devices;
    string line;
    int number = 0;
    bool hasErrors = false;
    while (getline(file, line)) {
        ++number;
        Result result = execute(std::move(devices), line);
        devices = std::move(result.devices);
        if (!result.valid) {
            hasErrors = true;
            cerr << "Ошибка в строке " << number << ": " << line << '\n';
        } else {
            cout << result.output;
        }
    }
    return hasErrors || file.bad() ? 1 : 0;
}
