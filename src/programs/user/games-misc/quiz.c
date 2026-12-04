#include <lib/user_api.h>
#include <mydos.h>

int main(int argc, char **argv, const mydos_user_api_t *api) {
    (void)argc;
    (void)argv;

    api->println("What is 2+2?", WHITE);

    int key;
    while ((key = api->getchar()) == 0) {}

    if (key == '4') {
        api->println("Correct!", WHITE);
    } else {
        api->println("WRONG! It was 4.", RED);
    }

    return 0;
}