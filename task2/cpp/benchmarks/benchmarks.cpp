#include <benchmark/benchmark.h>

#include <sstream>
#include <string>

#include "array.hpp"
#include "dlist.hpp"
#include "hashtable.hpp"
#include "queue.hpp"
#include "serialization.hpp"
#include "slist.hpp"
#include "stack.hpp"
#include "tree.hpp"

namespace {

std::string key(int index) {
    return "key_" + std::to_string(index);
}

void BM_ArrayPushBack(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::Array<int> array;
        for (int i = 0; i < count; ++i) {
            array.pushBack(i);
        }
        benchmark::DoNotOptimize(array.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_ArrayInsertFront(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::Array<int> array;
        for (int i = 0; i < count; ++i) {
            array.insertAt(0, i);
        }
        benchmark::DoNotOptimize(array.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_SinglyPushBack(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::SinglyLinkedList<int> list;
        for (int i = 0; i < count; ++i) {
            list.pushBack(i);
        }
        benchmark::DoNotOptimize(list.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_SinglyPushFront(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::SinglyLinkedList<int> list;
        for (int i = 0; i < count; ++i) {
            list.pushFront(i);
        }
        benchmark::DoNotOptimize(list.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_DoublyPushBack(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::DoublyLinkedList<int> list;
        for (int i = 0; i < count; ++i) {
            list.pushBack(i);
        }
        benchmark::DoNotOptimize(list.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_DoublyPushFront(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::DoublyLinkedList<int> list;
        for (int i = 0; i < count; ++i) {
            list.pushFront(i);
        }
        benchmark::DoNotOptimize(list.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_StackPushPop(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::Stack<int> stack;
        for (int i = 0; i < count; ++i) {
            stack.push(i);
        }
        for (int i = 0; i < count; ++i) {
            benchmark::DoNotOptimize(stack.pop());
        }
    }
    state.SetItemsProcessed(state.iterations() * count * 2LL);
}

void BM_QueuePushPop(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::Queue<int> queue;
        for (int i = 0; i < count; ++i) {
            queue.push(i);
        }
        for (int i = 0; i < count; ++i) {
            benchmark::DoNotOptimize(queue.pop());
        }
    }
    state.SetItemsProcessed(state.iterations() * count * 2LL);
}

void BM_ChainedSet(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::ChainedHashTable<int> table;
        for (int i = 0; i < count; ++i) {
            table.set(key(i), i);
        }
        benchmark::DoNotOptimize(table.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_ChainedGet(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    lr3::ChainedHashTable<int> table;
    for (int i = 0; i < count; ++i) {
        table.set(key(i), i);
    }
    for (auto _ : state) {
        for (int i = 0; i < count; ++i) {
            int value = 0;
            benchmark::DoNotOptimize(table.get(key(i), value));
        }
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_CuckooSet(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::CuckooHashTable<int> table;
        for (int i = 0; i < count; ++i) {
            table.set(key(i), i);
        }
        benchmark::DoNotOptimize(table.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_CuckooGet(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    lr3::CuckooHashTable<int> table;
    for (int i = 0; i < count; ++i) {
        table.set(key(i), i);
    }
    for (auto _ : state) {
        for (int i = 0; i < count; ++i) {
            int value = 0;
            benchmark::DoNotOptimize(table.get(key(i), value));
        }
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_TreeInsert(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    for (auto _ : state) {
        lr3::CompleteBinaryTree<int> tree;
        for (int i = 0; i < count; ++i) {
            tree.insert(i);
        }
        benchmark::DoNotOptimize(tree.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_TreeSearch(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    lr3::CompleteBinaryTree<int> tree;
    for (int i = 0; i < count; ++i) {
        tree.insert(i);
    }
    for (auto _ : state) {
        for (int i = 0; i < count; ++i) {
            benchmark::DoNotOptimize(tree.search(i));
        }
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_ArraySerialize(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    lr3::Array<int> array;
    for (int i = 0; i < count; ++i) {
        array.pushBack(i);
    }
    for (auto _ : state) {
        std::ostringstream buffer(std::ios::binary);
        lr3::BinaryWriter writer(buffer);
        array.serialize(writer);
        benchmark::DoNotOptimize(buffer.str().size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

void BM_ArrayDeserialize(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    lr3::Array<int> source;
    for (int i = 0; i < count; ++i) {
        source.pushBack(i);
    }
    std::ostringstream buffer(std::ios::binary);
    lr3::BinaryWriter writer(buffer);
    source.serialize(writer);
    const std::string data = buffer.str();
    for (auto _ : state) {
        std::istringstream input(data, std::ios::binary);
        lr3::BinaryReader reader(input);
        lr3::Array<int> target;
        target.deserialize(reader);
        benchmark::DoNotOptimize(target.size());
    }
    state.SetItemsProcessed(state.iterations() * count);
}

}  // namespace

BENCHMARK(BM_ArrayPushBack)->Range(8, 1 << 14);
BENCHMARK(BM_ArrayInsertFront)->Range(8, 1 << 12);
BENCHMARK(BM_SinglyPushBack)->Range(8, 1 << 14);
BENCHMARK(BM_SinglyPushFront)->Range(8, 1 << 14);
BENCHMARK(BM_DoublyPushBack)->Range(8, 1 << 14);
BENCHMARK(BM_DoublyPushFront)->Range(8, 1 << 14);
BENCHMARK(BM_StackPushPop)->Range(8, 1 << 14);
BENCHMARK(BM_QueuePushPop)->Range(8, 1 << 14);
BENCHMARK(BM_ChainedSet)->Range(8, 1 << 14);
BENCHMARK(BM_ChainedGet)->Range(8, 1 << 14);
BENCHMARK(BM_CuckooSet)->Range(8, 1 << 12);
BENCHMARK(BM_CuckooGet)->Range(8, 1 << 12);
BENCHMARK(BM_TreeInsert)->Range(8, 1 << 14);
BENCHMARK(BM_TreeSearch)->Range(8, 1 << 14);
BENCHMARK(BM_ArraySerialize)->Range(8, 1 << 14);
BENCHMARK(BM_ArrayDeserialize)->Range(8, 1 << 14);

BENCHMARK_MAIN();
