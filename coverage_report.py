"""Сборка с GCC и измерение покрытия до и после проверки командной строки."""
import json
import os
from pathlib import Path
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
REPORTS = ROOT / "coverage"
EXE = ".exe" if os.name == "nt" else ""


def run(*args):
    sp.run(args, cwd=ROOT, check=True)


def report(build, name):
    print(f"\n--- {name} ---", flush=True)
    summary = REPORTS / (name + ".json")
    run(sys.executable, "-m", "gcovr", "--root", ".", build,
        "--filter", r"^(main\.cpp|commands\.(cpp|h))$",
        "--print-summary", "--json-summary", summary, "--json-summary-pretty",
        "--html-details", REPORTS / (name + ".html"), "--html-single-page=static")
    data = json.loads(summary.read_text(encoding="utf-8"))
    files = {f["filename"] for f in data["files"]}
    if files != {"main.cpp", "commands.cpp", "commands.h"} or not data["line_covered"]:
        sys.exit(f"Проверьте данные gcov для файлов приложения: {files}")


def check_cli(app, args, expected_code, expected_text):
    result = sp.run([app, *args], cwd=ROOT, stdout=sp.PIPE, stderr=sp.STDOUT,
                    encoding="utf-8")
    if result.returncode != expected_code or result.stdout != expected_text:
        sys.exit(f"Ошибка запуска {args}: код {result.returncode}\n{result.stdout}")
    print("OK:", args or "без аргумента")


def measure(build):
    tests = build / ("unit_tests" + EXE)
    app = build / ("practice4" + EXE)
    module = build / "commands.o"
    flags = ["g++", "-std=c++17", "-O0", "--coverage"]
    run(*flags, "-c", "commands.cpp", "-o", module)
    run(*flags, "-c", "main.cpp", "-o", build / "main.o")
    run(*flags, build / "main.o", module, "-o", app)
    run("g++", "-std=c++17", "-O0", module, "unit_tests/tests.cpp", "-lgcov", "-o", tests)

    # Сначала измеряем вклад только модульных тестов, включая нулевое покрытие main.
    run(tests, "--no-colors=true")
    report(build, "unit")

    # Добавляем шесть проверок точки входа к уже собранным счётчикам.
    for i in (1, 2, 3):
        expected = (ROOT / f"tests/{i}.expected.txt").read_text(encoding="utf-8")
        check_cli(app, [f"tests/{i}.txt"], 1 if i == 3 else 0, expected)
    check_cli(app, [], 1, "Укажите путь к файлу команд.\n")
    missing = (build / "missing.txt").relative_to(ROOT).as_posix()
    check_cli(app, [missing], 1, f"Не удалось открыть файл: {missing}\n")
    # Проверяем чтение файла с меткой UTF-8 BOM и переводами строк Windows.
    bom = build / "bom.txt"
    bom.write_bytes(b"\xef\xbb\xbfPRINT\r\n")
    check_cli(app, [bom.relative_to(ROOT).as_posix()], 0, "Инструментов: 0\n")
    report(build, "combined")


if __name__ == "__main__":
    REPORTS.mkdir(exist_ok=True)
    # Каждый запуск использует новые счётчики .gcda.
    with tempfile.TemporaryDirectory(dir=ROOT) as folder:
        measure(Path(folder))
    print("Готово: coverage/unit.html и coverage/combined.html")
