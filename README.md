# Лабораторная работа №3. Объектно-ориентированное программирование

Многофайловые проекты на **C++17** и **Go** с реализацией абстрактных структур данных из ЛР1–ЛР2, unit-тестами, покрытием, benchmark, линтерами, бинарной и текстовой сериализацией и UML-диаграммами.

Код разложен по заданиям, как в репозитории-образце:

```text
task1/  — структуры данных
task2/  — тесты, benchmark, coverage
task3/  — сериализация, база данных, CLI
```

## Документация

- [COMMANDS.md](COMMANDS.md) — все команды CLI с примерами.
- [ЗАЩИТА.md](ЗАЩИТА.md) — что открывать на защите.
- [ТЕОРИЯ_К_ЗАЩИТЕ.md](ТЕОРИЯ_К_ЗАЩИТЕ.md) — теория ко всем вопросам.

## Что реализовано

| Требование ТЗ | Где реализовано |
|---|---|
| Многофайловый проект | `task1/`, `task2/`, `task3/`, `CMakeLists.txt` |
| Классы, private/public, конструкторы, деструкторы, списки инициализации | `task1/cpp/*/*.hpp`, `task3/cpp/database.*` |
| Шаблоны классов, интерфейсы, наследование, полиморфизм | `task1/cpp/common/container.hpp`, шаблоны контейнеров |
| Массив, односвязный и двусвязный списки, стек, очередь, хеш-таблицы, дерево | `task1/cpp/`, `task1/go/` |
| Дерево по варианту 3 — Complete Binary Tree | `task1/cpp/task7_tree/tree.hpp`, `task1/go/tree.go` |
| Юнит-тесты C++: Boost.Test, GoogleTest, Catch2 | `task2/cpp/tests/` |
| Юнит-тесты Go: testing + testify | `task2/go/*_test.go`, `task3/go/db/*_test.go` |
| Покрытие не менее 85 % + HTML | `task2/cpp/coverage_report/`, `task2/go/coverage.html` |
| Benchmark | `task2/cpp/benchmarks/benchmarks.cpp`, `task2/go/bench_test.go` |
| Сериализация C++ — бинарная и текстовая | `task1/cpp/common/serialization.hpp`, `task3/cpp/serialization.cpp`, `task3/cpp/database.cpp` |
| Сериализация Go — бинарная и текстовая (JSON) | `task3/go/serialization/`, `task3/go/db/database.go` |
| Линтеры | `scripts/lint.sh`, `task2/go/Makefile` |
| UML-диаграммы | `report/diagrams/cpp_classes.png`, `report/diagrams/go_classes.png` |
| Теоретическая часть | `report/report.docx`, `report/report.md` |
| Список источников | Раздел отчёта |

## Быстрый старт

### C++

```bash
cd /Users/matwey/Downloads/LR3

./scripts/build.sh
./scripts/test.sh
./scripts/coverage.sh
./scripts/lint.sh
LR3_BENCH_TIME=0.1s ./scripts/bench.sh
```

Или вручную:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix)"
cmake --build build -j 8
ctest --test-dir build --output-on-failure
```

### Go

```bash
cd /Users/matwey/Downloads/LR3

go mod tidy
go test ./...
go build -o build/go-dbms ./task3/go
```

Или через Makefile:

```bash
make -C task2/go test
make -C task2/go coverage
make -C task2/go lint
make -C task2/go bench
```

### Из корня проекта

```bash
cd /Users/matwey/Downloads/LR3
make test
make lint
make coverage
make bench
```

## CLI

C++: `./build/dbms`; Go: `./build/go-dbms`.

```bash
# C++: бинарный формат
./build/dbms --file data.bin --query 'MCREATE arr 2'
./build/dbms --file data.bin --query 'MPUSH arr a'
./build/dbms --file data.bin --query 'MPRINT arr'

