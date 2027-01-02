#include "fs.h"

FS::FS()
{
    current_dir = ROOT_BLOCK;
    loadFat();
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

int FS::removeEntry(uint16_t dir_blk, const std::string &name)
{
    uint8_t blk[BLOCK_SIZE];
    if (disk.read(dir_blk, blk) != 0)
        return -1;
    dir_entry *entries = reinterpret_cast<dir_entry *>(blk);
    const int N = BLOCK_SIZE / sizeof(dir_entry);

    for (int i = 0; i < N; i++)
    {
        if (entries[i].file_name[0] != '\0' && name == entries[i].file_name)
        {
            memset(&entries[i], 0, sizeof(dir_entry));
            return disk.write(dir_blk, blk);
        }
    }
    return -1;
}

int FS::readData(std::string &data, dir_entry &sourceFile)
{
    int16_t nextBlock = static_cast<int16_t>(sourceFile.first_blk);
    uint8_t blk[BLOCK_SIZE];
    uint32_t remaining = sourceFile.size;
    while (nextBlock != FAT_EOF && remaining > 0)
    {
        if (disk.read(nextBlock, blk) == -1)
            return -1;

        uint32_t sizeN = std::min<uint32_t>(remaining, BLOCK_SIZE);
        data.append(reinterpret_cast<char *>(blk), sizeN);
        remaining -= sizeN;
        nextBlock = fat[nextBlock];
    }

    return 0;
}

int FS::writeData(const std::string &data, const std::string &name, const uint16_t dir)
{
    size_t size = data.size();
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
            memcpy(buf, data.data() + offset, len);
        }
        disk.write(BLKNUM, buf);
    }

    // 6. Posten i katalogen
    if (addFileEntry(dir, name, size, first, TYPE_FILE, READ | WRITE) != 0)
        return -1;

    // 7. FAT sist
    storeFat();
    return 0;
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

