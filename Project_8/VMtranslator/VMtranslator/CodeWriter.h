#ifndef CODEWRITER_H
#define CODEWRITER_H

#include <string>
#include <fstream>
#include <filesystem>  
#include "Parser.h"
using namespace std;
namespace fs = std::filesystem;
class CodeWriter {
public:
    //string fileName;
    std::ofstream out;
    string current="";

    CodeWriter(const std::string &fileOut);
    void writeInit();
    void writeArithmetic(const std::string &command);
    void writePushPop(Parser::CommandType command, const std::string &segment, int index);
    void writeLabel(const std:: string &segment);
    void writeGoto(const std:: string &segment);
    void writeIf(const std:: string &segment);
    void writeFunction(const std::string &functionName,int nVars);
    void writeCall(const std:: string &functionName,int nArgs,int &count);
    void writeReturn();
    void setFileName(string source) ;
    string fileName;
    void close();

private:
    //std::ofstream out;
    int arthJumpFlag;
};

#endif

