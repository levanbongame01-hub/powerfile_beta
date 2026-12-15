#include "core.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

namespace fs = std::filesystem;
enum class Pattern { Zero, Sparse, Dense, Random, Repeated };
struct Scenario { const char* name; size_t bytes; Pattern pattern; };
static std::string csv_quote(const std::string& s) {
    std::string out="\"";
    for(char c:s) { if(c=='\"') out+='\"'; out+=c; }
    return out+"\"";
}
static uint64_t peak_rss_bytes() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    pmc.cb=sizeof(pmc);
    if(GetProcessMemoryInfo(GetCurrentProcess(),
       reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc),sizeof(pmc)))
        return static_cast<uint64_t>(pmc.PeakWorkingSetSize);
    return 0;
#else
    rusage usage{};
    if(getrusage(RUSAGE_SELF,&usage)==0)
        return static_cast<uint64_t>(usage.ru_maxrss)*1024u;
    return 0;
#endif
}
static void make_data(const fs::path& path,const Scenario& s,uint64_t seed) {
    std::vector<uint8_t> data(s.bytes,0);
    if(s.pattern==Pattern::Sparse) {
        if(!data.empty()) data.front()=0x80;
        if(data.size()>1) data[data.size()/2]=0x01;
        if(data.size()>2) data.back()=0x01;
    } else if(s.pattern==Pattern::Dense) {
        std::fill(data.begin(),data.end(),0xff);
    } else if(s.pattern==Pattern::Random) {
        std::mt19937_64 rng(seed);
        for(auto& b:data) b=static_cast<uint8_t>(rng());
    } else if(s.pattern==Pattern::Repeated) {
        static const uint8_t pattern[]={0x50,0x4f,0x57,0x45,0x52,0x46,0x49,0x4c,0x45};
        for(size_t i=0;i<data.size();++i) data[i]=pattern[i%sizeof(pattern)];
    }
    std::ofstream out(path,std::ios::binary);
    out.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));
    if(!out) throw std::runtime_error("cannot write benchmark input");
}
static bool files_equal(const fs::path& a,const fs::path& b) {
    std::ifstream x(a,std::ios::binary),y(b,std::ios::binary);
    if(!x||!y) return false;
    std::vector<char> xb(1024*1024),yb(1024*1024);
    for(;;) {
        x.read(xb.data(),static_cast<std::streamsize>(xb.size()));
        y.read(yb.data(),static_cast<std::streamsize>(yb.size()));
        if(x.gcount()!=y.gcount()) return false;
        if(!std::equal(xb.begin(),xb.begin()+x.gcount(),yb.begin())) return false;
        if(x.eof()||y.eof()) return x.eof()&&y.eof();
        if(!x||!y) return false;
    }
}
static double mib_per_second(uint64_t bytes,int64_t ms) {
    return ms>0 ? (static_cast<double>(bytes)/(1024.0*1024.0))/(static_cast<double>(ms)/1000.0) : 0.0;
}
int main(int argc,char** argv) {
    try {
        bool full=false;
        uint32_t budget=5;
        fs::path csv="powerfile_benchmark.csv";
        for(int i=1;i<argc;++i) {
            const std::string arg=argv[i];
            if(arg=="--full") full=true;
            else if(arg=="--quick") full=false;
            else if(arg=="--seconds-per-block" && i+1<argc) {
                const unsigned long v=std::stoul(argv[++i]);
                if(v>UINT32_MAX) throw std::runtime_error("seconds-per-block out of range");
                budget=static_cast<uint32_t>(v);
            } else if(arg=="--csv" && i+1<argc) csv=argv[++i];
            else throw std::runtime_error("usage: powerfile_benchmarks [--quick|--full] [--seconds-per-block N] [--csv path]");
        }
        constexpr size_t MiB=1024u*1024u;
        std::vector<Scenario> cases={
            {"small-sparse-64KiB",64u*1024u,Pattern::Sparse},
            {"small-random-256KiB",256u*1024u,Pattern::Random},
            {"block-zero-2MiB",2u*MiB,Pattern::Zero},
            {"block-sparse-2MiB",2u*MiB,Pattern::Sparse},
            {"multiblock-sparse-4MiB-plus-37",4u*MiB+37u,Pattern::Sparse}
        };
        if(full) {
            cases.push_back({"block-dense-2MiB",2u*MiB,Pattern::Dense});
            cases.push_back({"block-random-2MiB",2u*MiB,Pattern::Random});
            cases.push_back({"block-repeated-2MiB",2u*MiB,Pattern::Repeated});
            cases.push_back({"multiblock-random-4MiB",4u*MiB,Pattern::Random});
        }
        const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
        const fs::path root=fs::temp_directory_path()/("powerfile-bench-"+std::to_string(stamp));
        fs::create_directories(root);
        std::ofstream out(csv,std::ios::binary);
        if(!out) throw std::runtime_error("cannot create CSV report");
        const std::string header="scenario,source_bytes,blocks,budget_seconds_per_block,encode_wall_ms,decode_wall_ms,encode_cpu_ms,decode_cpu_ms,archive_bytes,archive_ratio,encode_MiB_s,decode_MiB_s,peak_RSS_bytes,k_per_block";
        out<<header<<"\n";
        std::cout<<header<<"\n";
        for(size_t i=0;i<cases.size();++i) {
            const auto& s=cases[i];
            const fs::path src=root/(std::to_string(i)+".src");
            const fs::path arc=root/(std::to_string(i)+".pwf");
            const fs::path dst=root/(std::to_string(i)+".out");
            make_data(src,s,0x504f57455246494cull+i);
            powerfile::Options options;
            options.optimization_time_seconds=budget;
            std::vector<std::string> block_results;
            options.progress=[&](const powerfile::Progress& p) {
                if(p.phase==powerfile::Phase::Encoding && p.message.rfind("Block ",0)==0)
                    block_results.push_back(p.message);
            };
            const auto e0=std::chrono::steady_clock::now();
            const std::clock_t ec0=std::clock();
            powerfile::encode_file(src,arc,options);
            const std::clock_t ec1=std::clock();
            const auto e1=std::chrono::steady_clock::now();
            powerfile::decode_file(arc,dst);
            const auto d1=std::chrono::steady_clock::now();
            const std::clock_t dc1=std::clock();
            if(!files_equal(src,dst)) throw std::runtime_error(std::string("round-trip mismatch: ")+s.name);
            const uint64_t source_bytes=fs::file_size(src), archive_bytes=fs::file_size(arc);
            const auto encode_ms=std::chrono::duration_cast<std::chrono::milliseconds>(e1-e0).count();
            const auto decode_ms=std::chrono::duration_cast<std::chrono::milliseconds>(d1-e1).count();
            const auto encode_cpu=static_cast<int64_t>(1000.0*(ec1-ec0)/CLOCKS_PER_SEC);
            const auto decode_cpu=static_cast<int64_t>(1000.0*(dc1-ec1)/CLOCKS_PER_SEC);
            std::ostringstream ks;
            for(size_t j=0;j<block_results.size();++j) { if(j) ks<<";"; ks<<block_results[j]; }
            const uint64_t blocks=(source_bytes+2u*MiB-1)/(2u*MiB);
            std::ostringstream row;
            row<<csv_quote(s.name)<<","<<source_bytes<<","<<blocks<<","<<budget<<","
               <<encode_ms<<","<<decode_ms<<","<<encode_cpu<<","<<decode_cpu<<","
               <<archive_bytes<<","<<std::setprecision(8)<<static_cast<double>(archive_bytes)/source_bytes<<","
               <<std::setprecision(4)<<mib_per_second(source_bytes,encode_ms)<<","
               <<mib_per_second(source_bytes,decode_ms)<<","<<peak_rss_bytes()<<","<<csv_quote(ks.str());
            out<<row.str()<<"\n"; out.flush();
            std::cout<<row.str()<<std::endl;
        }
        out.close();
        fs::remove_all(root);
        std::cout<<"Verified byte-for-byte. CSV: "<<csv.string()<<"\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"BENCHMARK ERROR: "<<e.what()<<"\n";
        return 1;
    }
}
