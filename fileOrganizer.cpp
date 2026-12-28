#include <cctype>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_set>

namespace fs = std::filesystem;

enum class SortMode {
    FirstChar,
    Extension,
};

// Rule 1: Route to A-Z, 0-9, or Misc
std::string classify_by_first_char(const fs::path& file_path) {
    // Store the temporary fs::path so .native()'s reference stays valid
    fs::path name_path = file_path.filename();
    const std::string& filename = name_path.native();

    if (filename.empty() || filename[0] == '.') {
        return "Misc";
    }

    unsigned char first = static_cast<unsigned char>(filename[0]);
    if (std::isalpha(first)) {
        return std::string(1, static_cast<char>(std::toupper(first)));
    }
    if (std::isdigit(first)) {
        return "0-9";
    }
    return "Misc";
}

// Rule 2: Route by lowercase extension without '.', or "" to skip
std::string classify_by_extension(const fs::path& file_path) {
    std::string ext = file_path.extension().string();
    if (ext.empty()) {
        return ""; // No extension (e.g., Makefile, .gitignore) -> skip
    }

    if (ext[0] == '.') {
        ext.erase(0, 1);
    }
    if (ext.empty()) {
        return "Misc"; // Trailing dot (e.g., "file.")
    }

    // Normalize so .JPG and .jpg share one folder on Linux
    for (char& ch : ext) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return ext;
}

std::string classify_file(const fs::path& file_path, SortMode mode) {
    switch (mode) {
        case SortMode::FirstChar: return classify_by_first_char(file_path);
        case SortMode::Extension: return classify_by_extension(file_path);
    }
    return "Misc";
}

// Single shared collision resolver (with safety cap)
fs::path resolve_collision(const fs::path& desired_path, std::error_code& ec) {
    if (!fs::exists(desired_path, ec)) {
        return desired_path;
    }

    fs::path parent = desired_path.parent_path();
    std::string stem = desired_path.stem().string();
    std::string ext = desired_path.extension().string();

    int counter = 1;
    fs::path candidate;
    do {
        candidate = parent / (stem + " (" + std::to_string(counter++) + ")" + ext);
    } while (fs::exists(candidate, ec) && counter < 10000);

    return candidate;
}

// Single shared pipeline for all modes
void organize_directory(const fs::path& target_dir, SortMode mode, bool dry_run = true) {
    std::error_code ec;
    if (!fs::exists(target_dir, ec) || !fs::is_directory(target_dir, ec)) {
        std::cerr << "Invalid directory: " << target_dir << " (" << ec.message() << ")\n";
        return;
    }

    std::unordered_set<std::string> created_dirs;

    for (const fs::directory_entry& entry : fs::directory_iterator(target_dir, ec)) {
        if (!entry.is_regular_file(ec)) {
            if (ec) {
                ec.clear();
            }
            continue;
        }

        const fs::path& source_path = entry.path();
        std::string bucket = classify_file(source_path, mode);
        if (bucket.empty()) {
            continue;
        }

        fs::path dest_dir = target_dir / bucket;
        if (created_dirs.insert(bucket).second) {
            if (dry_run) {
                std::cout << "[MKDIR] " << dest_dir << '\n';
            } else {
                fs::create_directories(dest_dir, ec);
                if (ec) {
                    std::cerr << "Failed to create " << dest_dir << ": " << ec.message() << '\n';
                    created_dirs.erase(bucket);
                    ec.clear();
                    continue;
                }
            }
        }

        fs::path dest_path = resolve_collision(dest_dir / source_path.filename(), ec);
        if (ec) {
            std::cerr << "Collision check failed for " << source_path.filename()
                      << ": " << ec.message() << '\n';
            ec.clear();
            continue;
        }

        if (dry_run) {
            std::cout << "[MOVE]  " << source_path.filename()
                      << " -> " << bucket << '/' << dest_path.filename() << '\n';
            continue;
        }

        fs::rename(source_path, dest_path, ec);
        if (ec) {
            std::cerr << "Failed to move " << source_path.filename()
                      << ": " << ec.message() << '\n';
            ec.clear();
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <directory> [--extsort] [--run]\n";
        return 1;
    }

    fs::path target = argv[1];
    SortMode mode = SortMode::FirstChar;
    bool dry_run = true;

    for (int i = 2; i < argc; ++i) {
        std::string_view flag{argv[i]};
        if (flag == "--run") {
            dry_run = false;
        } else if (flag == "--extsort") {
            mode = SortMode::Extension;
        } else {
            std::cerr << "Unknown flag: " << flag << '\n';
            return 1;
        }
    }

    if (dry_run) {
        std::cout << "=== DRY RUN MODE (add --run to execute moves) ===\n";
    }

    organize_directory(target, mode, dry_run);
    return 0;
}

