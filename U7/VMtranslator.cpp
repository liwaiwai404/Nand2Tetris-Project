#include <iostream>
#include <string>
#include <fstream>
#include <unordered_map>
#include <cctype>

/* 函数原型 */
std::string checkFormat(const int argc, char ** argv);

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

// 代码生成器
class CodeWriter
{
public:
    explicit CodeWriter(const std::string& filename);
    ~CodeWriter() { file.close(); }

    void writeArithmetic(const std::string& command);
    void writePushPop(CommandType pushOrpop, const std::string& segment, size_t index);
private:
    std::ofstream file;
    std::unordered_map<std::string, std::string> m_transTable; 
};

//==================================================================================
int main(int argc, char** argv)
{
    std::string fileName = checkFormat(argc, argv);
    std::string outFIleName(fileName.begin(), fileName.end() - 2);
    outFIleName += "asm";

    Parser parser(fileName);
    CodeWriter codeWriter(outFIleName);
    while (parser.advance())
    {
        CommandType commandType = parser.commandType();
        auto arg1 = parser.arg1();

        if (commandType == C_PUSH || commandType == C_POP) // arg1是segement
        {
            auto index = parser.arg2(); // arg2为index
            codeWriter.writePushPop(commandType, arg1, index);
        }
        else if (commandType == C_ARITHMETIC) // arg1是operator
        {
            codeWriter.writeArithmetic(arg1);
        }
    }
}
//==================================================================================



/*
命令行参数格式检查 filename.asm
*/
std::string checkFormat(const int argc, char ** argv)
{
// 参数数量检查
    if (argc != 2) // 数量不为2则报错
        throw std::runtime_error("Wrong Format!");

// 文件类型检查
    std::string fileName(argv[1]); // 获取文件名
    auto pos = fileName.find_last_of('.'); // 获取后缀.的下标位置

    if (pos == std::string::npos) // 文件名没有后缀
        throw std::runtime_error("Can't find type!");
    if (fileName.substr(pos) != ".vm") // 文件后缀名不正确
        throw std::runtime_error("Wrong file type!");
    
    return fileName;
}

std::string sanitizeName(const std::string& s)
{
    std::string result;
    for (char c : s)
    {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == '$' || c == ':')
            result += c;
        else
            result += '_';
    }
    return result;
}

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
    
    if (line.empty()) // 防止结尾空行被读取
        return false;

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

/*----------------------------------------------------------------
代码生成器 例程实现
*/
CodeWriter::CodeWriter(const std::string& filename)
{
    // 打开文件
    file.open(filename);
    if (!file.is_open())
        throw std::runtime_error("Can't open file: " + filename);
    
    m_transTable["local"] = "LCL";
    m_transTable["argument"] = "ARG";
    m_transTable["this"] = "THIS";
    m_transTable["that"] = "THAT";
    
    std::string name = sanitizeName(filename);
    name = name.substr(0, name.size() - 3);
    m_transTable["static"] = name;
}

void CodeWriter::writeArithmetic(const std::string& command)
{
    file << "// " << command << "\n";

    static unsigned compareCount = 0; // 比较运算计数
    if (command == "not" || command == "neg") // 单操作数操作符
    {
        file << "@SP\n";
        file << "AM=M-1\n";
        file << "D=M\n";
        file << ((command == "not") ? "D=!D" : "D=-D") << "\n";
        // D寄存器的值入栈
        file << "@SP\n"; // RAM[SP] = D
        file << "A=M\n";
        file << "M=D\n";
        file << "@SP\n"; // SP++
        file << "M=M+1\n";
    }
    else // 双操作数操作符
    {
        file << "@SP\n";
        file << "AM=M-1\n";
        file << "D=M\n";
        file << "@SP\n";
        file << "AM=M-1\n";
        if (command == "add" || command == "sub")
        {
            file << ((command == "add") ? "D=D+M" : "D=M-D") << "\n";    
        }
        else if (command == "and" || command == "or")
        {
            file << ((command == "and") ? "D=D&M" : "D=D|M") << "\n";    
        }
        else
        {   
            std::string trueLabel = "TRUE_" + std::to_string(compareCount);
            std::string endLabel  = "END_" + std::to_string(compareCount);
            ++compareCount;

            file << "D=M-D\n";
            if (command == "eq")
                file << "@" << trueLabel << "\n" << "D;JEQ\n";
            else if (command == "gt")
                file << "@" << trueLabel << "\n" << "D;JGT\n";
            else
                file << "@" << trueLabel << "\n" << "D;JLT\n";

            // false 分支
            file << "@SP\n";
            file << "A=M\n";
            file << "M=0\n";        // false -> 0
            file << "@" << endLabel << "\n";
            file << "0;JMP\n";

            // true 分支
            file << "(" << trueLabel << ")\n";
            file << "@SP\n";
            file << "A=M\n";
            file << "M=-1\n";       // true -> -1
            file << "(" << endLabel << ")\n";

            file << "@SP\n";
            file << "M=M+1\n";
            return;
        }

        file << "@SP\n";
        file << "A=M\n";
        file << "M=D\n";
        file << "@SP\n";
        file << "M=M+1\n";
    }
}

