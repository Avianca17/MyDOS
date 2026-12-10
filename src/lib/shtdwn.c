#include <mydos.h>

void shutdown(void)
{
    __asm__ volatile("cli");

    clear_screen();

    // QEMU ONLY
    __asm__ volatile("outw %0, %1"
                     :
                     : "a"((unsigned short)0x2000),
                       "Nd"((unsigned short)0x604));

    for (;;)
    {
        print("Sorry, but something went wrong while shutting down. Please hold the power button until the screen goes black :(", RED, 1, 1);
        __asm__ volatile("hlt");
    }
}
