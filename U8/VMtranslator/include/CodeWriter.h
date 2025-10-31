#pragma once

#include <string>
#include <fstream>
#include <unordered_map>
#include "Parser.h"

// 代码生成器
class CodeWriter
{
public:
    explicit CodeWriter(const std::string& filename);
    ~CodeWriter() { file.close(); }

    void writeArithmetic(const std::string& command);
    void writePushPop(CommandType pushOrpop, const std::string& segment, size_t index);
    void writeLabel(const std::string& label);
    void writeGoto(const std::string& label);
    void writeIf(const std::string& label);
    void writeFunction(const std::string& funcName, int nVars);
    void writeCall(const std::string& functionName, int nArgs);
    void writeReturn();
    void writeInit();
    void setFileName(const std::string& filename);
private:
    std::string m_currentName;
    std::ofstream file;
    std::unordered_map<std::string, std::string> m_transTable; 
private:
    std::string sanitizeName(const std::string& s);
};