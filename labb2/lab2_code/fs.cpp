#include <iostream>
#include <cstring>
#include <vector>
#include <sstream>
#include <algorithm>
#include "fs.h"

FS::FS()
{
    current_dir = ROOT_BLOCK;
    std::cout << "FS::FS()... Creating file system\n";
}

FS::~FS()
{
}
// -- TASK 1 HELPERS -- //
void FS::loadFat()
{
    disk.read(FAT_BLOCK, reinterpret_cast<uint8_t *>(fat));
}
void FS::storeFat()
{
    disk.write(FAT_BLOCK, reinterpret_cast<uint8_t *>(fat));
}

void FS::freeChain(uint16_t firstBLK)
{
    if (firstBLK <= 1 || firstBLK == FAT_FREE)
    {
        return;
    }
    int16_t current = firstBLK;
    while (current != FAT_EOF && current != FAT_FREE && current > 0)
    {
        int16_t next = fat[current];
        fat[current] = FAT_FREE;
        current = next;
    }
}

int FS::addEntry(uint16_t dirblk, const dir_entry &entry)
{
    uint8_t blk[BLOCK_SIZE];
    disk.read(dirblk, blk);
    dir_entry *entries = reinterpret_cast<dir_entry *>(blk);
    int N = BLOCK_SIZE / sizeof(dir_entry);
    int slot = -1;
    for (int i = 0; i < N; i++)
    {
        if (entries[i].file_name[0] == '\0')
        { // ledig plats
            slot = i;
            break;
        }
    }
    if (slot == -1)
        return -1; // katalogen är full

    entries[slot] = entry; // kopierar hela 64-bytesposten
    disk.write(dirblk, blk);
    return 0;
}

int FS::findEntry(uint16_t dir_blk, const std::string &name, dir_entry &out)
{
    uint8_t blk[BLOCK_SIZE];
    disk.read(dir_blk, blk);
    dir_entry *entries = reinterpret_cast<dir_entry *>(blk);
    const int N = BLOCK_SIZE / sizeof(dir_entry);

    for (int i = 0; i < N; ++i)
    {
        if (entries[i].file_name[0] != '\0' && name == entries[i].file_name)
        {
            out = entries[i];
            return i;
        }
    }
    return -1;
}

bool FS::dirHasSpace(uint16_t dir_blk)
{
    uint8_t blk[BLOCK_SIZE];
    disk.read(dir_blk, blk);
    dir_entry *entries = reinterpret_cast<dir_entry *>(blk);
    const int N = BLOCK_SIZE / sizeof(dir_entry);
    for (int i = 0; i < N; i++)
        if (entries[i].file_name[0] == '\0')
            return true;
    return false;
}

int FS::AllocateBlocks()
{
    for (int i = 2; i < BLOCK_SIZE / 2; i++)
    {
        if (fat[i] == FAT_FREE)
        {
            fat[i] = FAT_EOF;
            return i;
        }
    }

    return -1;
}

int FS::format()
{
    fat[ROOT_BLOCK] = FAT_EOF;
    fat[FAT_BLOCK] = FAT_EOF;
    for (int i = 2; i < BLOCK_SIZE / 2; i++)
        fat[i] = FAT_FREE;
    storeFat();

    uint8_t blk[BLOCK_SIZE];
    std::memset(blk, 0, BLOCK_SIZE);
    disk.write(ROOT_BLOCK, blk);

    current_dir = ROOT_BLOCK;
    return 0;
}

int FS::resolve_parent(const std::string &path, uint16_t &parent_blk, std::string &name)
{
    std::vector<std::string> parts = split_path(path);
    if (parts.empty())
        return -1; // t.ex. bara "/"

    uint16_t blk = (path[0] == '/') ? ROOT_BLOCK : current_dir;

    for (size_t i = 0; i + 1 < parts.size(); i++)
    { // alla utom sista
        dir_entry e;
        if (findEntry(blk, parts[i], e) == -1)
            return -1; // finns inte
        if (e.type != TYPE_DIR)
            return -1; // måste vara katalog
        blk = e.first_blk;
    }
    parent_blk = blk;
    name = parts.back();
    return 0;
}

std::vector<std::string> FS::split_path(const std::string &path)
{
    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string item;
    while (std::getline(ss, item, '/'))
        if (!item.empty()) // hoppar över tomma delar (inledande '/', "//")
            parts.push_back(item);
    return parts;
}

