#include "core.hpp"
#include <iostream>
#include <string>
#include <limits>
#include <cstdint>
#include <stdexcept>

int main(int argc,char** argv) {
    if (argc!=4 && argc!=5) {
        std::cerr << "PowerFile format v1\n"
                  << "  powerfile encode <source> <destination.pwf> [seconds-per-block]\n"
                  << "  powerfile decode <source.pwf> <restored-file>\n"
                  << "Lưu ý: tệp đích phải chưa tồn tại; chương trình không ghi đè.\n";
        return 2;
    }
    const std::string mode=argv[1];
    powerfile::Options options;
    if (argc == 5) {
        if (mode != "encode") { std::cerr << "Tham số thời gian chỉ dùng với encode.\\n"; return 2; }
        try {
            size_t used = 0;
            const unsigned long value = std::stoul(argv[4], &used, 10);
            if (used != std::string(argv[4]).size() || value == 0 || value > std::numeric_limits<uint32_t>::max())
                throw std::invalid_argument("invalid seconds");
            options.optimization_time_seconds = static_cast<uint32_t>(value);
        } catch (...) { std::cerr << "Thời gian phải là số nguyên dương (giây/block).\\n"; return 2; }
    }
    options.progress=[](const powerfile::Progress& p) {
        const auto pct=p.total_blocks? (100.0*static_cast<double>(p.completed_blocks)/static_cast<double>(p.total_blocks)):100.0;
        std::cerr << "\r" << powerfile::phase_name(p.phase) << ": "
                  << p.completed_blocks << "/" << p.total_blocks
                  << " block (" << static_cast<unsigned>(pct) << "%) - "
                  << p.message << "     " << std::flush;
        if (p.phase==powerfile::Phase::Completed) std::cerr << "\n";
    };
    try {
        if (mode=="encode") powerfile::encode_file(argv[2],argv[3],options);
        else if (mode=="decode") powerfile::decode_file(argv[2],argv[3],options);
        else throw std::runtime_error("Chế độ phải là encode hoặc decode.");
        std::cout << "Hoàn tất.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\nLỖI: " << e.what() << "\n";
        return 1;
    }
}
