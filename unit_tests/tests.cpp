#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "vendor/doctest.h"
#include "../commands.h"

using namespace std;

TEST_CASE("P01 - all seven keys") {
    CHECK(parseKey("до") == Key::Do);
    CHECK(parseKey("ре") == Key::Re);
    CHECK(parseKey("ми") == Key::Mi);
    CHECK(parseKey("фа") == Key::Fa);
    CHECK(parseKey("соль") == Key::Sol);
    CHECK(parseKey("ля") == Key::La);
    CHECK(parseKey("си") == Key::Si);
}

TEST_CASE("P02 - guitar with a quoted string type") {
    istringstream in("гитара ля 2019 \"нержавеющая сталь\" 7");
    auto guitar = readInstrument(in);
    REQUIRE(guitar != nullptr);
    CHECK(guitar->getType() == "гитара");
    CHECK(guitar->getKey() == Key::La);
    CHECK(guitar->getYear() == 2019);
    ostringstream out;
    guitar->print(out);
    CHECK(out.str() == "гитара | ля | 2019 | струны: нержавеющая сталь, количество: 7\n");
}

TEST_CASE("P03 - piano key count and type") {
    istringstream in("фортепиано соль 2018 88 \"кабинетный рояль\"");
    auto piano = readInstrument(in);
    REQUIRE(piano != nullptr);
    ostringstream out;
    piano->print(out);
    CHECK(out.str() == "фортепиано | соль | 2018 | клавиш: 88, тип: кабинетный рояль\n");
}

TEST_CASE("P04 - saxophone material and type") {
    istringstream in("саксофон ре 2022 \"жёлтая латунь\" альт");
    auto sax = readInstrument(in);
    REQUIRE(sax != nullptr);
    ostringstream out;
    sax->print(out);
    CHECK(out.str() == "саксофон | ре | 2022 | материал: жёлтая латунь, тип: альт\n");
}

TEST_CASE("P05 - PRINT empty and mixed lists in insertion order") {
    Instruments items;
    ostringstream out;
    CHECK(execute("PRINT", items, out));
    REQUIRE(execute("ADD гитара до 2020 нейлон 6", items, out));
    REQUIRE(execute("ADD фортепиано соль 2018 88 рояль", items, out));
    REQUIRE(execute("ADD саксофон ре 2022 латунь альт", items, out));
    CHECK(execute("PRINT", items, out));
    CHECK(items.size() == 3);
    CHECK(out.str() == "Инструментов: 0\nИнструментов: 3\n"
                       "гитара | до | 2020 | струны: нейлон, количество: 6\n"
                       "фортепиано | соль | 2018 | клавиш: 88, тип: рояль\n"
                       "саксофон | ре | 2022 | материал: латунь, тип: альт\n");
}

TEST_CASE("P06 - remove each type independently") {
    Instruments items;
    ostringstream out;
    REQUIRE(execute("ADD гитара до 2020 нейлон 6", items, out));
    REQUIRE(execute("ADD фортепиано до 2020 88 рояль", items, out));
    REQUIRE(execute("ADD саксофон до 2020 латунь тенор", items, out));
    istringstream condition("тип = фортепиано");
    REQUIRE(removeInstruments(condition, items, out));
    REQUIRE(items.size() == 2);
    CHECK(items[0]->getType() == "гитара");
    CHECK(items[1]->getType() == "саксофон");
    CHECK(execute("REM тип = гитара", items, out));
    CHECK(execute("REM тип = саксофон", items, out));
    CHECK(items.empty());
    CHECK(out.str() == "Удалено: 1\nУдалено: 1\nУдалено: 1\n");
}

TEST_CASE("P07 - remove adjacent instruments by key") {
    Instruments items;
    ostringstream out;
    REQUIRE(execute("ADD гитара ля 2019 сталь 7", items, out));
    REQUIRE(execute("ADD саксофон ля 2021 латунь тенор", items, out));
    REQUIRE(execute("ADD фортепиано си 2015 85 пианино", items, out));
    REQUIRE(execute("REM тональность = ля", items, out));
    REQUIRE(items.size() == 1);
    CHECK(items[0]->getKey() == Key::Si);
    CHECK(out.str() == "Удалено: 2\n");
}

// Строгое сравнение должно сохранить инструмент на границе диапазона.
TEST_CASE("P08 - remove years below threshold") {
    Instruments items;
    ostringstream out;
    REQUIRE(execute("ADD фортепиано соль 2018 88 рояль", items, out));
    REQUIRE(execute("ADD гитара до 2020 нейлон 6", items, out));
    REQUIRE(execute("REM год < 2020", items, out));
    REQUIRE(items.size() == 1);
    CHECK(items[0]->getYear() == 2020);
    CHECK(out.str() == "Удалено: 1\n");
}

