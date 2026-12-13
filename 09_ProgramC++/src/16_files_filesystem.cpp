// Topic 16 - File streams and std::filesystem
// -------------------------------------------
// Concepts:
//   - std::ofstream / std::ifstream / std::fstream: RAII files (closed by the destructor)
//   - Text mode with << and std::getline; binary mode with write()/read() (std::ios::binary)
//   - std::filesystem (C++17): paths, create_directories, exists, file_size, directory_iterator,
//     remove_all, copy, rename - portable across Windows and Linux
//   - Path joining with operator/ :  dir / "logs" / "run1.txt"
#include "topics.hpp"

#include <filesystem>
#include <fstream>
#include <vector>

namespace fs = std::filesystem;

void topic_16_files_filesystem() {
    using learn::sub;
    learn::title("16 Files and filesystem");

    const fs::path root = fs::temp_directory_path() / "learn_cpp_fs_demo";
    fs::remove_all(root);

    sub("create directories and write a text file");
    fs::create_directories(root / "logs");
    {
        std::ofstream out(root / "logs" / "can.log");
        for (int i = 0; i < 3; ++i) out << "frame " << i << " id=0x" << std::hex << (0x100 + i) << std::dec << '\n';
    }                                                   // closed here
    EXPECT(fs::exists(root / "logs" / "can.log"));

    sub("read it back line by line");
    std::ifstream in(root / "logs" / "can.log");
    std::vector<std::string> lines;
    for (std::string line; std::getline(in, line);) lines.push_back(line);
    for (const auto& l : lines) std::cout << "  " << l << '\n';
    EXPECT(lines.size() == 3 && lines[2] == "frame 2 id=0x102");

    sub("binary write / read");
    std::vector<std::uint16_t> samples{100, 200, 65535};
    {
        std::ofstream bin(root / "samples.bin", std::ios::binary);
        bin.write(reinterpret_cast<const char*>(samples.data()), static_cast<std::streamsize>(samples.size() * sizeof samples[0]));
    }
    std::vector<std::uint16_t> back(3);
    {
        std::ifstream bin(root / "samples.bin", std::ios::binary);
        bin.read(reinterpret_cast<char*>(back.data()), static_cast<std::streamsize>(back.size() * sizeof back[0]));
    }
    EXPECT(back == samples && fs::file_size(root / "samples.bin") == 6);

    sub("walk the directory tree");
    int files = 0;
    for (const auto& entry : fs::recursive_directory_iterator(root)) {
        std::cout << "  " << (entry.is_directory() ? "[dir]  " : "[file] ") << fs::relative(entry.path(), root).generic_string() << '\n';
        if (entry.is_regular_file()) ++files;
    }
    EXPECT(files == 2);

    sub("path pieces");
    fs::path p = root / "logs" / "can.log";
    std::cout << "  filename=" << p.filename() << " stem=" << p.stem() << " extension=" << p.extension() << '\n';
    EXPECT(p.extension() == ".log");

    fs::remove_all(root);
    EXPECT(!fs::exists(root));
}
