#include "CodeWriter.h"
#include "Parser.h"
#include <stdexcept>
#include <iostream>

CodeWriter::CodeWriter(const std::string &fileOut) : arthJumpFlag(0) {
    out.open(fileOut);
    if (!out.is_open()) {
        throw std::runtime_error("Could not open output file: " + fileOut);
    }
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
            out << "@R" << (16 + index) << "\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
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
            out << "@SP\nAM=M-1\nD=M\n@R" << (16 + index) << "\nM=D\n";
        }
    } else {
        throw std::runtime_error("writePushPop called with non-push/pop command");
    }
}

void CodeWriter::close() {
    out.close();
}
