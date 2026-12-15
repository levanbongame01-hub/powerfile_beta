#include "core.hpp"
#include "solver.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <system_error>
#include <vector>
#include <iterator>

#include <boost/multiprecision/cpp_int.hpp>

#ifdef _WIN32
#  define NOMINMAX
#  include <windows.h>
#else
#  include <unistd.h>
#endif

namespace fs = std::filesystem;
using boost::multiprecision::cpp_int;

namespace powerfile {
namespace {
constexpr uint64_t kBlockBits = uint64_t{1} << 24;
constexpr size_t kBlockBytes = static_cast<size_t>(kBlockBits / 8);
constexpr uint64_t kMaxU32 = std::numeric_limits<uint32_t>::max();
constexpr char kMagic[4] = {'P','W','F','L'};
constexpr size_t kHeaderBytes = 32;

uint64_t block_count_for(uint64_t bits) {
    const uint64_t q = bits / kBlockBits;
    const uint64_t r = bits % kBlockBits;
    return q + (r != 0 ? 1u : 0u);
}
uint32_t padding_for(uint64_t bits) {
    if (bits == 0) return 0;
    const uint64_t r = bits % kBlockBits;
    return r == 0 ? 0u : static_cast<uint32_t>(kBlockBits - r);
}
void check_cancel(const Options& o) {
    if (o.cancel && o.cancel->load(std::memory_order_relaxed))
        throw std::runtime_error("Tác vụ đã được người dùng hủy.");
}
void report(const Options& o, Phase p, uint64_t done, uint64_t total, const std::string& msg) {
    if (o.progress) o.progress(Progress{p, done, total, msg});
}
void diagnose(const Options& o, const std::string& message) {
    if (o.diagnostic) o.diagnostic(message);
}
void put_u16(std::ostream& out, uint16_t v) {
    out.put(static_cast<char>((v >> 8) & 0xff));
    out.put(static_cast<char>(v & 0xff));
}
void put_u32(std::ostream& out, uint32_t v) {
    for (int s=24; s>=0; s-=8) out.put(static_cast<char>((v >> s) & 0xff));
}
void put_u64(std::ostream& out, uint64_t v) {
    for (int s=56; s>=0; s-=8) out.put(static_cast<char>((v >> s) & 0xff));
}
uint16_t get_u16(std::istream& in) {
    unsigned char b[2];
    in.read(reinterpret_cast<char*>(b), 2);
    if (in.gcount()!=2) throw std::runtime_error("Header bị cắt: thiếu uint16.");
    return static_cast<uint16_t>((uint16_t(b[0])<<8)|b[1]);
}
uint32_t get_u32(std::istream& in) {
    unsigned char b[4];
    in.read(reinterpret_cast<char*>(b), 4);
    if (in.gcount()!=4) throw std::runtime_error("Header/bản ghi bị cắt: thiếu uint32.");
    uint32_t v=0; for (auto c:b) v=(v<<8)|c; return v;
}
uint64_t get_u64(std::istream& in) {
    unsigned char b[8];
    in.read(reinterpret_cast<char*>(b), 8);
    if (in.gcount()!=8) throw std::runtime_error("Bản ghi bị cắt: cần đủ 8 byte.");
    uint64_t v=0; for (auto c:b) v=(v<<8)|c; return v;
}
void write_header(std::ostream& out, uint64_t bits, uint64_t blocks, uint32_t padding) {
    out.write(kMagic, 4);
    put_u16(out, 1);                 // Version
    put_u16(out, 0);                 // Flags
    put_u64(out, bits);              // OriginalBitLength
    put_u64(out, blocks);            // BlockCount
    put_u16(out, static_cast<uint16_t>(padding >> 16));
    put_u16(out, static_cast<uint16_t>(padding & 0xffff));
    put_u32(out, 0);                 // Reserved
    if (!out) throw std::runtime_error("Không ghi được Header PowerFile.");
}
struct Header { uint64_t bits{}, blocks{}; uint32_t padding{}; };
Header read_header(std::istream& in) {
    char magic[4]{};
    in.read(magic,4);
    if (in.gcount()!=4 || !std::equal(magic,magic+4,kMagic))
        throw std::runtime_error("Magic không hợp lệ: tệp không phải PowerFile PWFL.");
    const auto version=get_u16(in);
    const auto flags=get_u16(in);
    Header h;
    h.bits=get_u64(in);
    h.blocks=get_u64(in);
    const uint32_t hi=get_u16(in), lo=get_u16(in);
    h.padding=(hi<<16)|lo;
    const auto reserved=get_u32(in);
    if (version!=1) throw std::runtime_error("Phiên bản PowerFile không được hỗ trợ.");
    if (flags!=0 || reserved!=0) throw std::runtime_error("Header có Flags/Reserved không hợp lệ.");
    if ((h.bits%8)!=0) throw std::runtime_error("Phiên bản này chỉ nhận tệp byte-aligned.");
    if (h.blocks!=block_count_for(h.bits)) throw std::runtime_error("BlockCount không khớp OriginalBitLength.");
    if (h.padding!=padding_for(h.bits)) throw std::runtime_error("Padding trong Header không khớp độ dài gốc.");
    if (h.blocks==0 && h.padding!=0) throw std::runtime_error("Tệp rỗng phải có Padding bằng 0.");
    return h;
}
cpp_int bytes_to_integer(const std::vector<uint8_t>& bytes) {
    cpp_int n=0;
    boost::multiprecision::import_bits(n, bytes.begin(), bytes.end(), 8, true);
    return n;
}
// Exact positive-integer product bound check. A product has at least
// msb(a)+msb(b)+1 bits; if that lower bound exceeds limit's bit width,
// it is certainly greater than limit. Otherwise multiply exactly and compare.
bool product_exceeds_limit(const cpp_int& a, const cpp_int& b,
                           const cpp_int& limit) {
    if (a == 0 || b == 0) return false;
    const auto a_msb = boost::multiprecision::msb(a);
    const auto b_msb = boost::multiprecision::msb(b);
    const auto limit_msb = boost::multiprecision::msb(limit);
    if (a_msb + b_msb > limit_msb) return true;
    return a * b > limit;
}
cpp_int pow_limited(uint32_t base, uint32_t exponent, const cpp_int& limit,
                    const Options* diagnostics = nullptr) {
    if (base==0 || exponent==0) throw std::runtime_error("Bản ghi số hạng 0 hoặc số mũ 0 không hợp lệ.");
    if (base==1) {
        if (exponent!=1) throw std::runtime_error("Số hạng 1 phải dùng cặp chuẩn (1,1).");
        return 1;
    }
    if (exponent==1) return cpp_int(base);
    cpp_int result=1, factor=base;
    uint32_t e=exponent;
    while (e) {
        if (e&1u) {
            if (factor!=0) {
                const auto bound_started = std::chrono::steady_clock::now();
                const bool exceeds = product_exceeds_limit(result, factor, limit);
                const auto bound_us = std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - bound_started).count();
                if (diagnostics) diagnose(*diagnostics, "decode pow_limited result-bound exact-multiply-check us=" +
                    std::to_string(bound_us) + " exponent_remaining=" + std::to_string(e));
                if (exceeds) throw std::runtime_error("Lũy thừa vượt giới hạn block.");
            }
            result*=factor;
        }
        e>>=1u;
        if (e) {
            const auto bound_started = std::chrono::steady_clock::now();
            const bool square_exceeds = product_exceeds_limit(factor, factor, limit);
            const auto bound_us = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - bound_started).count();
            if (diagnostics) diagnose(*diagnostics, "decode pow_limited square-bound exact-multiply-check us=" +
                std::to_string(bound_us) + " exponent_remaining=" + std::to_string(e));
            if (square_exceeds) factor=limit+1;
            else factor*=factor;
        }
    }
    if (result>limit) throw std::runtime_error("Lũy thừa vượt giới hạn block.");
    return result;
}
void write_record(std::ostream& out, uint32_t base, uint32_t exponent) {
    if (base==0 || exponent==0 || (base==1 && exponent!=1))
        throw std::logic_error("Encoder tạo bản ghi không chuẩn.");
    put_u64(out,(uint64_t(base)<<32)|exponent);
    if (!out) throw std::runtime_error("Lỗi ghi bản ghi PowerFile.");
}
struct BlockSearchSummary {
    uint64_t k{};
    uint64_t candidate_evaluations{};
    uint64_t elapsed_ms{};
    bool optimal_proven{};
};

