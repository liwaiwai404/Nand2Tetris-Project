#include "Parser.h"

/*----------------------------------------------------------------
分析器 例程实现
*/
// 构造函数
Parser::Parser(const std::string& filename)
{
    // 打开文件并检查是否打开成功
    file.open(filename);
    if (!file.is_open())
        throw std::runtime_error("Can't open file: " + filename);

    // 初始化命令表
    // 入栈出栈命令
    m_commandTable["push"] = C_PUSH;
    m_commandTable["pop"]  = C_POP;

    // 算术逻辑命令
    m_commandTable["add"] = C_ARITHMETIC; // 算数
    m_commandTable["sub"] = C_ARITHMETIC;
    m_commandTable["neg"] = C_ARITHMETIC;
    m_commandTable["eq"]  = C_ARITHMETIC; // 比较
    m_commandTable["gt"]  = C_ARITHMETIC;
    m_commandTable["lt"]  = C_ARITHMETIC;
    m_commandTable["and"] = C_ARITHMETIC; // 逻辑
    m_commandTable["or"]  = C_ARITHMETIC;
    m_commandTable["not"] = C_ARITHMETIC;

    m_commandTable["label"]  = C_LABEL;
    m_commandTable["goto"]  = C_GOTO;
    m_commandTable["if-goto"]  = C_IF;
    m_commandTable["function"]  = C_FUNCTION;
    m_commandTable["return"]  = C_RETURN;
    m_commandTable["call"]  = C_CALL;
}

// 判断是否还有更多行
bool Parser::hasMoreLines()
{
    // 查看下一个字符是否达到文件末尾
    return file.peek() != EOF;
}

// 读取下一条指令
bool Parser::advance()
{
    std::string line;
    // 跳过空格和注释, 读取指令行的元素    
    while (hasMoreLines()) 
    {
        std::getline(file, line); // 读取一行

        line.erase(0, line.find_first_not_of(" \t")); // 去除行首空白字符
        if (line.empty() || line.substr(0, 2) == "//") continue; // 跳过空行 注释行

        size_t pos = line.find("//");
        if (pos != std::string::npos) // 去除行内注释
            line = line.substr(0, pos);

        line.erase(line.find_last_not_of(" \t") + 1); // 去除行尾空白字符
        break; // 读取到指令行则退出循环
    }
    
    if (line.empty()) return false; // 防止结尾空行被读取

    // 判断指令类型并处理
    auto firstSpace =  line.find_first_of(' ');
    std::string command = (firstSpace == std::string::npos) // 获取命令字符串
                            ? line 
                            : line.substr(0, firstSpace); 

    m_commandType = m_commandTable.at(command); // 查找命令类型
    
    // 根据命令类型处理
    switch (m_commandType)
    {
        case C_ARITHMETIC: // 算数逻辑命令
            m_arg1 = command;
            break;
        case C_POP: // 出入栈命令
        case C_PUSH:
        case C_FUNCTION:
        case C_CALL:
        {
            if (firstSpace == std::string::npos) // 无参数    
                throw std::runtime_error("Invalid command format: missing arguments");

            std::string arg = line.substr(firstSpace + 1); // 参数段部分字符串
            auto secondSpace = arg.find_first_of(' ');
            m_arg1 = (secondSpace == std::string::npos) // 获取参数1字符串
                        ? arg 
                        : arg.substr(0, secondSpace);
            
            if (secondSpace == std::string::npos) // 无参数2
                throw std::runtime_error("Invalid command format: missing argument 2");                
            m_arg2 = std::stoi(arg.substr(secondSpace + 1));
            break;
        }
        case C_LABEL:
        case C_IF:
        case C_GOTO:
        {
            if (firstSpace == std::string::npos) // 无参数    
                throw std::runtime_error("Invalid command format: missing arguments");

            std::string arg = line.substr(firstSpace + 1); // 参数段部分字符串
            auto secondSpace = arg.find_first_of(' ');
            m_arg1 = (secondSpace == std::string::npos) // 获取参数1字符串
                        ? arg 
                        : arg.substr(0, secondSpace);
            
            if (secondSpace != std::string::npos) // 检查参数2是否存在
                throw std::runtime_error("Invalid command format: don't need argument 2");
            
            break;
        }
        case C_RETURN:
            break;
        default:
            throw std::runtime_error("Invalid command format: invalid command type");
            break;
    }
    return true;
}

std::string Parser::arg1()
{
    if (m_commandType == C_RETURN)
        throw std::runtime_error("Can't call arg1() in return command");
    return m_arg1;
}

int Parser::arg2()
{
    if (m_commandType == C_PUSH || m_commandType == C_POP || m_commandType == C_FUNCTION || m_commandType == C_CALL)
        return m_arg2;
    else
        throw std::runtime_error("Can't call arg2() in this command");
    
}

CommandType Parser::commandType()
{
    return m_commandType;
}
