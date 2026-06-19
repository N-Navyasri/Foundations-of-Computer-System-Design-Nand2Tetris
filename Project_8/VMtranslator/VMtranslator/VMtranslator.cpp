#include "Parser.h"
#include "CodeWriter.h"
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <stdexcept>
using namespace std;

int COUNT=0;
namespace fs = std::filesystem;


std::string getExt(const std::string &path) {
    auto pos = path.find_last_of('.');
    if (pos == std::string::npos) return "";
    return path.substr(pos);
}

// helper to get filename without extension
std::string getFileStem(const std::string &path) {
    return fs::path(path).stem().string();
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: VMtranslator <inputfile.vm | inputdir>" << std::endl;
        return 1;
    }

    std::string inputPath = argv[1];
    std::vector<std::string> vmFiles;
    std::string outputPath;

    if (fs::is_regular_file(inputPath)) {
        if (getExt(inputPath) != ".vm") {
            std::cerr << "Input file must have .vm extension" << std::endl;
            return 1;
        }
        vmFiles.push_back(inputPath);
        outputPath = fs::path(inputPath).replace_extension(".asm").string();
    } else if (fs::is_directory(inputPath)) {
        for (auto &entry : fs::directory_iterator(inputPath)) {
            if (entry.is_regular_file() && entry.path().extension() == ".vm") {
                vmFiles.push_back(entry.path().string());
            }
        }
        if (vmFiles.empty()) {
            std::cerr << "No .vm files found in directory." << std::endl;
            return 1;
        }
        string dirName = fs::path(inputPath).filename();
        //outputPath = inputPath +"/ "+(dirName + ".asm");
        outputPath = inputPath+"/"+ (dirName + ".asm");
    } else {
        std::cerr << "Invalid input path." << std::endl;
        return 1;
    }

    try {
        CodeWriter writer(outputPath);
        writer.writeInit();
      cout<<vmFiles.size()<<endl;
        for (const auto &file : vmFiles) {
            Parser parser(file);
            writer.setFileName(file);
            writer.out<<"\n// Translating "<<file<<"\n\n";
            while (parser.hasMoreCommands()) {
                parser.advance();
                auto type = parser.commandType();
                if (type == Parser::C_ARITHMETIC) {
                    writer.writeArithmetic(parser.arg1());
                } else {
                  if (type == Parser::C_PUSH || type == Parser::C_POP) {
                          writer.writePushPop(type, parser.arg1(), parser.arg2());
                  }else{
                    if(type == Parser::C_LABEL){
                      writer.writeLabel(parser.arg1());
                    }else{
                      if(type == Parser::C_GOTO){
                        writer.writeGoto(parser.arg1());
                      }else{
                        if(type == Parser::C_IF){
                          writer.writeIf(parser.arg1());
                        }else{
                            if(type == Parser::C_FUNCTION){
                              writer.writeFunction(parser.arg1(),parser.arg2());
                            }else{
                              if(type == Parser::C_CALL){
                                writer.writeCall(parser.arg1(),parser.arg2(),COUNT);
                                COUNT++;
                              }else{
                                writer.writeReturn();
                              }
                            }
                        }
                      }
                    }
                  }
            }
        }
}
        writer.close();
        std::cout << "Translation complete. Output written to " << outputPath << std::endl;

    } catch (std::exception &e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
