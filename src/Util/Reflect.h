#pragma once
#include "stdafx.h"
#include "Convert.h"
#include "Crc.h"
#include "TickTimer.h"
#include "Util\FilePreloader.h"

/*
	USEAGE:

	// Header file

	class MyClass
	{
		REFLECT_MEMBER_LIST()

	public:

		REFLECT(0)		int number1;
		REFLECT(1.5f)	float number2;

		MyClass()
		{
			ReflectBase::Initialize()
		}
	}

	// Source file

	#include "Header.h"

	#include "MyClass.inc"

	// Use Reflector.exe to generate .inc files
	// This can be handled with a custom build step

	ReflectItem MyClass::MemberList[] =
	{
		{ "number1", CLASS_OFFSET(MyClass,number1), int, 0 },
		{ "number2", CLASS_OFFSET(MyClass,number2), float, 1.5f },
	};
*/

#define CLASS_OFFSET(ClassName,Member) (size_t)(&((ClassName*)0)->Member)

// markup decorator class data members
// Reflector.exe looks for this to find which fields to expose
#define REFLECT(value)

//-----------------------------------------------------------------------------

enum ReflectType { Void, Bool, Int, Float, Color, StringType };

struct ReflectItem
{
	const char*	Name;
	unsigned	Offset;
	ReflectType	Type;
	double		Value;
};

//-----------------------------------------------------------------------------

#define RFX_BEGIN(Class) \
	template <typename Type> ReflectItem* MemberList_##Class( Type* ptr ) \
	{ \
		static ReflectItem list[] = \
		{

#define RFX_BOOL(Name,Value) { #Name, CLASS_OFFSET(Type,Name), Bool, Value },
#define RFX_INT(Name,Value) { #Name, CLASS_OFFSET(Type,Name), Int, Value },
#define RFX_FLOAT(Name,Value) { #Name, CLASS_OFFSET(Type,Name), Float, Value },
#define RFX_COLOR(Name,Value) { #Name, CLASS_OFFSET(Type,Name), Color, Value },
#define RFX_STRING(Name,Value) { #Name, CLASS_OFFSET(Type,Name), StringType, Value },

#define RFX_END(Class) \
			{ 0,0,Void,0 } \
		}; \
		return list; \
	}; \
	virtual ReflectItem* GetMemberList() \
	{ \
		return MemberList_##Class(this); \
	}


//-----------------------------------------------------------------------------

#define REFLECT_MEMBER_LIST() \
	static ReflectItem MemberList[]; \
	virtual ReflectItem* GetMemberList() { return MemberList; } \

#define REFLECT_INITIALIZE() \
	ReflectBase::Initialize();

#define REFLECT_CONSTRUCTOR(ClassName) \
	static ReflectItem MemberList[]; \
	ClassName() { REFLECT_INITIALIZE(); }

//-----------------------------------------------------------------------------
// String Utilities
//-----------------------------------------------------------------------------

	inline void StripComment(char* buffer)
	{
		char* ptr = strstr(buffer,"//");
		if (ptr != 0)
		{
			*ptr = 0; // terminate
		}
	}

	// clean white-space characters from begin/end of string
	inline void StripWhitespace(char* dest, size_t destSize, const char* src)
	{
		std::string str(src);

		const char* White = " \t\n\r";

		// trim leading
		std::string::size_type notwhite = str.find_first_not_of(White);
		str.erase(0,notwhite);

		notwhite = str.find_last_not_of(White);
		str.erase(notwhite+1);

		strncpy(dest, str.c_str(), destSize);
	}

//-----------------------------------------------------------------------------

class ReflectBase
{
public:

	virtual ReflectItem* GetMemberList() = 0;

	void Initialize()
	{
		InitializeMembers( this, GetMemberList() );
	}

	ReflectItem* Find(const char* name)
	{
		ReflectItem* item = GetMemberList();
		if (item != NULL)
		{
			while (item->Name != NULL)
			{
				if (stricmp(name,item->Name)==0)
				{
					return item;
				}
				item++;
			}
		}
		return NULL;
	}

#if 0
	void SetValue (const char* name, double value)
	{
	}
#endif

	bool SetValue (const char* name, const char* value)
	{
		ReflectItem* item = Find(name);
		if (item)
		{
			double number = 0;
			switch (item->Type)
			{
				case Int:
					number = Convert::ToInt(value);
					break;
				case Float:
					number = Convert::ToFloat(value);
					break;
				case Color:
					number = Convert::ToUnsigned(value);
					break;
				case Bool:
					number = (stricmp(value,"false")==0 || stricmp(value,"0")==0) ? 0 : 1;
					break;
#if 0
				case CrcType;
					number = CRC::Register(value);
					break;
#endif
				case StringType:
				{
					// Todo: store array length in ReflectItem and copy safely?
					int arrayLength = 32;
					strncpy_s( (char*)this + item->Offset, arrayLength, value, _TRUNCATE );
					return true;
				}
			}
			SetMemberValue(this, item, number);
			return true;
		}
		else
		{
			WARNING("Reflection class does not contain member: %s = %s\n", name, value);
			return false;
		}
	}

	// optional custom function to handle name prefix?
	virtual void Parse (const char* line)
	{
		const char* parm = line;
		const char* eq = strchr(parm,'=');
		if (eq != NULL)
		{
			char name[128];
			char value[128];
			strncpy_s(name, sizeof(name), parm, eq-parm);
			StripWhitespace(name, sizeof(name), name);
			StripWhitespace(value, sizeof(value), eq+1);
			SetValue(name,value);
		}
	}

	virtual bool Load (const char* fname)
	{
		TickTimer tick;
		tick.Start();
		bool success = false;
		PreloadedFile file( fname );
		if( file.IsLoaded() )
		{
			char buffer[256];
			char line[256];
			while ( file.fgets(buffer,sizeof(buffer)) )
			{
				StripComment(buffer);
				StripWhitespace(line,sizeof(line),buffer);
				if (line[0])
				{
					if (line[0] == '/' && line[1] == '/')
					{
						continue; // ignore comment lines
					}
					Parse(line);
				}
			}
			success = true;
		}
		else
		{
			WARNING( "Missing file = \"%s\"", fname );
			success = false;

		}
		tick.Stop("Load config.txt");
		return success;
	}

private:

	static void SetMemberValue(void* object, ReflectItem* item, double value)
	{
		void* ptr = (char*)object + item->Offset;
		switch (item->Type)
		{
			case Bool:
				*(bool*)ptr = (value != 0);
				break;
			case Int:
				*(int*)ptr = (int)value;
				break;
			case Float:
				*(float*)ptr = (float)value;
				break;
			case Color:
				*(D3DCOLOR*)ptr = (D3DCOLOR)value;
				break;
			case StringType:
				*(char*)ptr = 0; // Todo: support initialized strings?
				break;
			default:
				assert(false && "unknown type?");
				break;
		}
	}

	static void InitializeMembers(void* object, ReflectItem* memberList)
	{
		ReflectItem* item = memberList;
		while (item->Name != NULL)
		{
			SetMemberValue(object, item, item->Value);
			item++;
		}
	}
};