# C++: текстовый формат
./build/dbms --file data.txt --format text --query 'MPUSH arr a'
./build/dbms --file data.txt --query 'MPRINT arr'

# Go: JSON по умолчанию
./build/go-dbms --file data.json --query 'MCREATE arr 2'
./build/go-dbms --file data.json --query 'MPUSH arr a'
./build/go-dbms --file data.json --query 'MPRINT arr'

# Go: бинарный формат
./build/go-dbms --file data.bin --format binary --query 'MPUSH arr b'
```

Интерактивный режим:

```bash
./build/dbms --file data.bin
> MPUSH arr c
> MPRINT arr
> EXIT
```

Основные команды: `MCREATE/MPUSH/MINSERT/MGET/MSET/MDEL/MLEN`, `F...`/`L...` для списков, `SPUSH/SPOP/SPEEK`, `QPUSH/QPOP/QPEEK`, `HCREATE/HSET/HGET/HDEL/HCONTAINS/HLEN/HSTAT`, `CCREATE/CSET/CGET/CDEL/CCONTAINS/CLEN/CSTAT`, `TINSERT/TBUILD/TFIND/TGET/TISCOMPLETE/TISFULL/TINORDER/TPREORDER/TPOSTORDER/TBFS`, `PRINT`, `HELP`.

## Результаты

- C++: 10 сценариев × 3 фреймворка (Boost.Test, GoogleTest, Catch2) + CLI-сценарий — все проходят.
- Go: 34 теста (`testing` + `testify`) — все проходят.
- Покрытие C++: **93.9 %** строк и **99.1 %** функций (gcovr + LCOV), HTML: `task2/cpp/coverage_report/index.html` и `task2/cpp/coverage_report/lcov-html/index.html`.
- Покрытие Go: **89.6 %** по всем пакетам; по пакетам: structures 92.2 %, db 86.1 %, serialization 88.9 %, CLI 85.7 %; HTML: `task2/go/coverage.html`.
- Линтеры: cppcheck, clang static analyzer, clang-format — без замечаний; golangci-lint — `0 issues`.
- Дополнительно: тесты C++ проходят под AddressSanitizer/UndefinedBehaviorSanitizer.
- Benchmark: `report/assets/bench_cpp.txt`, `report/assets/bench_go.txt`.

## Структура

```text
LR3/
├── task1/
│   ├── cpp/
│   │   ├── common/            # Container, Serializable, TextSerializable
│   │   ├── task1_array/
│   │   ├── task2_slist/
│   │   ├── task3_dlist/
│   │   ├── task4_queue/
│   │   ├── task5_stack/
│   │   ├── task6_hashtable/
│   │   └── task7_tree/
│   └── go/                    # пакет structures
├── task2/
│   ├── cpp/
│   │   ├── tests/             # Boost.Test, GoogleTest, Catch2, CLI
│   │   ├── benchmarks/
│   │   └── coverage_report/
│   └── go/                    # тесты, coverage, benchmark
├── task3/
│   ├── cpp/                   # database, serialization, demo/CLI
│   └── go/                    # db, serialization, main.go
├── scripts/                   # build/test/coverage/lint/bench
├── report/
│   ├── report.md
│   ├── report.docx
│   ├── diagrams/
│   └── assets/
├── CMakeLists.txt
├── go.mod
├── README.md
├── COMMANDS.md
├── ЗАЩИТА.md
└── ТЕОРИЯ_К_ЗАЩИТЕ.md
```

## Примечания

- В C++ реализованы оба формата: бинарный и текстовый (строки в кавычках); в Go — бинарный и текстовый JSON.
- Для CBT по варианту 3 операция удаления заменена проверкой полноты (`isComplete`), дополнительно реализована `isFull`.
- `Database::save` пишет во временный файл и переименовывает его, чтобы не оставить повреждённый файл при сбое.
- Тесты и benchmark воспроизводимы скриптами; все пути и команды указаны в отчёте.
