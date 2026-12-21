#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/interview_ports.h"
#include "pdf/pdf_resume_parser.h"

using interview::core::ResumeParser;
using interview::pdf::PdfResumeParser;

namespace {

std::string EscapePdfLiteral(const std::string& text) {
    std::string out;
    for (char ch : text) {
        if (ch == '\\' || ch == '(' || ch == ')') {
            out.push_back('\\');
        }
        out.push_back(ch);
    }
    return out;
}

std::string BuildMinimalPdf(const std::vector<std::string>& page_texts) {
    std::ostringstream pdf;
    pdf << "%PDF-1.4\n";

    std::vector<std::size_t> offsets;
    offsets.push_back(0);  // object 0

    auto begin_obj = [&](int id) {
        offsets.push_back(static_cast<std::size_t>(pdf.tellp()));
        pdf << id << " 0 obj\n";
    };
    auto end_obj = [&]() { pdf << "\nendobj\n"; };

    // 1: Catalog
    begin_obj(1);
    pdf << "<< /Type /Catalog /Pages 2 0 R >>";
    end_obj();

    // 2: Pages
    begin_obj(2);
    pdf << "<< /Type /Pages /Kids [";
    for (std::size_t i = 0; i < page_texts.size(); ++i) {
        if (i > 0) {
            pdf << " ";
        }
        const int page_obj_id = 4 + static_cast<int>(i) * 2;
        pdf << page_obj_id << " 0 R";
    }
    pdf << "] /Count " << page_texts.size() << " >>";
    end_obj();

    // 3: Helvetica Type1 font
    begin_obj(3);
    pdf << "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>";
    end_obj();

    // Page & Content objects
    for (std::size_t i = 0; i < page_texts.size(); ++i) {
        const int page_obj_id = 4 + static_cast<int>(i) * 2;
        const int content_obj_id = page_obj_id + 1;

        begin_obj(page_obj_id);
        pdf << "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] "
            << "/Resources << /Font << /F1 3 0 R >> >> "
            << "/Contents " << content_obj_id << " 0 R >>";
        end_obj();

        std::string stream_body;
        if (!page_texts[i].empty()) {
            stream_body = "BT /F1 12 Tf 72 720 Td (" + EscapePdfLiteral(page_texts[i]) + ") Tj ET";
        }

        begin_obj(content_obj_id);
        pdf << "<< /Length " << stream_body.size() << " >>\nstream\n" << stream_body << "\nendstream";
        end_obj();
    }

    const std::size_t xref_offset = static_cast<std::size_t>(pdf.tellp());
    pdf << "xref\n0 " << offsets.size() << "\n";
    pdf << "0000000000 65535 f \n";
    for (std::size_t i = 1; i < offsets.size(); ++i) {
        pdf << std::setw(10) << std::setfill('0') << offsets[i] << " 00000 n \n";
    }

    pdf << "trailer\n<< /Size " << offsets.size() << " /Root 1 0 R >>\n";
    pdf << "startxref\n" << xref_offset << "\n%%EOF\n";
    return pdf.str();
}

void WriteBytes(const std::filesystem::path& path, const std::string& bytes) {
    std::ofstream ofs(path, std::ios::binary);
    assert(ofs.is_open());
    ofs.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    ofs.close();
}

void TestPdfResumeParser() {
    static_assert(!std::is_copy_constructible_v<PdfResumeParser>);
    static_assert(!std::is_copy_assignable_v<PdfResumeParser>);
    static_assert(std::is_nothrow_move_constructible_v<PdfResumeParser>);
    static_assert(std::is_nothrow_move_assignable_v<PdfResumeParser>);
    static_assert(sizeof(PdfResumeParser) == 2 * sizeof(void*));
    static_assert(std::is_base_of_v<ResumeParser, PdfResumeParser>);

    const std::filesystem::path temp_dir =
        std::filesystem::temp_directory_path() / "ai_interview_test_pdf";
    std::filesystem::remove_all(temp_dir);
    std::filesystem::create_directories(temp_dir);

    PdfResumeParser parser;
    ResumeParser& parser_port = parser;

    // 1. 空路径与不存在文件
    assert(!parser.IsValidPdf(""));
    assert(!parser.IsValidPdf((temp_dir / "missing.pdf").string()));

    bool threw_empty = false;
    try {
        (void)parser_port.ExtractText("");
    } catch (const std::runtime_error&) {
        threw_empty = true;
    }
    assert(threw_empty);

    // 2. 非 PDF 扩展名（含目录名带点号）
    const std::filesystem::path txt_file = temp_dir / "dir.with.dot" / "resume.txt";
    std::filesystem::create_directories(txt_file.parent_path());
    WriteBytes(txt_file, "C++17 developer");
    assert(!parser.IsValidPdf(txt_file.string()));

    bool threw_non_pdf = false;
    try {
        (void)parser_port.ExtractText(txt_file.string());
    } catch (const std::runtime_error&) {
        threw_non_pdf = true;
    }
    assert(threw_non_pdf);

    // 3. 损坏的 PDF 文件
    const std::filesystem::path corrupt_pdf = temp_dir / "corrupt.pdf";
    WriteBytes(corrupt_pdf, "not a valid pdf header");
    assert(!parser.IsValidPdf(corrupt_pdf.string()));

    bool threw_corrupt = false;
    try {
        (void)parser_port.ExtractText(corrupt_pdf.string());
    } catch (const std::runtime_error&) {
        threw_corrupt = true;
    }
    assert(threw_corrupt);

    // 4. 合法但无可选中文本的空白 PDF
    const std::filesystem::path blank_pdf = temp_dir / "blank.pdf";
    WriteBytes(blank_pdf, BuildMinimalPdf({""}));
    assert(parser.IsValidPdf(blank_pdf.string()));

    bool threw_blank = false;
    try {
        (void)parser_port.ExtractText(blank_pdf.string());
    } catch (const std::runtime_error&) {
        threw_blank = true;
    }
    assert(threw_blank);

    // 5. 多页有效 PDF（大小写混合扩展名 .PDF），验证文本提取与空白标准化
    const std::filesystem::path valid_pdf = temp_dir / "candidate.PDF";
    WriteBytes(valid_pdf, BuildMinimalPdf({"Alice   Cpp17   Developer", "Skills:   PImpl   RAII"}));
    assert(parser.IsValidPdf(valid_pdf.string()));

    const std::string extracted = parser_port.ExtractText(valid_pdf.string());
    assert(extracted.find("Alice Cpp17 Developer") != std::string::npos);
    assert(extracted.find("Skills: PImpl RAII") != std::string::npos);
    assert(extracted.find("\n\n") != std::string::npos);

    // 6. 移动语义与 moved-from 防护
    PdfResumeParser moved_parser(std::move(parser));
    bool threw_moved = false;
    try {
        (void)parser.ExtractText(valid_pdf.string());
    } catch (const std::logic_error&) {
        threw_moved = true;
    }
    assert(threw_moved);
    assert(moved_parser.IsValidPdf(valid_pdf.string()));

    std::filesystem::remove_all(temp_dir);
}

}  // namespace

int main() {
    TestPdfResumeParser();
    return 0;
}
