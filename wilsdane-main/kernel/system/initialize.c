#include <barelib.h>
#include <interrupts.h>
extern void init_queues(void);
#include <thread.h>
#include <malloc.h>
#include <tty.h>
#include <fs.h>


extern void kprintf(const char* format, ...);
void display_kernel_info(void) {
    /* Pre-boot student code goes here */
    
    kprintf("Kernel start:x %x\n", &text_start);
    kprintf("--Kernel size: %d\n", (unsigned int)(&data_start - &text_start));
    kprintf("Globals start: %x\n", &data_start);
    kprintf("Heap/Stack start: %x\n", &mem_start);
    kprintf("--Free Memory Available: %d\n", (unsigned int)(&mem_end - &mem_start));
    /* ------------------------------- */
}
/*
 *  This function calls any initialization functions to set up
 *  devices and other systems.
 */
void initialize(void) {
    // termninal
    init_tty();
    init_uart(); 
    init_interrupts();
    init_threads();
    init_queues(); 
    init_heap();

    // Initialize the ramdisk (create the block device)
    uint32 block_size = MDEV_BLOCK_SIZE;  // Size of each block (can be modified as needed)
    uint32 num_blocks = MDEV_NUM_BLOCKS;  // Number of blocks in the device
    if (mk_ramdisk(block_size, num_blocks) != 0) {
        kprintf("Failed to initialize the ramdisk.\n");
        return;  // Handle error if ramdisk creation fails
    }

    // Create the filesystem
    mkfs();

    // Mount the filesystem
    if (mount_fs() != 0) {
        kprintf("Failed to mount the filesystem.\n");
        return;  // Handle error if filesystem mounting fails
    }

    kprintf("Kernel initialization complete.\n");
}