#include "core.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <vector>
#include <stdexcept>

namespace fs=std::filesystem;
static void write_bytes(const fs::path& p,const std::vector<unsigned char>& v) {
    std::ofstream f(p,std::ios::binary); f.write(reinterpret_cast<const char*>(v.data()),static_cast<std::streamsize>(v.size()));
    if(!f) throw std::runtime_error("test write failed");
}
static std::vector<unsigned char> read_bytes(const fs::path& p) {
    std::ifstream f(p,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}};
}
static void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main() {
    const auto root=fs::temp_directory_path()/"powerfile-format-tests";
    fs::remove_all(root); fs::create_directories(root);
    try {
        std::vector<std::vector<unsigned char>> cases;
        cases.push_back({});
        cases.push_back({0});
        cases.push_back({1});
        cases.push_back({0,0,0,0,0});
        cases.push_back({0,1,2,3,127,128,254,255,0,0,17,34,51});
        cases.push_back(std::vector<unsigned char>(2*1024*1024,0));
        cases.back()[0]=0x80; cases.back().back()=0x01;
        cases.push_back(std::vector<unsigned char>(2*1024*1024+37,0));
        cases.back()[0]=0x12; cases.back()[2*1024*1024+36]=0xA5;
        std::mt19937_64 rng(0x504F57455246494Cull);
        std::vector<unsigned char> random_data(131071);
        for(auto& b:random_data)b=static_cast<unsigned char>(rng());
        cases.push_back(std::move(random_data));

        unsigned index=0;
        for(const auto& data:cases) {
            const auto src=root/("src-"+std::to_string(index));
            const auto enc=root/("enc-"+std::to_string(index)+".pwf");
            const auto dst=root/("dst-"+std::to_string(index));
            write_bytes(src,data);
            powerfile::encode_file(src,enc);
            powerfile::decode_file(enc,dst);
            require(read_bytes(src)==read_bytes(dst),"round-trip byte mismatch");
            ++index;
        }

        // Existing destination must never be truncated/overwritten.
        const auto src=root/"src-protect"; const auto dst=root/"existing";
        write_bytes(src,{1,2,3}); write_bytes(dst,{9,8,7});
        bool rejected=false;
        try { powerfile::encode_file(src,dst); } catch(...) { rejected=true; }
        require(rejected,"existing destination should be rejected");
        require(read_bytes(dst)==std::vector<unsigned char>({9,8,7}),"existing destination was modified");

        // Truncated header must fail without publishing a partial output.
        const auto bad=root/"bad.pwf"; write_bytes(bad,{0x50,0x57});
        const auto badout=root/"bad-out";
        rejected=false;
        try { powerfile::decode_file(bad,badout); } catch(...) { rejected=true; }
        require(rejected,"truncated input should fail");
        require(!fs::exists(badout),"failed decode must not publish output");

        fs::remove_all(root);
        std::cout<<"PASS: "<<cases.size()<<" round-trip cases plus output-safety and truncated-header checks\n";
        return 0;
    } catch(const std::exception& e) {
        fs::remove_all(root);
        std::cerr<<"FAIL: "<<e.what()<<"\n";
        return 1;
    }
}
