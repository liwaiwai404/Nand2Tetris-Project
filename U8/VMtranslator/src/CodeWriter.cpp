#include "CodeWriter.h"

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

    writeInit();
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
            file << ((index == 0) ? "@THIS\n" : "@THAT\n");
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
            file << ((index == 0) ? "@THIS\n" : "@THAT\n");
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

void CodeWriter::writeLabel(const std::string& label)
{
    file << "// label\n";
    file << "(" << label << ")\n";
}

void CodeWriter::writeGoto(const std::string& label)
{
    file << "// goto\n";
    file << "@" << label << "\n";
    file << "0;JMP\n";
}

void CodeWriter::writeIf(const std::string& label)
{
    file << "// if-goto\n";
    file << "@SP\n";
    file << "AM=M-1\n";
    file << "D=M\n";
    file << "@" << label << "\n";
    file << "D;JNE\n";
}

/// @brief 
/// @param funcName 函数名 
/// @param nVars 函数局部变量数数量
void CodeWriter::writeFunction(const std::string& funcName, int nVars)
{
    file << "// function " << funcName << " " << nVars << "\n";

    file << "(" << funcName << ")\n";

    for (int i = 0; i < nVars; ++i)
    {
        file << "@SP\n"; // *SP = 0
        file << "A=M\n";
        file << "M=0\n";
        file << "@SP\n"; // SP++
        file << "M=M+1\n";
    }
}

/// @brief 
/// @param functionName 被调用函数的函数名 
/// @param nArgs 被调用函数参数数量
void CodeWriter::writeCall(const std::string& functionName, int nArgs)
{
    static int callCount = 0;
    std::string returnLabel = m_transTable["static"] + "$" + functionName + "$ret." + std::to_string(callCount++);

    file << "@" << returnLabel << "\n";
    file << "D=A\n";
    file << "@SP\nA=M\nM=D\n@SP\nM=M+1\n"; // *SP = returnLabel SP++

    // 保存该函数的信息
    for (const char* seg : {"LCL", "ARG", "THIS", "THAT"})
    {
        file << "@" << seg << "\n";
        file << "D=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n"; // *SP = seg
    }

    // 设置被调用函数的ARG LCL
    file << "@SP\nD=M\n@5\nD=D-A\n@" << nArgs << "\nD=D-A\n@ARG\nM=D\n"; // ARG = SP - nArgs - 5
    file << "@SP\nD=M\n@LCL\nM=D\n"; // LCL = SP

    file << "@" << functionName << "\n";
    file << "0;JMP\n";

    file << "(" << returnLabel << ")\n";
}

void CodeWriter::writeReturn()
{
    file << "// return\n";

    file << "@LCL\nD=M\n@R13\nM=D\n"; // FRAME = LCL

    file << "@5\nA=D-A\nD=M\n@R14\nM=D\n"; // R14 = *(FRAME - 5) : returnLabel

    file << "@SP\nAM=M-1\nD=M\n@ARG\nA=M\nM=D\n"; // *ARG0 = pop() : return value

    file << "@ARG\nD=M+1\n@SP\nM=D\n"; // SP = ARG + 1

    // 恢复调用函数的信息
    file << "@R13\nAM=M-1\nD=M\n@THAT\nM=D\n"; // THAT = *(FRAME - 1) : 保存的THAT指针
    file << "@R13\nAM=M-1\nD=M\n@THIS\nM=D\n"; // THIS = *(FRAME - 2) : THIS指针
    file << "@R13\nAM=M-1\nD=M\n@ARG\nM=D\n"; // ARG = *(FRAME - 3) : ARG
    file << "@R13\nAM=M-1\nD=M\n@LCL\nM=D\n"; // LCL = *(FRAME - 4) : LCL

    // 跳转到returnLabel
    file << "@R14\nA=M\n0;JMP\n";
}

void CodeWriter::writeInit()
{
    file << "// bootstrap code\n";
    file << "@256\nD=A\n@SP\nM=D\n"; // SP = 256
    writeCall("Sys.init", 0);
}

void CodeWriter::setFileName(const std::string& filename)
{
    m_currentName = filename;
    std::string name = sanitizeName(filename);
    auto pos = name.find_last_of("/\\"); // 去掉路径
    if (pos != std::string::npos) name = name.substr(pos + 1);
    if (name.size() > 3) name = name.substr(0, name.size() - 3); // 去掉 ".vm"
    m_transTable["static"] = name;
}



std::string CodeWriter::sanitizeName(const std::string& s)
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