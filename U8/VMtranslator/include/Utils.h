#pragma once

#include <vector>
#include <filesystem>
#include <stdexcept>

struct FileInfo
{
    std::vector<std::string> files;
    std::string outfile;
};

/* 函数原型 */
FileInfo checkFormat(const int argc, char ** argv);