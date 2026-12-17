#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "vendor/doctest.h"
#include "../commands.h"

using namespace std;

TEST_CASE("P01 - smartphone with quoted manufacturer and OS") {
    istringstream in("smartphone \"Example Mobile\" 2024 \"Android 14\" 128");
    auto phone = readDevice(in);
    REQUIRE(phone != nullptr);
    CHECK(phone->getType() == "smartphone");
    CHECK(phone->getManufacturer() == "Example Mobile");
    CHECK(phone->getYear() == 2024);
    ostringstream out;
    phone->print(out);
    CHECK(out.str() == "smartphone | Example Mobile | 2024 | OS: Android 14, memory: 128 GB\n");
}

TEST_CASE("P02 - laptop CPU and RAM") {
    istringstream in("laptop Asus 2020 \"Core i5\" 16");
    auto laptop = readDevice(in);
    REQUIRE(laptop != nullptr);
    ostringstream out;
    laptop->print(out);
    CHECK(out.str() == "laptop | Asus | 2020 | CPU: Core i5, RAM: 16 GB\n");
}

TEST_CASE("P03 - fractional screen size and battery capacity") {
    istringstream in("tablet Apple 2022 10.9 7600");
    auto tablet = readDevice(in);
    REQUIRE(tablet != nullptr);
    ostringstream out;
    tablet->print(out);
    CHECK(out.str() == "tablet | Apple | 2022 | screen: 10.9 inches, battery: 7600 mAh\n");
}

TEST_CASE("P04 - PRINT empty list") {
    Devices devices;
    ostringstream out;
    CHECK(execute("PRINT", devices, out));
    CHECK(out.str() == "--- Devices ---\nStorage is empty\n");
}

TEST_CASE("P05 - PRINT preserves order and content") {
    Devices devices;
    ostringstream out;
    REQUIRE(execute("ADD smartphone Samsung 2023 Android 8", devices, out));
    REQUIRE(execute("ADD laptop Asus 2020 Ryzen5 16", devices, out));
    REQUIRE(execute("ADD tablet Apple 2022 10.9 7600", devices, out));
    CHECK(execute("PRINT", devices, out));
    CHECK(devices.size() == 3);
    CHECK(out.str() == "--- Devices ---\n"
                       "smartphone | Samsung | 2023 | OS: Android, memory: 8 GB\n"
                       "laptop | Asus | 2020 | CPU: Ryzen5, RAM: 16 GB\n"
                       "tablet | Apple | 2022 | screen: 10.9 inches, battery: 7600 mAh\n");
}

TEST_CASE("P06 - remove tablets only") {
    Devices devices;
    ostringstream out;
    REQUIRE(execute("ADD tablet Apple 2022 10.9 7600", devices, out));
    REQUIRE(execute("ADD smartphone Apple 2022 iOS 64", devices, out));
    istringstream condition("type = tablet");
    REQUIRE(removeDevices(condition, devices, out));
    REQUIRE(devices.size() == 1);
    CHECK(devices[0]->getType() == "smartphone");
    CHECK(out.str() == "Removed: 1\n");
}

TEST_CASE("P07 - remove adjacent devices by exact manufacturer") {
    Devices devices;
    ostringstream out;
    REQUIRE(execute("ADD tablet \"Example Mobile\" 2022 10 7000", devices, out));
    REQUIRE(execute("ADD laptop \"Example Mobile\" 2023 Ryzen5 16", devices, out));
    REQUIRE(execute("ADD smartphone Example 2024 Android 64", devices, out));
    REQUIRE(execute("REM manufacturer = \"Example Mobile\"", devices, out));
    REQUIRE(devices.size() == 1);
    CHECK(devices[0]->getManufacturer() == "Example");
    CHECK(out.str() == "Removed: 2\n");
}

// Год, равный границе, должен остаться при строгом сравнении.
TEST_CASE("P08 - remove years below threshold") {
    Devices devices;
    ostringstream out;
    REQUIRE(execute("ADD laptop Asus 2021 Ryzen5 8", devices, out));
    REQUIRE(execute("ADD laptop Dell 2022 Ryzen7 16", devices, out));
    REQUIRE(execute("REM year < 2022", devices, out));
    REQUIRE(devices.size() == 1);
    CHECK(devices[0]->getYear() == 2022);
    CHECK(out.str() == "Removed: 1\n");
}

