#include <cmd/cmd.h>
#include <io.h>

void cmd_sleep(char *args, int *cursor_y)
{
    uint32_t seconds = 0;

    // Ensure args pointer is not null before tokenizing
    if (args == 0)
    {
        println("Usage: sleep <seconds>", RED, 0, cursor_y);
        return;
    }

    char *token = cmd_next_token(&args);

    // Require exactly one argument token
    if (token == 0 || cmd_next_token(&args) != 0)
    {
        println("Usage: sleep <seconds>", RED, 0, cursor_y);
        return;
    }

    /*
        char *character = token; --> Point at the first character of 'token'
        *character != '\0' --> Has the string reached a null terminator?
        character++ --> Advance to the next character in 'token'
    */
    for (char *character = token; *character != '\0'; character++)
    {
        // Reject anything that is not an ASCII digit ('0'-'9')
        if (*character < '0' || *character > '9')
        {
            println("Usage: sleep <seconds>", RED, 0, cursor_y);
            return;
        }

        /*
            unsigned int digit --> Non-negative (0+) digit value
            (unsigned int) --> Cast the result to unsigned int so no warnings or conflicts appear
            (*character - '0') --> Convert the ASCII digit character to its numeric value 0-9
        */
        unsigned int digit = (unsigned int)(*character - '0');

        /*
            Prevent uint32_t overflow when multiplying by 1000 later:
            UINT32_MAX (4294967295) / 1000 = 4294967 seconds max.
        */
        if (seconds > (4294967u - digit) / 10u)
        {
            println("sleep: duration is too large", RED, 0, cursor_y);
            return;
        }
        seconds = seconds * 10u + digit;
    }

    // Final bounds check before converting seconds to milliseconds
    if (seconds > 4294967u)
    {
        println("sleep: duration is too large", RED, 0, cursor_y);
        return;
    }

    // Convert seconds to milliseconds and sleep
    wait(seconds * 1000u);
}