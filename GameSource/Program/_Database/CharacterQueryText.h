#ifndef CHARACTER_QUERY_TEXT_H
#define CHARACTER_QUERY_TEXT_H
#include <cstdarg>
#include <cstdio>
#include <cstring>
namespace CharacterQueryText
{
    // Use the existing bounded ANSI archive reader; reject hidden embedded NULs.
template<class Archive, size_t N>
inline BOOL ReadText(Archive& archive, char (&text)[N])
{
    const size_t before=archive.GetRemaining();
    if(!archive.ReadString(text,(int)N) || archive.IsOverrun())return FALSE;
    const size_t after=archive.GetRemaining();
    if(after>before || before-after<sizeof(int) ||
       before-after-sizeof(int)!=strlen(text))
    {
        text[0]=0;
        return FALSE;
    }
    return TRUE;
}

inline BOOL IsBankPin(const char* pin)
    {
        if(!pin || strlen(pin)!=4) return FALSE;
        for(size_t i=0;i<4;++i) if(pin[i]<'0' || pin[i]>'9') return FALSE;
        return TRUE;
    }
    // Every failure clears the result so a caller cannot execute a SQL prefix.
    inline BOOL Format(char* output, size_t capacity, const char* format, ...)
    {
        if( !output || !capacity ) return FALSE;
        va_list args;
        va_start(args, format);
        const int length = vsnprintf(output, capacity, format, args);
        va_end(args);
        if( length < 0 || (size_t)length >= capacity ) { output[0] = 0; return FALSE; }
        return TRUE;
    }
    inline BOOL Append(char* output, size_t capacity, const char* text)
    {
        if( !output || !capacity || !text ) return FALSE;
        const char* end = (const char*)memchr(output, 0, capacity);
        if( !end ) { output[0] = 0; return FALSE; }
        const size_t used = end - output;
        const size_t added = strlen(text);
        if( added >= capacity - used ) { output[0] = 0; return FALSE; }
        memcpy(output + used, text, added + 1);
        return TRUE;
    }
}
#endif
