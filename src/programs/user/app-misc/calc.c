#include <lib/user_api.h>

#define CALC_INPUT_MAX 72
#define CALC_VALUE_MAX 2147483647.0
#define CALC_VALUE_MIN (-2147483648.0)
#define CALC_MAX_WIDTH 160
#define CALC_MAX_HEIGHT 60

typedef enum
{
    CALC_OK,
    CALC_INVALID_EXPRESSION,
    CALC_DIVIDE_BY_ZERO,
    CALC_NEGATIVE_SQRT,
    CALC_INVALID_EXPONENT,
    CALC_OVERFLOW
} calc_status;

static const mydos_user_api_t *calc_api;
static const char *parse_position;
static calc_status parse_status;

static void calc_move_cursor(int x, int y)
{
    if (calc_api->version >= 7 && calc_api->move_cursor != 0)
    {
        calc_api->move_cursor(x, y);
    }
    else
    {
        calc_api->print("_", 0x0E, x, y);
    }
}

static void calc_clear(void)
{
    char blank[CALC_MAX_WIDTH + 1];
    for (int x = 0; x < calc_api->screen_width; x++)
    {
        blank[x] = ' ';
    }
    blank[calc_api->screen_width] = '\0';
    for (int y = 0; y < calc_api->screen_height; y++)
    {
        calc_api->print(blank, 0x07, 0, y);
    }
}

static void calc_border(int y)
{
    char border[CALC_MAX_WIDTH + 1];
    int width = calc_api->screen_width;
    for (int x = 0; x < width; x++)
    {
        border[x] = '=';
    }
    border[width] = '\0';
    calc_api->print(border, 0x01, 0, y);
}

static void calc_row(int y, const char *text, uint8_t color)
{
    char row[CALC_MAX_WIDTH + 1];
    int width = calc_api->screen_width - 4;
    int i = 0;
    while (i < width && text[i] != '\0')
    {
        row[i] = text[i];
        i++;
    }
    while (i < width)
    {
        row[i++] = ' ';
    }
    row[width] = '\0';
    calc_api->print("||", 0x0B, 0, y);
    calc_api->print(row, color, 2, y);
    calc_api->print("||", 0x0B, calc_api->screen_width - 2, y);
}

static void calc_draw_ui(void)
{
    calc_clear();
    calc_border(0);
    calc_row(1, "  CALCULATOR     F1 | Exit", 0x0E);
    calc_border(2);
    calc_row(3, " Decimals and + - * /; sqrt(n), exp(exponent, number). Enter=eval.", 0x0F);
    calc_border(4);
    calc_row(5, " > ", 0x0F);
    for (int y = 6; y < calc_api->screen_height - 1; y++)
    {
        calc_row(y, "", 0x07);
    }
    calc_border(calc_api->screen_height - 1);
    calc_move_cursor(5, 5);
}

static void skip_spaces(void)
{
    while (*parse_position == ' ' || *parse_position == '\t')
    {
        parse_position++;
    }
}

static int consume(char expected)
{
    skip_spaces();
    if (*parse_position != expected)
    {
        return 0;
    }
    parse_position++;
    return 1;
}

static int consume_word(const char *word)
{
    int i = 0;
    skip_spaces();
    while (word[i] != '\0' && parse_position[i] == word[i])
    {
        i++;
    }
    if (word[i] != '\0')
    {
        return 0;
    }
    parse_position += i;
    return 1;
}

static int parse_expression(double *value);

static int value_in_range(double value)
{
    return value >= CALC_VALUE_MIN && value <= CALC_VALUE_MAX;
}

static double square_root(double number)
{
    double guess = number >= 1.0 ? number : 1.0;
    for (int i = 0; i < 40; i++)
    {
        double next = (guess + number / guess) / 2.0;
        if (next == guess)
        {
            break;
        }
        guess = next;
    }
    return guess;
}

