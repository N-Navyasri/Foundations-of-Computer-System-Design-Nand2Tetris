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

    std::ifstream inputStream(file);
    if (!inputStream.is_open()) {
        throw std::runtime_error("Could not open file: " + file);
    }

    std::string rawLine;
    while (std::getline(inputStream, rawLine)) {
        size_t commentIndex = rawLine.find("//");
        if (commentIndex != std::string::npos) {
            rawLine = rawLine.substr(0, commentIndex);
        }

        size_t trimStart = rawLine.find_first_not_of(" \t\r\n");
        size_t trimEnd   = rawLine.find_last_not_of(" \t\r\n");

        if (trimStart != std::string::npos && trimEnd != std::string::npos) {
            commandLines.push_back(rawLine.substr(trimStart, trimEnd - trimStart + 1));
        }
    }
}

bool Parser::hasMoreCommands() {
    return currentIndex < static_cast<int>(commandLines.size());
}

void Parser::advance() {
    if (!hasMoreCommands()) {
        throw std::runtime_error("No more commands");
    }

    currentCommand = commandLines[currentIndex++];
    std::istringstream tokenizer(currentCommand);
    std::vector<std::string> tokens;
    std::string currentToken;

    while (tokenizer >> currentToken) {
        tokens.push_back(currentToken);
    }

    if (arithmetic.count(tokens[0])) {
        argType = C_ARITHMETIC;
        argument1 = tokens[0];
    } else if (tokens[0] == "return") {
        argType = C_RETURN;
        argument1 = "return";
    } else {
        if (tokens[0] == "push") argType = C_PUSH;
        else if (tokens[0] == "pop") argType = C_POP;
        else if (tokens[0] == "label") argType = C_LABEL;
        else if (tokens[0] == "goto") argType = C_GOTO;
        else if (tokens[0] == "if-goto") argType = C_IF;
        else if (tokens[0] == "function") argType = C_FUNCTION;
        else if (tokens[0] == "call") argType = C_CALL;
        else throw std::runtime_error("Unknown command: " + tokens[0]);

        argument1 = tokens[1];

        if (argType == C_PUSH || argType == C_POP || argType == C_FUNCTION || argType == C_CALL) {
            argument2 = std::stoi(tokens[2]);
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

