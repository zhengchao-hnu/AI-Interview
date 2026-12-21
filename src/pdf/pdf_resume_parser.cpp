#include "pdf/pdf_resume_parser.h"

#include <cctype>
#include <cstddef>
#include <exception>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#if defined(AI_INTERVIEW_ENABLE_PODOFO)
#include <podofo/podofo.h>
#endif

namespace interview {
namespace pdf {
namespace {

/**
 * @brief 判断路径是否指向一个可读取的文件
 * @param path 文件路径
 * @return true 表示文件可以被输入流打开，false 表示路径为空、文件不存在或不可读
 */
bool IsReadableFile(const std::string& path) {
    if (path.empty()) {
        return false;
    }

    std::ifstream file(path, std::ios::binary);
    return file.good();
}

/**
 * @brief 获取路径中的小写扩展名
 * @param path 文件路径
 * @return 小写扩展名，包含点号；没有扩展名时返回空字符串
 */
std::string GetLowerExtension(const std::string& path) {
    const auto slash_pos = path.find_last_of("/\\");
    const auto dot_pos = path.find_last_of('.');

    if (dot_pos == std::string::npos) {
        return "";
    }

    if (slash_pos != std::string::npos && dot_pos < slash_pos) {
        return "";
    }

    std::string extension = path.substr(dot_pos);
    for (char& ch : extension) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }

    return extension;
}

/**
 * @brief 判断路径扩展名是否为 PDF
 * @param path 文件路径
 * @return true 表示扩展名为 .pdf，false 表示不是 PDF 路径
 */
bool HasPdfExtension(const std::string& path) {
    return GetLowerExtension(path) == ".pdf";
}

/**
 * @brief 去除字符串首尾空白字符
 * @param value 原始字符串
 * @return 去除首尾空白后的字符串
 */
std::string TrimCopy(const std::string& value) {
    std::size_t first = 0;
    while (first < value.size() && std::isspace(static_cast<unsigned char>(value[first])) != 0) {
        ++first;
    }

    std::size_t last = value.size();
    while (last > first && std::isspace(static_cast<unsigned char>(value[last - 1])) != 0) {
        --last;
    }

    return value.substr(first, last - first);
}

/**
 * @brief 标准化 PDF 提取出的文本，保留基本段落换行
 * @param raw_text PDF 解析库返回的原始文本
 * @return 清理连续空格、页间空白和首尾空白后的文本
 */
std::string NormalizeExtractedText(const std::string& raw_text) {
    std::string normalized;
    bool pending_space = false;
    int consecutive_newlines = 0;

    for (unsigned char raw_ch : raw_text) {
        const char ch = static_cast<char>(raw_ch);

        if (ch == '\r') {
            continue;
        }

        if (ch == '\n') {
            while (!normalized.empty() && normalized.back() == ' ') {
                normalized.pop_back();
            }

            if (!normalized.empty() && consecutive_newlines < 2) {
                normalized.push_back('\n');
            }

            pending_space = false;
            ++consecutive_newlines;
            continue;
        }

        if (std::isspace(raw_ch) != 0) {
            pending_space = !normalized.empty() && normalized.back() != '\n';
            continue;
        }

        if (pending_space) {
            normalized.push_back(' ');
            pending_space = false;
        }

        normalized.push_back(ch);
        consecutive_newlines = 0;
    }

    return TrimCopy(normalized);
}

}  // namespace

class PdfResumeParser::Impl {
public:
    std::string ExtractText(const std::string& resume_path) const {
        ValidateResumePath(resume_path);

        const std::string raw_text = ExtractRawPdfText(resume_path);
        const std::string normalized_text = NormalizeExtractedText(raw_text);

        if (normalized_text.empty()) {
            throw std::runtime_error("failed to extract resume text: PDF contains no selectable text");
        }

        return normalized_text;
    }

    bool IsValidPdf(const std::string& resume_path) const {
        if (resume_path.empty() || !IsReadableFile(resume_path) || !HasPdfExtension(resume_path)) {
            return false;
        }

#if defined(AI_INTERVIEW_ENABLE_PODOFO)
        try {
            PoDoFo::PdfMemDocument document;
            document.Load(resume_path);
            return true;
        } catch (...) {
            return false;
        }
#else
        return false;
#endif
    }

private:
    static void ValidateResumePath(const std::string& resume_path) {
        if (resume_path.empty()) {
            throw std::runtime_error("resume path is empty");
        }

        if (!IsReadableFile(resume_path)) {
            throw std::runtime_error("resume file is not readable: " + resume_path);
        }

        if (!HasPdfExtension(resume_path)) {
            throw std::runtime_error("resume file must be a PDF: " + resume_path);
        }
    }

    static std::string ExtractRawPdfText(const std::string& resume_path) {
#if defined(AI_INTERVIEW_ENABLE_PODOFO)
        try {
            PoDoFo::PdfMemDocument document;
            document.Load(resume_path);

            std::ostringstream text_stream;
            const auto& pages = document.GetPages();
            const unsigned page_count = pages.GetCount();

            for (unsigned page_index = 0; page_index < page_count; ++page_index) {
                const PoDoFo::PdfPage& page = pages.GetPageAt(page_index);

                std::vector<PoDoFo::PdfTextEntry> entries;
                page.ExtractTextTo(entries);

                for (const auto& entry : entries) {
                    text_stream << entry.Text << " ";
                }

                if (page_index + 1 < page_count) {
                    text_stream << "\n\n";
                }
            }

            return text_stream.str();
        } catch (const PoDoFo::PdfError& error) {
            throw std::runtime_error("failed to parse PDF resume: " + std::string(error.what()));
        } catch (const std::exception& error) {
            throw std::runtime_error("failed to parse PDF resume: " + std::string(error.what()));
        }
#else
        (void)resume_path;
        throw std::runtime_error("PDF parsing requires PoDoFo; rebuild with podofo available to parse resumes");
#endif
    }
};

PdfResumeParser::PdfResumeParser() : pImpl(std::make_unique<Impl>()) {}

PdfResumeParser::~PdfResumeParser() = default;

PdfResumeParser::PdfResumeParser(PdfResumeParser&&) noexcept = default;

PdfResumeParser& PdfResumeParser::operator=(PdfResumeParser&&) noexcept = default;

std::string PdfResumeParser::ExtractText(const std::string& resume_path) {
    if (!pImpl) {
        throw std::logic_error("PdfResumeParser used after move.");
    }
    return pImpl->ExtractText(resume_path);
}

bool PdfResumeParser::IsValidPdf(const std::string& resume_path) const {
    if (!pImpl) {
        throw std::logic_error("PdfResumeParser used after move.");
    }
    return pImpl->IsValidPdf(resume_path);
}

}  // namespace pdf
}  // namespace interview
