#include <iostream>
#include <string>
#include <fstream>
#include <unordered_map>
#include <bitset>
#include <vector>

std::string checkFormat(const int argc, char** argv);
std::string decimalToBinaryString(const std::string &decimalStr);
// 分析器
class Parser
{
public:
    enum InstructionType : short {A_INSTRUCTION, C_INSTRUCTION, L_INSTRUCTION};
    explicit Parser(const std::string& filename);

    bool hasMoreLines();
    void advance();

    short instructionType();
    std::string symbol();
    std::string dest();
    std::string comp();
    std::string jump();

    std::ifstream file;
private:
    InstructionType m_instructionType; // 指令类型 A C L
    std::string m_symbol; // A指令@xxx 或 L指令(xxx) 的xxx
    std::string m_dest, m_comp, m_jump; // C指令的三部分
};

// 解码器
class Code
{
public:
    Code();

    void addEntry(const std::string& symbol, const std::string& address);

    std::string dest(const std::string &destPart);
    std::string comp(const std::string &compPart);
    std::string jump(const std::string &jumpPart);
private:
    std::unordered_map<std::string, std::string> destTable;
    std::unordered_map<std::string, std::string> compTable;
    std::unordered_map<std::string, std::string> jumpTable;
public:
    std::unordered_map<std::string, std::string> symbolTable;
};



// main函数 程序入口 =================================================================
int main(int argc, char** argv)
{
    std::string fileName = checkFormat(argc, argv);
    Code code;
    Parser parser(fileName);

// 第一次扫描 存储所有符号到符号表里
    unsigned lineCount = 0; // 行号
    while (parser.hasMoreLines())
    {
        parser.advance(); // 读取一行
        if (parser.instructionType() == 2) // L指令 处理标号符号
        {
            std::string symbol = parser.symbol();
            std::string address = std::to_string(lineCount);
            code.addEntry(symbol, address);
        }
        else
        {
            ++lineCount;    
        } 
    }
// 第二次扫描 存储所有自定义变量符号
    parser.file.clear(); // 清除EOF状态
    parser.file.seekg(0, std::ios::beg); // 文件读取指针移动回开头

    unsigned varAddress = 16; // 自定义变量地址
    while (parser.hasMoreLines())
    {
        parser.advance(); // 读取一行
        if (parser.instructionType() != 0) // 非A指令跳过
            continue;

        std::string symbol = parser.symbol();
        // 首字符为字母 符号表中不存在的 说明为自定义符号
        if (std::isalpha(symbol.at(0)) && !code.symbolTable.contains(symbol))
        {
            std::string address = std::to_string(varAddress);
            code.addEntry(symbol, address);
            ++varAddress;
        }
    }

    std::cout << "\nSymbol Table:\n";
    for (auto [symbol, address] : code.symbolTable)
        std::cout << symbol << " " << address << "\n";

// 写入文件
    std::string outFIleName(fileName.begin(), fileName.end() - 3);
    outFIleName += "hack";
    std::ofstream outFile(outFIleName);
    if (!outFile.is_open())
        throw std::runtime_error("generate file failed");
    
    // 第三次扫描 编译指令
    parser.file.clear(); // 清除EOF状态
    parser.file.seekg(0, std::ios::beg); // 文件读取指针移动回开头

    std::vector<std::string> machineCodes; // 存储所有二进制指令

    while (parser.hasMoreLines())
    {
        parser.advance();

        if (parser.instructionType() == 0) // A指令
        {
            std::string symbol = parser.symbol();
            std::string binaryCode;
            if (code.symbolTable.contains(symbol)) // 符号
                binaryCode = decimalToBinaryString(code.symbolTable.at(symbol));
            else // 常量
                binaryCode = decimalToBinaryString(symbol);

            machineCodes.push_back("0" + binaryCode);
        }
        else if (parser.instructionType() == 1) // C指令
        {
            machineCodes.push_back(
                "111" + code.comp(parser.comp()) + code.dest(parser.dest()) + code.jump(parser.jump())
            );
        }
    }

    // 写入时控制换行
    for (size_t i = 0; i < machineCodes.size(); ++i)
    {
        outFile << machineCodes[i];
        if (i != machineCodes.size() - 1) // 不是最后一行才换行
            outFile << '\n';
    }

    parser.file.close();
    outFile.close();
    std::cout << "[Compilation successful]\n";
}
//====================================================================================


