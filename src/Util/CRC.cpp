#include "stdafx.h"
#include "CRC.h"

//-----------------------------------------------------------------------------

typedef std::map< CrcValue, const char* > CrcMap;

CrcMap CrcDatabase; 

//-----------------------------------------------------------------------------

const char* CRC::Lookup (CrcValue id)
{
	if (id != CRC::Invalid)
	{
		CrcMap::iterator it = CrcDatabase.find(id);
		if (it != CrcDatabase.end())
		{
			return it->second;
		}
		return "CRC::Undefined";
	}
	return "CRC::Invalid";
}

//-----------------------------------------------------------------------------

CrcValue CRC::Register (const char* name)
{
	if (name != NULL && name[0] != 0)
	{
		CrcValue id = CRC32(name);
		CrcMap::iterator it = CrcDatabase.find(id);
		if (it == CrcDatabase.end())
		{
			CrcDatabase[id] = strdup(name); // Todo: store in concat buffer?
			return id;
		}
		else
		{
			const char* orig = it->second;
			if (strcmp(name,orig) != 0)
			{
				ERROR("CRC32: string collision '%s' and '%s' have same CrcValue.",orig,name);
			}
			return id;
		}
	}
	return CRC::Invalid;
}

//-----------------------------------------------------------------------------

void CrcTest()
{
#ifdef _DEBUG
	TickTimer ticks;
	ticks.Start();
	FILE* file = fopen("crc.txt","rt");
	if (file)
	{
		char buffer[256];
		char line[256];
		while ( fgets(buffer,sizeof(buffer),file) )
		{
			StripWhitespace(line,sizeof(line),buffer);
			if (line[0])
			{
				CRC::Register(line);
			}
		}
		fclose(file);
	}
	ticks.Stop("CrcTest");
#endif
}

//-----------------------------------------------------------------------------

#define CRC_NAME			"CRC-32"
#define POLYNOMIAL			0x04C11DB7
#define INITIAL_REMAINDER	0xFFFFFFFF
#define FINAL_XOR_VALUE		0xFFFFFFFF
#define CHECK_VALUE			0xCBF43926

/*
 * Derive parameters from the standard-specific parameters in crc.h.
 */
#define WIDTH    (8 * sizeof(CrcValue))
#define TOPBIT   (1 << (WIDTH - 1))

#define REFLECT_DATA(X)			((unsigned char) Reflect((X), 8))

#define REFLECT_REMAINDER(X)	((CrcValue) Reflect((X), WIDTH))

//-----------------------------------------------------------------------------

// Reorder the bits of a binary sequence, by reflecting them about the middle position.
// Returns the reflection of the original data.
static unsigned Reflect(unsigned data, unsigned nBits)
{
	unsigned reflection = 0x00000000;

	// Reflect the data about the center bit.
	for (unsigned bit = 0; bit < nBits; ++bit)
	{
		// If the LSB bit is set, set the reflection of it.
		if (data & 0x01)
		{
			reflection |= (1 << ((nBits - 1) - bit));
		}
		data = (data >> 1);
	}

	return (reflection);
}


//-----------------------------------------------------------------------------

static bool CrcReady = false;
static CrcValue crcTable[256];

// Populate the partial CRC lookup table.
void CrcInit(void)
{
    CrcValue	   remainder;

    // Compute the remainder of each possible dividend.
    for (int dividend = 0; dividend < 256; ++dividend)
    {
		// Start with the dividend followed by zeros.
        remainder = dividend << (WIDTH - 8);

		// Perform modulo-2 division, a bit at a time.
        for (int bit = 8; bit > 0; --bit)
        {
			// Try to divide the current data bit.
            if (remainder & TOPBIT)
            {
                remainder = (remainder << 1) ^ POLYNOMIAL;
            }
            else
            {
                remainder = (remainder << 1);
            }
        }

		// Store the result into the table.
        crcTable[dividend] = remainder;
    }
}

//-----------------------------------------------------------------------------

CrcValue CRC32(const void* data, unsigned dataLength)
{
	if (!CrcReady)
	{
		CrcReady = true;
		CrcInit();
		//CrcTest();
	}

    CrcValue remainder = INITIAL_REMAINDER;

    // Divide the message by the polynomial, a byte at a time.
    for (unsigned i=0; i < dataLength; ++i)
    {
		unsigned char b = ((unsigned char*)data)[i];
        unsigned char ch = REFLECT_DATA(b) ^ (remainder >> (WIDTH - 8));
  		remainder = crcTable[ch] ^ (remainder << 8);
    }

    // The final remainder is the CRC.
	CrcValue result = (REFLECT_REMAINDER(remainder) ^ FINAL_XOR_VALUE);
    return result;
}

//-----------------------------------------------------------------------------

CrcValue CRC32 (const char* text)
{
	if (text != NULL)
	{
		unsigned length = strlen(text);
		return CRC32(text,length);
	}
	return CRC::Invalid;
}


