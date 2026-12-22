// The parts of <dirent.h> that the DPP tests use, for Windows.

#ifndef _DPPTEST_WIN32_DIRENT_H_
#define _DPPTEST_WIN32_DIRENT_H_

#include <filesystem>
#include <string.h>

struct dirent
{
    char d_name[260];
};

struct DIR
{
    std::filesystem::directory_iterator next;
    struct dirent entry;
};

inline DIR *opendir(const char *path)
{
    std::error_code ec;
    std::filesystem::directory_iterator it(path, ec);
    return ec ? nullptr : new DIR{ it, {} };
}

inline struct dirent *readdir(DIR *dir)
{
    if (dir->next == std::filesystem::directory_iterator())
        return nullptr;
    strncpy_s(dir->entry.d_name, dir->next->path().filename().string().c_str(), _TRUNCATE);
    ++dir->next;
    return &dir->entry;
}

inline int closedir(DIR *dir)
{
    delete dir;
    return 0;
}

#endif /* _DPPTEST_WIN32_DIRENT_H_ */
