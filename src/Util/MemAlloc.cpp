#include "stdafx.h"
#include "DebugChannel.h"

// Note: tracking memory allocations currently slows down XMemFree() calls,
// so it should not be left ON as a general feature.
#ifdef _DEBUG
	#define TRACK_MEMORY 1
#else
	#define TRACK_MEMORY 0
#endif

//-----------------------------------------------------------------------------

namespace MEM
{
#if !TRACK_MEMORY
	void Add(void* ptr, DWORD att)
	{
	}
	void Remove(void* ptr)
	{
	}
#else
	int m_pointerCount = 0;
	void* m_pointerList[65536];
	DWORD m_attribList[65536];

	void Add(void* ptr, DWORD att)
	{
		if (ptr != NULL)
		{
			if (m_pointerCount < countof(m_pointerList))
			{
				m_pointerList[ m_pointerCount ] = ptr;
				m_attribList[ m_pointerCount ] = att;
				m_pointerCount += 1;
			}
			else
			{
				assert(false); // out of bounds!
			}
		}
	}

	// WARNING: linear search is not that slow, but it may cause frame-rate stuttering in debug!
	void Remove(void* ptr)
	{
		if (ptr != NULL)
		{
			for (int i=0; i<m_pointerCount; ++i)
			{
				if (m_pointerList[i] == ptr)
				{
					m_pointerList[i] = NULL;
					if (i+1 < m_pointerCount)
					{
						m_pointerList[i] = m_pointerList[ m_pointerCount-1 ];
						m_attribList[i] = m_attribList[ m_pointerCount-1 ];
					}
					m_pointerCount -= 1;
					return;
				}
			}
			ASSERT_MESSAGE(false, "pointer not found?");
		}
	}

	int NumAllocs()
	{
		return m_pointerCount;
	}
	int TotalUsed()
	{
		int total = 0;
		for (int i=0; i<m_pointerCount; ++i)
		{
			int sz = XMemSizeDefault( m_pointerList[i], m_attribList[i] );
			total += sz;
		}
		return total;
	}
	int SmallBlocks(int size)
	{
		int count = 0;
		for (int i=0; i<m_pointerCount; ++i)
		{
			int sz = XMemSizeDefault( m_pointerList[i], m_attribList[i] );
			if (sz <= size)
			{
				count += 1;
			}
		}
		return count;
	}
#endif
};

//-----------------------------------------------------------------------------

// Todo: implement a small-block heap to avoid memory fragmentation?
// NOTE: 2329 of 2390 allocations are 4KB or less in size (Sep-24-2007)
VOID* WINAPI XMemAlloc( SIZE_T size, DWORD attributes )
{
	VOID* ptr = XMemAllocDefault(size,attributes);
	MEM::Add(ptr,attributes);
	return ptr;
}

VOID WINAPI XMemFree( VOID* pMemory, DWORD dwAllocAttributes )
{
	MEM::Remove( pMemory );
	XMemFreeDefault(pMemory, dwAllocAttributes);
}

SIZE_T WINAPI XMemSize( VOID* pAddress, DWORD dwAllocAttributes )
{
	return XMemSizeDefault(pAddress, dwAllocAttributes);
}

//-----------------------------------------------------------------------------

#if TRACK_MEMORY

VOID RCmdMemory( int argc, char* argv[] )
{
	int count = MEM::NumAllocs();
	DebugChannel.Printf("Num Allocations = %d\n", count);

	int total = MEM::TotalUsed() / 1024;
	DebugChannel.Printf("Total Memory Used = %d KB\n", total);

	int ssmall = MEM::SmallBlocks(4096);
	DebugChannel.Printf("Total Small Blocks (4KB or less) = %d\n", ssmall);
}

CONSOLE("mem", RCmdMemory, "List memory usage statistics");

#endif

//-----------------------------------------------------------------------------

#ifdef _DEBUG // HeapWalk function only available in debug XAPI libs

VOID RCmdHeapWalk( int argc, char* argv[] )
{
	HANDLE heap = GetProcessHeap();
	if (HeapLock(heap))
	{
		int numBlocks = 0;
		int numFree = 0;
		int numUsed = 0;
		int overhead = 0;
		PROCESS_HEAP_ENTRY entry;
		entry.lpData = NULL;
		while (HeapWalk(heap, &entry))
		{
			numBlocks += 1;
			int size = entry.cbData;
			overhead += entry.cbOverhead;
			if (entry.wFlags & PROCESS_HEAP_ENTRY_BUSY)
			{
				numUsed += size;
			}
			else
			{
				numFree += size;
			}
		}
		HeapUnlock(heap);
		DebugChannel.Printf("HeapWalk\n");
		DebugChannel.Printf("  Number of blocks = %d\n", numBlocks);
		DebugChannel.Printf("  Overhead = %d KB\n", overhead/1024);
		DebugChannel.Printf("  Used memory = %d KB\n", numUsed/1024);
		DebugChannel.Printf("  Free memory = %d KB\n", numFree/1024);
	}
	else
	{
		DebugChannel.Printf("Heap not avialable.\n");
	}
}

CONSOLE("HeapWalk", RCmdHeapWalk, "walk the process heap and report statistics");

#endif
