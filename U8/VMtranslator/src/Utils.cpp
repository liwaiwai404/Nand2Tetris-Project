#include "Utils.h"

/*
命令行参数格式检查 filename.asm
*/
FileInfo checkFormat(const int argc, char ** argv)
{
    // 命令行用法检查
    if (argc != 2) // 数量不为2则报错
        throw std::runtime_error("Usage: VMtranslator <file.vm | directory>");

    // 路径是否存在检查
    std::filesystem::path inputPath(argv[1]); // 获取参数路径
    if (!std::filesystem::exists(inputPath))
        throw std::runtime_error("Error: path dose not exist!");

    FileInfo info;
    // 单文件情况
    if (std::filesystem::is_regular_file(inputPath))
    {
        // 文件类型检查
        if (inputPath.extension() != ".vm")
            throw std::runtime_error("Error: file must have .vm extension!");

        info.files.push_back(inputPath.string());

        // 替换后缀名作为输出文件名
        std::filesystem::path outputPath = inputPath;
        outputPath.replace_extension(".asm");

        info.outfile = outputPath.string();
    }
    // 目录情况
    else if (std::filesystem::is_directory(inputPath))
    {
        // 遍历目录中的文件
        for (const auto& entry : std::filesystem::directory_iterator(inputPath))
        {
            // 获取vm文件
            if (entry.is_regular_file() && entry.path().extension() == ".vm")
                info.files.push_back(entry.path().string());
        }

        // 检查是否获取到vm文件
        if (info.files.empty())
            throw std::runtime_error("Error: no .vm files found in directory!");

        // 设置输出文件名
        std::filesystem::path outPath = (inputPath.filename().empty()) ? inputPath.parent_path() : inputPath;
        info.outfile = outPath.string() + ".asm";
    }
    else 
        throw std::runtime_error("Error: invalid input path!");

    return info;
}