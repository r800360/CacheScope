#pragma once

// One translation unit per CLI includes this entry point.
int cli_main(int argc, char** argv);

#if defined(_WIN32)
#include "windows_utf8.hpp"

#include <iostream>
#include <vector>

int wmain(int argc, wchar_t** argv) {
    try {
        std::vector<std::string> arguments;
        arguments.reserve(static_cast<std::size_t>(argc));
        for (int i = 0; i < argc; ++i) arguments.push_back(cachescope::detail::utf16_to_utf8(argv[i]));
        std::vector<char*> pointers;
        pointers.reserve(arguments.size() + 1);
        for (auto& arg : arguments) pointers.push_back(arg.data());
        pointers.push_back(nullptr);
        return cli_main(argc, pointers.data());
    } catch (const std::exception& error) {
        std::cerr << "CacheScope could not read the command line: " << error.what() << '\n';
        return 1;
    }
}
#else
int main(int argc, char** argv) { return cli_main(argc, argv); }
#endif
