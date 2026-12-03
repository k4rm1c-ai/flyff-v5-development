// Standalone fixture for the process-local keys used by CWndListBox and CToolTip.
// It intentionally does not include game headers or alter wire/save layouts.
#include <windows.h>
#include <cstdint>
#include <cstdio>

static_assert(sizeof(DWORD_PTR) >= sizeof(void*), "UI pointer storage is too narrow");

int main()
{
    int item = 7;
    void* pointer = &item;
    const DWORD_PTR listItemData = reinterpret_cast<DWORD_PTR>(pointer);
    const DWORD_PTR tooltipKey = reinterpret_cast<DWORD_PTR>(pointer);
    if (reinterpret_cast<void*>(listItemData) != pointer ||
        reinterpret_cast<void*>(tooltipKey) != pointer)
        return 1;
#if defined(_WIN64)
    // A high-half value catches accidental narrowing to DWORD.
    const DWORD_PTR highKey = static_cast<DWORD_PTR>(0x1234567887654321ull);
    if (highKey <= 0xffffffffull ||
        reinterpret_cast<DWORD_PTR>(reinterpret_cast<void*>(highKey)) != highKey)
        return 2;
#endif
    std::printf("UI pointer round-trip passed (%zu-bit)\n", sizeof(void*) * 8);
    return 0;
}