static int parse_primary(double *value)
{
    skip_spaces();
    if (consume_word("sqrt"))
    {
        double argument;
        if (!consume('(') || !parse_expression(&argument) || !consume(')'))
        {
            return 0;
        }
        if (argument < 0)
        {
            parse_status = CALC_NEGATIVE_SQRT;
            return 0;
        }
        *value = square_root(argument);
        return 1;
    }

    if (consume_word("exp"))
    {
        double exponent_value;
        double base;
        double result = 1.0;
        double factor;
        int exponent;
        if (!consume('(') || !parse_expression(&exponent_value) ||
            !consume(',') || !parse_expression(&base) || !consume(')'))
        {
            return 0;
        }
        if (exponent_value < 0.0 || exponent_value > CALC_VALUE_MAX ||
            exponent_value != (int)exponent_value)
        {
            parse_status = CALC_INVALID_EXPONENT;
            return 0;
        }
        exponent = (int)exponent_value;
        factor = base;
        while (exponent > 0)
        {
            if (exponent & 1)
            {
                result *= factor;
                if (!value_in_range(result))
                {
                    parse_status = CALC_OVERFLOW;
                    return 0;
                }
            }
            exponent >>= 1;
            if (exponent > 0)
            {
                factor *= factor;
                if (!value_in_range(factor))
                {
                    parse_status = CALC_OVERFLOW;
                    return 0;
                }
            }
        }
        *value = result;
        return 1;
    }

    if (consume('('))
    {
        if (!parse_expression(value) || !consume(')'))
        {
            return 0;
        }
        return 1;
    }

    skip_spaces();
    if ((*parse_position >= '0' && *parse_position <= '9') ||
        *parse_position == '.')
    {
        double number = 0.0;
        double place = 0.1;
        int digits = 0;
        while (*parse_position >= '0' && *parse_position <= '9')
        {
            number = number * 10.0 + (*parse_position - '0');
            if (number > CALC_VALUE_MAX)
            {
                parse_status = CALC_OVERFLOW;
                return 0;
            }
            parse_position++;
            digits++;
        }
        if (*parse_position == '.')
        {
            parse_position++;
            while (*parse_position >= '0' && *parse_position <= '9')
            {
                number += (*parse_position - '0') * place;
                place *= 0.1;
                parse_position++;
                digits++;
            }
        }
        if (digits == 0 || number > CALC_VALUE_MAX)
        {
            parse_status = number > CALC_VALUE_MAX
                               ? CALC_OVERFLOW
                               : CALC_INVALID_EXPRESSION;
            return 0;
        }
        *value = number;
        return 1;
    }
    return 0;
}

static int parse_unary(double *value)
{
    if (consume('+'))
    {
        return parse_unary(value);
    }
    if (consume('-'))
    {
        if (!parse_unary(value))
        {
            return 0;
        }
        *value = -*value;
        return 1;
    }
    return parse_primary(value);
}

static int parse_term(double *value)
{
    double right;
    if (!parse_unary(value))
    {
        return 0;
    }
    for (;;)
    {
        if (consume('*'))
        {
            if (!parse_unary(&right))
            {
                return 0;
            }
            *value *= right;
            if (!value_in_range(*value))
            {
                parse_status = CALC_OVERFLOW;
                return 0;
            }
        }
        else if (consume('/'))
        {
            if (!parse_unary(&right))
            {
                return 0;
            }
            if (right == 0)
            {
                parse_status = CALC_DIVIDE_BY_ZERO;
                return 0;
            }
            *value /= right;
            if (!value_in_range(*value))
            {
                parse_status = CALC_OVERFLOW;
                return 0;
            }
        }
        else
        {
            return 1;
        }
    }
}

static int parse_expression(double *value)
{
    double right;
    if (!parse_term(value))
    {
        return 0;
    }
    for (;;)
    {
        if (consume('+'))
        {
            if (!parse_term(&right))
            {
                return 0;
            }
            *value += right;
            if (!value_in_range(*value))
            {
                parse_status = CALC_OVERFLOW;
                return 0;
            }
        }
        else if (consume('-'))
        {
            if (!parse_term(&right))
            {
                return 0;
            }
            *value -= right;
            if (!value_in_range(*value))
            {
                parse_status = CALC_OVERFLOW;
                return 0;
            }
        }
        else
        {
            return 1;
        }
    }
}

static calc_status evaluate(const char *expression, double *value)
{
    parse_position = expression;
    parse_status = CALC_INVALID_EXPRESSION;
    if (!parse_expression(value))
    {
        return parse_status;
    }
    skip_spaces();
    if (*parse_position != '\0')
    {
        return CALC_INVALID_EXPRESSION;
    }
    return CALC_OK;
}

static int allowed_input_char(int key)
{
    if ((key >= '0' && key <= '9') || key == '+' || key == '-' ||
        key == '*' || key == '/' || key == '.' || key == '(' ||
        key == ')' || key == ',' || key == ' ' || key == '\t')
    {
        return 1;
    }
    return key == 's' || key == 'q' || key == 'r' || key == 't' ||
           key == 'e' || key == 'x' || key == 'p';
}

