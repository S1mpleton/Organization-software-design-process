#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct Device {
    int price;
    string company;

    Device(int price, string company) : price(price), company(company) {}
    virtual ~Device() = default;
    virtual void print() const = 0;
};

struct Mouse : Device {
    string type;
    int buttons;

    Mouse(int price, string company, string type, int buttons)
        : Device(price, company), type(type), buttons(buttons) {}

    void print() const override {
        cout << "Мышь: " << company << ", " << price << " руб., "
             << type << ", кнопок: " << buttons << '\n';
    }
};

struct Keyboard : Device {
    string type;
    string connector;

    Keyboard(int price, string company, string type, string connector)
        : Device(price, company), type(type), connector(connector) {}

    void print() const override {
        cout << "Клавиатура: " << company << ", " << price << " руб., "
             << type << ", разъём: " << connector << '\n';
    }
};

struct Monitor : Device {
    int width;
    int height;

    Monitor(int price, string company, int width, int height)
        : Device(price, company), width(width), height(height) {}

    void print() const override {
        cout << "Монитор: " << company << ", " << price << " руб., "
             << width << " x " << height << " пикс.\n";
    }
};

using Devices = vector<unique_ptr<Device>>;

unique_ptr<Device> readDevice(istringstream& in) {
    string kind, company, type;
    int price;
    if (!(in >> kind >> price >> quoted(company)) || price < 0 || company.empty())
        return nullptr;

    if (kind == "мышь") {
        int buttons;
        if (in >> type >> buttons && buttons > 0 &&
            (type == "шариковая" || type == "лазерная"))
            return make_unique<Mouse>(price, company, type, buttons);
    } else if (kind == "клавиатура") {
        string connector;
        if (in >> type >> connector &&
            (type == "мембранная" || type == "купольная" ||
             type == "емкостная" || type == "ёмкостная"))
            return make_unique<Keyboard>(price, company, type, connector);
    } else if (kind == "монитор") {
        int width, height;
        if (in >> width >> height && width > 0 && height > 0)
            return make_unique<Monitor>(price, company, width, height);
    }
    return nullptr;
}

bool removeDevices(istringstream& in, Devices& devices) {
    string field, op, company;
    int price = 0;
    if (!(in >> field >> op))
        return false;

    if (field == "цена" && (op == ">" || op == "<" || op == "=")) {
        if (!(in >> price))
            return false;
    } else if (field == "компания" && op == "=") {
        if (!(in >> quoted(company)) || company.empty())
            return false;
    } else {
        return false;
    }
    if (!(in >> ws).eof())
        return false;

    for (auto it = devices.begin(); it != devices.end();) {
        const Device& device = **it;
        bool match = (field == "компания" && device.company == company) ||
                     (field == "цена" && op == ">" && device.price > price) ||
                     (field == "цена" && op == "<" && device.price < price) ||
                     (field == "цена" && op == "=" && device.price == price);

        // erase возвращает итератор на следующий элемент.
        if (match)
            it = devices.erase(it);
        else
            ++it;
    }
    return true;
}

bool execute(const string& line, Devices& devices) {
    istringstream in(line);
    string command;
    if (!(in >> command))
        return true;

    if (command == "ADD") {
        auto device = readDevice(in);
        if (!device || !(in >> ws).eof())
            return false;
        devices.push_back(std::move(device));
    } else if (command == "REM") {
        return removeDevices(in, devices);
    } else if (command == "PRINT" && (in >> ws).eof()) {
        cout << "Устройств: " << devices.size() << '\n';
        for (const auto& device : devices)
            device->print();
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

    Devices devices;
    string line;
    int number = 0;
    bool hasErrors = false;
    while (getline(file, line)) {
        ++number;
        if (!execute(line, devices)) {
            hasErrors = true;
            cerr << "Ошибка в строке " << number << ": " << line << '\n';
        }
    }
    return hasErrors || file.bad() ? 1 : 0;
}
