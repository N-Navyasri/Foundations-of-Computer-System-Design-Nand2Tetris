#include "Parser.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cctype>

std::unordered_set<std::string> Parser::arithmetic;

void Parser::init_arithmetic() {
    arithmetic = {
        "add", "sub", "neg",
        "eq", "gt", "lt",
        "and", "or", "not"
    };
}

Parser::Parser(const std::string &file) : currentIndex(0) {
    if (arithmetic.empty()) {
        init_arithmetic();
    }

    std::ifstream inputFile(file);
    if (!inputFile.is_open()) {
        throw std::runtime_error("Could not open file: " + file);
    }

    std::string rawLine;
    while (std::getline(inputFile, rawLine)) {
        auto commentPos = rawLine.find("//");
        if (commentPos != std::string::npos) {
            rawLine = rawLine.substr(0, commentPos);
        }

        auto trimmedStart = rawLine.find_first_not_of(" \t\r\n");
        auto trimmedEnd   = rawLine.find_last_not_of(" \t\r\n");
        if (trimmedStart != std::string::npos && trimmedEnd != std::string::npos) {
            cleanedCommands.push_back(rawLine.substr(trimmedStart, trimmedEnd - trimmedStart + 1));
        }
    }
}

bool Parser::hasMoreCommands() {
    return currentIndex < static_cast<int>(cleanedCommands.size());
}

void Parser::advance() {
    if (!hasMoreCommands()) {
        throw std::runtime_error("No more commands");
    }

    currentLine = cleanedCommands[currentIndex++];
    std::istringstream lineStream(currentLine);
    std::vector<std::string> components;
    std::string part;

    while (lineStream >> part) {
        components.push_back(part);
    }

    if (arithmetic.count(components[0])) {
        argType = C_ARITHMETIC;
        argument1 = components[0];
    } else if (components[0] == "return") {
        argType = C_RETURN;
        argument1 = "return";
    } else {
        if (components[0] == "push") argType = C_PUSH;
        else if (components[0] == "pop") argType = C_POP;
        else if (components[0] == "label") argType = C_LABEL;
        else if (components[0] == "goto") argType = C_GOTO;
        else if (components[0] == "if-goto") argType = C_IF;
        else if (components[0] == "function") argType = C_FUNCTION;
        else if (components[0] == "call") argType = C_CALL;
        else throw std::runtime_error("Unknown command: " + components[0]);

        argument1 = components[1];
        if (argType == C_PUSH || argType == C_POP || argType == C_FUNCTION || argType == C_CALL) {
            argument2 = std::stoi(components[2]);
        }
    }
}

Parser::CommandType Parser::commandType() {
    return argType;
}

std::string Parser::arg1() {
    if (argType == C_RETURN) {
        throw std::runtime_error("arg1() called on RETURN command");
    }
    return argument1;
}

int Parser::arg2() {
    if (argType == C_PUSH || argType == C_POP || argType == C_FUNCTION || argType == C_CALL) {
        return argument2;
    }
    throw std::runtime_error("arg2() not applicable for this command");
}

