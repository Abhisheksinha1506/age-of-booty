#pragma once

typedef unsigned CrcValue;

struct CRC
{
	static const int Invalid = 0;

	CrcValue Id;
	const char* Name;

	CRC()
	{
		Id = Invalid;
		Name = NULL;
	}

	CRC (const char* name)
	{
		Id = Register(name);
		Name = Lookup(Id);
	}

	// Todo?
	//static bool IsDefined (CrcValue id);
	//static bool IsDefined (const char* name);

	bool operator < ( CRC a ) const { return Id < a.Id; }
	bool operator == ( CRC a ) const { return Id == a.Id; }

	static CrcValue Register (const char* name);
	static const char* Lookup (CrcValue id);
};

CrcValue CRC32 (const char* text);
CrcValue CRC32 (const void* data, unsigned length);
