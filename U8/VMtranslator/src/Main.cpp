#include "Parser.h"
#include "CodeWriter.h"
#include "Utils.h"
#include <iostream>

/* -------------------------Main------------------------ */
int main(int argc, char** argv)
{
    // 获取文件信息
    FileInfo info = checkFormat(argc, argv);

    // 翻译器打开 输出文件
    CodeWriter codeWriter(info.outfile);

    // 遍历文件集
    for (const auto& file : info.files)
    {
        // 解析器打开文件
        Parser parser(file);

        // 设置当前正在处理的文件名
        codeWriter.setFileName(file);

        // 处理文件
        while (parser.advance())
        {
            CommandType type = parser.commandType();

            switch (type)
            {
                case C_ARITHMETIC:
                    codeWriter.writeArithmetic(parser.arg1());
                    break;  
                case C_PUSH:
                case C_POP:
                    codeWriter.writePushPop(type, parser.arg1(), parser.arg2());
                    break;
                case C_LABEL:
                    codeWriter.writeLabel(parser.arg1());
                    break;
                case C_GOTO:
                    codeWriter.writeGoto(parser.arg1());
                    break;
                case C_IF:
                    codeWriter.writeIf(parser.arg1());
                    break;
                case C_FUNCTION:
                    codeWriter.writeFunction(parser.arg1(), parser.arg2());
                    break;
                case C_RETURN:
                    codeWriter.writeReturn();
                    break;
                case C_CALL:
                    codeWriter.writeCall(parser.arg1(), parser.arg2());
                    break;
                default:
                    throw std::runtime_error("Unknown command type!");
            }
        }
    }

    std::cout << "Translation completed successfully!" << std::endl;
}

