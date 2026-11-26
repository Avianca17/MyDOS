// Importing the required headers
#include <lib/user_api.h>
#include <mydos.h>
#include <stdint.h> // For uintX_t

typedef struct {
	const char *lines[2];
	uint8_t line_count;
} dadjoke_msg_t;

int main(int argc, char **argv, const mydos_user_api_t *api) {
	// Now for the array of dad jokes
	static const dadjoke_msg_t jokes[] = {
		{
			.lines = {
				"Why don't programmers like nature?",
				"Cause it has too many bugs!"
			},
			.line_count = 2
		},
		{
			.lines = {
				"Why do scarecrows win awards?",
				"Because they were outstanding in their field!"
			},
			.line_count = 2
		},
		{
			.lines = {
				"I used to hate facial hair...",
				"But then it grew on me."
			},
			.line_count = 2
		},
		{
			.lines = {
				"What do you call fake spaghetti?",
				"An impasta!"
			},
			.line_count = 2
		},
		{
			.lines = {
				"Why couldn't the bicycle stand up by itself?",
				"Because it was two tired!"
			},
			.line_count = 2
		},
		{
			.lines = {
				"What do you call cheese that isn't yours?",
				"Nacho cheese!"
			},
			.line_count = 2
		},
		{
			.lines = {
				"How does a penguin build its house?",
				"Igloos it together!"
			},
			.line_count = 2
		},
		{
			.lines = {
				"Why did the coffee file a police report?",
				"It got mugged!"
			},
			.line_count = 2
		},
		{
			.lines = {
				"What do you call a bear with no teeth?",
				"A gummy bear!"
			},
			.line_count = 2
		},
		{
			.lines = {
				"Why don't skeletons fight each other?",
				"They don't have the guts!"
			},
			.line_count = 2
		},
		{
			.lines = {
				"What did the ocean say to the beach?",
				"Nothing, it just waved."
			},
			.line_count = 2
		},
		{
			.lines = {
				"Why did the golfer bring two pairs of pants?",
				"In case he got a hole in one!"
			},
			.line_count = 2
		}
	};
	// What a long list...
	// ANYWAYS

	uint8_t opsec_joke_counter = sizeof(jokes) / sizeof(jokes[0]);
	uint8_t idx = (uint8_t)(api->run_count % opsec_joke_counter);
	const dadjoke_msg_t *joke = &jokes[idx];

	// Now print them
	for(uint8_t i = 0; i < joke->line_count && i < 2; ++i) {
		if(joke->lines[i]) {
			api->println(joke->lines[i], WHITE);
		}
	}

	(void)argc;
	(void)argv;

	return 0;
}
