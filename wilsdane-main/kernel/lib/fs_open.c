#include <barelib.h>
#include <fs.h>

extern fsystem_t* fsd;
extern filetable_t oft[NUM_FD];

/* Custom strcmp implementation */
static int strcmp1(const char* str1, const char* str2) {
    while (*str1 && (*str1 == *str2)) {
        str1++;
        str2++;
    }
    return (unsigned char)*str1 - (unsigned char)*str2;
}

/* Open a file by filename
 * Returns file descriptor index on success, -1 on failure
 */
int32 open(char* filename) {
    if (fsd == NULL || filename == NULL) {
        kprintf("Error: Invalid filesystem or filename.\n");
        return -1;
    }

    // Search root directory for the file
    int32 dir_entry_index = -1;
    for (int i = 0; i < DIR_SIZE; i++) {
        if (fsd->root_dir.entry[i].inode_block != EMPTY &&
            strcmp1(fsd->root_dir.entry[i].name, filename) == 0) {
            dir_entry_index = i;
            break;
        }
    }

    if (dir_entry_index == -1) {
        kprintf("Error: File '%s' not found in root directory.\n", filename);
        return -1;
    }

    // Check if file is already open in oft
    for (int fd = 0; fd < NUM_FD; fd++) {
        if (oft[fd].state == FSTATE_OPEN && oft[fd].direntry == (uint32)dir_entry_index) {
            kprintf("File '%s' is already open with file descriptor %d.\n", filename, fd);
            return fd;
        }
    }

    // Find a free slot in oft
    int32 free_fd = -1;
    for (int fd = 0; fd < NUM_FD; fd++) {
        if (oft[fd].state == FSTATE_CLOSED) {
            free_fd = fd;
            break;
        }
    }

    if (free_fd == -1) {
        kprintf("Error: No free file descriptor available.\n");
        return -1;
    }

    // Read inode from block device
    inode_t inode;
    uint32 inode_block = fsd->root_dir.entry[dir_entry_index].inode_block;
    uint32 read_result = read_bs(inode_block, 0, &inode, sizeof(inode_t));
    if (read_result == 0) {
        kprintf("Error: Failed to read inode block %u.\n", inode_block);
        return -1;
    }

    // Initialize filetable entry
    oft[free_fd].state = FSTATE_OPEN;
    oft[free_fd].head = 0;
    oft[free_fd].direntry = (uint32)dir_entry_index;
    oft[free_fd].inode = inode;

    kprintf("File '%s' opened successfully with file descriptor %d.\n", filename, free_fd);
    return free_fd;
}
