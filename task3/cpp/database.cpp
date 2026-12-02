#include "database.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <utility>

#include "array.hpp"
#include "dlist.hpp"
#include "hashtable.hpp"
#include "queue.hpp"
#include "serialization.hpp"
#include "slist.hpp"
#include "stack.hpp"
#include "tree.hpp"

namespace lr3 {
namespace {

constexpr const char* kMagic = "LR3DB";
constexpr std::uint32_t kVersion = 1;
constexpr std::uint32_t kMaxPayload = 512U * 1024U * 1024U;

void requireArgs(const std::vector<std::string>& tokens, std::size_t minCount, std::size_t maxCount,
                 const std::string& usage) {
    if (tokens.size() < minCount || (maxCount != 0 && tokens.size() > maxCount)) {
        throw CommandError("usage: " + usage);
    }
}

std::string join(const std::vector<std::string>& values) {
    std::ostringstream out;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            out << ' ';
        }
        out << values[i];
    }
    return out.str();
}

std::string printContainer(const Container& container) {
    std::ostringstream out;
    container.print(out);
    return out.str();
}

}  // namespace

std::string Database::upper(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    return value;
}

std::unique_ptr<Container> Database::makeContainer(char type) {
    switch (type) {
        case 'M':
            return std::make_unique<Array<std::string>>();
        case 'F':
            return std::make_unique<SinglyLinkedList<std::string>>();
        case 'L':
            return std::make_unique<DoublyLinkedList<std::string>>();
        case 'S':
            return std::make_unique<Stack<std::string>>();
        case 'Q':
            return std::make_unique<Queue<std::string>>();
        case 'H':
            return std::make_unique<ChainedHashTable<std::string>>();
        case 'C':
            return std::make_unique<CuckooHashTable<std::string>>();
        case 'T':
            return std::make_unique<CompleteBinaryTree<std::string>>();
        default:
            return nullptr;
    }
}

Database::Record* Database::findRecord(const std::string& name) {
    const auto iterator = records_.find(name);
    return iterator == records_.end() ? nullptr : &iterator->second;
}

const Database::Record* Database::findRecord(const std::string& name) const {
    const auto iterator = records_.find(name);
    return iterator == records_.end() ? nullptr : &iterator->second;
}

Container& Database::getOrCreate(const std::string& name, char type) {
    if (Record* record = findRecord(name); record != nullptr) {
        if (record->type != type) {
            throw CommandError("container '" + name + "' has another type");
        }
        return *record->container;
    }
    auto container = makeContainer(type);
    if (!container) {
        throw CommandError("unknown container type");
    }
    Record record{type, name, std::move(container)};
    auto [iterator, inserted] = records_.emplace(name, std::move(record));
    (void)inserted;
    return *iterator->second.container;
}

Container& Database::getExisting(const std::string& name, char type) {
    Record* record = findRecord(name);
    if (record == nullptr) {
        throw CommandError("container '" + name + "' not found");
    }
    if (record->type != type) {
        throw CommandError("container '" + name + "' has another type");
    }
    return *record->container;
}

Database::Record& Database::getRecord(const std::string& name) {
    Record* record = findRecord(name);
    if (record == nullptr) {
        throw CommandError("container '" + name + "' not found");
    }
    return *record;
}

const Database::Record& Database::getRecord(const std::string& name) const {
    const Record* record = findRecord(name);
    if (record == nullptr) {
        throw CommandError("container '" + name + "' not found");
    }
    return *record;
}

std::size_t Database::parseIndex(const std::string& token) {
    try {
        std::size_t position = 0;
        const long long value = std::stoll(token, &position);
        if (position != token.size() || value < 0) {
            throw CommandError("invalid index: " + token);
        }
        return static_cast<std::size_t>(value);
    } catch (const std::exception&) {
        throw CommandError("invalid index: " + token);
    }
}

void Database::clear() noexcept {
    records_.clear();
    changed_ = false;
}

