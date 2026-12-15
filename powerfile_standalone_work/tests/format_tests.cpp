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
#include <limits>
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

static void write_test_archive(const fs::path& p, uint64_t bits, uint64_t blocks,
                               uint32_t padding, const std::vector<uint64_t>& records) {
    std::ofstream out(p,std::ios::binary);
    const auto put16=[&](uint16_t v) {
        out.put(static_cast<char>((v>>8)&0xff));
        out.put(static_cast<char>(v&0xff));
    };
    const auto put32=[&](uint32_t v) {
        for(int shift=24;shift>=0;shift-=8)
            out.put(static_cast<char>((v>>shift)&0xff));
    };
    const auto put64=[&](uint64_t v) {
        for(int shift=56;shift>=0;shift-=8)
            out.put(static_cast<char>((v>>shift)&0xff));
    };
    out.write("PWFL",4);
    put16(1); put16(0);
    put64(bits); put64(blocks);
    put16(static_cast<uint16_t>(padding>>16));
    put16(static_cast<uint16_t>(padding));
    put32(0);
    for(const auto record:records) put64(record);
    if(!out) throw std::runtime_error("test archive write failed");
}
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

        cpp_int three_chunk_value = cpp_int(0x12345678u);
        three_chunk_value <<= 32;
        three_chunk_value += 0xabcdef01u;
        three_chunk_value <<= 32;
        three_chunk_value += 0x13579bdfu;
        const auto chunk_fallback = powerfile::optimize_block(three_chunk_value, 0);
        require(chunk_fallback.best_k == 3 && chunk_fallback.residual == three_chunk_value &&
                chunk_fallback.prefix.empty(),
                "zero-budget exact fallback must count nonzero 32-bit chunks, not individual set bits");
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
        fast_options.optimization_time_seconds = 0; // format fixtures use exact 32-bit-chunk fallback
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


        // Priority 1: decoder header validation, record-domain boundaries,
        // block-power limits, separators, trailing bytes and output safety.
        const uint64_t one_block_bits = uint64_t{1} << 24;
        const uint64_t two_block_bits = one_block_bits * 2;
        const uint64_t canonical_one = (uint64_t{1} << 32) | 1u;
        const auto make_single_record = [&](const std::string& name, uint32_t base,
                                            uint32_t exponent) {
            const auto archive=root/(name+".pwf");
            write_test_archive(archive,one_block_bits,1,0,
                {(uint64_t(base)<<32)|exponent});
            return archive;
        };
        const auto expect_decode_rejected = [&](const std::string& name,
                                                 const fs::path& archive) {
            const auto output=root/(name+"-out.bin");
            std::error_code remove_ec;
            fs::remove(output,remove_ec);
            bool was_rejected=false;
            try { powerfile::decode_file(archive,output); }
            catch(const std::exception&) { was_rejected=true; }
            require(was_rejected,("decoder should reject "+name).c_str());
            require(!fs::exists(output),("decoder published output for "+name).c_str());
        };

        // A uint32-maximum base with exponent 1 is valid and must decode exactly.
        const auto max_base_archive=make_single_record(
            "max-u32-base",std::numeric_limits<uint32_t>::max(),1);
        const auto max_base_output=root/"max-u32-base-out.bin";
        powerfile::decode_file(max_base_archive,max_base_output);
        const auto max_base_bytes=read_bytes(max_base_output);
        require(max_base_bytes.size()==2*1024*1024,
                "uint32 maximum base should decode to one full block");
        require(max_base_bytes[max_base_bytes.size()-4]==0xff &&
                max_base_bytes[max_base_bytes.size()-3]==0xff &&
                max_base_bytes[max_base_bytes.size()-2]==0xff &&
                max_base_bytes[max_base_bytes.size()-1]==0xff,
                "uint32 maximum base decoded bytes mismatch");

        // The highest representable bit in a block is valid; the next bit is not.
        const auto highest_bit_archive=make_single_record(
            "highest-block-bit",2,static_cast<uint32_t>(one_block_bits-1));
        const auto highest_bit_output=root/"highest-block-bit-out.bin";
        powerfile::decode_file(highest_bit_archive,highest_bit_output);
        const auto highest_bit_bytes=read_bytes(highest_bit_output);
        require(highest_bit_bytes.size()==2*1024*1024 &&
                highest_bit_bytes.front()==0x80 && highest_bit_bytes.back()==0,
                "highest in-block power of two should decode exactly");
        expect_decode_rejected("power-one-bit-past-block",
            make_single_record("power-one-bit-past-block",2,
                               static_cast<uint32_t>(one_block_bits)));

        // The canonical representation of the integer one remains valid.
        const auto canonical_one_archive=make_single_record("canonical-one",1,1);
        const auto canonical_one_output=root/"canonical-one-out.bin";
        powerfile::decode_file(canonical_one_archive,canonical_one_output);
        const auto canonical_one_bytes=read_bytes(canonical_one_output);
        require(canonical_one_bytes.size()==2*1024*1024 &&
                canonical_one_bytes.back()==1,
                "canonical (1,1) record should decode to integer one");

        // Repeated highest-bit terms would carry beyond the block and must fail.
        const auto block_sum_overflow=root/"block-sum-overflow.pwf";
        const uint64_t highest_bit_record=
            (uint64_t{2}<<32)|static_cast<uint32_t>(one_block_bits-1);
        write_test_archive(block_sum_overflow,one_block_bits,1,0,
            {highest_bit_record,highest_bit_record});
        expect_decode_rejected("block-sum-overflow",block_sum_overflow);

        // Invalid term encodings and exponent/base domain edges.
        expect_decode_rejected("zero-base",make_single_record("zero-base",0,1));
        expect_decode_rejected("zero-exponent",make_single_record("zero-exponent",3,0));
        expect_decode_rejected("zero-exponent-base-two",make_single_record("zero-exponent-base-two",2,0));
        expect_decode_rejected("noncanonical-one",make_single_record("noncanonical-one",1,2));
        expect_decode_rejected("zero-zero-term",make_single_record("zero-zero-term",0,0));
        expect_decode_rejected("uint32-max-exponent-overflow",
            make_single_record("uint32-max-exponent-overflow",
                               std::numeric_limits<uint32_t>::max(),
                               std::numeric_limits<uint32_t>::max()));

        // A non-final block must have its 64-bit zero separator.
        const auto missing_separator=root/"missing-middle-separator.pwf";
        write_test_archive(missing_separator,two_block_bits,2,0,
            {canonical_one,canonical_one});
        expect_decode_rejected("missing-middle-separator",missing_separator);

        // A separator shorter than eight bytes is not a valid block boundary.
        const auto short_separator=root/"short-middle-separator.pwf";
        write_test_archive(short_separator,two_block_bits,2,0,{canonical_one});
        {
            std::ofstream append(short_separator,std::ios::binary|std::ios::app);
            for(int i=0;i<7;++i) append.put(0);
            const uint64_t record=canonical_one;
            for(int shift=56;shift>=0;shift-=8)
                append.put(static_cast<char>((record>>shift)&0xff));
        }
        expect_decode_rejected("short-middle-separator",short_separator);

        // A non-final block separator followed by a partial final record is malformed.
        const auto partial_after_separator=root/"partial-after-separator.pwf";
        write_test_archive(partial_after_separator,two_block_bits,2,0,
            {canonical_one,0,canonical_one});
        { std::ofstream append(partial_after_separator,std::ios::binary|std::ios::app);
          append.put(0x5a); }
        expect_decode_rejected("partial-record-after-separator",partial_after_separator);

        // Empty archives may not contain any payload, even a single zero byte.
        const auto empty_with_trailing=root/"empty-with-trailing.pwf";
        write_test_archive(empty_with_trailing,0,0,0,{});
        { std::ofstream append(empty_with_trailing,std::ios::binary|std::ios::app);
          append.put(0); }
        expect_decode_rejected("empty-archive-trailing-byte",empty_with_trailing);

        // Header fields are validated independently before an output is published.
        const auto expect_bad_header = [&](const std::string& name, size_t offset,
                                           unsigned char value) {
            auto bytes=read_bytes(root/"enc-0.pwf");
            require(bytes.size()==32,"empty archive fixture header size mismatch");
            bytes[offset]=value;
            const auto archive=root/(name+".pwf");
            write_bytes(archive,bytes);
            expect_decode_rejected(name,archive);
        };
        expect_bad_header("bad-version",5,2);
        expect_bad_header("bad-flags",7,1);
        expect_bad_header("bad-block-count",23,1);
        expect_bad_header("bad-padding",27,1);
        expect_bad_header("bad-reserved",31,1);
        expect_bad_header("bad-magic",0,0);

        // Non-byte-aligned bit lengths are rejected by this byte-oriented v1 implementation.
        auto non_aligned_header=read_bytes(root/"enc-0.pwf");
        non_aligned_header[15]=1;
        const auto non_aligned_archive=root/"non-byte-aligned-header.pwf";
        write_bytes(non_aligned_archive,non_aligned_header);
        expect_decode_rejected("non-byte-aligned-header",non_aligned_archive);

        fs::remove_all(root);
        std::cout<<"PASS: "<<cases.size()<<" round-trip cases plus decoder corruption and boundary checks\n";
        return 0;
    } catch(const std::exception& e) {
        fs::remove_all(root);
        std::cerr<<"FAIL: "<<e.what()<<"\n";
        return 1;
    }
}
