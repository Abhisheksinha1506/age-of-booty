#include "stdafx.h"
#include "PerfTiming.h"
#include "Util\String.h"

void FreeNode(struct PerfNode* node);

//-----------------------------------------------------------------------------

struct PerfNode
{
	double		Time;
	const char* Name;	// static string
	PerfNode*   Next;
	PerfNode*   Child;

	PerfNode()
	{
		Time = 0;
		Name = NULL;
		Next = NULL;
		Child = NULL;
	}

	void DestroyChildren()
	{
		PerfNode* ptr = Child;
		Child = NULL;
		while (ptr != NULL)
		{
			PerfNode* next = ptr->Next;
			ptr->DestroyChildren();
			FreeNode(ptr);
			ptr = next;
		}
	}

	void AddToPIX(const char* prefix)
	{
		CharString<128> name;
		name.Set( prefix );
		if (Name != NULL)
		{
			name.Append(":");
			name.Append(Name);
			float time = (float)(1000.0 * Time);
			PIXAddNamedCounter( time, name.c_str() );
		}
		for (PerfNode* ptr = Child; ptr != NULL; ptr=ptr->Next)
		{
			ptr->AddToPIX( name.c_str() );
		}
	}

	PerfNode* FindChild(const char* name)
	{
		for (PerfNode* ptr = Child; ptr != NULL; ptr=ptr->Next)
		{
			if (ptr->Name == name)
			{
				return ptr;
			}
		}
		return NULL;
	}

	void AddChild(PerfNode* perf)
	{
		perf->Next = Child;
		Child = perf;
	}
};

//-----------------------------------------------------------------------------

struct NodeAllocator
{
	static const int Max = 256;

	PerfNode m_nodeArray[Max];
	PerfNode* m_freeNodes[Max];
	unsigned m_freeCount;

	NodeAllocator()
	{
		Reset();
	}

	void Reset()
	{
		m_freeCount = Max;
		for (unsigned i=0; i<Max; ++i)
		{
			m_freeNodes[i] = &m_nodeArray[i];
		}
	}

	PerfNode* Alloc()
	{
		if (m_freeCount > 0)
		{
			PerfNode* node = m_freeNodes[ --m_freeCount ];
			return node;
		}
		return NULL;
	}

	void Free(PerfNode* node)
	{
		ASSERT(node != NULL);
		ASSERT(m_freeCount < countof(m_freeNodes));
		ASSERT(node >= &m_nodeArray[0] && node <= &m_nodeArray[Max-1]);
		m_freeNodes[ m_freeCount++ ] = node;
	}
};

NodeAllocator s_allocator;

static PerfNode s_RootNode;

PerfNode* StackTop = NULL;

//-----------------------------------------------------------------------------

void FreeNode(struct PerfNode* node)
{
	s_allocator.Free(node);
}

void ResetTimingData()
{
	s_RootNode.AddToPIX("");
	s_RootNode.DestroyChildren();
	ASSERT(s_allocator.m_freeCount == s_allocator.Max);
}

void SpewTimingData()
{
#if 0 // Todo?
	TimingMap::iterator it;
	for( it = s_Timings.begin(); it != s_Timings.end(); it++ )
	{
		char msg[1024];
		sprintf( msg, "%s - %f\n", it->first, 1000.0 * it->second );
		Debug::Print( msg );
	}
#endif
}

//-----------------------------------------------------------------------------

PerfTiming::PerfTiming( const char* name )
{
	Name = name;
	Start = Global.GetTimeDouble();

	Parent = (StackTop != NULL) ? StackTop : &s_RootNode;
	Node = Parent->FindChild( Name );

	if (Node == NULL)
	{
		Node = s_allocator.Alloc();
		Node->Name = Name;
		Node->Child = NULL;
		Node->Next = NULL;
		Node->Time = 0;
		Parent->AddChild( Node );
	}
	StackTop = Node;
}

PerfTiming::~PerfTiming()
{
	ASSERT(StackTop == Node);
	StackTop = Parent;

	double duration = Global.GetTimeDouble() - Start;
	Node->Time += duration;
}