std::vector<std::string> Database::names() const {
    std::vector<std::string> result;
    result.reserve(records_.size());
    for (const auto& [name, record] : records_) {
        (void)record;
        result.push_back(name);
    }
    return result;
}

std::string Database::execute(const std::string& query) {
    std::istringstream input(query);
    std::vector<std::string> tokens;
    for (std::string token; input >> token;) {
        tokens.push_back(token);
    }
    if (tokens.empty()) {
        throw CommandError("empty query");
    }

    const std::string command = upper(tokens[0]);
    if (command == "HELP") {
        return "commands: MCREATE MPUSH MINSERT MGET MSET MDEL MLEN | "
               "FCREATE FPUSHHEAD FPUSHTAIL FPUSHBEFORE FPUSHAFTER FDELHEAD FDELTAIL "
               "FDELBEFORE FDELAFTER FDELVAL FGET FFIND FREVERSE | "
               "L... | SPUSH SPOP SPEEK | QPUSH QPOP QPEEK | "
               "HCREATE HSET HGET HDEL HCONTAINS HLEN HSTAT | "
               "CCREATE CSET CGET CDEL CCONTAINS CLEN CSTAT | "
               "TINSERT TBUILD TFIND TGET TISCOMPLETE TISFULL TINORDER TPREORDER "
               "TPOSTORDER TBFS | PRINT";
    }

    if (command == "PRINT") {
        requireArgs(tokens, 2, 2, "PRINT name");
        return printContainer(*getRecord(tokens[1]).container);
    }

    const char type = command.empty() ? '\0' : command[0];
    if (std::string("MFLSQHCT").find(type) == std::string::npos) {
        throw CommandError("unknown command: " + tokens[0]);
    }

    if (type == 'M') {
        if (command == "MCREATE") {
            requireArgs(tokens, 2, 3, "MCREATE name [capacity]");
            if (Record* record = findRecord(tokens[1]); record != nullptr) {
                if (record->type != 'M') {
                    throw CommandError("container '" + tokens[1] + "' has another type");
                }
                return "OK";
            }
            const std::size_t capacity = tokens.size() == 3 ? parseIndex(tokens[2]) : 4;
            if (capacity == 0) {
                throw CommandError("capacity must be positive");
            }
            records_.emplace(
                tokens[1], Record{'M', tokens[1], std::make_unique<Array<std::string>>(capacity)});
            changed_ = true;
            return "OK";
        }
        if (command == "MPUSH") {
            requireArgs(tokens, 3, 3, "MPUSH name value");
            auto& array = dynamic_cast<Array<std::string>&>(getOrCreate(tokens[1], 'M'));
            array.pushBack(tokens[2]);
            changed_ = true;
            return tokens[2];
        }
        if (command == "MINSERT") {
            requireArgs(tokens, 4, 4, "MINSERT name index value");
            auto& array = dynamic_cast<Array<std::string>&>(getOrCreate(tokens[1], 'M'));
            const std::size_t index = parseIndex(tokens[2]);
            if (!array.insertAt(index, tokens[3])) {
                throw CommandError("index out of range");
            }
            changed_ = true;
            return tokens[3];
        }
        if (command == "MGET") {
            requireArgs(tokens, 3, 3, "MGET name index");
            auto& array = dynamic_cast<Array<std::string>&>(getExisting(tokens[1], 'M'));
            std::string value;
            if (!array.getAt(parseIndex(tokens[2]), value)) {
                throw CommandError("index out of range");
            }
            return value;
        }
        if (command == "MSET") {
            requireArgs(tokens, 4, 4, "MSET name index value");
            auto& array = dynamic_cast<Array<std::string>&>(getExisting(tokens[1], 'M'));
            if (!array.setAt(parseIndex(tokens[2]), tokens[3])) {
                throw CommandError("index out of range");
            }
            changed_ = true;
            return tokens[3];
        }
        if (command == "MDEL") {
            requireArgs(tokens, 3, 3, "MDEL name index");
            auto& array = dynamic_cast<Array<std::string>&>(getExisting(tokens[1], 'M'));
            std::string value;
            const std::size_t index = parseIndex(tokens[2]);
            if (!array.getAt(index, value) || !array.removeAt(index)) {
                throw CommandError("index out of range");
            }
            changed_ = true;
            return value;
        }
        if (command == "MLEN") {
            requireArgs(tokens, 2, 2, "MLEN name");
            return std::to_string(getExisting(tokens[1], 'M').size());
        }
        if (command == "MPRINT") {
            requireArgs(tokens, 2, 2, "MPRINT name");
            return printContainer(getExisting(tokens[1], 'M'));
        }
        throw CommandError("unknown command: " + tokens[0]);
    }

    if (type == 'F' || type == 'L') {
        const bool singly = type == 'F';
        const std::string prefix(1, type);
        const auto createName = prefix + "CREATE";
        if (command == createName) {
            requireArgs(tokens, 2, 2, prefix + "CREATE name");
            if (Record* record = findRecord(tokens[1]); record != nullptr) {
                if (record->type != type) {
                    throw CommandError("container '" + tokens[1] + "' has another type");
                }
                return "OK";
            }
            if (singly) {
                records_.emplace(
                    tokens[1],
                    Record{'F', tokens[1], std::make_unique<SinglyLinkedList<std::string>>()});
            } else {
                records_.emplace(
                    tokens[1],
                    Record{'L', tokens[1], std::make_unique<DoublyLinkedList<std::string>>()});
            }
            changed_ = true;
            return "OK";
        }

        auto listOf = [&](bool needExisting) -> Container& {
            return needExisting ? getExisting(tokens[1], type) : getOrCreate(tokens[1], type);
        };

        const auto pushHead = prefix + "PUSHHEAD";
        const auto pushTail = prefix + "PUSHTAIL";
        const auto pushBefore = prefix + "PUSHBEFORE";
        const auto pushAfter = prefix + "PUSHAFTER";
        const auto delHead = prefix + "DELHEAD";
        const auto delTail = prefix + "DELTAIL";
        const auto delBefore = prefix + "DELBEFORE";
        const auto delAfter = prefix + "DELAFTER";
        const auto delValue = prefix + "DELVAL";
        const auto getCommand = prefix + "GET";
        const auto findCommand = prefix + "FIND";
        const auto reverseCommand = prefix + "REVERSE";
        const auto printCommand = prefix + "PRINT";
        const auto printReverseCommand = prefix + "PRINTREV";

        if (command == pushHead) {
            requireArgs(tokens, 3, 3, command + " name value");
            if (singly) {
                dynamic_cast<SinglyLinkedList<std::string>&>(listOf(false)).pushFront(tokens[2]);
            } else {
                dynamic_cast<DoublyLinkedList<std::string>&>(listOf(false)).pushFront(tokens[2]);
            }
            changed_ = true;
            return tokens[2];
        }
        if (command == pushTail) {
            requireArgs(tokens, 3, 3, command + " name value");
            if (singly) {
                dynamic_cast<SinglyLinkedList<std::string>&>(listOf(false)).pushBack(tokens[2]);
            } else {
                dynamic_cast<DoublyLinkedList<std::string>&>(listOf(false)).pushBack(tokens[2]);
            }
            changed_ = true;
            return tokens[2];
        }
        if (command == pushBefore || command == pushAfter) {
            requireArgs(tokens, 4, 4, command + " name reference value");
            bool ok = false;
            if (singly) {
                auto& list = dynamic_cast<SinglyLinkedList<std::string>&>(listOf(false));
                ok = command == pushBefore ? list.insertBefore(tokens[2], tokens[3])
                                           : list.insertAfter(tokens[2], tokens[3]);
            } else {
                auto& list = dynamic_cast<DoublyLinkedList<std::string>&>(listOf(false));
                ok = command == pushBefore ? list.insertBefore(tokens[2], tokens[3])
                                           : list.insertAfter(tokens[2], tokens[3]);
            }
            if (!ok) {
                throw CommandError("reference value not found");
            }
            changed_ = true;
            return tokens[3];
        }
        if (command == delHead || command == delTail) {
            requireArgs(tokens, 2, 2, command + " name");
            std::optional<std::string> removed;
            if (singly) {
                auto& list = dynamic_cast<SinglyLinkedList<std::string>&>(listOf(true));
                removed = command == delHead ? list.popFront() : list.popBack();
            } else {
                auto& list = dynamic_cast<DoublyLinkedList<std::string>&>(listOf(true));
                removed = command == delHead ? list.popFront() : list.popBack();
            }
            if (!removed.has_value()) {
                throw CommandError("list is empty");
            }
            changed_ = true;
            return *removed;
        }
        if (command == delBefore || command == delAfter) {
            requireArgs(tokens, 3, 3, command + " name reference");
            std::optional<std::string> removed;
            if (singly) {
                auto& list = dynamic_cast<SinglyLinkedList<std::string>&>(listOf(true));
                removed = command == delBefore ? list.removeBefore(tokens[2])
                                               : list.removeAfter(tokens[2]);
            } else {
                auto& list = dynamic_cast<DoublyLinkedList<std::string>&>(listOf(true));
                removed = command == delBefore ? list.removeBefore(tokens[2])
                                               : list.removeAfter(tokens[2]);
            }
            if (!removed.has_value()) {
                throw CommandError("neighbour element not found");
            }
            changed_ = true;
            return *removed;
        }
        if (command == delValue) {
            requireArgs(tokens, 3, 3, command + " name value");
            std::optional<std::string> removed;
            if (singly) {
                removed = dynamic_cast<SinglyLinkedList<std::string>&>(listOf(true))
                              .removeValue(tokens[2]);
            } else {
                removed = dynamic_cast<DoublyLinkedList<std::string>&>(listOf(true))
                              .removeValue(tokens[2]);
            }
            if (!removed.has_value()) {
                throw CommandError("value not found");
            }
            changed_ = true;
            return *removed;
        }
        if (command == getCommand) {
            requireArgs(tokens, 3, 3, command + " name index");
            std::string value;
            bool ok = false;
            if (singly) {
                ok = dynamic_cast<SinglyLinkedList<std::string>&>(listOf(true))
                         .get(parseIndex(tokens[2]), value);
            } else {
                ok = dynamic_cast<DoublyLinkedList<std::string>&>(listOf(true))
                         .get(parseIndex(tokens[2]), value);
            }
            if (!ok) {
                throw CommandError("index out of range");
            }
            return value;
        }
        if (command == findCommand) {
            requireArgs(tokens, 3, 3, command + " name value");
            bool found = false;
            if (singly) {
                found =
                    dynamic_cast<SinglyLinkedList<std::string>&>(listOf(true)).find(tokens[2]) !=
                    nullptr;
            } else {
                found =
                    dynamic_cast<DoublyLinkedList<std::string>&>(listOf(true)).find(tokens[2]) !=
                    nullptr;
            }
            return found ? "TRUE" : "FALSE";
        }
        if (command == reverseCommand) {
            requireArgs(tokens, 2, 2, command + " name");
            if (singly) {
                dynamic_cast<SinglyLinkedList<std::string>&>(listOf(true)).reverse();
            } else {
                dynamic_cast<DoublyLinkedList<std::string>&>(listOf(true)).reverse();
            }
            changed_ = true;
            return "OK";
        }
        if (command == printCommand) {
            requireArgs(tokens, 2, 2, command + " name");
            return printContainer(listOf(true));
        }
        if (command == printReverseCommand) {
            requireArgs(tokens, 2, 2, command + " name");
            std::ostringstream out;
            if (singly) {
                dynamic_cast<SinglyLinkedList<std::string>&>(listOf(true)).printReverse(out);
            } else {
                dynamic_cast<DoublyLinkedList<std::string>&>(listOf(true)).printReverse(out);
            }
            return out.str();
        }
        throw CommandError("unknown command: " + tokens[0]);
    }

    if (type == 'S') {
        if (command == "SPUSH") {
            requireArgs(tokens, 3, 3, "SPUSH name value");
            dynamic_cast<Stack<std::string>&>(getOrCreate(tokens[1], 'S')).push(tokens[2]);
            changed_ = true;
            return tokens[2];
        }
        if (command == "SPOP") {
            requireArgs(tokens, 2, 2, "SPOP name");
            auto& stack = dynamic_cast<Stack<std::string>&>(getExisting(tokens[1], 'S'));
            if (stack.empty()) {
                throw CommandError("stack is empty");
            }
            changed_ = true;
            return stack.pop();
        }
        if (command == "SPEEK") {
            requireArgs(tokens, 2, 2, "SPEEK name");
            auto& stack = dynamic_cast<Stack<std::string>&>(getExisting(tokens[1], 'S'));
            if (stack.empty()) {
                throw CommandError("stack is empty");
            }
            return stack.top();
        }
        if (command == "SPRINT") {
            requireArgs(tokens, 2, 2, "SPRINT name");
            return printContainer(getExisting(tokens[1], 'S'));
        }
        throw CommandError("unknown command: " + tokens[0]);
    }

    if (type == 'Q') {
        if (command == "QPUSH") {
            requireArgs(tokens, 3, 3, "QPUSH name value");
            dynamic_cast<Queue<std::string>&>(getOrCreate(tokens[1], 'Q')).push(tokens[2]);
            changed_ = true;
            return tokens[2];
        }
        if (command == "QPOP") {
            requireArgs(tokens, 2, 2, "QPOP name");
            auto& queue = dynamic_cast<Queue<std::string>&>(getExisting(tokens[1], 'Q'));
            if (queue.empty()) {
                throw CommandError("queue is empty");
            }
            changed_ = true;
            return queue.pop();
        }
        if (command == "QPEEK") {
            requireArgs(tokens, 2, 2, "QPEEK name");
            auto& queue = dynamic_cast<Queue<std::string>&>(getExisting(tokens[1], 'Q'));
            if (queue.empty()) {
                throw CommandError("queue is empty");
            }
            return queue.front();
        }
        if (command == "QPRINT") {
            requireArgs(tokens, 2, 2, "QPRINT name");
            return printContainer(getExisting(tokens[1], 'Q'));
        }
        throw CommandError("unknown command: " + tokens[0]);
    }

    if (type == 'H' || type == 'C') {
        const bool chained = type == 'H';
        const std::string prefix(1, type);
        const auto createName = prefix + "CREATE";
        if (command == createName) {
            requireArgs(tokens, 2, 3, command + " name [capacity]");
            if (Record* record = findRecord(tokens[1]); record != nullptr) {
                if (record->type != type) {
                    throw CommandError("container '" + tokens[1] + "' has another type");
                }
                return "OK";
            }
            const std::size_t capacity = tokens.size() == 3 ? parseIndex(tokens[2]) : 16;
            if (capacity == 0) {
                throw CommandError("capacity must be positive");
            }
            if (chained) {
                records_.emplace(tokens[1],
                                 Record{'H', tokens[1],
                                        std::make_unique<ChainedHashTable<std::string>>(capacity)});
            } else {
                records_.emplace(tokens[1],
                                 Record{'C', tokens[1],
                                        std::make_unique<CuckooHashTable<std::string>>(capacity)});
            }
            changed_ = true;
            return "OK";
        }

        auto tableOf = [&](bool needExisting) -> Container& {
            return needExisting ? getExisting(tokens[1], type) : getOrCreate(tokens[1], type);
        };
        const auto setCommand = prefix + "SET";
        const auto getCommand = prefix + "GET";
        const auto delCommand = prefix + "DEL";
        const auto containsCommand = prefix + "CONTAINS";
        const auto lenCommand = prefix + "LEN";
        const auto printCommand = prefix + "PRINT";
        const auto statCommand = prefix + "STAT";

        if (command == setCommand) {
            requireArgs(tokens, 4, 4, command + " name key value");
            if (chained) {
                dynamic_cast<ChainedHashTable<std::string>&>(tableOf(false))
                    .set(tokens[2], tokens[3]);
            } else {
                dynamic_cast<CuckooHashTable<std::string>&>(tableOf(false))
                    .set(tokens[2], tokens[3]);
            }
            changed_ = true;
            return tokens[3];
        }
        if (command == getCommand) {
            requireArgs(tokens, 3, 3, command + " name key");
            std::string value;
            bool found = false;
            if (chained) {
                found = dynamic_cast<ChainedHashTable<std::string>&>(tableOf(true))
                            .get(tokens[2], value);
            } else {
                found = dynamic_cast<CuckooHashTable<std::string>&>(tableOf(true))
                            .get(tokens[2], value);
            }
            if (!found) {
                throw CommandError("key not found");
            }
            return value;
        }
        if (command == delCommand) {
            requireArgs(tokens, 3, 3, command + " name key");
            bool removed = false;
            if (chained) {
                removed =
                    dynamic_cast<ChainedHashTable<std::string>&>(tableOf(true)).remove(tokens[2]);
            } else {
                removed =
                    dynamic_cast<CuckooHashTable<std::string>&>(tableOf(true)).remove(tokens[2]);
            }
            if (!removed) {
                throw CommandError("key not found");
            }
            changed_ = true;
            return "TRUE";
        }
        if (command == containsCommand) {
            requireArgs(tokens, 3, 3, command + " name key");
            bool found = false;
            if (chained) {
                found =
                    dynamic_cast<ChainedHashTable<std::string>&>(tableOf(true)).contains(tokens[2]);
            } else {
                found =
                    dynamic_cast<CuckooHashTable<std::string>&>(tableOf(true)).contains(tokens[2]);
            }
            return found ? "TRUE" : "FALSE";
        }
        if (command == lenCommand) {
            requireArgs(tokens, 2, 2, command + " name");
            return std::to_string(tableOf(true).size());
        }
        if (command == printCommand) {
            requireArgs(tokens, 2, 2, command + " name");
            return printContainer(tableOf(true));
        }
        if (command == statCommand) {
            requireArgs(tokens, 2, 2, command + " name");
            std::ostringstream out;
            out << std::fixed << std::setprecision(3);
            if (chained) {
                auto& table = dynamic_cast<ChainedHashTable<std::string>&>(tableOf(true));
                out << "buckets=" << table.bucketCount() << ", size=" << table.size()
                    << ", load=" << table.loadFactor();
            } else {
                auto& table = dynamic_cast<CuckooHashTable<std::string>&>(tableOf(true));
                out << "capacity=" << table.bucketCount() << ", size=" << table.size()
                    << ", load=" << table.loadFactor();
            }
            return out.str();
        }
        throw CommandError("unknown command: " + tokens[0]);
    }

    if (type == 'T') {
        if (command == "TINSERT") {
            requireArgs(tokens, 3, 3, "TINSERT name value");
            dynamic_cast<CompleteBinaryTree<std::string>&>(getOrCreate(tokens[1], 'T'))
                .insert(tokens[2]);
            changed_ = true;
            return tokens[2];
        }
        if (command == "TBUILD") {
            requireArgs(tokens, 3, 0, "TBUILD name value...");
            std::vector<std::optional<std::string>> nodes;
            nodes.reserve(tokens.size() - 2);
            for (std::size_t i = 2; i < tokens.size(); ++i) {
                if (tokens[i] == "#") {
                    nodes.emplace_back(std::nullopt);
                } else {
                    nodes.emplace_back(tokens[i]);
                }
            }
            dynamic_cast<CompleteBinaryTree<std::string>&>(getOrCreate(tokens[1], 'T'))
                .buildFromLevelOrder(nodes);
            changed_ = true;
            return "OK";
        }
        if (command == "TFIND") {
            requireArgs(tokens, 3, 3, "TFIND name value");
            const bool found =
                dynamic_cast<CompleteBinaryTree<std::string>&>(getExisting(tokens[1], 'T'))
                    .search(tokens[2]);
            return found ? "TRUE" : "FALSE";
        }
        if (command == "TGET") {
            requireArgs(tokens, 3, 3, "TGET name index");
            std::string value;
            if (!dynamic_cast<CompleteBinaryTree<std::string>&>(getExisting(tokens[1], 'T'))
                     .get(parseIndex(tokens[2]), value)) {
                throw CommandError("index is empty or out of range");
            }
            return value;
        }
        if (command == "TISCOMPLETE" || command == "TISFULL") {
            requireArgs(tokens, 2, 2, command + " name");
            auto& tree =
                dynamic_cast<CompleteBinaryTree<std::string>&>(getExisting(tokens[1], 'T'));
            const bool result = command == "TISCOMPLETE" ? tree.isComplete() : tree.isFull();
            return result ? "TRUE" : "FALSE";
        }
        if (command == "TINORDER" || command == "TPREORDER" || command == "TPOSTORDER" ||
            command == "TBFS") {
            requireArgs(tokens, 2, 2, command + " name");
            auto& tree =
                dynamic_cast<CompleteBinaryTree<std::string>&>(getExisting(tokens[1], 'T'));
            std::vector<std::string> values;
            if (command == "TINORDER") {
                values = tree.inorder();
            } else if (command == "TPREORDER") {
                values = tree.preorder();
            } else if (command == "TPOSTORDER") {
                values = tree.postorder();
            } else {
                values = tree.bfs();
            }
            return join(values);
        }
        if (command == "TPRINT") {
            requireArgs(tokens, 2, 2, "TPRINT name");
            return printContainer(getExisting(tokens[1], 'T'));
        }
        throw CommandError("unknown command: " + tokens[0]);
    }

    throw CommandError("unknown command: " + tokens[0]);
}

