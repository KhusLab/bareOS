#include <barelib.h>
#include <fs.h>

/* fs_read - Takes a file descriptor index into the 'oft', a  pointer to a  *
 *           buffer that the function writes data to and a number of bytes  *
 *           to read.                                                       *
 *                                                                          *
 *           'fs_read' reads data starting at the open file's 'head' until  *
 *           it has  copied either 'len' bytes  from the file's  blocks or  *
 *           the 'head' reaches the end of the file.                        *
 *                                                                          *
 * returns - 'fs_read' should return the number of bytes read (either 'len' *
 *           or the  number of bytes  remaining in the file,  whichever is  *
 *           smaller).                                                      */
int32 read(uint32 fd, char* buff, uint32 len) {
    if (fd >= NUM_FD || oft[fd].state == FSTATE_CLOSED) {
        return -1;  // Invalid file descriptor or closed file
    }

    filetable_t *file = &oft[fd];
    inode_t *inode = &file->inode;
    uint32 head = file->head;  // Current position in the file
    uint32 file_size = inode->size;

    if (head >= file_size) {
        return 0; // EOF
    }

    uint32 bytes_remaining = file_size - head;
    uint32 bytes_to_read = (len < bytes_remaining) ? len : bytes_remaining;
    uint32 bytes_read = 0;
    uint32 remaining = bytes_to_read;

    while (remaining > 0) {
        uint32 block_idx = head / MDEV_BLOCK_SIZE;
        uint32 offset = head % MDEV_BLOCK_SIZE;

        if (block_idx >= INODE_BLOCKS) {
            break; // No more blocks
        }

        uint32 block_num = inode->blocks[block_idx];
        if (block_num == EMPTY) {
            break; // Block not allocated
        }

        uint32 block_space = MDEV_BLOCK_SIZE - offset;
        uint32 to_read = (remaining < block_space) ? remaining : block_space;

        if (read_bs(block_num, offset, buff + bytes_read, to_read) == -1) {
            break; // Read error
        }

        head += to_read;
        bytes_read += to_read;
        remaining -= to_read;
    }

    file->head = head;
    return bytes_read;
}
