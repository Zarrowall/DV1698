int FS::mv(std::string sourcepath, std::string destpath)
{
    loadFat();
    dir_entry src;
    uint16_t src_parent;
    std::string src_name;
    // check if source exists
    if (resolvePath(sourcepath, src, src_parent, src_name) != 0)
        return 1;
    // Check if source is of type DIR if so dont do anything
    if (src.type == TYPE_DIR)
        return 1;

    dir_entry dest_entry;
    uint16_t dest_parent;
    uint16_t dest_dir = current_dir;
    std::string dest_name;

    // Destination already exists
    if (resolvePath(destpath, dest_entry, dest_parent, dest_name) == 0)
    {
        // check if dest entry is a dir
        if (dest_entry.type != TYPE_DIR)
            return 1;
        // check permissions
        if (!(dest_entry.access_rights & WRITE))
            return 1;
        // all checks passed, Dir exists no conflicts, move into dir, keep source's name
        dest_dir = dest_entry.first_blk;
        dest_name = src_name;
    }
    else
    {
        // destination doesnt
        // if (resolvePath(destpath, dest_entry, dest_parent, dest_name) != 0)
        //     return 1;
        return 1;
    }

    std::cout << "FS::mv(" << sourcepath << "," << destpath << ")\n";
    return 0;
}