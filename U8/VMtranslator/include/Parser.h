#pragma once

#include <string>
#include <fstream>
#include <unordered_map>

/* 类 */
// 命令类型
enum CommandType : short 
{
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

//解析器
class Parser
{
public:
    explicit Parser(const std::string& filename);
    ~Parser() { file.close(); }

    bool hasMoreLines();
    bool advance();

    CommandType commandType();
    std::string arg1();
    int arg2();
public:
    std::ifstream file; // vm文件流
private:
    CommandType m_commandType; // 命令类型
    std::unordered_map<std::string, CommandType> m_commandTable; 
    std::string m_arg1; // 命令参数1
    int m_arg2; // 命令参数2    
};