/*
分析器 例程实现
*/
// 构造函数
Parser::Parser(const std::string& filename)
{
// 打开文件并检查是否打开成功
    file.open(filename);
    if (!file.is_open())
        throw std::runtime_error("Can't open file: " + filename);
}

// 判断是否还有更多行
bool Parser::hasMoreLines()
{
// 查看下一个字符是否达到文件末尾
    return file.peek() != EOF;
}

// 返回指令类型
short Parser::instructionType()
{
    return m_instructionType;
}

// 返回A L指令的符号
std::string Parser::symbol()
{
    if (m_instructionType == C_INSTRUCTION)
        throw std::runtime_error("Can't call symbol() in C_INSTRUCTION");
    return m_symbol;
}

// 返回C指令的三部分
std::string Parser::dest()
{
    if (m_instructionType != C_INSTRUCTION)
        throw std::runtime_error("Can't call dest() in A/L_INSTRUCTION");
    return m_dest;
}
std::string Parser::comp()
{
    if (m_instructionType != C_INSTRUCTION)
        throw std::runtime_error("Can't call dest() in A/L_INSTRUCTION");
    return m_comp;
}
std::string Parser::jump()
{
    if (m_instructionType != C_INSTRUCTION)
        throw std::runtime_error("Can't call dest() in A/L_INSTRUCTION");
    return m_jump;
}

// 读取下一条指令
void Parser::advance()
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

// 判断指令类型并处理
    if (line.at(0) == '@') // A指令
    {
        m_instructionType = A_INSTRUCTION;
        m_symbol = line.substr(1); // A指令去除头部@
    }
    else if (line.at(0) == '(' && line.back() == ')') // L指令
    {
        m_instructionType = L_INSTRUCTION;
        m_symbol = line.substr(1,line.size() - 2); // L指令去除()
    }
    else // C指令
    {
        m_instructionType = C_INSTRUCTION;
        size_t eqPos = line.find('=');
        size_t scPos = line.find(';');

        m_dest = (eqPos != std::string::npos) ? line.substr(0, eqPos) : "";
        m_comp = line.substr(((eqPos != std::string::npos) ? eqPos + 1 : 0)
                          ,((scPos != std::string::npos) ? (scPos - (eqPos + 1)) : std::string::npos));
        m_jump = (scPos != std::string::npos) ? line.substr(scPos + 1) : "";
    }
}


