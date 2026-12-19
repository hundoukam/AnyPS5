#include "ElfFixture.hpp"
#include "RelinkerProcess.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

using namespace RelinkerTests;

void require(const bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

const Bytes kCode = {0xC3};

constexpr std::size_t kTagStride = 16;
constexpr std::size_t kTagBase = kCodeOffset + kDynamicVaddr;
constexpr std::size_t kStrTabTag = 0;
constexpr std::size_t kSymTabTag = 2;
constexpr std::size_t kRelaTag = 4;
constexpr std::size_t kRelaSzTag = 5;
constexpr std::int64_t kDtStrTab = 5;
constexpr std::int64_t kDtRela = 7;
constexpr std::int64_t kDtOsSymtab = 0x61000039;
constexpr std::int64_t kDtRelaSz = 8;
constexpr std::uint64_t kBogusOffset = 0xFFFFFFFFFFFFFFFEull;
constexpr std::size_t kRelaEntry = kCodeOffset + 0x700;
constexpr std::size_t kStrSzTag = 1;
constexpr std::int64_t kDtPltRelSz = 2;
constexpr std::int64_t kDtPltGot = 3;
constexpr std::int64_t kDtSymTab = 6;
constexpr std::int64_t kDtRelaEnt = 9;
constexpr std::int64_t kDtStrSz = 10;
constexpr std::int64_t kDtSymEnt = 11;
constexpr std::int64_t kDtPltRel = 20;
constexpr std::int64_t kDtJmpRel = 23;
constexpr std::int64_t kDtOsSymtabSz = 0x6100003F;
constexpr std::uint64_t kRGlobDat = 6;
constexpr std::uint64_t kRJumpSlot = 7;
constexpr std::uint8_t kGlobalFunction = 0x12;
constexpr std::uint32_t kReadWriteExecute = 7;
constexpr std::uint64_t kShortFileSize = 0x700;
constexpr std::uint64_t kSymbolTable = 0x6E8;
constexpr std::uint64_t kJumpSlotTable = 0x768;
constexpr char kImportStrings[] = "\0sceKernelGetpid";
constexpr char kExportStrings[] = "\0ExportedFunction";

void WriteTag(Bytes& image, const std::size_t index, const std::int64_t tag, const std::uint64_t value) {
    Write<std::int64_t>(image, kTagBase + index * kTagStride, tag);
    Write<std::uint64_t>(image, kTagBase + index * kTagStride + 8, value);
}

void WriteDynamic(Bytes& image, const std::initializer_list<std::pair<std::int64_t, std::uint64_t>> tags) {
    std::size_t index = 0;
    for (const auto& [tag, value] : tags) WriteTag(image, index++, tag, value);
    WriteTag(image, index++, 0, 0);
    Write<std::uint64_t>(image, 64 + 56 + 32, index * kTagStride);
    Write<std::uint64_t>(image, 64 + 56 + 40, index * kTagStride);
}

void SetCodeFileSize(Bytes& image, const std::uint64_t fileSize) {
    Write<std::uint64_t>(image, 64 + 32, fileSize);
}

void MakeCodeWritable(Bytes& image) {
    Write<std::uint32_t>(image, 64 + 4, kReadWriteExecute);
}

template<std::size_t TSize>
void WriteStrings(Bytes& image, const std::uint64_t vaddr, const char (&strings)[TSize]) {
    std::copy(std::begin(strings), std::end(strings), image.begin() + static_cast<std::ptrdiff_t>(kCodeOffset + vaddr));
}

void WriteRela(Bytes& image, const std::uint64_t vaddr, const std::uint64_t offset, const std::uint64_t info) {
    Write<std::uint64_t>(image, kCodeOffset + vaddr, offset);
    Write<std::uint64_t>(image, kCodeOffset + vaddr + 8, info);
    Write<std::uint64_t>(image, kCodeOffset + vaddr + 16, 0);
}

void WriteSymbol(Bytes& image, const std::uint64_t vaddr, const std::uint32_t name, const std::uint8_t info, const std::uint16_t section, const std::uint64_t size) {
    Write<std::uint32_t>(image, kCodeOffset + vaddr, name);
    Write<std::uint8_t>(image, kCodeOffset + vaddr + 4, info);
    Write<std::uint8_t>(image, kCodeOffset + vaddr + 5, 0);
    Write<std::uint16_t>(image, kCodeOffset + vaddr + 6, section);
    Write<std::uint64_t>(image, kCodeOffset + vaddr + 8, 0);
    Write<std::uint64_t>(image, kCodeOffset + vaddr + 16, size);
}

Bytes MakeGlobDatImport(const std::uint64_t fileSize) {
    Bytes image = MakeExecutable(kCode);
    SetCodeFileSize(image, fileSize);
    MakeCodeWritable(image);
    WriteDynamic(image, {{kDtStrTab, 0x6A0}, {kDtStrSz, sizeof(kImportStrings)}, {kDtSymTab, kSymbolTable}, {kDtSymEnt, 24},
                         {kDtRela, 0x6C0}, {kDtRelaSz, 24}, {kDtRelaEnt, 24}});
    WriteStrings(image, 0x6A0, kImportStrings);
    WriteRela(image, 0x6C0, 0x690, (1ull << 32) | kRGlobDat);
    WriteSymbol(image, kSymbolTable + 24, 1, kGlobalFunction, 0, 0);
    return image;
}

Bytes MakeSymbolExport(const std::uint64_t fileSize) {
    Bytes image = MakeExecutable(kCode);
    SetCodeFileSize(image, fileSize);
    WriteDynamic(image, {{kDtStrTab, 0x6A0}, {kDtStrSz, sizeof(kExportStrings)}, {kDtSymTab, kSymbolTable}, {kDtSymEnt, 24}, {kDtOsSymtabSz, 48}});
    WriteStrings(image, 0x6A0, kExportStrings);
    WriteSymbol(image, kSymbolTable + 24, 1, kGlobalFunction, 1, 1);
    return image;
}

Bytes MakeJumpSlotImports(const std::uint64_t fileSize) {
    Bytes image = MakeExecutable(kCode);
    SetCodeFileSize(image, fileSize);
    MakeCodeWritable(image);
    WriteDynamic(image, {{kDtStrTab, 0x6C0}, {kDtStrSz, sizeof(kImportStrings)}, {kDtSymTab, 0x690}, {kDtSymEnt, 24},
                         {kDtJmpRel, kJumpSlotTable}, {kDtPltRelSz, 48}, {kDtPltRel, kDtRela}, {kDtPltGot, 0x6E0}});
    WriteStrings(image, 0x6C0, kImportStrings);
    WriteSymbol(image, 0x6A8, 1, kGlobalFunction, 0, 0);
    WriteRela(image, kJumpSlotTable, 0x6F8, (1ull << 32) | kRJumpSlot);
    WriteRela(image, kJumpSlotTable + 24, 0x700, (1ull << 32) | kRJumpSlot);
    return image;
}

RelinkerRun RunImage(const std::string& binary, const TempDirectory& directory, const Bytes& image) {
    const auto input = directory.Path() / "input.elf";
    const auto output = directory.Path() / "output.elf";
    WriteFile(input, image);
    return RunRelinker(binary, {"--skip-sce-module", "--to-intel", input.string(), output.string()}, directory.Path() / "relinker.log");
}

void RequireRejected(const std::string& binary, const TempDirectory& directory, const Bytes& image, const std::string& expected, const std::string& context) {
    const auto run = RunImage(binary, directory, image);
    require(run.ExitCode != 0, context + " and exited 0:\n" + run.Output);
    require(run.Output.find(expected) != std::string::npos, context + " without reporting \"" + expected + "\":\n" + run.Output);
}

void RequireConverted(const std::string& binary, const TempDirectory& directory, const Bytes& image, const std::string& context) {
    const auto run = RunImage(binary, directory, image);
    require(run.ExitCode == 0, context + ":\n" + run.Output);
}

void WriteRelaEntry(Bytes& image, const std::uint64_t info) {
    Write<std::uint64_t>(image, kRelaEntry, 0);
    Write<std::uint64_t>(image, kRelaEntry + 8, info);
    Write<std::uint64_t>(image, kRelaEntry + 16, 0);
}

}

