#include <barelib.h>
#include <fs.h>

/* fs_write - Writes data to a file, starting at the current head position.
 *            The function may overwrite existing data and allocates new blocks if necessary.
 *            Updates the file's head position and inode size accordingly.
 *            Returns the number of bytes written or -1 if no free blocks remain.
 */
int32 fs_write(uint32 fd, char* buff, uint32 len) {
    if (fd >= NUM_FD || oft[fd].state == FSTATE_CLOSED) {
        return -1;  // Invalid file descriptor or closed file
    }

    filetable_t *file = &oft[fd];
    inode_t *inode = &file->inode;
    uint32 head = file->head;  // Current position in the file
    uint32 bytes_written = 0;
    uint32 remaining = len;

    while (remaining > 0) {
        uint32 block_idx = head / MDEV_BLOCK_SIZE; // Index of the block to write to
        uint32 offset = head % MDEV_BLOCK_SIZE;    // Offset within the block

        if (block_idx >= INODE_BLOCKS) {
            // No more blocks can be allocated
            break;
        }

        // Allocate new block if needed
        if (inode->blocks[block_idx] == EMPTY) {
            uint32 free_block_idx = EMPTY;
            for (uint32 i = 0; i < MDEV_NUM_BLOCKS; i++) {
                if (getmaskbit_fs(i) == 0) {  // Check for free block
                    free_block_idx = i;
                    break;
                }
            }
            if (free_block_idx == EMPTY) {
                // No free blocks available
                break;
            }
            inode->blocks[block_idx] = free_block_idx;
            setmaskbit_fs(free_block_idx);  // Mark the block as used
        }

        uint32 block_num = inode->blocks[block_idx];
        uint32 block_space = MDEV_BLOCK_SIZE - offset;
        uint32 to_write = (remaining < block_space) ? remaining : block_space;

        if (write_bs(block_num, offset, buff + bytes_written, to_write) == -1) {
            // Write failed
            break;
        }

        head += to_write;
        bytes_written += to_write;
        remaining -= to_write;
    }

    // Update file head position
    file->head = head;

    // Update inode size if head moved beyond current size
    if (head > inode->size) {
        inode->size = head;
    }

    // Return number of bytes written or -1 if none
    return (bytes_written > 0) ? bytes_written : -1;
}

/* write - Wrapper function to call fs_write, providing the missing symbol */
int write(int fd, const void* buf, unsigned int count) {
    return fs_write(fd, (char*)buf, count);
}