Format Database::resolveFormat(const std::filesystem::path& path, Format format) {
    if (format != Format::Auto) {
        return format;
    }
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    if (extension == ".txt" || extension == ".json" || extension == ".text" ||
        extension == ".lr3t") {
        return Format::Text;
    }
    return Format::Binary;
}

void Database::load(const std::filesystem::path& path, Format format) {
    std::error_code error;
    if (!std::filesystem::exists(path, error)) {
        clear();
        return;
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw CommandError("cannot open database file: " + path.string());
    }
    input.seekg(0, std::ios::end);
    if (input.tellg() == 0) {
        clear();
        return;
    }
    input.seekg(0, std::ios::beg);

    if (format == Format::Auto) {
        char prefixBuffer[7] = {};
        input.read(prefixBuffer, sizeof(prefixBuffer));
        const std::string prefix(prefixBuffer, static_cast<std::size_t>(input.gcount()));
        input.clear();
        input.seekg(0, std::ios::beg);
        if (prefix.rfind(kMagic, 0) == 0) {
            format = Format::Binary;
        } else if (prefix.rfind("LR3TEXT", 0) == 0) {
            format = Format::Text;
        } else {
            throw SerializationError("unknown database format");
        }
    }

    if (format == Format::Binary) {
        loadBinary(input);
    } else {
        loadText(input);
    }
}