/*
解码器 例程实现
*/
Code::Code()
{
    // dest
    destTable[""]    = "000";
    destTable["M"]   = "001";
    destTable["D"]   = "010";
    destTable["DM"]  = "011";
    destTable["MD"]  = "011";
    destTable["A"]   = "100";
    destTable["AM"]  = "101";
    destTable["MA"]  = "101";
    destTable["AD"]  = "110";
    destTable["DA"]  = "110";
    destTable["ADM"] = "111";
    destTable["AMD"] = "111";
    destTable["DMA"] = "111";
    destTable["DAM"] = "111";
    destTable["MAD"] = "111";
    destTable["MDA"] = "111";

    // comp
    compTable["0"]   = "0101010"; // a == 0
    compTable["1"]   = "0111111";
    compTable["-1"]  = "0111010";
    compTable["D"]   = "0001100";
    compTable["A"]   = "0110000";
    compTable["!D"]  = "0001101";
    compTable["!A"]  = "0110001";
    compTable["-D"]  = "0001111";
    compTable["-A"]  = "0110011";
    compTable["D+1"] = "0011111";
    compTable["A+1"] = "0110111";
    compTable["D-1"] = "0001110";
    compTable["A-1"] = "0110010";
    compTable["D+A"] = "0000010";
    compTable["D-A"] = "0010011";
    compTable["A-D"] = "0000111";
    compTable["D&A"] = "0000000";
    compTable["D|A"] = "0010101";
    compTable["M"]   = "1110000"; // a == 1
    compTable["!M"]  = "1110001";
    compTable["-M"]  = "1110011";
    compTable["M+1"] = "1110111";
    compTable["M-1"] = "1110010";
    compTable["D+M"] = "1000010";
    compTable["D-M"] = "1010011";
    compTable["M-D"] = "1000111";
    compTable["D&M"] = "1000000";
    compTable["D|M"] = "1010101";

    // jump
    jumpTable[""]    = "000";
    jumpTable["JGT"] = "001";
    jumpTable["JEQ"] = "010";
    jumpTable["JGE"] = "011";
    jumpTable["JLT"] = "100";
    jumpTable["JNE"] = "101";
    jumpTable["JLE"] = "110";
    jumpTable["JMP"] = "111";

    // symbol
    symbolTable["R0"]  = "0";
    symbolTable["R1"]  = "1";
    symbolTable["R2"]  = "2";
    symbolTable["R3"]  = "3";
    symbolTable["R4"]  = "4";
    symbolTable["R5"]  = "5";
    symbolTable["R6"]  = "6";
    symbolTable["R7"]  = "7";
    symbolTable["R8"]  = "8";
    symbolTable["R9"]  = "9";
    symbolTable["R10"] = "10";
    symbolTable["R11"] = "11";
    symbolTable["R12"] = "12";
    symbolTable["R13"] = "13";
    symbolTable["R14"] = "14";
    symbolTable["R15"] = "15";
    symbolTable["SP"]   = "0";
    symbolTable["LCL"]  = "1";
    symbolTable["ARG"]  = "2";
    symbolTable["THIS"] = "3";
    symbolTable["THAT"] = "4";
    symbolTable["SCREEN"] = "16384";
    symbolTable["KBD"]    = "24576";
}

// 添加符号地址对
void Code::addEntry(const std::string& symbol, const std::string& address)
{
    if (symbolTable.contains(symbol))
        throw std::runtime_error("Symbol: " + symbol + " already exist!");
    symbolTable[symbol] = address;
}

// 翻译对应C指令部分为二进制代码
std::string Code::dest(const std::string& destPart)
{
    if (!destTable.contains(destPart))
        throw std::runtime_error("Wrong instruction: dest part!");
    return destTable[destPart];
}
std::string Code::comp(const std::string &compPart)
{
    if (!compTable.contains(compPart))
        throw std::runtime_error("Wrong instruction: comp part!");
    return compTable[compPart];
}
std::string Code::jump(const std::string &jumpPart)
{
    if (!jumpTable.contains(jumpPart))
        throw std::runtime_error("Wrong instruction: jump part!");
    return jumpTable[jumpPart];
}


/*
命令行参数格式检查 filename.asm
*/
std::string checkFormat(const int argc, char ** argv)
{
// 参数数量检查
    if (argc != 2) // 数量不为2则报错
        throw std::runtime_error("Wrong Formate!");

// 文件类型检查
    std::string fileName(argv[1]); // 获取文件名
    std::string extension(fileName.end() - 3, fileName.end()); // 获取文件后缀名
    if (extension != "asm") // 检查后缀
        throw std::runtime_error("Not assembly file!");
    return fileName; // 返回文件名
}

std::string decimalToBinaryString(const std::string &decimalStr) 
{
    // 将字符串转为整数
    int num = stoi(decimalStr);

    // 手动转换为二进制字符串
    std::string binaryStr = std::bitset<15>(num).to_string();
    return binaryStr;
}