int FS::create(std::string filepath)
{

    // 1. Katalog och filnamn
    uint16_t dir;
    std::string name;
    if (resolve_parent(filepath, dir, name) != 0)
        return 1;

    // 3. Felkontroller innan något allokeras
    if (name.size() > 55 || name == "." || name == "..")
        return 1;
    dir_entry tmp;
    if (findEntry(dir, name, tmp) != -1)
        return 1; // namnet finns redan (fil eller katalog)
    if (!dirHasSpace(dir))
        return 1; // katalogen full

    // 2. Läs datan först (shellen har redan bett om den)

    std::string line, fileData;
    while (std::getline(std::cin, line))
    {
        if (line.empty())
            break;
        fileData += line;
        fileData += "\n";
    }
    // 4. Antal block, tom fil får ett block
    size_t size = fileData.size();
    int nblocks = (size + BLOCK_SIZE - 1) / BLOCK_SIZE;
    if (nblocks == 0)
        nblocks = 1;

    int freeBlocks = 0;
    for (int i = 2; i < BLOCK_SIZE / 2; i++)
        if (fat[i] == FAT_FREE)
            freeBlocks++;
    if (freeBlocks < nblocks)
        return -1;

    // 5. Allokera, länka, skriv
    int first = -1, previous = -1;
    for (int b = 0; b < nblocks; b++)
    {
        int BLKNUM = AllocateBlocks();
        if (BLKNUM < 0)
        {
            if (first != -1)
                freeChain(first);
            return -1;
        }
        if (first == -1)
            first = BLKNUM;
        else
            fat[previous] = BLKNUM;
        previous = BLKNUM;

        uint8_t buf[BLOCK_SIZE] = {0};
        uint32_t offset = b * BLOCK_SIZE;
        if (offset < size)
        {
            uint32_t len = std::min<uint32_t>(BLOCK_SIZE, size - offset);
            memcpy(buf, fileData.data() + offset, len);
        }
        disk.write(BLKNUM, buf);
    }

    // 6. Posten i katalogen
    dir_entry e;
    memset(&e, 0, sizeof(e));
    strncpy(e.file_name, name.c_str(), 55);
    e.size = size;
    e.first_blk = first;
    e.type = TYPE_FILE;
    e.access_rights = READ | WRITE;
    if (addEntry(dir, e) != 0)
    {
        freeChain(first); // släpp blocken om posten inte fick plats
        return -1;
    }

    // 7. FAT sist
    storeFat();
    return 0;
}

// cat <filepath> reads the content of a file and prints it on the screen
int FS::cat(std::string filepath)
{
    dir_entry tmp_entry;
    if (findEntry(current_dir, filepath, tmp_entry) == -1)
    {
        return 1;
    }
    if (tmp_entry.type == TYPE_DIR)
    {
        return 1;
    }
    if ((tmp_entry.access_rights & READ) == 0)
    {
        return 1;
    }
    // Potential crash here fix later
    uint16_t nextBlock = tmp_entry.first_blk;
    uint8_t blk[BLOCK_SIZE];
    uint32_t remaining = tmp_entry.size;
    while (nextBlock != -1 && remaining > 0)
    {
        disk.read(nextBlock, blk);
        uint32_t sizeN = std::min<uint32_t>(remaining, BLOCK_SIZE);
        std::cout.write(reinterpret_cast<char *>(blk), sizeN);
        remaining -= sizeN;
        nextBlock = fat[nextBlock];
    }

    return 0;
}

// ls lists the content in the currect directory (files and sub-directories)
int FS::ls()
{
    uint8_t blk[BLOCK_SIZE];

    if (disk.read(current_dir, blk) != 0)
    {
        return 1;
    }
    dir_entry *entries = reinterpret_cast<dir_entry *>(blk);
    const int N = BLOCK_SIZE / sizeof(dir_entry);
    std::cout << "name\t size\n";
    for (int i = 0; i < N; i++)
    {
        if (entries[i].file_name[0] == '\0')
        {
            continue;
        }

        std::cout << entries[i].file_name << "\t " << std::to_string(entries[i].size) << "\n";
    }

    return 0;
}

// cp <sourcepath> <destpath> makes an exact copy of the file
// <sourcepath> to a new file <destpath>
int FS::cp(std::string sourcepath, std::string destpath)
{
    std::cout << "FS::cp(" << sourcepath << "," << destpath << ")\n";
    return 0;
}

// mv <sourcepath> <destpath> renames the file <sourcepath> to the name <destpath>,
// or moves the file <sourcepath> to the directory <destpath> (if dest is a directory)
int FS::mv(std::string sourcepath, std::string destpath)
{
    std::cout << "FS::mv(" << sourcepath << "," << destpath << ")\n";
    return 0;
}

// rm <filepath> removes / deletes the file <filepath>
int FS::rm(std::string filepath)
{
    std::cout << "FS::rm(" << filepath << ")\n";
    return 0;
}

// append <filepath1> <filepath2> appends the contents of file <filepath1> to
// the end of file <filepath2>. The file <filepath1> is unchanged.
int FS::append(std::string filepath1, std::string filepath2)
{
    std::cout << "FS::append(" << filepath1 << "," << filepath2 << ")\n";
    return 0;
}

// mkdir <dirpath> creates a new sub-directory with the name <dirpath>
// in the current directory
int FS::mkdir(std::string dirpath)
{
    std::cout << "FS::mkdir(" << dirpath << ")\n";
    return 0;
}

// cd <dirpath> changes the current (working) directory to the directory named <dirpath>
int FS::cd(std::string dirpath)
{
    std::cout << "FS::cd(" << dirpath << ")\n";
    return 0;
}

// pwd prints the full path, i.e., from the root directory, to the current
// directory, including the currect directory name
int FS::pwd()
{
    std::cout << "FS::pwd()\n";
    return 0;
}

// chmod <accessrights> <filepath> changes the access rights for the
// file <filepath> to <accessrights>.
int FS::chmod(std::string accessrights, std::string filepath)
{
    std::cout << "FS::chmod(" << accessrights << "," << filepath << ")\n";
    return 0;
}
