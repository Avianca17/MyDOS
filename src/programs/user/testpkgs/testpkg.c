#include <lib/user_api.h>
#include <mydos.h>

int main(int argc, char **argv, const mydos_user_api_t *api)
{
	api->println("testpkg1", GREEN);

	int key = 0;
	while ((key = api->getchar()) == 0)
	{
		if (key == '1')
			api->println("1", WHITE);
		else
			api->println("hi", RED);
	}
	(void)argv;
	(void)argc;

	return 0;
}
