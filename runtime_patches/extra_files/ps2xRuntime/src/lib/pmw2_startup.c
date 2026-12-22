// Startup checks and messages. The runner is compiled for AVX2 and FMA. On an older CPU it would stop with an illegal instruction and
// no explanation, possibly before main(). This file must be compiled WITHOUT those extensions
// (-march=x86-64) and runs before every other constructor.
#if defined(_WIN32) && (defined(__x86_64__) || defined(_M_X64))
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#if defined(__GNUC__) || defined(__clang__)
#define PMW2_HAS_CPU_CHECK 1
#include <cpuid.h>
#endif

void pmw2ShowStartupMessage(const wchar_t *text, int fatal)
{
    if (GetEnvironmentVariableA("PMW2_TEST_EXIT_SEC", NULL, 0) != 0)
        return; // automated run
    MessageBoxW(NULL, text, L"Pac-Man World 2", MB_OK | (fatal ? MB_ICONERROR : MB_ICONWARNING));
}

#if defined(PMW2_HAS_CPU_CHECK)
static int hasRequiredCpu(void)
{
    unsigned a, b, c, d;
    if (!__get_cpuid(1, &a, &b, &c, &d))
        return 0;
    // SSE4.1, SSE4.2, POPCNT, FMA, OSXSAVE, AVX
    const unsigned need = (1u << 19) | (1u << 20) | (1u << 23) | (1u << 12) | (1u << 27) | (1u << 28);
    if ((c & need) != need)
        return 0;
    // The operating system must save the YMM registers.
    unsigned xcr0, high;
    __asm__ volatile("xgetbv" : "=a"(xcr0), "=d"(high) : "c"(0));
    if ((xcr0 & 6u) != 6u)
        return 0;
    return __get_cpuid_count(7, 0, &a, &b, &c, &d) && (b & (1u << 5)) != 0u; // AVX2
}

__attribute__((constructor(101))) static void checkCpu(void)
{
#if !defined(PMW2_CPU_CHECK_FORCE_FAIL)
    if (hasRequiredCpu())
        return;
#endif
    pmw2ShowStartupMessage(L"This game needs a processor with AVX2 and FMA support (Intel Core 4th generation, "
                           L"AMD Ryzen, or newer).\n\nIn a virtual machine or emulator, enable these instructions.",
                           1);
    ExitProcess(3);
}
#endif
#endif
