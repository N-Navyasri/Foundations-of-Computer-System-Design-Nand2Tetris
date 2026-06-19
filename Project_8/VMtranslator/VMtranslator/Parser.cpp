#include "Parser.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cctype>
using namespace std;

// initialize static container
std::unordered_set<std::string> Parser::arithmetic;

void Parser::init_arithmetic() {
    arithmetic = {
        "add", "sub", "neg",
        "eq", "gt", "lt",
        "and", "or", "not"
    };
}

Parser::Parser(const std::string &file) : idx(0) {
    // initialize arithmetic set once
    if (arithmetic.empty()) {
        init_arithmetic();
    }

    std::ifstream in(file);
    if (!in.is_open()) {
        throw std::runtime_error("Could not open file: " + file);
    }

    std::string line;
    while (std::getline(in, line)) {
        // remove comments
        auto pos = line.find("//");
        if (pos != std::string::npos) {
            line = line.substr(0, pos);
        }

        // trim whitespace
        auto start = line.find_first_not_of(" \t\r\n");
        auto end   = line.find_last_not_of(" \t\r\n");
        if (start != std::string::npos && end != std::string::npos) {
            cmds.push_back(line.substr(start, end - start + 1));
        }
    }
}

bool Parser::hasMoreCommands() {
    return idx < (int)cmds.size();
}

void Parser::advance() {
    if (!hasMoreCommands()) {
        throw std::runtime_error("No more commands");
    }
    currentCmd = cmds[idx++];
    std::istringstream iss(currentCmd);
    std::vector<std::string> segs;
    std::string token;
    while (iss >> token) {
        segs.push_back(token);
    }

    if (arithmetic.count(segs[0])) {
        argType = C_ARITHMETIC;
        argument1 = segs[0];
    } else if (segs[0] == "return") {
        argType = C_RETURN;
        argument1 = "return";
    } else {
        if (segs[0] == "push") argType = C_PUSH;
        else if (segs[0] == "pop") argType = C_POP;
        else if (segs[0] == "label") argType = C_LABEL;
        else if (segs[0] == "goto") argType = C_GOTO;
        else if (segs[0] == "if-goto") argType = C_IF;
        else if (segs[0] == "function") argType = C_FUNCTION;
        else if (segs[0] == "call") argType = C_CALL;
        else throw std::runtime_error("Unknown command: " + segs[0]);

        argument1 = segs[1];
        if (argType == C_PUSH || argType == C_POP || argType == C_FUNCTION || argType == C_CALL) {
            argument2 = std::stoi(segs[2]);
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
