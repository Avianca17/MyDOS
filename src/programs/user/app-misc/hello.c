#include <lib/user_api.h>

int main(int argc, char **argv, const mydos_user_api_t *api) {
    if (api == 0 || api->version < 3 || api->println == 0) {
        return 1;
    }

    api->println("Hello from a MyDOS user binary!", 15);
    if (argc > 1) {
        api->println(argv[1], 7);
    }
    return 0;
}