int main(const int argc, char** argv) {
    try {
        require(argc == 2, "usage: dynamic_table_bounds_tests <relinker>");
        const std::string binary = RelinkerArgument(argv);
        const TempDirectory directory;
        const auto input = directory.Path() / "input.elf";
        const auto output = directory.Path() / "output.elf";

        {
            Bytes image = MakeExecutable(kCode);
            WriteRelaEntry(image, (1ull << 32) | 6ull);
            WriteTag(image, kRelaSzTag, kDtRelaSz, 24);
            WriteTag(image, kSymTabTag, kDtOsSymtab, kBogusOffset);
            WriteFile(input, image);

            const auto run = RunRelinker(binary, {"--skip-sce-module", "--to-intel", input.string(), output.string()}, directory.Path() / "relinker.log");
            require(run.ExitCode != 0, "Relinker read a symbol table outside the file and exited 0:\n" + run.Output);
            require(run.Output.find("Symbol table entry out of bounds") != std::string::npos,
                    "Relinker did not report the symbol table entry as out of bounds:\n" + run.Output);
        }

        {
            Bytes image = MakeExecutable(kCode);
            WriteTag(image, kRelaTag, kDtRela, kBogusOffset);
            WriteFile(input, image);

            const auto run = RunRelinker(binary, {"--skip-sce-module", "--to-intel", input.string(), output.string()}, directory.Path() / "relinker.log");
            require(run.ExitCode != 0, "Relinker read a relocation table outside the file and exited 0:\n" + run.Output);
            require(run.Output.find("Virtual address not mapped by any PT_LOAD segment") != std::string::npos,
                    "Relinker did not report the relocation table entry as out of bounds:\n" + run.Output);
        }

        {
            Bytes image = MakeExecutable(kCode);
            WriteTag(image, kStrTabTag, kDtStrTab, kBogusOffset);
            WriteFile(input, image);

            const auto run = RunRelinker(binary, {"--skip-sce-module", "--to-intel", input.string(), output.string()}, directory.Path() / "relinker.log");
            require(run.ExitCode != 0, "Relinker read a string table outside the file and exited 0:\n" + run.Output);
            require(run.Output.find("Virtual address not mapped by any PT_LOAD segment") != std::string::npos,
                    "Relinker did not report the string table entry as out of bounds:\n" + run.Output);
        }

        {
            Bytes image = MakeExecutable(kCode);
            SetCodeFileSize(image, kShortFileSize);
            WriteTag(image, kRelaTag, kDtRela, kShortFileSize - 0x10);
            WriteTag(image, kRelaSzTag, kDtRelaSz, 24);
            RequireRejected(binary, directory, image, "Relocation table extends past the file data of its PT_LOAD segment",
                            "Relinker read a relocation table past its PT_LOAD file data");
            WriteTag(image, kRelaTag, kDtRela, kShortFileSize - 24);
            RequireConverted(binary, directory, image, "Relinker rejected a relocation table that ends at its PT_LOAD file data");
        }

        {
            Bytes image = MakeExecutable(kCode);
            SetCodeFileSize(image, kShortFileSize);
            WriteTag(image, kStrTabTag, kDtStrTab, kShortFileSize - 0x8);
            WriteTag(image, kRelaTag, kDtRela, kShortFileSize - 0x10);
            WriteTag(image, kStrSzTag, kDtStrSz, 0x10);
            RequireRejected(binary, directory, image, "Dynamic string table extends past the file data of its PT_LOAD segment",
                            "Relinker read a string table past its PT_LOAD file data");
            WriteTag(image, kStrTabTag, kDtStrTab, kShortFileSize - 0x10);
            RequireConverted(binary, directory, image, "Relinker rejected a string table that ends at its PT_LOAD file data");
        }

        RequireRejected(binary, directory, MakeJumpSlotImports(kJumpSlotTable + 24), "Jump relocation table extends past the file data of its PT_LOAD segment",
                        "Relinker imported a jump slot past its PT_LOAD file data");
        RequireConverted(binary, directory, MakeJumpSlotImports(kJumpSlotTable + 48), "Relinker rejected a jump relocation table that ends at its PT_LOAD file data");

        RequireRejected(binary, directory, MakeGlobDatImport(kSymbolTable + 24), "Symbol table entry out of bounds",
                        "Relinker imported a symbol past its PT_LOAD file data");
        RequireConverted(binary, directory, MakeGlobDatImport(kSymbolTable + 48), "Relinker rejected an imported symbol that ends at its PT_LOAD file data");

        RequireRejected(binary, directory, MakeSymbolExport(kSymbolTable + 24), "Dynamic symbol table extends past the file data of its PT_LOAD segment",
                        "Relinker exported a symbol past its PT_LOAD file data");
        RequireConverted(binary, directory, MakeSymbolExport(kSymbolTable + 48), "Relinker rejected an exported symbol that ends at its PT_LOAD file data");

        return 0;
    } catch (const std::exception& error) {
        std::cerr << "dynamic_table_bounds_tests: " << error.what() << '\n';
        return 1;
    }
}