uint8_t FS::dirRights(uint16_t dir_block)
{
    if (dir_block == ROOT_BLOCK)
    {
        return READ | WRITE | EXECUTE;
        // dir_entry dir;
        // if (findEntry(ROOT_BLOCK, "..", dir) != -1)
        //     return dir.access_rights;
        // return 0;
    }
    dir_entry dotdot;
    if (findEntry(dir_block, "..", dotdot) == -1)
        return 0;

    uint16_t parent = dotdot.first_blk;

    uint8_t blk[BLOCK_SIZE];

    if (disk.read(parent, blk) != 0)
        return 0;
    dir_entry *entries = reinterpret_cast<dir_entry *>(blk);
    const int N = BLOCK_SIZE / sizeof(dir_entry);
    for (int i = 0; i < N; i++)
    {
        if (entries[i].file_name[0] == '\0')
            continue;
        if (entries[i].type == TYPE_DIR && entries[i].first_blk == dir_block)
            return entries[i].access_rights;
    }
    return 0;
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
std::string FS::rightsToString(uint8_t r)
{
    std::string s;
    s += (r & READ) ? 'r' : '-';
    s += (r & WRITE) ? 'w' : '-';
    s += (r & EXECUTE) ? 'x' : '-';

    return s;
}

int FS::format()
{

    fat[ROOT_BLOCK] = FAT_EOF;
    fat[FAT_BLOCK] = FAT_EOF;
    for (int i = 2; i < BLOCK_SIZE / 2; i++)
        fat[i] = FAT_FREE;

    uint8_t blk[BLOCK_SIZE];
    std::memset(blk, 0, BLOCK_SIZE);
    disk.write(ROOT_BLOCK, blk);

    // dir_entry dotdot;
    // memset(&dotdot, 0, sizeof(dotdot));
    // strcpy(dotdot.file_name, "..");
    // dotdot.type = TYPE_DIR;
    // dotdot.first_blk = ROOT_BLOCK;
    // dotdot.access_rights = READ | WRITE | EXECUTE;
    // addEntry(ROOT_BLOCK, dotdot);

    storeFat();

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
int FS::resolvePath(const std::string &path, dir_entry &out, uint16_t &parent_blk, std::string &leaf_name)
{
    std::vector<std::string> parts = split_path(path);
    if (parts.empty())
        return -1; // om tom path "/" return

    uint16_t blk = (path[0] == '/') ? ROOT_BLOCK : current_dir;
    /*
    Walk every component except for last
    They must Exists and be a directory otherwise the path doesnt continue.
    */
    for (size_t i = 0; i + 1 < parts.size(); i++)
    {
        dir_entry entry;
        if (findEntry(blk, parts[i], entry) == -1)
            return -1; // missing
        if (entry.type != TYPE_DIR)
            return -1; // not a directory
        blk = entry.first_blk;
    }
    // look up leaf in the directory we landed in
    leaf_name = parts.back();
    if (findEntry(blk, leaf_name, out) == -1)
        return -1; // final not found

    parent_blk = blk;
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

int FS::addFileEntry(uint16_t dir_blk, const std::string &name, uint32_t size, uint16_t first_blk, uint8_t type, uint8_t rights)
{

    dir_entry e;
    memset(&e, 0, sizeof(e));
    strncpy(e.file_name, name.c_str(), 55);
    e.size = size;
    e.first_blk = first_blk;
    e.type = type;
    e.access_rights = rights;
    if (addEntry(dir_blk, e) != 0)
    {
        freeChain(first_blk); // släpp blocken om posten inte fick plats
        return -1;
    }

    // 7. FAT sist
    // storeFat();
    return 0;
}

int FS::create(std::string filepath)
{

    // 1. Katalog och filnamn
    uint16_t dir;
    std::string name;
    if (resolve_parent(filepath, dir, name) != 0)
        return 1;

    // 3. Felkontroller innan något allokeras
    if (name.size() > 55 || name == "." || name == ".." || name.find("/") != std::string::npos)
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
    if (writeData(fileData, name, dir) == -1)
        return 1;

    return 0;
}

// cat <filepath> reads the content of a file and prints it on the screen
int FS::cat(std::string filepath)
{
    dir_entry src;
    uint16_t parent_blk;
    std::string leaf;

    if (resolvePath(filepath, src, parent_blk, leaf) != 0)
    {
        return 1;
    }
    if (src.type == TYPE_DIR)
    {
        return 1;
    }
    if (!(src.access_rights & READ))
    {
        return 1;
    }
    // Potential crash here fix later
    int16_t nextBlock = static_cast<int16_t>(src.first_blk);
    uint8_t blk[BLOCK_SIZE];
    uint32_t remaining = src.size;
    while (nextBlock != FAT_EOF && remaining > 0)
    {
        if (disk.read(nextBlock, blk) == -1)
            return 1;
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
    std::cout << "name\ttype\taccessrights\tsize\n";
    auto printEntries = [&](uint8_t type)
    {
        for (int i = 0; i < N; i++)
        {
            if (entries[i].file_name[0] == '\0' || strcmp(entries[i].file_name, "..") == 0)
            {
                continue;
            }

            if (entries[i].type != type)
            {
                continue;
            }

            std::cout << entries[i].file_name << "\t" << (entries[i].type == TYPE_DIR ? "dir" : "file") << "\t" << rightsToString(entries[i].access_rights) << "\t" << (entries[i].type == TYPE_DIR ? "-" : std::to_string(entries[i].size)) << "\n";
        }
    };

    printEntries(TYPE_DIR);
    printEntries(TYPE_FILE);

    return 0;
}

// cp <sourcepath> <destpath> makes an exact copy of the file
// <sourcepath> to a new file <destpath>
int FS::cp(std::string sourcepath, std::string destpath) // cp <sourcefilename> <destfilename>:
{
    loadFat();
    /*
    1. Hitta SOURCE entry, Kopiera dess size, first datablock, type och rights
    2. Hitta DESTINATION ~vet ej hur jag ska beskriva processen
    3. Duplicera Datablocks genom att gå Genom Chainen av FAT från första -> EOF För varje block skapar vi nya blocks | Read source write Destination
    4. skapa ny dir entry på destination med nya namnet kopierade size och nya blk
    */
    // std::cout << "FS::cp(" << sourcepath << "," << destpath << ")\n";

    /*
        1 Resolve Source
    */
    dir_entry src;
    uint16_t src_parent;
    std::string src_name;

    if (resolvePath(sourcepath, src, src_parent, src_name) != 0)
        return 1;
    if (src.type == TYPE_DIR)
        return 1;
    if (!(src.access_rights & READ))
        return 1;
    /*
        2 Destination
    */
    uint16_t dest_dir = current_dir;
    std::string dest_name;
    dir_entry destination_entry;

    uint16_t destination_parent;
    std::string destination_leaf;

    if (resolvePath(destpath, destination_entry, destination_parent, destination_leaf) == 0)
    {
        // destpath already exists
        if (destination_entry.type != TYPE_DIR)
            return 1; // file already exists
        if (!(destination_entry.access_rights & WRITE))
            return 1; // no write on dir
        // existing Directory copy into it with source name
        dest_dir = destination_entry.first_blk;
        dest_name = src_name;
    }
    else
    {
        // destpath doesnt exist split into parent dir + new name
        if (resolve_parent(destpath, dest_dir, dest_name) != 0)
            return 1;
        if (!(dirRights(dest_dir) & WRITE))
            return 1;
        if (dest_name.empty() || dest_name.size() > 55 || dest_name == "." || dest_name == "..")
            return 1;
        dir_entry tmp;
        if (findEntry(dest_dir, dest_name, tmp) != -1) // if name taken throw an error
            return 1;
    }
    if (!dirHasSpace(dest_dir)) // out of space bozo
        return 1;

    /*
        3 Copy Datablocks
    */

    std::string data;
    if (readData(data, src) == -1)
        return 1;
    /*
        4 New directory entry
    */

    if (writeData(data, dest_name, dest_dir) == -1)
        return 1;

    return 0;
}

// mv <sourcepath> <destpath> renames the file <sourcepath> to the name <destpath>,
// or moves the file <sourcepath> to the directory <destpath> (if dest is a directory)
/*
int FS::mv(std::string sourcepath, std::string destpath)
{
    loadFat();
    dir_entry src;
    int src_index = findEntry(current_dir, sourcepath, src);

    if (src_index == -1)
        return 1; // source not found
    if (src.type == TYPE_DIR)
        return 1;

    dir_entry tmp;
    if (findEntry(current_dir, destpath, tmp) != -1)
        return 1; // dest already exists
    if (destpath.empty() || destpath.size() > 55 || destpath == "." || destpath == "..")
        return 1;

    uint8_t blk[BLOCK_SIZE];
    if (disk.read(current_dir, blk) != 0)
        return 1;
    dir_entry *entries = reinterpret_cast<dir_entry *>(blk);
    memset(entries[src_index].file_name, 0, sizeof(entries[src_index].file_name));
    strncpy(entries[src_index].file_name, destpath.c_str(), 55);
    if (disk.write(current_dir, blk) != 0)
        return 1;
    storeFat();

    std::cout << "FS::mv(" << sourcepath << "," << destpath << ")\n";
    return 0;
}*/

int FS::mv(std::string sourcepath, std::string destpath)
{
    loadFat();

    // 1. Resolve source
    dir_entry src;
    uint16_t src_parent;
    std::string src_name;

    if (resolvePath(sourcepath, src, src_parent, src_name) != 0)
        return 1;

    if (src.type != TYPE_FILE)
        return 1;

    if (!(dirRights(src_parent) & WRITE))
        return 1;

    // 2. Resolve destination
    uint16_t dest_dir;
    std::string dest_name;

    dir_entry destination;
    uint16_t dest_parent;
    std::string dest_leaf;

    if (resolvePath(destpath, destination, dest_parent, dest_leaf) == 0)
    {
        // Destination already exists
        if (destination.type != TYPE_DIR)
            return 1;
        if (!(destination.access_rights & WRITE))
            return 1;

        // Move into existing directory
        dest_dir = destination.first_blk;
        dest_name = src_name;
    }
    else
    {
        // Destination does not exist.
        // Resolve its parent and new filename.
        if (resolve_parent(destpath, dest_dir, dest_name) != 0)
            return 1;
        if (!(dirRights(dest_dir) & WRITE))
            return 1;
    }

    // 3. Validate destination name
    if (dest_name.empty() || dest_name.size() > 55 ||
        dest_name == "." || dest_name == "..")
        return 1;

    // 4. Nothing to do if source and destination are identical
    if (dest_dir == src_parent && dest_name == src_name)
        return 0;

    // 5. Check if destination name is already taken
    dir_entry tmp;

    if (findEntry(dest_dir, dest_name, tmp) != -1)
        return 1;

    // 6. Same directory = rename only
    if (dest_dir == src_parent)
    {
        uint8_t blk[BLOCK_SIZE];

        if (disk.read(src_parent, blk) != 0)
            return 1;

        dir_entry *entries =
            reinterpret_cast<dir_entry *>(blk);

        int index = findEntry(src_parent, src_name, tmp);

        if (index == -1)
            return 1;

        memset(entries[index].file_name, 0,
               sizeof(entries[index].file_name));

        strncpy(entries[index].file_name,
                dest_name.c_str(), 55);

        return disk.write(src_parent, blk);
    }

    // 7. Check if destination has space
    if (!dirHasSpace(dest_dir))
        return 1;

    // 8. Add entry to destination
    memset(src.file_name, 0, sizeof(src.file_name));

    strncpy(src.file_name, dest_name.c_str(), 55);

    if (addEntry(dest_dir, src) != 0)
        return 1;

    // 9. Remove entry from source directory
    if (removeEntry(src_parent, src_name) != 0)
    {

        // Rollback destination entry if removal failed
        removeEntry(dest_dir, dest_name);
        return 1;
    }

    return 0;
}

// rm <filepath> removes / deletes the file <filepath>
int FS::rm(std::string filepath)
{
    loadFat();
    dir_entry src;
    uint16_t parent_blk;
    std::string leaf;
    if (resolvePath(filepath, src, parent_blk, leaf) != 0)
    {
        return 1;
    }
    if (leaf == ".." || leaf == ".")
        return 1;
    if (!(dirRights(parent_blk) & WRITE))
        return 1;

    if (src.type == TYPE_DIR)
    {
        uint8_t dir_blk[BLOCK_SIZE];
        if (disk.read(src.first_blk, dir_blk) != 0)
            return 1;
        dir_entry *subEntries = reinterpret_cast<dir_entry *>(dir_blk);
        for (int i = 0; i < BLOCK_SIZE / sizeof(dir_entry); i++)
        {
            if (subEntries[i].file_name[0] == '\0')
                continue;

            if (strcmp(subEntries[i].file_name, ".") == 0 || strcmp(subEntries[i].file_name, "..") == 0)
                continue;

            return 1;
        }
    }

    freeChain(src.first_blk);
    storeFat();
    return removeEntry(parent_blk, leaf);
}

// append <filepath1> <filepath2> appends the contents of file <filepath1> to
// the end of file <filepath2>. The file <filepath1> is unchanged.
int FS::append(std::string filepath1, std::string filepath2)
{

    dir_entry f1;
    dir_entry f2;

    uint16_t p1;
    uint16_t p2;

    std::string n1;
    std::string n2;

    if (resolvePath(filepath1, f1, p1, n1) != 0)
        return 1;
    if (resolvePath(filepath2, f2, p2, n2) != 0)
        return 1;

    if (f1.type == TYPE_DIR || f2.type == TYPE_DIR)
        return 1; // F1 or F2 is a directory
    if (!(f1.access_rights & READ) || !(f2.access_rights & WRITE))
        return 1; // F1 has no read perm, or f2 has no write perm
    if (f1.size == 0)
        return 0; // F1 is empty, nothing to append
    if (p1 == p2 && n1 == n2)
        return 1;

    std::string data;
    if (readData(data, f1) == -1)
        return 1;

    uint16_t last = f2.first_blk;
    while (fat[last] != FAT_EOF && fat[last] != FAT_FREE && fat[last] > 0)
    {
        last = fat[last];
    }

    uint16_t f2_tail = f2.size % BLOCK_SIZE;
    if (f2_tail == 0 && f2.size > 0)
    {
        f2_tail = BLOCK_SIZE;
    }
    int written = 0;
    int total = data.size();

    while (written < total)
    {
        uint32_t space = BLOCK_SIZE - f2_tail;
        if (space == 0)
        {
            int newBlock = AllocateBlocks();
            if (newBlock < 0)
            {
                storeFat();
                return 1;
            }
            fat[last] = newBlock;
            last = newBlock;
            f2_tail = 0;
            space = BLOCK_SIZE;
        }
        uint32_t take = std::min<uint32_t>(space, total - written);

        uint8_t destination[BLOCK_SIZE];
        if (disk.read(last, destination) == -1)
            return 1;
        memcpy(destination + f2_tail, data.data() + written, take);
        if (disk.write(last, destination) == -1)
            return 1;

        written += take;
        f2_tail += take;

        if (written < total)
        {
            int newBlock = AllocateBlocks();
            if (newBlock < 0)
            {
                storeFat();
                return 1;
            }
            fat[last] = newBlock;
            last = newBlock;
            f2_tail = 0;
        }
    }

    uint8_t dir_blk[BLOCK_SIZE];
    if (disk.read(p2, dir_blk) == -1) // Read dir block
        return 1;
    int idx2 = findEntry(p2, n2, f2);
    if (idx2 == -1)
        return 1;
    dir_entry *entries = reinterpret_cast<dir_entry *>(dir_blk);
    entries[idx2].size = f2.size + data.size(); // Update f2 entry
    if (disk.write(p2, dir_blk) == -1)
        return 1;

    storeFat();
    return 0;
}

// mkdir <dirpath> creates a new sub-directory with the name <dirpath>
// in the current directory
// mkdir /mapp1/mapp2
//
int FS::mkdir(std::string dirpath)
{
    loadFat();
    if (dirpath.empty() || dirpath.size() > 55 || dirpath == "." || dirpath == "..")
        return 1;

    uint16_t parent_dir = current_dir;
    std::string dir_name = dirpath;

    if (dirpath.find("/") != std::string::npos)
    {
        if (resolve_parent(dirpath, parent_dir, dir_name) != 0)
            return 1;
        if (dir_name.empty() || dir_name.size() > 55 || dir_name == "." || dir_name == "..")
            return 1;
    }
    dir_entry tmp;
    if (findEntry(parent_dir, dir_name, tmp) != -1)
        return 1;
    if (!dirHasSpace(parent_dir))
        return 1;
    if (!(dirRights(parent_dir) & WRITE))
        return 1;

    int newBlk = AllocateBlocks();
    if (newBlk < 0)
        return 1;
    uint8_t blk[BLOCK_SIZE];
    memset(blk, 0, BLOCK_SIZE);
    dir_entry *entries = reinterpret_cast<dir_entry *>(blk);
    strncpy(entries[0].file_name, "..", 55);
    entries[0].size = 0;
    entries[0].first_blk = parent_dir;
    entries[0].access_rights = READ | WRITE | EXECUTE;
    entries[0].type = TYPE_DIR;
    disk.write(newBlk, blk);

    if (addFileEntry(parent_dir, dir_name, 0, newBlk, TYPE_DIR, (READ | WRITE | EXECUTE)) != 0)
    {
        storeFat();
        return 1;
    }

    storeFat();
    return 0;
}

// cd <dirpath> changes the current (working) directory to the directory named <dirpath>
int FS::cd(std::string dirpath)
{
    loadFat();

    dir_entry entry;
    if (dirpath == "/")
    {
        current_dir = ROOT_BLOCK;
        return 0;
    }

    uint16_t parent_blk;
    std::string leaf;
    if (resolvePath(dirpath, entry, parent_blk, leaf) != 0)
        return 1;
    if (entry.type != TYPE_DIR)
        return 1;
    if (!(entry.access_rights & EXECUTE))
        return 1;

    current_dir = entry.first_blk;

    // std::cout << "FS::cd(" << dirpath << ")\n";
    return 0;
}

// pwd prints the full path, i.e., from the root directory, to the current
// directory, including the currect directory name
int FS::pwd()
{

    if (current_dir == ROOT_BLOCK)
    {
        std::cout << "/\n";
        return 0;
    }
    std::stack<std::string> parts;
    uint16_t cur = current_dir;
    while (cur != ROOT_BLOCK)
    {

        dir_entry dotdot;
        if (findEntry(cur, "..", dotdot) == -1)
            return 1;
        uint16_t parent = dotdot.first_blk;
        uint8_t blk[BLOCK_SIZE];
        if (disk.read(parent, blk) == -1)
        {
            return 1;
        }

        dir_entry *parentEntries = reinterpret_cast<dir_entry *>(blk);
        bool found = false;

        for (int i = 0; i < BLOCK_SIZE / sizeof(dir_entry); ++i)
        {
            if (parentEntries[i].type == TYPE_DIR && parentEntries[i].first_blk == cur)
            {
                parts.push(parentEntries[i].file_name);
                found = true;
                break;
            }
        }

        if (!found)
            return 1;

        cur = parent;
    }
    while (!parts.empty())
    {
        std::cout << "/" << parts.top();
        parts.pop();
    }
    std::cout << "\n";
    return 0;
}

// chmod <accessrights> <filepath> changes the access rights for the
// file <filepath> to <accessrights>.
int FS::chmod(std::string accessrights, std::string filepath)
{
    uint8_t r = 0;

    if (accessrights.size() == 1 && accessrights[0] >= '0' && accessrights[0] <= '7')
    {
        r = accessrights[0] - '0';
    }
    else if (accessrights.size() == 3)
    {
        for (char c : accessrights)
            if (c != 'r' && c != 'w' && c != 'x' && c != '-')
                return 1;
        if (accessrights[0] == 'r')
            r |= READ;
        if (accessrights[1] == 'w')
            r |= WRITE;
        if (accessrights[2] == 'x')
            r |= EXECUTE;
    }
    else
    {
        return 1;
    }

    dir_entry entry;
    uint16_t parent;
    std::string name;

    if (resolvePath(filepath, entry, parent, name) != 0)
    {
        return 1;
    }

    uint8_t blk[BLOCK_SIZE];
    if (disk.read(parent, blk) != 0)
    {
        return 1;
    }

    dir_entry *entries = reinterpret_cast<dir_entry *>(blk);
    dir_entry tmp;
    int blkIndex = findEntry(parent, name, tmp);
    if (blkIndex == -1)
        return 1;
    entries[blkIndex].access_rights = r;
    if (disk.write(parent, blk) != 0)
    {
        return 1;
    }
    return 0;
    // A Thousand bucks baby
}