static void format_decimal(double value, char *output)
{
    char whole_text[32];
    char fraction_text[7];
    double magnitude = value < 0.0 ? -value : value;
    unsigned int whole = (unsigned int)magnitude;
    unsigned int fraction =
        (unsigned int)((magnitude - whole) * 1000000.0 + 0.5);
    int position = 0;

    if (value < 0)
    {
        output[position++] = '-';
    }
    if (fraction >= 1000000u)
    {
        whole++;
        fraction = 0;
    }
    unsigned int converted = whole;
    int digits = 0;
    do
    {
        whole_text[digits++] = (char)('0' + converted % 10u);
        converted /= 10u;
    } while (converted != 0);
    while (digits > 0)
    {
        output[position++] = whole_text[--digits];
    }

    if (fraction > 0)
    {
        for (int i = 5; i >= 0; i--)
        {
            fraction_text[i] = (char)('0' + fraction % 10u);
            fraction /= 10u;
        }
        fraction_text[6] = '\0';
        int end = 6;
        while (end > 0 && fraction_text[end - 1] == '0')
        {
            end--;
        }
        output[position++] = '.';
        for (int i = 0; i < end; i++)
        {
            output[position++] = fraction_text[i];
        }
    }
    output[position] = '\0';
}

static void show_evaluation(const char *input, int input_y)
{
    double value;
    char result[24];
    int result_y = input_y + 1;
    calc_status status = evaluate(input, &value);
    if (status == CALC_OK)
    {
        format_decimal(value, result);
        calc_row(result_y, " = ", 0x02);
        calc_api->print(result, 0x02, 5, result_y);
    }
    else if (status == CALC_DIVIDE_BY_ZERO)
    {
        calc_row(result_y, " Can't divide by 0!", 0x04);
    }
    else if (status == CALC_NEGATIVE_SQRT)
    {
        calc_row(result_y, " sqrt requires a non-negative number.", 0x04);
    }
    else if (status == CALC_INVALID_EXPONENT)
    {
        calc_row(result_y, " exp requires a non-negative integer exponent.", 0x04);
    }
    else if (status == CALC_OVERFLOW)
    {
        calc_row(result_y, " Result is outside the supported number range.", 0x04);
    }
    else
    {
        calc_row(result_y, " Invalid expression.", 0x04);
    }
}

static int scroll_calc_history(void)
{
    if (calc_api->version >= 7 && calc_api->scroll_region != 0)
    {
        int last_input_row = calc_api->screen_height - 2;
        calc_api->scroll_region(5, last_input_row, 2);
        calc_row(last_input_row - 1, "", 0x07);
        calc_row(last_input_row, "", 0x07);
        return 1;
    }
    calc_draw_ui();
    return 0;
}

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    (void)argc;
    (void)argv;
    if (api == 0 || api->version < 6 || api->getchar == 0 ||
        api->print == 0 || api->screen_width < 40 ||
        api->screen_width > CALC_MAX_WIDTH ||
        api->screen_height < 15 ||
        api->screen_height > CALC_MAX_HEIGHT)
    {
        return 1;
    }

    calc_api = api;
    char input[CALC_INPUT_MAX + 1];
    int length = 0;
    int input_y = 5;
    calc_draw_ui();
    input[0] = '\0';

    for (;;)
    {
        int key = api->getchar();
        if (key == 0)
        {
            continue;
        }
        if (key == 0xCD)
        {
            calc_clear();
            break;
        }
        if (key == '\b')
        {
            if (length > 0)
            {
                length--;
                input[length] = '\0';
                api->print(" ", 0x0F, 5 + length, input_y);
                calc_move_cursor(5 + length, input_y);
            }
        }
        else if (key == '\n' || key == '\r')
        {
            if (length > 0)
            {
                if (input_y >= api->screen_height - 2)
                {
                    if (scroll_calc_history())
                    {
                        input_y -= 2;
                    }
                    else
                    {
                        input_y = 5;
                    }
                }
                show_evaluation(input, input_y);
                input_y += 2;
                calc_row(input_y, " > ", 0x0F);
                length = 0;
                input[0] = '\0';
                calc_move_cursor(5, input_y);
            }
        }
        else if (allowed_input_char(key) && length < CALC_INPUT_MAX &&
                 5 + length < api->screen_width - 2)
        {
            input[length++] = (char)key;
            input[length] = '\0';
            char glyph[2] = {(char)key, '\0'};
            api->print(glyph, 0x0F, 5 + length - 1, input_y);
            calc_move_cursor(5 + length, input_y);
        }
    }
    return 0;
}
