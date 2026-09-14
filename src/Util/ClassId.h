#pragma once

struct RawClassId
{
	const char* ClassName;

	RawClassId(const char* name)
	{
		ClassName = name;
	}
};

typedef RawClassId* ClassId;

#define DEFINE_CLASS_ID(class_name) \
	public: \
	static ClassId StaticClassId() \
	{ \
		static RawClassId id(#class_name); \
		return &id; \
	} \
	virtual ClassId GetClassId() { return StaticClassId(); } \
	private:
