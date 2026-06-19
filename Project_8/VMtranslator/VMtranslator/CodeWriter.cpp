
#include "CodeWriter.h"
#include "Parser.h"
#include <stdexcept>
#include <iostream>
#include <filesystem>  
using namespace std;
namespace fs = std::filesystem;
string popD = "@SP\nAM=M-1\nD=M\n";
CodeWriter::CodeWriter(const std::string &fileOut) : arthJumpFlag(0) {
    out.open(fileOut);
    if (!out.is_open()) {
        throw std::runtime_error("Could not open output file: " + fileOut);
    }
}
void CodeWriter :: writeInit() {
        int b=0;
        out<< "// Bootstrap\n";
        out << "@256\nD=A\n@SP\nM=D\n";
        writeCall("Sys.init",0,b);
    }

void CodeWriter :: setFileName(string source) { fileName = fs::path(source).stem(); }
void CodeWriter::writeLabel(const std:: string &segment){
    out<<"("<<current<<"$"<<segment<<")"<<endl;
}

void CodeWriter::writeGoto(const std:: string &segment){
    out<<"@"<<current<<"$"<<segment<<endl;
    out<<"0;JMP\n";
}

void CodeWriter::writeIf(const std:: string &segment){
    out<<"@SP\nAM=M-1\nD=M\n";
    out<<"@"<<current<<"$"<<segment<<endl;
    out<<"D;JNE"<<endl;
}

void CodeWriter::writeFunction(const std::string &functionName,int nVars){
    current=functionName;
    out<<"("<<functionName<<")"<<endl;
    for(int i=0;i<nVars;i++){
      out<<"@0\nD=A\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
    }
}

void CodeWriter::writeCall(const std:: string &functionName,int nArgs,int &count){
  std::string returnA = "RET_"+functionName+"_"+to_string(count);
  out<<"@"<<returnA<<endl;
  out<<"D=A\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
  std::vector<std::string> ptrs={"LCL","ARG","THIS","THAT"};
  for(const auto& p:ptrs){
    out<<"@"<<p<<endl;
    out<<"D=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
  }
  out<<"@SP\nD=M\n@5\nD=D-A\n@"<<std::to_string(nArgs)<<endl;
  out<<"D=D-A\n@ARG\nM=D\n";
  out<<"@SP\nD=M\n@LCL\nM=D\n";
  out<<"@"<<functionName<<endl;
  out<<"0;JMP\n";
  out<<"("<<returnA<<")"<<endl;
  count++;
}

void CodeWriter::writeReturn(){
  out<<"@LCL\nD=M\n@R13\nM=D\n@5\nA=D-A\nD=M\n@R14\nM=D\n"<<popD<<"@ARG\nA=M\nM=D\n";
        out<<"@ARG\nD=M+1\n@SP\nM=D\n";
        for(int i=1;i<=4;i++){ 
            out<<"@R13\nD=M\n@" << to_string(i) <<"\nA=D-A\nD=M\n"; 
            string seg; switch(i){case 1: seg="THAT"; break; case 2: seg="THIS"; break; case 3: seg="ARG"; break; case 4: seg="LCL"; break;} 
            out<<"@"<<seg<<"\nM=D\n"; 
        }
        out<<"@R14\nA=M\n0;JMP\n";
  /*out<<"@LCL\nD=M\n@R13\nM=D\n";
  out<<"@5\nA=D-A\nD=M\n@R14\nM=D\n";
  out<<"@SP\nM=M-1\nA=M\nD=M\n@ARG\nA=M\nM=D\n";
  out<<"@ARG\nD=M+1\n@SP\nM=D\n";
  std::vector<std::string> ptrs={"THAT","THIS","ARG","LCL"};
  for(const auto& p:ptrs){
    out<<"@R13\nM=M-1\nA=M\nD=M\n@"<<p<<endl;
    out<<"M=D\n";
  }
  out<<"@R14\nA=M\n0;JMP\n";*/
  
}
void CodeWriter::writeArithmetic(const std::string &command) {
    if (command == "add" || command == "sub" || command == "and" || command == "or") {
        out << "@SP\nAM=M-1\nD=M\nA=A-1\n";
        if (command == "add") out << "M=M+D\n";
        else if (command == "sub") out << "M=M-D\n";
        else if (command == "and") out << "M=M&D\n";
        else if (command == "or") out << "M=M|D\n";
    } else if (command == "neg" || command == "not") {
        out << "@SP\nA=M-1\n";
        if (command == "neg") out << "M=-M\n";
        else out << "M=!M\n";
    } else if (command == "eq" || command == "gt" || command == "lt") {
        std::string labelTrue = "TRUE" + std::to_string(arthJumpFlag);
        std::string labelEnd  = "END" + std::to_string(arthJumpFlag);
        arthJumpFlag++;

        out << "@SP\nAM=M-1\nD=M\nA=A-1\nD=M-D\n";
        out << "@" << labelTrue << "\n";
        if (command == "eq") out << "D;JEQ\n";
        else if (command == "gt") out << "D;JGT\n";
        else if (command == "lt") out << "D;JLT\n";
        out << "@SP\nA=M-1\nM=0\n";
        out << "@" << labelEnd << "\n0;JMP\n";
        out << "(" << labelTrue << ")\n@SP\nA=M-1\nM=-1\n";
        out << "(" << labelEnd << ")\n";
    } else {
        throw std::runtime_error("Unknown arithmetic command: " + command);
    }
}

void CodeWriter::writePushPop(Parser::CommandType command, const std::string &segment, int index) {
    if (command == Parser::C_PUSH) {
        if (segment == "constant") {
            out << "@" << index << "\nD=A\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        } else if (segment == "local" || segment == "argument" || segment == "this" || segment == "that") {
            std::string base;
            if (segment == "local") base = "LCL";
            else if (segment == "argument") base = "ARG";
            else if (segment == "this") base = "THIS";
            else base = "THAT";
            out << "@" << index << "\nD=A\n@" << base << "\nA=M+D\nD=M\n";
            out << "@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        } else if (segment == "temp") {
            out << "@R" << (5 + index) << "\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        } else if (segment == "pointer") {
            if (index == 0) out << "@THIS\nD=M\n";
            else out << "@THAT\nD=M\n";
            out << "@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        } else if (segment == "static") {
            out << "@"<<fileName<<"."<<index<<"\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        }
    } else if (command == Parser::C_POP) {
        if (segment == "local" || segment == "argument" || segment == "this" || segment == "that") {
            std::string base;
            if (segment == "local") base = "LCL";
            else if (segment == "argument") base = "ARG";
            else if (segment == "this") base = "THIS";
            else base = "THAT";
            out << "@" << index << "\nD=A\n@" << base << "\nD=M+D\n@R13\nM=D\n";
            out << "@SP\nAM=M-1\nD=M\n@R13\nA=M\nM=D\n";
        } else if (segment == "temp") {
            out << "@SP\nAM=M-1\nD=M\n@R" << (5 + index) << "\nM=D\n";
        } else if (segment == "pointer") {
            out << "@SP\nAM=M-1\nD=M\n";
            if (index == 0) out << "@THIS\nM=D\n";
            else out << "@THAT\nM=D\n";
        } else if (segment == "static") {
            out << "@SP\nAM=M-1\nD=M\n@"<<fileName<<"."<<index<<"\nM=D\n";
        }
    } else {
        throw std::runtime_error("writePushPop called with non-push/pop command");
    }
}

void CodeWriter::close() {
    out.close();
}
