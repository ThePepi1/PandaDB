#pragma once
#include <filesystem>
#include <string>
#include "FileMenager.h"

// Helpers for small files that are always written and read as a whole (metadata, codebooks, ...).
// Readers and writers from FileMenager open positioned at the END of the file, so both helpers
// seek to the start first.
namespace file {

    // Replaces the file safely: `write` fills a fresh "<path>.tmp" from offset 0, which is then
    // renamed over `path`. Until the rename the old file stays intact, so a crash mid-write
    // never leaves a half written file behind; the rename itself is atomic on Linux.
    template<typename F>
    void writeWhole(const std::string& path, F&& write) {
        const std::string tmp = path + ".tmp";
        std::filesystem::remove(tmp);                 // leftover from an earlier crash
        {
            auto writer = FileMenager::getInstance().subbscribeFileReaderWriter(tmp);
            writer->seek(0);
            write(*writer);
            writer->commit();
        }                                             // writer released before the rename
        std::filesystem::rename(tmp, path);
    }

    // Lets `read` consume the file from offset 0. Returns false when the file does not exist.
    template<typename F>
    bool readWhole(const std::string& path, F&& read) {
        if (!std::filesystem::exists(path)) return false;
        auto reader = FileMenager::getInstance().subbscribeFileReader(path);
        reader->seek(0);
        read(*reader);
        return true;
    }
}