void write_binary_residual(std::ostream& out, const cpp_int& residual) {
    if (residual == 0) return;
    std::vector<uint8_t> bytes;
    boost::multiprecision::export_bits(residual, std::back_inserter(bytes), 8, true);
    for (size_t byte_index = 0; byte_index < bytes.size(); ++byte_index) {
        const uint8_t byte = bytes[byte_index];
        if (byte == 0) continue;
        for (int bit_in_byte = 7; bit_in_byte >= 0; --bit_in_byte) {
            if ((byte & static_cast<uint8_t>(1u << bit_in_byte)) == 0) continue;
            const uint64_t bit_index =
                static_cast<uint64_t>(bytes.size() - 1 - byte_index) * 8u +
                static_cast<unsigned>(bit_in_byte);
            if (bit_index == 0) write_record(out, 1, 1);
            else write_record(out, 2, static_cast<uint32_t>(bit_index));
        }
    }
}

BlockSearchSummary encode_block(std::ostream& out,
                                const std::vector<uint8_t>& bytes,
                                const Options& options) {
    diagnose(options, "encode block: before bytes_to_integer");
    const cpp_int n = bytes_to_integer(bytes);
    diagnose(options, "encode block: after bytes_to_integer");
    if (n == 0) return BlockSearchSummary{0, 0, 0, true};
    if (n <= kMaxU32) {
        write_record(out, n.convert_to<uint32_t>(), 1);
        return BlockSearchSummary{1, 0, 0, true};
    }

    // Anytime LAG/beam search keeps an exact incumbent. If the time budget
    // expires, the remaining value is represented exactly in binary.
    diagnose(options, "encode block: before optimize_block");
    const SolverResult solution =
        optimize_block(n, options.optimization_time_seconds, options.cancel);
    diagnose(options, "encode block: after optimize_block elapsed_ms=" +
        std::to_string(solution.elapsed_ms) +
        " evaluations=" + std::to_string(solution.candidate_evaluations) +
        " prefix_terms=" + std::to_string(solution.prefix.size()) +
        " residual_zero=" + std::to_string(solution.residual == 0 ? 1 : 0));
    diagnose(options, "encode block: before writing terms/residual");
    for (const PowerTerm& term : solution.prefix)
        write_record(out, term.base, term.exponent);

    if (solution.residual > kMaxU32) {
        write_binary_residual(out, solution.residual);
    } else if (solution.residual != 0) {
        write_record(out, solution.residual.convert_to<uint32_t>(), 1);
    }
    diagnose(options, "encode block: after writing terms/residual");

    return BlockSearchSummary{solution.best_k,
                              solution.candidate_evaluations,
                              solution.elapsed_ms,
                              solution.optimal_proven};
}
void add_power_of_two(std::vector<uint64_t>& limbs,uint32_t exponent) {
    if (exponent==0 || exponent>=kBlockBits)
        throw std::runtime_error("Số hạng 2^y ngoài miền block hoặc không chuẩn hóa.");
    size_t index=static_cast<size_t>(exponent/64);
    const unsigned bit=exponent%64;
    const uint64_t addend=uint64_t{1}<<bit;
    const uint64_t before=limbs[index];
    limbs[index]+=addend;
    bool carry=limbs[index]<before;
    while (carry) {
        ++index;
        if (index>=limbs.size()) throw std::runtime_error("Tràn bộ cộng lũy thừa nhị phân.");
        const uint64_t old=limbs[index];
        ++limbs[index];
        carry=limbs[index]<old;
    }
}
std::vector<uint8_t> integer_to_padded_block(const cpp_int& value, uint64_t valid_bits, uint32_t padding) {
    const cpp_int max_value=(cpp_int(1)<<kBlockBits)-1;
    if (value<0 || value>max_value) throw std::runtime_error("Tổng số hạng vượt 2^24 bit.");
    if (padding && value!=0 && boost::multiprecision::lsb(value)<padding)
        throw std::runtime_error("Các bit padding cuối block không bằng 0.");
    std::vector<uint8_t> packed;
    boost::multiprecision::export_bits(value,std::back_inserter(packed),8,true);
    if (packed.size()>kBlockBytes) throw std::runtime_error("Block sau giải mã vượt 2 MiB.");
    std::vector<uint8_t> full(kBlockBytes,0);
    std::copy(packed.begin(),packed.end(),full.end()-static_cast<std::ptrdiff_t>(packed.size()));
    const uint64_t valid_bytes=valid_bits/8;
    if (valid_bytes>kBlockBytes) throw std::logic_error("valid_bytes vượt kích thước block.");
    full.resize(static_cast<size_t>(valid_bytes));
    return full;
}
class TempOutput {
public:
    explicit TempOutput(const fs::path& destination) : destination_(fs::absolute(destination)) {
        if (fs::exists(destination_)) throw std::runtime_error("Tệp đích đã tồn tại; hãy chọn tên khác để tránh ghi đè.");
        auto parent=destination_.parent_path();
        if (parent.empty()) parent=fs::current_path();
        if (!fs::exists(parent) || !fs::is_directory(parent))
            throw std::runtime_error("Thư mục đích không tồn tại.");
        const auto tick=std::chrono::steady_clock::now().time_since_epoch().count();
        for (unsigned i=0;i<100;++i) {
            fs::path candidate=destination_.filename();
            candidate += ".powerfile-tmp-"+std::to_string(tick)+"-"+std::to_string(i);
            temp_=parent/candidate;
            if (!fs::exists(temp_)) break;
            temp_.clear();
        }
        if (temp_.empty()) throw std::runtime_error("Không tạo được tên tệp tạm.");
        stream_.open(temp_,std::ios::binary|std::ios::out|std::ios::trunc);
        if (!stream_) throw std::runtime_error("Không tạo được tệp tạm trong thư mục đích.");
    }
    ~TempOutput() {
        if (!published_) {
            stream_.close();
            std::error_code ec; fs::remove(temp_,ec);
        }
    }
    std::ostream& stream() { return stream_; }
    const fs::path& path() const { return temp_; }
    void seal() {
        if (sealed_) return;
        stream_.flush();
        if (!stream_) throw std::runtime_error("Lỗi flush tệp tạm.");
        stream_.close();
        if (stream_.fail()) throw std::runtime_error("Lỗi đóng tệp tạm.");
        sealed_=true;
    }
    void publish() {
        seal();
#ifdef _WIN32
        if (!MoveFileW(temp_.c_str(),destination_.c_str()))
            throw std::runtime_error("Không thể công bố tệp đích (có thể tệp đã tồn tại hoặc bị khóa).");
#else
        if (::link(temp_.c_str(),destination_.c_str())!=0)
            throw std::runtime_error("Không thể công bố tệp đích (có thể tệp đã tồn tại hoặc filesystem không hỗ trợ hard-link).");
        if (::unlink(temp_.c_str())!=0)
            throw std::runtime_error("Đã tạo tệp đích nhưng không xóa được tên tệp tạm.");
#endif
        published_=true;
    }
private:
    fs::path destination_,temp_;
    std::ofstream stream_;
    bool published_=false;
    bool sealed_=false;
};
bool files_equal(const fs::path& a,const fs::path& b,const Options& options) {
    std::ifstream left(a,std::ios::binary), right(b,std::ios::binary);
    if (!left || !right) throw std::runtime_error("Không mở được tệp để đối chiếu byte.");
    // Keep the two 1 MiB comparison buffers on the heap. Two local
    // std::array objects consume 2 MiB of stack and can overflow the default
    // Windows thread stack when this function is entered.
    std::vector<char> x(1024 * 1024);
    std::vector<char> y(1024 * 1024);
    for (;;) {
        check_cancel(options);
        left.read(x.data(),static_cast<std::streamsize>(x.size()));
        right.read(y.data(),static_cast<std::streamsize>(y.size()));
        const auto nx=left.gcount(), ny=right.gcount();
        if (nx!=ny || !std::equal(x.begin(),x.begin()+nx,y.begin())) return false;
        if (nx==0) return left.eof() && right.eof();
        if (left.bad() || right.bad()) throw std::runtime_error("Lỗi đọc khi đối chiếu byte.");
    }
}
void ensure_distinct_paths(const fs::path& source,const fs::path& destination) {
    const auto a=fs::absolute(source).lexically_normal();
    const auto b=fs::absolute(destination).lexically_normal();
    if (a==b) throw std::runtime_error("Tệp nguồn và tệp đích không được trùng nhau.");
    if (!fs::exists(source) || !fs::is_regular_file(source))
        throw std::runtime_error("Tệp nguồn không tồn tại hoặc không phải tệp thường.");
}
} // namespace

