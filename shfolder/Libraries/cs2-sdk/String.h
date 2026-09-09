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


struct CBufferString
{
    // Lower 30 bits = Current string length / capacity flags
    // Bit 31 (0x40000000) = SSO Flag. If 0, string is on the Heap. If 1, string is Inline.
    uint32_t m_nFlagsAndLength;

    // Explicit padding to keep 64-bit alignment intact for the union pointer
    uint32_t m_nPadding;

    union
    {
        // Option A: Active when (m_nFlagsAndLength & 0x40000000) == 0
        char* m_pHeapBuffer;

        // Option B: Active when (m_nFlagsAndLength & 0x40000000) != 0
        // Source 2 typically leaves a 16-to-32 byte inline stack buffer
        char m_szInlineBuffer[16];
    } m_Storage;

    // --- High-Utility C++ Helper Methods ---

    // Safely resolves whether to pull text from the stack or heap
    const char* GetCStr() const
    {
        if ((m_nFlagsAndLength & 0x40000000) == 0)
        {
            return m_Storage.m_pHeapBuffer ? m_Storage.m_pHeapBuffer : "";
        }
        return m_Storage.m_szInlineBuffer;
    }

    char* GetCStr()
    {
        if ((m_nFlagsAndLength & 0x40000000) == 0)
        {
            return m_Storage.m_pHeapBuffer;
        }
        return m_Storage.m_szInlineBuffer;
    }

    // Returns the exact string length by stripping away Valve's allocation flags
    uint32_t GetLength() 
    {
        return m_nFlagsAndLength & 0x3FFFFFFF;
    }

    // Replicates the clean logic seen in your sub_18001EC70 decompile
    void Clear()
    {
        char* ptr = GetCStr();
        if (ptr && GetLength() > 0)
        {
            *ptr = '\0'; // Null-terminate string at head
        }
        m_nFlagsAndLength &= 0xC0000000; // Reset length bits, preserve SSO flags
    }
};
