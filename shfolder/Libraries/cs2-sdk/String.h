#pragma once
class CUtlString
{
  public:
    const char* Get() const
    {
        return m_pString ? m_pString : "";
    }
    operator const char*() const
    {
        return Get();
    }



    // sometimes also:
    // int Length() const;
    // bool IsEmpty() const;

  private:
    char* m_pString; // owned pointer (or null)
};
struct CUtlBuffer
{
    void* m_pMemory; // Указатель на сырые данные в памяти
    int m_nAllocationSize;
    int m_nGet; // Текущая позиция чтения
    int m_nPut; // Текущая позиция записи
};
struct CBufferString
{
    int m_nLength;
    int m_nAllocatedSize;
    union
    {
        char* m_pString;
        char m_szString[8];
    };

    CBufferString()
        : m_nLength(0), m_nAllocatedSize(0x80000000 | 0x40000000 | 8)
    {
        m_pString = nullptr;
    }
};