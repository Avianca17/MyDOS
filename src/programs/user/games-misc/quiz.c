#include <lib/user_api.h>
#include <mydos.h>
#include <stdint.h>

typedef struct
{
    const char *prompt;
    char expected_key;
    const char *wrong_msg;
} quiz_t;

static int ask_question(const mydos_user_api_t *api, const quiz_t *q)
{
    api->println(q->prompt, WHITE); // Print the question prompt

    /* Wait for a keypress */
    int key;
    while ((key = api->getchar()) == 0)
    {
    }

    if (key == (int)q->expected_key) // If the key pressed is
    {
        api->println("Correct!", WHITE);
        return 1;
    }

    api->println(q->wrong_msg, RED);
    return 0;
}

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    static const quiz_t opsec_questions[] = {
        {"What is (528+402)-50? (a) 880 (b) 900 (c) 920", 'a', "Nope! It was (a) 880."},
        {"What is 5*3? (a) 12 (b) 15 (c) 18", 'b', "Nope! It was (b) 15."},
        {"How many bits are in a byte? (a) 4 (b) 8 (c) 16", 'b', "Nope! It was (b) 8. I thought everyone knew this..."},
        {"How many bases are in a DNA molecule? (a) 2 (b) 3 (c) 4", 'c', "Nope! It was (c) 4."},
        {"Okay, what's the capital of France? (a) London (b) Berlin (c) Paris", 'c', "Oh oui oui oui, it is Paris, merci!"},
        {"In hex, what comes after 9? (a) A (b) B (c) F", 'a', "Nope! It was (a) A."},
        {"Which of these is a prime number? (a) 4 (b) 6 (c) 7", 'c', "Nope! It was (c) 7."},
        {"What is the square root of 64? (a) 6 (b) 8 (c) 10", 'b', "It was (b) 8."},
        {"What is the chemical symbol for water? (a) H2O (b) CO2 (c) O2", 'a', "It was (a) H2O... How do you not know this?!?!?!?"},
        {"What is the largest planet in our solar system? (a) Earth (b) Jupiter (c) Saturn", 'b', "... It's Jupiter."},
        {"What's the chemical symbol for Hydrogen and Helium mixed together? (a) H (b) He (c) H2 (d) None", 'd', "It was (d) None! Hydrogen and Helium are separate elements, so they don't have a combined symbol."},
        {"Choose the correct first 15 digits of pi. (a) 3.14159265358979 (b) 3.141592653589793 (c) 3.1415926535897932", 'b', "It was (b) 3.141592653589793."},
        {"How fast does light go in a vacuum? (a) 299,792,458 m/s (b) 300,000,000 m/s (c) 299,792,457 m/s", 'a', "It was (a) 299,792,458 m/s."},
        {"What is the chemical symbol for gold? (a) Au (b) Ag (c) Gd", 'a', "It was (a) Au."},
        {"What is the square root of 144? (a) 10 (b) 12 (c) 14", 'b', "It was (b) 12."},
        {"What is the capital of Japan? (a) Tokyo (b) Kyoto (c) Osaka", 'a', "It was (a) Tokyo."},
        {"What is the largest ocean on Earth? (a) Atlantic Ocean (b) Indian Ocean (c) Pacific Ocean", 'c', "It was (c) Pacific Ocean."},
        {"What is the chemical symbol for sodium? (a) Na (b) S (c) So", 'a', "It was (a) Na."},
        {"What is the smallest prime number? (a) 0 (b) 1 (c) 2", 'c', "It was (c) 2."},
        {"What is the capital of Australia? (a) Sydney (b) Melbourne (c) Canberra", 'c', "It was (c) Canberra."}};

    uint8_t total_opsec_questions = (uint8_t)(sizeof(opsec_questions) / sizeof(opsec_questions[0]));
    uint8_t score = 0;

    for (uint8_t i = 0; i < total_opsec_questions; ++i)
    {
        if (ask_question(api, &opsec_questions[i]))
        {
            ++score;
        }
    }

    static const char *const num_str[] = {
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10",
        "11", "12", "13", "14", "15", "16", "17", "18", "19", "20"};

    api->println("Quiz finished!", WHITE);
    api->println("This is your score:", WHITE);
    api->println(num_str[score], WHITE);
    api->println("out of", WHITE);
    api->println(num_str[total_opsec_questions], WHITE);

    (void)argc;
    (void)argv;

    return 0;
}