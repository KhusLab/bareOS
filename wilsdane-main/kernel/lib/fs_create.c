#include <barelib.h>
#include <fs.h>

extern fsystem_t* fsd;

/* Custom strcmp implementation */
int strcmp2(const char* str1, const char* str2) {
  while (*str1 && (*str1 == *str2)) {
      str1++;
      str2++;
  }
  return (unsigned char)*str1 - (unsigned char)*str2;
}

/* Custom memcpy2 implementation */
void* memcpy2(void* dst, const void* src, int n) {
  while (--n >= 0) 
    ((char*)dst)[n] = ((char*)src)[n];
  return dst;
}

/* Search for 'filename' in the root directory. If the file exists, 
 * returns an error. Otherwise, create a new file entry in the root 
 * directory, allocate an unused block in the block device and assign 
 * it to the new file. */
int32 create(char* filename) {
  directory_t* dir = &fsd->root_dir;

  // If directory is full, return error
  if (dir->numentries == DIR_SIZE) {
      return -1;  // Directory is full
  }

  // If filename already exists, return error
  for (int i = 0; i < dir->numentries; i++) {
      if (strcmp2(dir->entry[i].name, filename) == 0) {
          return -1;  // File already exists
      }
  }

  // Set the directory entry to the next available index
  int index = dir->numentries;

  // Find a free block for the inode
  uint32 newBlock = -1;
  for (int i = 0; i < fsd->device.nblocks; i++) {  // Start from 2, since 0 and 1 are reserved for superblock and bitmask
      if (getmaskbit_fs(i) == 0) {  // Block is free
          newBlock = i;
          setmaskbit_fs(i);  // Mark block as used
          break;
      }
  }

  if (newBlock == -1) {
      return -1;  // No free block available for inode
  }

  // Increment the directory entry count
  dir->numentries++;

  // Allocate a block for the inode and fill it with metadata
  inode_t newNode;
  newNode.id = newBlock;
  newNode.size = 0;  // File size is initially 0

  // Copy the filename into the directory entry
  memcpy2(dir->entry[index].name, filename, FILENAME_LEN);
  dir->entry[index].inode_block = newBlock;

  // Write the inode to the blockstore
  write_bs(newBlock, 0, &newNode, sizeof(inode_t));

  // Write the updated freemask to the blockstore
  write_bs(BM_BIT, 0, fsd->freemask, fsd->freemasksz);

  // Write the superblock (which contains root_dir) back to blockstore
  write_bs(SB_BIT, 0, fsd, sizeof(fsystem_t));

  return 0;  // File successfully created
}
