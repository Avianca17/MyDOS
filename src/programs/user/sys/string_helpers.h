#ifndef MYDOS_USER_STRING_HELPERS_H
#define MYDOS_USER_STRING_HELPERS_H

static int equal(const char *left, const char *right)
{
    while (*left != 0 && *left == *right)
    {
        left++;
        right++;
    }
    return *left == *right;
}

#endif