TEST_CASE("P09 - remove years above threshold") {
    Devices devices;
    ostringstream out;
    REQUIRE(execute("ADD laptop Dell 2022 Ryzen7 16", devices, out));
    REQUIRE(execute("ADD tablet Acer 2023 11 7000", devices, out));
    REQUIRE(execute("REM year > 2022", devices, out));
    REQUIRE(devices.size() == 1);
    CHECK(devices[0]->getYear() == 2022);
    CHECK(out.str() == "Removed: 1\n");
}

TEST_CASE("P10 - remove an exact year") {
    Devices devices;
    ostringstream out;
    REQUIRE(execute("ADD laptop Dell 2022 Ryzen7 16", devices, out));
    REQUIRE(execute("ADD tablet Acer 2023 11 7000", devices, out));
    REQUIRE(execute("REM year = 2022", devices, out));
    REQUIRE(devices.size() == 1);
    CHECK(devices[0]->getYear() == 2023);
    CHECK(out.str() == "Removed: 1\n");
}

TEST_CASE("P11 - no matches and empty storage") {
    Devices devices;
    ostringstream out;
    REQUIRE(execute("REM year < 2022", devices, out));
    REQUIRE(execute("ADD laptop Dell 2022 Ryzen7 16", devices, out));
    REQUIRE(execute("REM manufacturer = dell", devices, out));
    CHECK(devices.size() == 1);
    CHECK(out.str() == "Removed: 0\nRemoved: 0\n");
}

TEST_CASE("P12 - ignore whitespace and comments") {
    Devices devices;
    ostringstream out;
    CHECK(execute("   \t", devices, out));
    CHECK(execute("   # comment", devices, out));
    CHECK(devices.empty());
    CHECK(out.str().empty());
    CHECK(execute("  PRINT  \r", devices, out));
    CHECK(out.str() == "--- Devices ---\nStorage is empty\n");
}

// Ошибка не должна удалять старые записи, добавлять новые или печатать результат.
void checkRejected(const string& line) {
    CAPTURE(line);
    Devices devices;
    ostringstream out;
    REQUIRE(execute("ADD laptop Dell 2022 Ryzen7 16", devices, out));
    CHECK_FALSE(execute(line, devices, out));
    CHECK(out.str().empty());
    REQUIRE(execute("PRINT", devices, out));
    CHECK(out.str() == "--- Devices ---\nlaptop | Dell | 2022 | CPU: Ryzen7, RAM: 16 GB\n");
}

TEST_CASE("N01 - unknown command or device") {
    checkRejected("CLEAR");
    checkRejected("ADD camera Sony 2024 12 4");
}

TEST_CASE("N02 - missing manufacturer or invalid year") {
    checkRejected("ADD");
    checkRejected("ADD laptop \"\" 2022 Ryzen7 16");
    checkRejected("ADD laptop Dell 0 Ryzen7 16");
    checkRejected("ADD laptop Dell new Ryzen7 16");
}

TEST_CASE("N03 - invalid smartphone OS or memory") {
    checkRejected("ADD smartphone Samsung 2023 \"\" 64");
    checkRejected("ADD smartphone Samsung 2023 Android 0");
    checkRejected("ADD smartphone Samsung 2023 Android");
}

TEST_CASE("N04 - invalid laptop CPU or RAM") {
    checkRejected("ADD laptop Asus 2023 \"\" 8");
    checkRejected("ADD laptop Asus 2023 Ryzen5 -1");
    checkRejected("ADD laptop Asus 2023 Ryzen5 text");
}

TEST_CASE("N05 - invalid tablet screen or battery") {
    checkRejected("ADD tablet Acer 2022 0 7600");
    checkRejected("ADD tablet Acer 2022 10.9 -10");
    checkRejected("ADD tablet Acer 2022 10.9");
}

TEST_CASE("N06 - extra data after ADD or PRINT") {
    checkRejected("ADD tablet Apple 2022 10.9 7600 extra");
    checkRejected("PRINT 1");
}

TEST_CASE("N07 - invalid removal field, operator or year") {
    checkRejected("REM price = 100");
    checkRejected("REM type > laptop");
    checkRejected("REM year >= 2022");
    checkRejected("REM year = new");
}

TEST_CASE("N08 - incomplete or malformed removal") {
    checkRejected("REM");
    checkRejected("REM manufacturer =");
    checkRejected("REM manufacturer = \"\"");
    checkRejected("REM year = 2022 extra");
}
