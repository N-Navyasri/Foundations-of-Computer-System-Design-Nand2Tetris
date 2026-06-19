#ifndef CODEWRITER_H
#define CODEWRITER_H

#include <string>
#include <fstream>
#include "Parser.h"

class CodeWriter {
public:
    CodeWriter(const std::string &fileOut);
    void writeArithmetic(const std::string &command);
    void writePushPop(Parser::CommandType command, const std::string &segment, int index);
    void close();

private:
    std::ofstream out;
    int arthJumpFlag;
};

#endif