void Database::loadBinary(std::istream& input) {
    BinaryReader reader(input);
    readMagic(reader, kMagic);
    const std::uint32_t fileVersion = reader.readU32();
    if (fileVersion != kVersion) {
        throw SerializationError("unsupported database version");
    }
    const std::uint32_t count = reader.readU32();
    if (count > 1'000'000U) {
        throw SerializationError("database has too many records");
    }

    Database loaded;
    for (std::uint32_t index = 0; index < count; ++index) {
        const char type = static_cast<char>(reader.readU8());
        const std::string name = reader.readString();
        const std::uint32_t payloadSize = reader.readU32();
        if (payloadSize > kMaxPayload) {
            throw SerializationError("record payload is too large");
        }
        std::string payload(payloadSize, '\0');
        reader.readRaw(payload.data(), payload.size());
        auto container = makeContainer(type);
        if (!container) {
            throw SerializationError("unknown record type in database");
        }
        std::istringstream payloadStream(payload);
        BinaryReader payloadReader(payloadStream);
        auto* serializable = dynamic_cast<Serializable*>(container.get());
        if (serializable == nullptr) {
            throw SerializationError("record is not binary-serializable");
        }
        serializable->deserialize(payloadReader);
        if (!payloadReader.eof()) {
            throw SerializationError("trailing bytes in record payload");
        }
        const auto [iterator, inserted] =
            loaded.records_.emplace(name, Record{type, name, std::move(container)});
        (void)iterator;
        if (!inserted) {
            throw SerializationError("duplicate container name in database");
        }
    }
    loaded.changed_ = false;
    *this = std::move(loaded);
}

