#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <unordered_set>

class Parser {
public:
    enum CommandType {
        C_ARITHMETIC,
        C_PUSH,
        C_POP,
        C_LABEL,
        C_GOTO,
        C_IF,
        C_FUNCTION,
        C_RETURN,
        C_CALL
    };

    Parser(const std::string &file);
    bool hasMoreCommands();
    void advance();
    CommandType commandType();
    std::string arg1();
    int arg2();

private:
    static std::unordered_set<std::string> arithmetic;
    static void init_arithmetic();   // stays private

    std::vector<std::string> cmds;
    int idx;
    std::string currentCmd;
    CommandType argType;
    std::string argument1;
    int argument2;
};

#endif
