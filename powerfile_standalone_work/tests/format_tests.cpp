#include "core.hpp"
#include "solver.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <chrono>
#include <vector>
#include <iterator>
#include <stdexcept>

namespace fs=std::filesystem;
static void write_bytes(const fs::path& p,const std::vector<unsigned char>& v) {
    std::ofstream f(p,std::ios::binary);
    if (!v.empty()) f.write(reinterpret_cast<const char*>(v.data()),static_cast<std::streamsize>(v.size()));
    if(!f) throw std::runtime_error("test write failed");
}
static std::vector<unsigned char> read_bytes(const fs::path& p) {
    std::ifstream f(p,std::ios::binary); return {std::istreambuf_iterator<char>(f),{}};
}
static void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main() {
    using boost::multiprecision::cpp_int;
    try {
        std::cerr << "STAGE 0: test process entered" << std::endl;
        cpp_int exact_power = 1;
        for (unsigned i = 0; i < 40; ++i) exact_power *= 3;
        std::cerr << "STAGE 1: before exact-power optimize_block" << std::endl;
        const auto exact_result = powerfile::optimize_block(exact_power, 2);
        std::cerr << "STAGE 2: after exact-power optimize_block" << std::endl;
        require(exact_result.best_k == 1 && exact_result.optimal_proven &&
                exact_result.prefix.size() == 1 && exact_result.residual == 0,
                "solver must prove a discovered one-term power is globally optimal");

        std::cerr << "STAGE 3: before near-power optimize_block" << std::endl;
        const auto near_power_result = powerfile::optimize_block(exact_power + 5, 2);
        std::cerr << "STAGE 4: after near-power optimize_block" << std::endl;
        require(near_power_result.best_k <= 2 && !near_power_result.optimal_proven,
                "solver should retain the exact two-term candidate without claiming global optimality");
    } catch(const std::exception& e) {
        std::cerr << "FAIL: solver tests: " << e.what() << "\n";
        return 1;
    }
    std::cerr << "STAGE 5: solver unit checks passed" << std::endl;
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

        powerfile::Options fast_options;
        fast_options.optimization_time_seconds = 0; // format fixtures use exact binary fallback
        unsigned index=0;
        std::cerr << "STAGE 6: before format round-trip fixtures" << std::endl;
        for(const auto& data:cases) {
            std::cerr << "STAGE 6 fixture " << index << std::endl;
            const auto src=root/("src-"+std::to_string(index));
            const auto enc=root/("enc-"+std::to_string(index)+".pwf");
            const auto dst=root/("dst-"+std::to_string(index));
            write_bytes(src,data);
            std::cerr << "STAGE 6 fixture " << index << " source written" << std::endl;
            auto fixture_options=fast_options;
            if (index==0) fixture_options.diagnostic=[](const std::string& message) {
                std::cerr << "DIAG " << message << std::endl;
            };
            const auto fixture_start = std::chrono::steady_clock::now();
            auto phase_start = fixture_start;
            powerfile::encode_file(src,enc,fixture_options);
            const auto encode_end = std::chrono::steady_clock::now();
            std::cerr << "TIMING fixture " << index << " bytes=" << data.size()
                      << " encode_ms=" << std::chrono::duration_cast<std::chrono::milliseconds>(encode_end-phase_start).count()
                      << std::endl;
            phase_start = encode_end;
            powerfile::decode_file(enc,dst);
            const auto decode_end = std::chrono::steady_clock::now();
            std::cerr << "TIMING fixture " << index
                      << " decode_ms=" << std::chrono::duration_cast<std::chrono::milliseconds>(decode_end-phase_start).count()
                      << std::endl;
            phase_start = decode_end;
            require(read_bytes(src)==read_bytes(dst),"round-trip byte mismatch");
            const auto compare_end = std::chrono::steady_clock::now();
            std::cerr << "TIMING fixture " << index
                      << " compare_ms=" << std::chrono::duration_cast<std::chrono::milliseconds>(compare_end-phase_start).count()
                      << " total_ms=" << std::chrono::duration_cast<std::chrono::milliseconds>(compare_end-fixture_start).count()
                      << std::endl;
            std::cerr << "STAGE 6 fixture " << index << " compared" << std::endl;
            ++index;
        }

        // Integration: run the time-bounded solver through the real encoder,
        // then decode and compare the complete 2 MiB block byte-for-byte.
        std::cerr << "STAGE 7: format fixtures passed; before solver integration" << std::endl;
        const auto solver_source=root/"solver-enabled-source.bin";
        const auto solver_archive=root/"solver-enabled.pwf";
        const auto solver_decoded=root/"solver-enabled-decoded.bin";
        std::vector<unsigned char> solver_data(2*1024*1024,0);
        uint64_t integration_value=1;
        for (unsigned i=0;i<40;++i) integration_value*=3;
        integration_value+=5;
        for (unsigned i=0;i<8;++i) {
            solver_data[solver_data.size()-1-i]=
                static_cast<unsigned char>((integration_value>>(i*8))&0xffu);
        }
        write_bytes(solver_source,solver_data);
        powerfile::Options solver_options;
        solver_options.optimization_time_seconds=2;
        bool solver_result_reported=false;
        const auto integration_started = std::chrono::steady_clock::now();
        auto integration_log = [&](const std::string& message) {
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now()-integration_started).count();
            std::cerr << "INTEGRATION +" << elapsed << "ms " << message << std::endl;
        };
        solver_options.diagnostic=integration_log;
        solver_options.progress=[&](const powerfile::Progress& p) {
            if (p.phase==powerfile::Phase::Encoding &&
                p.message.find("Block 1: k=")==0) {
                solver_result_reported=true;
                integration_log("progress: " + p.message);
            }
        };
        std::cerr << "INTEGRATION source_bytes=" << fs::file_size(solver_source) << std::endl;
        std::cerr << "STAGE 8: before solver-enabled encode_file" << std::endl;
        powerfile::encode_file(solver_source,solver_archive,solver_options);
        integration_log("after encode_file archive_bytes=" +
            std::to_string(fs::file_size(solver_archive)));
        std::cerr << "STAGE 9: after solver-enabled encode_file" << std::endl;
        require(solver_result_reported,"solver-enabled encode must report its block result");
        std::cerr << "STAGE 10: before solver-enabled decode_file" << std::endl;
        powerfile::Options decode_options;
        decode_options.diagnostic=integration_log;
        powerfile::decode_file(solver_archive,solver_decoded,decode_options);
        integration_log("after external decode_file");
        std::cerr << "STAGE 11: after solver-enabled decode_file" << std::endl;
        require(read_bytes(solver_source)==read_bytes(solver_decoded),
                "solver-enabled 2 MiB integration round-trip mismatch");

        // Empty-file archive is exactly the fixed 32-byte v1 header.
        const auto empty_archive=read_bytes(root/"enc-0.pwf");
        require(empty_archive.size()==32,"empty archive must contain only the 32-byte header");
        require(empty_archive[0]=='P' && empty_archive[1]=='W' && empty_archive[2]=='F' && empty_archive[3]=='L',
                "v1 magic mismatch");

        // Corrupt the final block by adding a 1-bit into the declared zero-padding tail.
        bool rejected=false;
        const auto corrupt_padding=root/"corrupt-padding.pwf";
        fs::copy_file(root/"enc-4.pwf",corrupt_padding);
        {
            std::ofstream append(corrupt_padding,std::ios::binary|std::ios::app);
            const uint64_t record=(uint64_t(1)<<32)|1u; // canonical 1^1 term
            for(int shift=56;shift>=0;shift-=8) append.put(static_cast<char>((record>>shift)&0xff));
        }
        rejected=false;
        try { powerfile::decode_file(corrupt_padding,root/"corrupt-padding-out"); } catch(...) { rejected=true; }
        require(rejected,"nonzero bits in the padding tail must be rejected");
        require(!fs::exists(root/"corrupt-padding-out"),"invalid padding must not publish output");

        // A separator after the final block is forbidden.
        const auto final_separator=root/"final-separator.pwf";
        fs::copy_file(root/"enc-4.pwf",final_separator);
        {
            std::ofstream append(final_separator,std::ios::binary|std::ios::app);
            for(int i=0;i<8;++i) append.put(0);
        }
        rejected=false;
        try { powerfile::decode_file(final_separator,root/"final-separator-out"); } catch(...) { rejected=true; }
        require(rejected,"separator after final block must be rejected");
        require(!fs::exists(root/"final-separator-out"),"final separator error must not publish output");

        // A partial 64-bit record must be rejected.
        const auto partial_record=root/"partial-record.pwf";
        fs::copy_file(root/"enc-4.pwf",partial_record);
        { std::ofstream append(partial_record,std::ios::binary|std::ios::app); append.put(0x7f); }
        rejected=false;
        try { powerfile::decode_file(partial_record,root/"partial-record-out"); } catch(...) { rejected=true; }
        require(rejected,"truncated 64-bit record must be rejected");
        require(!fs::exists(root/"partial-record-out"),"truncated record must not publish output");

        // Header BlockCount mismatch must be rejected before creating a destination.
        auto bad_count_bytes=read_bytes(root/"enc-0.pwf");
        bad_count_bytes[23]=1; // BlockCount = 1 while OriginalBitLength = 0
        const auto bad_count=root/"bad-count.pwf";
        write_bytes(bad_count,bad_count_bytes);
        rejected=false;
        try { powerfile::decode_file(bad_count,root/"bad-count-out"); } catch(...) { rejected=true; }
        require(rejected,"inconsistent Header BlockCount must be rejected");
        require(!fs::exists(root/"bad-count-out"),"invalid Header must not publish output");

        // Existing destination must never be truncated/overwritten.
        const auto src=root/"src-protect"; const auto dst=root/"existing";
        write_bytes(src,{1,2,3}); write_bytes(dst,{9,8,7});
        rejected=false;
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
        std::cout<<"PASS: "<<cases.size()<<" round-trip cases plus padding, output-safety and truncated-header checks\n";
        return 0;
    } catch(const std::exception& e) {
        fs::remove_all(root);
        std::cerr<<"FAIL: "<<e.what()<<"\n";
        return 1;
    }
}