const char* phase_name(Phase p) noexcept {
    switch(p) {
        case Phase::Reading:return "Đang đọc";
        case Phase::Encoding:return "Đang phân rã";
        case Phase::Decoding:return "Đang hợp nhất";
        case Phase::Verifying:return "Đang xác minh";
        case Phase::Publishing:return "Đang công bố tệp";
        case Phase::Completed:return "Hoàn tất";
    }
    return "Không rõ";
}
void encode_file(const fs::path& source,const fs::path& destination,const Options& options) {
    diagnose(options, "encode: entered");
    ensure_distinct_paths(source,destination);
    diagnose(options, "encode: paths validated");
    const auto raw_size=fs::file_size(source);
    diagnose(options, "encode: source size read");
    if (raw_size>std::numeric_limits<uint64_t>::max()/8)
        throw std::runtime_error("Kích thước tệp vượt giới hạn Header uint64.");
    const uint64_t file_bytes=static_cast<uint64_t>(raw_size);
    const uint64_t bits=file_bytes*8;
    const uint64_t blocks=block_count_for(bits);
    const uint32_t padding=padding_for(bits);
    std::ifstream in(source,std::ios::binary);
    if (!in) throw std::runtime_error("Không mở được tệp nguồn.");
    diagnose(options, "encode: source stream opened");
    TempOutput temp(destination);
    diagnose(options, "encode: temporary output created");
    auto& out=temp.stream();
    write_header(out,bits,blocks,padding);
    diagnose(options, "encode: header written");
    std::vector<uint8_t> block(kBlockBytes,0);
    diagnose(options, "encode: block buffer allocated");
    uint64_t completed=0;
    while (completed<blocks) {
        check_cancel(options);
        const uint64_t bit_offset=completed*kBlockBits; // completed < blocks derived from uint64 bits
        const uint64_t valid_bits=std::min<uint64_t>(kBlockBits,bits-bit_offset);
        const size_t valid_bytes=static_cast<size_t>(valid_bits/8);
        std::fill(block.begin(),block.end(),uint8_t{0});
        in.read(reinterpret_cast<char*>(block.data()),static_cast<std::streamsize>(valid_bytes));
        if (static_cast<size_t>(in.gcount())!=valid_bytes)
            throw std::runtime_error("Tệp nguồn thay đổi hoặc bị cắt trong khi đọc.");
        report(options, Phase::Encoding, completed, blocks,
               "Đang tìm k (ngân sách " + std::to_string(options.optimization_time_seconds) + " giây/block)");
        const BlockSearchSummary search = encode_block(out, block, options);
        if (completed + 1 < blocks) put_u64(out, 0);
        if (!out) throw std::runtime_error("Lỗi ghi dữ liệu mã hóa.");
        ++completed;
        const std::string proof = search.optimal_proven ? "OPTIMAL_PROVEN" : "BEST_FOUND";
        const std::string message = "Block " + std::to_string(completed) +
            ": k=" + std::to_string(search.k) + " — " + proof +
            " — " + std::to_string(search.elapsed_ms) + " ms — " +
            std::to_string(search.candidate_evaluations) + " ứng viên";
        report(options, Phase::Encoding, completed, blocks, message);
    }
    if (in.peek()!=std::char_traits<char>::eof())
        throw std::runtime_error("Tệp nguồn dài hơn kích thước đã đo; hủy kết quả để tránh mất dữ liệu.");
    diagnose(options, "encode: source EOF checked");
    check_cancel(options);
    diagnose(options, "encode: cancellation checked");
    report(options,Phase::Verifying,completed,blocks,"Đang kiểm tra giải mã ngược từng byte");
    // Independent read-back: decode the just-written temporary archive, then
    // compare every byte with the original before publishing the archive.
    diagnose(options, "encode: before sealing archive");
    temp.seal();
    diagnose(options, "encode: archive sealed");
    fs::path verify_path=temp.path();
    verify_path += ".roundtrip-check";
    try {
        Options verify_options;
        verify_options.cancel=options.cancel;
        verify_options.diagnostic=options.diagnostic;
        diagnose(options, "encode: before internal decode");
        decode_file(temp.path(),verify_path,verify_options);
        diagnose(options, "encode: internal decode returned");
        const bool identical=files_equal(source,verify_path,options);
        diagnose(options, "encode: source comparison returned");
        std::error_code cleanup_ec; fs::remove(verify_path,cleanup_ec);
        if (!identical) throw std::runtime_error("Đối chiếu round-trip thất bại: dữ liệu khôi phục khác tệp nguồn.");
    } catch (...) {
        std::error_code cleanup_ec; fs::remove(verify_path,cleanup_ec);
        throw;
    }
    diagnose(options, "encode: before publishing archive");
    temp.publish();
    diagnose(options, "encode: archive published");
    report(options,Phase::Completed,completed,blocks,"Đã xác minh byte-for-byte và công bố tệp PowerFile");
}
void decode_file(const fs::path& source,const fs::path& destination,const Options& options) {
    diagnose(options, "decode: entered");
    ensure_distinct_paths(source,destination);
    diagnose(options, "decode: paths validated");
    std::ifstream in(source,std::ios::binary);
    if (!in) throw std::runtime_error("Không mở được tệp PowerFile.");
    diagnose(options, "decode: archive stream opened");
    const Header h=read_header(in);
    diagnose(options, "decode: header parsed");
    TempOutput temp(destination);
    diagnose(options, "decode: temporary output created");
    auto& out=temp.stream();
    if (h.blocks==0) {
        diagnose(options, "decode: empty archive branch");
        if (in.peek()!=std::char_traits<char>::eof())
            throw std::runtime_error("Tệp rỗng có payload thừa sau Header.");
        diagnose(options, "decode: empty payload EOF checked");
        temp.publish();
        diagnose(options, "decode: empty output published");
        report(options,Phase::Completed,0,0,"Đã khôi phục tệp rỗng");
        return;
    }
    const cpp_int max_block=(cpp_int(1)<<kBlockBits)-1;
    uint64_t written_bytes=0;
    for (uint64_t block=0;block<h.blocks;++block) {
        check_cancel(options);
        cpp_int other_sum=0;
        std::vector<uint64_t> power2_limbs(static_cast<size_t>(kBlockBits/64),0);
        uint64_t block_record_count = 0;
        auto accept_record=[&](uint64_t rec) { 
            ++block_record_count;
            const uint32_t base=static_cast<uint32_t>(rec>>32);
            const uint32_t exponent=static_cast<uint32_t>(rec);
            if (base==2) {
                add_power_of_two(power2_limbs,exponent);
            } else {
                const auto power_started = std::chrono::steady_clock::now();
                const cpp_int term = pow_limited(base,exponent,max_block,&options);
                const auto power_us = std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - power_started).count();
                diagnose(options, "decode record power base=" + std::to_string(base) +
                    " exponent=" + std::to_string(exponent) + " total_us=" +
                    std::to_string(power_us));
                other_sum+=term;
                if (other_sum>max_block) throw std::runtime_error("Tổng số hạng vượt giới hạn block.");
            }
        };
        diagnose(options, "decode block: before reading records");
        if (block+1<h.blocks) {
            // Non-final block ends only at its required zero separator.
            for (;;) {
                const uint64_t rec=get_u64(in);
                if (rec==0) break;
                accept_record(rec);
            }
        } else {
            // Final block ends at physical EOF; a zero record is forbidden here.
            uint64_t io_iteration = 0;
            uint64_t peek_total_us = 0;
            uint64_t read_total_us = 0;
            while (true) {
                const auto peek_started = std::chrono::steady_clock::now();
                const int next = in.peek();
                const auto peek_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - peek_started).count();
                peek_total_us += static_cast<uint64_t>(peek_elapsed);
                if (options.diagnostic) {
                    diagnose(options, "decode io peek#" + std::to_string(io_iteration) +
                        " us=" + std::to_string(peek_elapsed) +
                        " value=" + std::to_string(next) +
                        " rdstate=" + std::to_string(static_cast<int>(in.rdstate())) +
                        " gcount=" + std::to_string(in.gcount()));
                }
                if (next == std::char_traits<char>::eof()) break;

                const auto read_started = std::chrono::steady_clock::now();
                const uint64_t rec = get_u64(in);
                const auto read_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - read_started).count();
                read_total_us += static_cast<uint64_t>(read_elapsed);
                if (options.diagnostic) {
                    diagnose(options, "decode io read#" + std::to_string(io_iteration) +
                        " us=" + std::to_string(read_elapsed) +
                        " rdstate=" + std::to_string(static_cast<int>(in.rdstate())) +
                        " gcount=" + std::to_string(in.gcount()));
                }
                ++io_iteration;
                if (rec==0) throw std::runtime_error("Separator sau block cuối không hợp lệ.");
                accept_record(rec);
            }
            if (options.diagnostic) {
                diagnose(options, "decode io summary iterations=" + std::to_string(io_iteration) +
                    " peek_total_us=" + std::to_string(peek_total_us) +
                    " read_total_us=" + std::to_string(read_total_us));
            }
            if (in.bad()) throw std::runtime_error("Lỗi đọc tệp PowerFile.");
        }
        diagnose(options, "decode block: after reading records count=" +
            std::to_string(block_record_count));
        cpp_int binary_sum=0;
        // Avoid passing a full all-zero limb range to Boost.Multiprecision.
        // Besides wasting time on empty/zero blocks, this path triggered a
        // Windows/MSVC runtime crash in the CI test executable. Import only
        // through the highest non-zero limb; an all-zero vector stays cpp_int(0).
        diagnose(options, "decode block: before importing power2 limbs");
        const auto highest_nonzero = std::find_if(
            power2_limbs.rbegin(), power2_limbs.rend(),
            [](uint64_t limb) { return limb != 0; });
        if (highest_nonzero != power2_limbs.rend()) {
            boost::multiprecision::import_bits(
                binary_sum, highest_nonzero, power2_limbs.rend(), 64, true);
        }
        diagnose(options, "decode block: after importing power2 limbs");
        cpp_int sum=other_sum+binary_sum;
        if (sum>max_block) throw std::runtime_error("Tổng số hạng vượt giới hạn block.");
        const uint64_t bit_offset=block*kBlockBits;
        const uint64_t valid_bits=std::min<uint64_t>(kBlockBits,h.bits-bit_offset);
        const uint32_t block_padding=(block+1==h.blocks)?h.padding:0;
        report(options,Phase::Verifying,block,h.blocks,"Đang xác minh block và padding");
        diagnose(options, "decode block: before integer_to_padded_block");
        auto bytes=integer_to_padded_block(sum,valid_bits,block_padding);
        diagnose(options, "decode block: after integer_to_padded_block");
        diagnose(options, "decode block: before output write");
        out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
        if (!out) throw std::runtime_error("Lỗi ghi block khôi phục.");
        diagnose(options, "decode block: after output write");
        written_bytes+=static_cast<uint64_t>(bytes.size());
        report(options,Phase::Decoding,block+1,h.blocks,"Đã hợp nhất và ghi block");
    }
    if (in.peek()!=std::char_traits<char>::eof())
        throw std::runtime_error("Dữ liệu thừa sau block cuối.");
    if (written_bytes!=h.bits/8)
        throw std::runtime_error("Kích thước tệp khôi phục không khớp OriginalBitLength.");
    report(options,Phase::Publishing,h.blocks,h.blocks,"Đang công bố tệp đã xác minh");
    temp.publish();
    report(options,Phase::Completed,h.blocks,h.blocks,"Khôi phục chính xác theo Header hoàn tất");
}
} // namespace powerfile
