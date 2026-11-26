/*
    Welcome!
    This file is for people who want to create their own user programs for MyDOS.
    Please read the file to get an idea on how everything works.
*/

#include <lib/user_api.h> // Include this for println, print, and more stuff ( MOST IMPORTANT!! )
#include <mydos.h> // Include this for more stuff, like colors!

// This is where the program begins
int main(int argc, char **argv, const mydos_user_api_t *api) {
    // To print something, you just do:
    api->println("Hello, World!", WHITE);

    /*
        api->println(text, COLOR)
        println automatically scrolls, so you don't have to write scrl(&cursor_y); every time.
        api->print(text, COLOR, x, y) doesn't scroll though.
    */

    /*
        To get the user's input with getchar(), create an integer variable to store the key.
        We'll name it "key" and set it to 0.
    */
    int key = 0;

    /*
        Call api->getchar() inside the while loop so it keeps checking for a key.
        Using "=" assigns the returned key to "key", and "while (... == 0)" keeps looping
        until a non-zero key arrives.
    */
    while ( ( key = api->getchar() ) == 0) {}

    /*
        Now we can check!
        We can do this via if-statements, like this:
    */
    if (key == '4') { // Check if the input is '4'. If it is, do this:
        api->println("You entered the number 4!", WHITE);
    } else { // If it isn't '4', do this:
        api->println("You did not enter the number 4.", WHITE);
    }

    /*
        Notice how in the main function, argc and **argv aren't used?
        The compiler (GCC) will give us warnings, but it will still compile like normal.
        Obviously if they ARE used, you should skip this step. I assume they aren't used.
        To silence these warnings, we do this:
    */
    (void)argc;
    (void)argv;

    // Let's return code 0 to indicate the program ran successfully!
    return 0;

    /*
        Now that the program itself is ready, let's add it to the Makefile so that it compiles.
        We can do that by going into the Makefile and adding our program to USER_BINARIES
        (use += to append without overwriting existing programs):
        USER_BINARIES += $(BUILD_DIR)/bin/myprogram.elf
    */

    // If you want to check the other programs out, theyre in src/programs/user!

    // Congratulations! You have just made your first MyDOS program! :)
    // You should be proud of yourself.
}