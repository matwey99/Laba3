#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

echo "== cppcheck =="
cppcheck --enable=warning,performance,portability --std=c++17 --language=c++ \
    --inline-suppr --suppress=missingIncludeSystem \
    --suppress=uninitMemberVarNoCtor --suppress=unknownMacro \
    --error-exitcode=1 \
    -I task1/cpp/common -I task1/cpp/task1_array -I task1/cpp/task2_slist \
    -I task1/cpp/task3_dlist -I task1/cpp/task4_queue -I task1/cpp/task5_stack \
    -I task1/cpp/task6_hashtable -I task1/cpp/task7_tree -I task3/cpp \
    task1/cpp task2/cpp task3/cpp

echo "== clang static analyzer =="
INCLUDES="-Itask1/cpp/common -Itask1/cpp/task1_array -Itask1/cpp/task2_slist -Itask1/cpp/task3_dlist -Itask1/cpp/task4_queue -Itask1/cpp/task5_stack -Itask1/cpp/task6_hashtable -Itask1/cpp/task7_tree -Itask3/cpp"
for source in task1/cpp/task6_hashtable/hashtable.cpp task3/cpp/serialization.cpp task3/cpp/database.cpp; do
    echo "-- $source"
    clang++ --analyze -std=c++17 $INCLUDES -Wall -Wextra "$source"
done

echo "== clang-format =="
xcrun clang-format --dry-run --Werror \
    $(find task1/cpp task2/cpp task3/cpp -name '*.hpp' -o -name '*.tpp' -o -name '*.cpp')

echo "C++ lint passed"
