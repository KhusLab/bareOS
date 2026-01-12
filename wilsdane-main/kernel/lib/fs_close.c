#include <barelib.h>
#include <fs.h>

extern fsystem_t* fsd;
extern filetable_t oft[NUM_FD];


/* Custom memset function to fill memory with a specific value */
void* memset1(void* ptr, int value, int num) {
  unsigned char* p = ptr;  // Convert the pointer to unsigned char to work byte by byte
  while (num--) {
      *p++ = (unsigned char)value;  // Set each byte to the specified value
  }
  return ptr;  // Return the original pointer
}

/*  Modify  the state  of the open  file table to  close  *
 *  the 'fd' index and write the inode back to the block  *
    device.  If the  entry is already closed,  return an  *
 *  error.                                                */
int32 close(int32 fd) {
  kprintf("close() called with fd=%d\n", fd);

  // Check if the file descriptor is valid and the entry is open
  if (fd < 0 || fd >= NUM_FD || oft[fd].state == FSTATE_CLOSED) {
      kprintf("close() error: invalid fd or already closed, fd=%d, state=%d\n", fd, (fd >= 0 && fd < NUM_FD) ? oft[fd].state : -1);
      return -1;  // Invalid file descriptor or already closed
  }

  // Write the inode back to the ramdisk
  uint32 inode_block = fsd->root_dir.entry[oft[fd].direntry].inode_block;
  kprintf("close() writing inode to block %u\n", inode_block);
  if (write_bs(inode_block, 0, &oft[fd].inode, sizeof(inode_t)) != 0) {
      kprintf("close() error: failed to write inode to block %u\n", inode_block);
      return -1;  // Error writing inode back to the block device
  }

  // Close the entry in the open file table by setting its state to FSTATE_CLOSED
  oft[fd].state = FSTATE_CLOSED;
  oft[fd].head = 0;  // Reset the head (not necessary but good practice)
  oft[fd].direntry = 0;  // Reset directory entry reference
  memset1(&oft[fd].inode, 0, sizeof(inode_t));  // Clear inode data

  kprintf("close() successfully closed fd=%d\n", fd);
  return 0;  // File successfully closed
}