void CodeWriter::writePushPop(CommandType pushOrpop, const std::string& segment, size_t index)
{
    if (pushOrpop != C_PUSH && pushOrpop != C_POP)
        throw std::runtime_error("Invalid command type: must be push or pop");
    
    if (pushOrpop == C_PUSH) // PUSH
    {
        file << "// " << "push " << segment << " " << index << "\n";

        if (segment == "constant") // 常量 D = index
        {
            file << "@" << index << "\n";
            file << "D=A\n";
        }
        else if (segment == "temp") 
        {
            file << "@" << index << "\n";
            file << "D=A\n";
            file << "@5\n";
            file << "A=D+A\n";
            file << "D=M\n";
        }
        else if (segment == "pointer") 
        {
            if (index == 0)
                file << "@THIS\n";
            else
                file << "@THAT\n";
            file << "D=M\n";
        }
        else if (segment == "static")
        {
            file << "@" << m_transTable.at(segment) << index << "\n";
            file << "D=M\n";
        }
        else
        {
            std::string keyword = m_transTable.at(segment);
            file << "@" << index << "\n";
            file << "D=A\n";
            file << "@" << keyword << "\n";
            file << "A=D+M\n";
            file << "D=M\n";
        }
        
        // D寄存器的值入栈
        file << "@SP\n"; // RAM[SP] = D
        file << "A=M\n";
        file << "M=D\n";
        file << "@SP\n"; // SP++
        file << "M=M+1\n";
    }
    else // POP
    {
        file << "// " << "pop " << segment << " " << index << "\n";

        if (segment == "temp")
        {
            // 将目标位置地址暂存在R13寄存器
            file << "@" << index << "\n";
            file << "D=A\n"; // 偏移量
            file << "@5\n"; // 基地址
            file << "D=D+A\n";
            file << "@R13\n"; 
            file << "M=D\n";
        }
        else if (segment == "pointer")
        {
            if (index == 0)
                file << "@THIS\n";
            else
                file << "@THAT\n";
            file << "D=A\n"; // 目标位置地址
            file << "@R13\n"; 
            file << "M=D\n"; 
        }
        else if (segment == "static")
        {
            file << "@SP\n";
            file << "AM=M-1\n"; // A = --SP
            file << "D=M\n";
            file << "@" << m_transTable.at(segment) << index << "\n";
            file << "M=D\n";
            return;
        }
        else
        {
            // local, argument, this, that
            std::string keyword = m_transTable.at(segment);
            file << "@" << index << "\n";
            file << "D=A\n";
            file << "@" << keyword << "\n";
            file << "D=D+M\n";
            file << "@R13\n";
            file << "M=D\n";
        }

        // 弹出栈顶元素并存入R13存储的地址的位置
        file << "@SP\n";
        file << "AM=M-1\n"; // A = --SP
        file << "D=M\n"; // D = *A
        file << "@R13\n";
        file << "A=M\n"; // A = *R13
        file << "M=D\n"; // *A = D
    }
}