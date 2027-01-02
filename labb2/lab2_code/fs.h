#include <iostream>
#include <cstdint>
#include "disk.h"
#include <cstring>
#include <vector>
#include <sstream>
#include <algorithm>
#include <string>
#include <stack>
#include <cstring>

#ifndef __FS_H__
#define __FS_H__

#define ROOT_BLOCK 0
#define FAT_BLOCK 1
#define FAT_FREE 0
#define FAT_EOF -1

#define TYPE_FILE 0
#define TYPE_DIR 1
#define READ 0x04
#define WRITE 0x02
#define EXECUTE 0x01

struct dir_entry
{
    char file_name[56];    // name of the file / sub-directory
    uint32_t size;         // size of the file in bytes
    uint16_t first_blk;    // index in the FAT for the first block of the file
    uint8_t type;          // directory (1) or file (0)
    uint8_t access_rights; // read (0x04), write (0x02), execute (0x01)
};

class FS
{
private:
    Disk disk;
    // size of a FAT entry is 2 bytes
    int16_t fat[BLOCK_SIZE / 2];
    uint16_t current_dir;

    // --- TASK 1 HELPERS --- //
    void loadFat();
    void storeFat();
    void freeChain(uint16_t first_blk);

    int addEntry(uint16_t dirblk, const dir_entry &entry);
    int findEntry(uint16_t dir_blk, const std::string &name);
    int removeEntry(uint16_t dir_blk, const std::string &name);
    int readData(std::string &data, dir_entry &sourceFile);
    int writeData(const std::string &data, const std::string &name, const uint16_t dir);
    int AllocateBlocks();
    int resolve_parent(const std::string &path, uint16_t &parent_blk, std::string &name);
    int resolvePath(const std::string &path, dir_entry &out, uint16_t &parent_blk, std::string &leaf_name);
    std::vector<std::string> split_path(const std::string &path);
    bool dirHasSpace(uint16_t dir_blk);
    int findEntry(uint16_t dir_blk, const std::string &name, dir_entry &out);
    int addFileEntry(uint16_t dir_blk, const std::string &name, uint32_t size, uint16_t first_blk, uint8_t type, uint8_t rights);
    std::string rightsToString(uint8_t r);
    uint8_t dirRights(uint16_t dir_block);

public:
    FS();
    ~FS();
    // formats the disk, i.e., creates an empty file system
    int format();
    // create <filepath> creates a new file on the disk, the data content is
    // written on the following rows (ended with an empty row)
    int create(std::string filepath);
    // cat <filepath> reads the content of a file and prints it on the screen
    int cat(std::string filepath);
    // ls lists the content in the current directory (files and sub-directories)
    int ls();

    // cp <sourcepath> <destpath> makes an exact copy of the file
    // <sourcepath> to a new file <destpath>
    int cp(std::string sourcepath, std::string destpath);
    // mv <sourcepath> <destpath> renames the file <sourcepath> to the name <destpath>,
    // or moves the file <sourcepath> to the directory <destpath> (if dest is a directory)
    int mv(std::string sourcepath, std::string destpath);
    // rm <filepath> removes / deletes the file <filepath>
    int rm(std::string filepath);
    // append <filepath1> <filepath2> appends the contents of file <filepath1> to
    // the end of file <filepath2>. The file <filepath1> is unchanged.
    int append(std::string filepath1, std::string filepath2);

    // mkdir <dirpath> creates a new sub-directory with the name <dirpath>
    // in the current directory
    int mkdir(std::string dirpath);
    // cd <dirpath> changes the current (working) directory to the directory named <dirpath>
    int cd(std::string dirpath);
    // pwd prints the full path, i.e., from the root directory, to the current
    // directory, including the current directory name
    int pwd();

    // chmod <accessrights> <filepath> changes the access rights for the
    // file <filepath> to <accessrights>.
    int chmod(std::string accessrights, std::string filepath);
};

#endif // __FS_H__