TEST_CASE("P09 - remove years above threshold") {
    Instruments items;
    ostringstream out;
    REQUIRE(execute("ADD гитара до 2020 нейлон 6", items, out));
    REQUIRE(execute("ADD саксофон фа 2021 латунь бас", items, out));
    REQUIRE(execute("REM год > 2020", items, out));
    REQUIRE(items.size() == 1);
    CHECK(items[0]->getYear() == 2020);
    CHECK(out.str() == "Удалено: 1\n");
}

TEST_CASE("P10 - remove an exact year") {
    Instruments items;
    ostringstream out;
    REQUIRE(execute("ADD гитара до 2020 нейлон 6", items, out));
    REQUIRE(execute("ADD фортепиано ми 2021 88 рояль", items, out));
    REQUIRE(execute("REM год = 2020", items, out));
    REQUIRE(items.size() == 1);
    CHECK(items[0]->getYear() == 2021);
    CHECK(out.str() == "Удалено: 1\n");
}

TEST_CASE("P11 - no matches in empty and nonempty lists") {
    Instruments items;
    ostringstream out;
    CHECK(execute("REM год < 2020", items, out));
    REQUIRE(execute("ADD гитара до 2020 нейлон 6", items, out));
    CHECK(execute("REM тональность = ми", items, out));
    CHECK(items.size() == 1);
    CHECK(out.str() == "Удалено: 0\nУдалено: 0\n");
}

TEST_CASE("P12 - ignore whitespace and comments") {
    Instruments items;
    ostringstream out;
    CHECK(execute("", items, out));
    CHECK(execute("  \t ", items, out));
    CHECK(execute("  # комментарий", items, out));
    CHECK(items.empty());
    CHECK(out.str().empty());
    CHECK(execute("  PRINT  \r", items, out));
    CHECK(out.str() == "Инструментов: 0\n");
}

// Ошибочная команда должна вернуть false и сохранить уже добавленную гитару.
void checkRejected(const string& line) {
    CAPTURE(line);
    Instruments items;
    ostringstream out;
    REQUIRE(execute("ADD гитара до 2020 нейлон 6", items, out));
    CHECK_FALSE(execute(line, items, out));
    CHECK(out.str().empty());
    REQUIRE(execute("PRINT", items, out));
    CHECK(out.str() == "Инструментов: 1\nгитара | до | 2020 | струны: нейлон, количество: 6\n");
}

TEST_CASE("N01 - unknown command or instrument") {
    checkRejected("CLEAR");
    checkRejected("ADD");
    checkRejected("ADD скрипка ми 2021 дерево 4");
}

TEST_CASE("N02 - unsupported keys") {
    checkRejected("ADD гитара ДО 2022 нейлон 6");
    checkRejected("ADD саксофон соль-диез 2023 латунь альт");
    checkRejected("REM тональность = бемоль");
    checkRejected("REM тональность =");
}

TEST_CASE("N03 - invalid year") {
    checkRejected("ADD гитара до 0 нейлон 6");
    checkRejected("ADD гитара до -1 нейлон 6");
    checkRejected("ADD гитара до вчера нейлон 6");
    checkRejected("ADD гитара до 2020нейлон 6");
    checkRejected("ADD гитара до 2020.5 нейлон 6");
}

TEST_CASE("N04 - invalid string type or string count") {
    checkRejected("ADD гитара до 2020 \"\" 6");
    checkRejected("ADD гитара до 2020 нейлон 0");
    checkRejected("ADD гитара до 2020 нейлон -1");
    checkRejected("ADD гитара до 2020 нейлон 6.5");
    checkRejected("ADD гитара до 2020 нейлон");
}

TEST_CASE("N05 - invalid piano key count or type") {
    checkRejected("ADD фортепиано фа 2015 0 рояль");
    checkRejected("ADD фортепиано фа 2015 много рояль");
    checkRejected("ADD фортепиано фа 2015 88 \"\"");
    checkRejected("ADD фортепиано фа 2015 88");
}

TEST_CASE("N06 - missing or malformed saxophone fields") {
    checkRejected("ADD саксофон ре 2017 \"\" альт");
    checkRejected("ADD саксофон ре 2017 латунь");
    checkRejected("ADD саксофон ре 2017 латунь \"\"");
    checkRejected("ADD саксофон ре 2017 \"латунь альт");
}

TEST_CASE("N07 - trailing data") {
    checkRejected("ADD гитара до 2020 нейлон 6 лишнее");
    checkRejected("PRINT 1");
    checkRejected("REM год = 2020 лишнее");
    checkRejected("REM тональность = до лишнее");
}

TEST_CASE("N08 - invalid removal conditions") {
    checkRejected("REM");
    checkRejected("REM тип =");
    checkRejected("REM тип = флейта");
    checkRejected("REM материал = дерево");
    checkRejected("REM год >= 2020");
    checkRejected("REM год < вчера");
    checkRejected("REM год = 0");
    checkRejected("REM тональность > до");
    checkRejected("REM тип < гитара");
}
