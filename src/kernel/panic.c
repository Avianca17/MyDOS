#include <mydos.h>

static const char *const exclamation_pattern[] = {
    " ## ",
    "####",
    "####",
    " ## ",
    "    ",
    " ## "};

static const char *const exception_names[32] = {
    [0x00] = "Divide-by-Zero Error (#DE)",
    [0x01] = "Debug Exception (#DB)",
    [0x02] = "Non-Maskable Interrupt (#NMI)",
    [0x03] = "Breakpoint Exception (#BP)",
    [0x04] = "Overflow Exception (#OF)",
    [0x05] = "Bound Range Exceeded (#BR)",
    [0x06] = "Invalid Opcode (#UD)",
    [0x07] = "Device Not Available (#NM)",
    [0x08] = "Double Fault (#DF)",
    [0x09] = "Coprocessor Segment Overrun",
    [0x0A] = "Invalid TSS (#TS)",
    [0x0B] = "Segment Not Present (#NP)",
    [0x0C] = "Stack-Segment Fault (#SS)",
    [0x0D] = "General Protection Fault (#GP)",
    [0x0E] = "Page Fault (#PF)",
    [0x0F] = "Reserved Exception",
    [0x10] = "x87 FPU Floating-Point Error (#MF)",
    [0x11] = "Alignment Check (#AC)",
    [0x12] = "Machine Check (#MC)",
    [0x13] = "SIMD Floating-Point Exception (#XM)",
    [0x14] = "Virtualization Exception (#VE)",
    [0x15] = "Control Protection Exception (#CP)",
    [0x16] = "Reserved Exception",
    [0x17] = "Reserved Exception",
    [0x18] = "Reserved Exception",
    [0x19] = "Reserved Exception",
    [0x1A] = "Reserved Exception",
    [0x1B] = "Reserved Exception",
    [0x1C] = "Hypervisor Injection Exception",
    [0x1D] = "VMM Communication Exception",
    [0x1E] = "Security Exception",
    [0x1F] = "Reserved Exception"};

static void print_centered(const char *prefix, const char *body, int y)
{
    int prefix_len = prefix ? strlen(prefix) : 0;
    int body_len = body ? strlen(body) : 0;
    int total_len = prefix_len + body_len;

    int x = (vga_screen_width() - total_len) / 2;
    if (x < 1)
        x = 1;

    if (prefix && prefix[0] != '\0')
    {
        print(prefix, WHITE, x, y);
    }
    if (body && body[0] != '\0')
    {
        print(body, WHITE, x + prefix_len, y);
    }
}

static void panic_draw_mascot(int x, int y)
{
    static const char *const rows[] = {
        "       X", "      /", "      |", "   -----------",
        " #-------------#", "  |           |", "  |   O    O  |",
        "  |           |", "  |           |", "  |/\\/\\/\\/\\/\\/|"};
    for (unsigned int row = 0; row < 10; row++)
    {
        print(rows[row], WHITE, x, y + (int)row);
    }
}

static void print_register_pair(const char *left_name, unsigned int left_value, const char *right_name, unsigned int right_value, int y)
{
    char left_hex[11];
    char right_hex[11];
    itohex(left_value, left_hex);
    itohex(right_value, right_hex);

    int x = (vga_screen_width() - (int)(strlen(left_name) + strlen(right_name) + 26u)) / 2;
    if (x < 0)
    {
        x = 0;
    }

    print(left_name, WHITE, x, y);
    x += strlen(left_name);
    print(": ", WHITE, x, y);
    x += 2;
    print(left_hex, WHITE, x, y);
    x += 12;

    print(right_name, WHITE, x, y);
    x += strlen(right_name);
    print(": ", WHITE, x, y);
    x += 2;
    print(right_hex, WHITE, x, y);
}

static void panic_render(unsigned int code, const char *exception_name, const char *message, const struct registers *regs) __attribute__((noreturn));

static void panic_render(unsigned int code, const char *exception_name, const char *message, const struct registers *regs)
{
    __asm__ volatile("cli");

    pc_speaker_beep();
    clear_screen();
    panic_draw_mascot(2, 2);
    draw_pattern(exclamation_pattern, 4, 6, WHITE, 20, 2);

    print_centered("", "KERNEL PANIC!", 10);
    print_centered("", "Please reboot your computer.", 12);

    char hex_buf[11];
    itohex(code, hex_buf);
    print_centered("Code: ", hex_buf, 14);

    if (exception_name && exception_name[0] != '\0')
    {
        print_centered("Exception: ", exception_name, 15);
    }
    if (message && message[0] != '\0')
    {
        print_centered("Error: ", message, 17);
    }
    if (regs != 0 && vga_screen_height() >= 25)
    {
        print_register_pair("EAX", regs->eax, "EBX", regs->ebx, 19);
        print_register_pair("ECX", regs->ecx, "EDX", regs->edx, 20);
        print_register_pair("ESI", regs->esi, "EDI", regs->edi, 21);
        print_register_pair("EBP", regs->ebp, "ESP", regs->esp, 22);
        print_register_pair("EIP", regs->eip, "EFLAGS", regs->eflags, 23);
    }
    move_cursor(vga_screen_width() - 1, vga_screen_height() - 1);
    while (1)
    {
        __asm__ volatile("hlt");
    }
}

void panic(const char *message)
{
    panic_code(0x00000001, message);
}

void panic_code(unsigned int code, const char *message)
{
    panic_render(code, 0, message, 0);
}

void panic_exception(unsigned char vector, unsigned int error_code,
                     const char *extra_msg, const struct registers *regs)
{
    const char *name = (vector < 32 && exception_names[vector]) ? exception_names[vector] : "Unknown CPU Exception";
    unsigned int code = (error_code != 0) ? error_code : (unsigned int)vector;
    panic_render(code, name, extra_msg, regs);
}
