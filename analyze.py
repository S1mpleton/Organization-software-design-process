"""Повторная проверка трёх версий main.cpp без переключения веток."""
import shutil
import subprocess
import sys
import tempfile
from importlib.util import find_spec
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BASE = "d93de62d9081c0f25b755ac9e42ea4f57eca0bcf"
FIRST = "30647124dd3195f04b6d1ba66dfccaa9e528b69b"
CHECKS = {
    "clang-tidy": "misc-non-private-member-variables-in-classes,performance-unnecessary-value-param",
    "Clang Static Analyzer": "clang-analyzer-*",
}

# Пакет из pip работает даже тогда, когда его папка Scripts не входит в PATH.
if find_spec("clang_tidy"):
    tool = [sys.executable, "-c", "from clang_tidy import clang_tidy; clang_tidy()"]
elif shutil.which("clang-tidy"):
    tool = ["clang-tidy"]
else:
    sys.exit("Установите clang-tidy по инструкции из README.md.")


def snapshot(commit):
    # В архиве без .git обе исходные версии лежат в папке history.
    copy = ROOT / "history" / commit[:7] / "main.cpp"
    if not (ROOT / ".git").exists() and copy.is_file():
        return copy.read_bytes()
    return subprocess.check_output(["git", "show", commit + ":main.cpp"], cwd=ROOT)


def analyze(source):
    for name, rules in CHECKS.items():
        cmd = tool + ["--config={}", "--checks=-*," + rules, "main.cpp", "--", "-std=c++17"]
        run = subprocess.run(cmd, cwd=source.parent, capture_output=True,
                             encoding="utf-8", errors="replace")
        if run.returncode:
            sys.exit(run.stdout + run.stderr)
        # Общая сводка в stderr учитывает также подавленные замечания из заголовков.
        output = run.stdout.replace(str(source), "main.cpp")
        print(name, "— предупреждений в main.cpp:", output.count(": warning:"))
        if output:
            print(output.rstrip())


if __name__ == "__main__":
    subprocess.run(tool + ["--version"], check=True)
    with tempfile.TemporaryDirectory() as folder:
        source = Path(folder) / "main.cpp"
        for label, commit in [("Практическая №1", BASE), ("После улучшения 1", FIRST)]:
            print(f"\n{label} ({commit[:7]})", flush=True)
            source.write_bytes(snapshot(commit))
            analyze(source)
    print("\nТекущий main.cpp", flush=True)
    analyze(ROOT / "main.cpp")
