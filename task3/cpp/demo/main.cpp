#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "database.hpp"

namespace {

void printUsage(std::ostream& out, const char* program) {
    out << "Usage: " << program
        << " [--file <path>] [--format auto|binary|text] [--query <command>]\n"
        << "  --file    database file (default: data.bin)\n"
        << "  --format  auto, binary or text (default: auto)\n"
        << "  --query   one command to execute; without it an interactive REPL starts\n"
        << "  --help    show this help\n";
}

bool parseFormat(const std::string& value, lr3::Format& format) {
    std::string lower = value;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    if (lower == "auto") {
        format = lr3::Format::Auto;
        return true;
    }
    if (lower == "binary" || lower == "bin") {
        format = lr3::Format::Binary;
        return true;
    }
    if (lower == "text" || lower == "txt" || lower == "json") {
        format = lr3::Format::Text;
        return true;
    }
    return false;
}

std::string formatResponse(const std::string& value) {
    return "-> " + value;
}

}  // namespace

int main(int argc, char** argv) {
    std::filesystem::path file = "data.bin";
    lr3::Format format = lr3::Format::Auto;
    std::string query;
    bool hasQuery = false;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--help" || argument == "-h") {
            printUsage(std::cout, argv[0]);
            return 0;
        }
        if (argument == "--file" && i + 1 < argc) {
            file = argv[++i];
            continue;
        }
        if (argument.rfind("--file=", 0) == 0) {
            file = argument.substr(7);
            continue;
        }
        if (argument == "--query" && i + 1 < argc) {
            query = argv[++i];
            hasQuery = true;
            continue;
        }
        if (argument.rfind("--query=", 0) == 0) {
            query = argument.substr(8);
            hasQuery = true;
            continue;
        }
        if (argument == "--format" && i + 1 < argc) {
            if (!parseFormat(argv[++i], format)) {
                std::cerr << "-> ERROR: unknown format\n";
                return 1;
            }
            continue;
        }
        if (argument.rfind("--format=", 0) == 0) {
            if (!parseFormat(argument.substr(9), format)) {
                std::cerr << "-> ERROR: unknown format\n";
                return 1;
            }
            continue;
        }
        std::cerr << "Unknown argument: " << argument << '\n';
        printUsage(std::cerr, argv[0]);
        return 1;
    }

    lr3::Database database;
    try {
        database.load(file, format);
    } catch (const std::exception& error) {
        std::cerr << "-> ERROR: " << error.what() << '\n';
        return 1;
    }

    if (hasQuery) {
        try {
            std::cout << formatResponse(database.execute(query)) << '\n';
            if (database.changed()) {
                database.save(file, format);
            }
            return 0;
        } catch (const std::exception& error) {
            std::cout << "-> ERROR: " << error.what() << '\n';
            return 1;
        }
    }

    std::string line;
    while (true) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) {
            break;
        }
        if (line == "EXIT" || line == "QUIT" || line == "exit" || line == "quit") {
            break;
        }
        if (line.empty()) {
            continue;
        }
        try {
            std::cout << formatResponse(database.execute(line)) << '\n';
            if (database.changed()) {
                database.save(file, format);
            }
        } catch (const std::exception& error) {
            std::cout << "-> ERROR: " << error.what() << '\n';
        }
    }
    return 0;
}
