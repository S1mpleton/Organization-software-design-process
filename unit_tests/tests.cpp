#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "vendor/doctest.h"
#include "../commands.h"

using namespace std;

TEST_CASE("P01 - fish habitats") {
    for (string place : {"река", "море", "озеро"}) {
        CAPTURE(place);
        istringstream in("рыба Окунь " + place);
        auto fish = readAnimal(in);
        REQUIRE(fish != nullptr);
        CHECK(fish->getType() == "рыба");
        CHECK(fish->getName() == "Окунь");
        ostringstream out;
        fish->print(out);
        CHECK(out.str() == "Рыба: Окунь, место обитания: " + place + "\n");
    }
}

TEST_CASE("P02 - bird with a quoted name and fractional speed") {
    istringstream in("птица \"Белый аист\" 45.5");
    auto bird = readAnimal(in);
    REQUIRE(bird != nullptr);
    CHECK(bird->getName() == "Белый аист");
    ostringstream out;
    bird->print(out);
    CHECK(out.str() == "Птица: Белый аист, скорость: 45.5 км/ч\n");
}

TEST_CASE("P03 - insect size and date") {
    istringstream in("насекомое Жук 3.25 02.05.2024");
    auto insect = readAnimal(in);
    REQUIRE(insect != nullptr);
    ostringstream out;
    insect->print(out);
    CHECK(out.str() == "Насекомое: Жук, размер: 3.25 мм, дата обнаружения: 02.05.2024\n");
}

TEST_CASE("P04 - PRINT empty list") {
    Animals animals;
    ostringstream out;
    CHECK(execute("PRINT", animals, out));
    CHECK(out.str() == "Животных: 0\n");
}

TEST_CASE("P05 - PRINT preserves order and content") {
    Animals animals;
    ostringstream out;
    REQUIRE(execute("ADD рыба Щука река", animals, out));
    REQUIRE(execute("ADD птица Аист 45.5", animals, out));
    REQUIRE(execute("ADD насекомое Жук 2 01.06.2025", animals, out));
    CHECK(execute("PRINT", animals, out));
    CHECK(animals.size() == 3);
    CHECK(out.str() == "Животных: 3\n"
                       "Рыба: Щука, место обитания: река\n"
                       "Птица: Аист, скорость: 45.5 км/ч\n"
                       "Насекомое: Жук, размер: 2 мм, дата обнаружения: 01.06.2025\n");
}

TEST_CASE("P06 - remove birds between two other animals") {
    Animals animals;
    ostringstream out;
    REQUIRE(execute("ADD рыба Карп озеро", animals, out));
    REQUIRE(execute("ADD птица Сокол 90", animals, out));
    REQUIRE(execute("ADD насекомое Оса 12 05.05.2024", animals, out));
    istringstream condition("тип = птица");
    REQUIRE(removeAnimals(condition, animals));
    REQUIRE(animals.size() == 2);
    CHECK(animals[0]->getName() == "Карп");
    CHECK(animals[1]->getName() == "Оса");
}

TEST_CASE("P07 - remove adjacent duplicates by quoted name") {
    Animals animals;
    ostringstream out;
    REQUIRE(execute("ADD рыба \"Морской окунь\" море", animals, out));
    REQUIRE(execute("ADD рыба \"Морской окунь\" море", animals, out));
    REQUIRE(execute("ADD рыба Окунь река", animals, out));
    REQUIRE(execute("REM название = \"Морской окунь\"", animals, out));
    REQUIRE(animals.size() == 1);
    CHECK(animals[0]->getName() == "Окунь");
}

TEST_CASE("P08 - remove the last fish") {
    Animals animals;
    ostringstream out;
    REQUIRE(execute("ADD рыба Сом река", animals, out));
    CHECK(execute("REM тип = рыба", animals, out));
    CHECK(animals.empty());
}

TEST_CASE("P09 - remove insects from an empty list") {
    Animals animals;
    ostringstream out;
    CHECK(execute("REM тип = насекомое", animals, out));
    CHECK(animals.empty());
    CHECK(out.str().empty());
}

TEST_CASE("P10 - name matching is case sensitive") {
    Animals animals;
    ostringstream out;
    REQUIRE(execute("ADD птица Сокол 80", animals, out));
    CHECK(execute("REM название = сокол", animals, out));
    CHECK(animals.size() == 1);
}

TEST_CASE("P11 - ignore blank lines") {
    Animals animals;
    ostringstream out;
    CHECK(execute("", animals, out));
    CHECK(execute("   \t", animals, out));
    CHECK(animals.empty());
    CHECK(out.str().empty());
}

TEST_CASE("P12 - spaces and carriage return at line end") {
    Animals animals;
    ostringstream out;
    REQUIRE(execute("  ADD  насекомое  Оса  9.5  01.06.2025\r", animals, out));
    REQUIRE(animals.size() == 1);
    CHECK(execute("REM тип = насекомое   \r", animals, out));
    CHECK(animals.empty());
}

// Ошибочная команда должна вернуть false и сохранить уже добавленную запись.
void checkRejected(const string& line) {
    CAPTURE(line);
    Animals animals;
    ostringstream out;
    REQUIRE(execute("ADD птица Сокол 90", animals, out));
    CHECK_FALSE(execute(line, animals, out));
    CHECK(out.str().empty());
    REQUIRE(execute("PRINT", animals, out));
    CHECK(out.str() == "Животных: 1\nПтица: Сокол, скорость: 90 км/ч\n");
}

TEST_CASE("N01 - unknown command or animal") {
    checkRejected("CLEAR");
    checkRejected("ADD зверь Волк лес");
}

TEST_CASE("N02 - missing or invalid name") {
    checkRejected("ADD");
    checkRejected("ADD рыба");
    checkRejected("ADD рыба \"\" река");
    checkRejected("ADD птица \"Белый аист 45.5");
}

TEST_CASE("N03 - invalid habitat") {
    checkRejected("ADD рыба Карп лес");
    checkRejected("ADD рыба Карп");
}

TEST_CASE("N04 - invalid speed") {
    checkRejected("ADD птица Аист 0");
    checkRejected("ADD птица Аист -1");
    checkRejected("ADD птица Аист быстро");
}

TEST_CASE("N05 - invalid insect size or missing date") {
    checkRejected("ADD насекомое Жук 0 01.01.2025");
    checkRejected("ADD насекомое Жук -2 01.01.2025");
    checkRejected("ADD насекомое Жук 2");
}

TEST_CASE("N06 - extra data after ADD or PRINT") {
    checkRejected("ADD рыба Карп река лишнее");
    checkRejected("PRINT 1");
}

TEST_CASE("N07 - invalid removal field, operator or type") {
    checkRejected("REM цвет = белый");
    checkRejected("REM название > Сокол");
    checkRejected("REM тип = зверь");
}

TEST_CASE("N08 - incomplete or malformed removal") {
    checkRejected("REM");
    checkRejected("REM тип =");
    checkRejected("REM название = \"\"");
    checkRejected("REM тип = птица лишнее");
}
