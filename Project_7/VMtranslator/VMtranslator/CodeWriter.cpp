#include "CodeWriter.h"
#include "Parser.h"
#include <stdexcept>
#include <iostream>

CodeWriter::CodeWriter(const std::string &outputFile) : arithmeticJumpCounter(0) {
    outputStream.open(outputFile);
    if (!outputStream.is_open()) {
        throw std::runtime_error("Could not open output file: " + outputFile);
    }
}

void CodeWriter::writeArithmetic(const std::string &cmd) {
    if (cmd == "add" || cmd == "sub" || cmd == "and" || cmd == "or") {
        outputStream << "@SP\nAM=M-1\nD=M\nA=A-1\n";
        if (cmd == "add") outputStream << "M=M+D\n";
        else if (cmd == "sub") outputStream << "M=M-D\n";
        else if (cmd == "and") outputStream << "M=M&D\n";
        else if (cmd == "or") outputStream << "M=M|D\n";
    } else if (cmd == "neg" || cmd == "not") {
        outputStream << "@SP\nA=M-1\n";
        if (cmd == "neg") outputStream << "M=-M\n";
        else outputStream << "M=!M\n";
    } else if (cmd == "eq" || cmd == "gt" || cmd == "lt") {
        std::string trueLabel = "TRUE" + std::to_string(arithmeticJumpCounter);
        std::string endLabel  = "END" + std::to_string(arithmeticJumpCounter);
        arithmeticJumpCounter++;

        outputStream << "@SP\nAM=M-1\nD=M\nA=A-1\nD=M-D\n";
        outputStream << "@" << trueLabel << "\n";
        if (cmd == "eq") outputStream << "D;JEQ\n";
        else if (cmd == "gt") outputStream << "D;JGT\n";
        else if (cmd == "lt") outputStream << "D;JLT\n";
        outputStream << "@SP\nA=M-1\nM=0\n";
        outputStream << "@" << endLabel << "\n0;JMP\n";
        outputStream << "(" << trueLabel << ")\n@SP\nA=M-1\nM=-1\n";
        outputStream << "(" << endLabel << ")\n";
    } else {
        throw std::runtime_error("Unknown arithmetic command: " + cmd);
    }
}

void CodeWriter::writePushPop(Parser::CommandType cmdType, const std::string &memSegment, int memIndex) {
    if (cmdType == Parser::C_PUSH) {
        if (memSegment == "constant") {
            outputStream << "@" << memIndex << "\nD=A\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        } else if (memSegment == "local" || memSegment == "argument" || memSegment == "this" || memSegment == "that") {
            std::string baseAddr;
            if (memSegment == "local") baseAddr = "LCL";
            else if (memSegment == "argument") baseAddr = "ARG";
            else if (memSegment == "this") baseAddr = "THIS";
            else baseAddr = "THAT";
            outputStream << "@" << memIndex << "\nD=A\n@" << baseAddr << "\nA=M+D\nD=M\n";
            outputStream << "@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        } else if (memSegment == "temp") {
            outputStream << "@R" << (5 + memIndex) << "\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        } else if (memSegment == "pointer") {
            if (memIndex == 0) outputStream << "@THIS\nD=M\n";
            else outputStream << "@THAT\nD=M\n";
            outputStream << "@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        } else if (memSegment == "static") {
            outputStream << "@R" << (16 + memIndex) << "\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        }
    } else if (cmdType == Parser::C_POP) {
        if (memSegment == "local" || memSegment == "argument" || memSegment == "this" || memSegment == "that") {
            std::string baseAddr;
            if (memSegment == "local") baseAddr = "LCL";
            else if (memSegment == "argument") baseAddr = "ARG";
            else if (memSegment == "this") baseAddr = "THIS";
            else baseAddr = "THAT";
            outputStream << "@" << memIndex << "\nD=A\n@" << baseAddr << "\nD=M+D\n@R13\nM=D\n";
            outputStream << "@SP\nAM=M-1\nD=M\n@R13\nA=M\nM=D\n";
        } else if (memSegment == "temp") {
            outputStream << "@SP\nAM=M-1\nD=M\n@R" << (5 + memIndex) << "\nM=D\n";
        } else if (memSegment == "pointer") {
            outputStream << "@SP\nAM=M-1\nD=M\n";
            if (memIndex == 0) outputStream << "@THIS\nM=D\n";
            else outputStream << "@THAT\nM=D\n";
        } else if (memSegment == "static") {
            outputStream << "@SP\nAM=M-1\nD=M\n@R" << (16 + memIndex) << "\nM=D\n";
        }
    } else {
        throw std::runtime_error("writePushPop called with non-push/pop command");
    }
}

void CodeWriter::close() {
    outputStream.close();
}

