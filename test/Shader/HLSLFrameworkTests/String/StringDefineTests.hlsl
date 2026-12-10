
#include "/Test/STF/ShaderTestFramework.hlsli"
#include "/Test/TTL/string.hlsli"

[numthreads(1,1,1)]
void Test()
{
    CREATE_STRING(actual, TEST_STRING);
    CREATE_STRING(expected, EXPECTED_STRING);

    ASSERT(AreEqual, actual.Size, expected.Size);
    const uint wordCount = ttl::aligned_offset(actual.Size, sizeof(uint)) / sizeof(uint);
    for (uint i = 0; i < wordCount; ++i)
    {
        ASSERT(AreEqual, actual.Data[i], expected.Data[i]);
    }
}