void Database::loadText(std::istream& input) {
    std::string header;
    if (!std::getline(input, header)) {
        throw SerializationError("empty text database");
    }
    std::istringstream headerStream(header);
    std::string magic;
    std::uint32_t fileVersion = 0;
    headerStream >> magic >> fileVersion;
    if (magic != "LR3TEXT" || fileVersion != kVersion) {
        throw SerializationError("unsupported text database header");
    }

    Database loaded;
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        std::istringstream row(line);
        char type = '\0';
        std::string name;
        row >> type >> std::quoted(name);
        if (!row) {
            throw SerializationError("invalid text database record");
        }
        auto container = makeContainer(type);
        if (!container) {
            throw SerializationError("unknown record type in database");
        }
        auto* textSerializable = dynamic_cast<TextSerializable*>(container.get());
        if (textSerializable == nullptr) {
            throw SerializationError("record is not text-serializable");
        }
        textSerializable->deserializeText(row);
        row >> std::ws;
        if (!row.eof()) {
            throw SerializationError("trailing text data in record");
        }
        const auto [iterator, inserted] =
            loaded.records_.emplace(name, Record{type, name, std::move(container)});
        (void)iterator;
        if (!inserted) {
            throw SerializationError("duplicate container name in database");
        }
    }
    loaded.changed_ = false;
    *this = std::move(loaded);
}

void Database::saveBinary(std::ostream& output) const {
    BinaryWriter writer(output);
    writeMagic(writer, kMagic);
    writer.writeU32(kVersion);
    writer.writeU32(static_cast<std::uint32_t>(records_.size()));
    for (const auto& [name, record] : records_) {
        writer.writeU8(static_cast<std::uint8_t>(record.type));
        writer.writeString(name);
        std::ostringstream payload;
        BinaryWriter payloadWriter(payload);
        const auto* serializable = dynamic_cast<const Serializable*>(record.container.get());
        if (serializable == nullptr) {
            throw SerializationError("container is not binary-serializable");
        }
        serializable->serialize(payloadWriter);
        const std::string data = payload.str();
        writer.writeU32(static_cast<std::uint32_t>(data.size()));
        writer.writeRaw(data.data(), data.size());
    }
}

void Database::saveText(std::ostream& output) const {
    output << "LR3TEXT " << kVersion << '\n';
    for (const auto& [name, record] : records_) {
        const auto* serializable = dynamic_cast<const TextSerializable*>(record.container.get());
        if (serializable == nullptr) {
            throw SerializationError("container is not text-serializable");
        }
        output << record.type << ' ' << std::quoted(name) << ' ';
        serializable->serializeText(output);
        output << '\n';
    }
}

void Database::save(const std::filesystem::path& path, Format format) const {
    if (path.has_parent_path()) {
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
    }
    std::filesystem::path temporary = path;
    temporary += ".tmp";
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw CommandError("cannot create database file: " + temporary.string());
    }

    format = resolveFormat(path, format);
    if (format == Format::Binary) {
        saveBinary(output);
    } else {
        saveText(output);
    }
    output.flush();
    if (!output) {
        throw CommandError("failed to write database file");
    }
    output.close();
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::filesystem::remove(path, error);
        error.clear();
        std::filesystem::rename(temporary, path, error);
        if (error) {
            throw CommandError("failed to replace database file: " + error.message());
        }
    }
}

}  // namespace lr3
